// Result depth gate for Safe C++: take a borrow, change what it points into, use the borrow.
//
// Part "user": the borrow is the result (or an out-parameter) of a checked function with no written
// lifetime. The oracle is the proved rule (safe-c-lean/SafeCxx/Compose.lean, retStep): the result holds
// the argument's loans extended by `**`, so every change below that may free memory ends it. Every
// program here must be refused; one the compiler accepts is looser than the model and fails the gate,
// whether or not ASan fires.
//
// Part "library": the borrow comes straight from library members (the table in safecxx-std.apinotes and
// the standard view members keep an exact depth there, which the model does not prove). The oracle is
// ASan: a program the compiler accepts is built as plain C++ and run; a report is a wrong table entry.
//
//   bun gen.ts [--check] [--part user|library] [--filter REGEX] [--every N] [--jobs N] [--out DIR] [--list]
//
// --every N keeps one program in N (by a hash of its id); the gate runs --every 5, a full run takes hours. CXX and ASAN_CXX as in ../conformance.
import { mkdirSync, writeFileSync, existsSync, rmSync } from "node:fs";
import { join, resolve } from "node:path";
import { tmpdir } from "node:os";

const argv = process.argv.slice(2);
const opt = (k: string) => (argv.indexOf(k) >= 0 ? argv[argv.indexOf(k) + 1] : undefined);
const CHECK = argv.includes("--check");
const PART = opt("--part");
const FILTER = opt("--filter") ? new RegExp(opt("--filter")!) : null;
const EVERY = Number(opt("--every") ?? 1);
const JOBS = Number(opt("--jobs") ?? 3);
const OUT = resolve(opt("--out") ?? join(tmpdir(), "safe-cxx-resultdepth"));
const ROOT = resolve(import.meta.dir, "../../../..");
const CXX = process.env.CXX ?? join(ROOT, "build.noindex/bin/clang++");
const HOMEBREW = "/opt/homebrew/opt/llvm/bin/clang++";
const ASAN_CXX = process.env.ASAN_CXX ?? (existsSync(HOMEBREW) ? HOMEBREW : "/usr/bin/clang++");

const HEAD = `#include <array>
#include <cstdio>
#include <deque>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>
struct Leaf { int value = 7; };
// name is past the short-string buffer, so replacing it frees heap memory.
struct Node {
  std::vector<Node> children;
  std::string name = std::string(64, 'x');
  std::unique_ptr<Leaf> next = std::make_unique<Leaf>();
  std::optional<std::vector<int>> opt;
  int value = 42;
  int arr[4] = {1, 2, 3, 4};
};
using Sp = std::span<Node>;
using CSp = std::span<const Node>;
using It = std::vector<Node>::iterator;
static void fill(Node &n, int depth = 2) {
  n.opt.emplace(4, 1);
  if (depth == 0) return;
  n.children.resize(2);
  for (Node &c : n.children) fill(c, depth - 1);
}
`;
const BIG = "1u << 16";

type Prog = { id: string; part: "user" | "library"; src: string; control: string };
const progs: Prog[] = [];

// ---------------------------------------------------------------------------------------------
// Part "user": parameter kind x result kind x change.

const W = `struct [[clang::lifetime_params(x)]] W { [[clang::lifetime(x)]] Sp s; explicit W(Sp s) : s(s) {} };\n`;
// [id, parameter, a Node glvalue reached from it, the argument in main]
const PARAMS: [string, string, string, string][] = [
  ["sp", "Sp p", "p[0]", "Sp(roots)"], ["spref", "Sp &p", "p[0]", "a"], ["cspref", "const Sp &p", "p[0]", "a"],
  ["csp", "CSp p", "p[0]", "CSp(roots)"], ["node", "Node &p", "p", "roots[0]"], ["cnode", "const Node &p", "p", "roots[0]"],
  ["vec", "std::vector<Node> &p", "p[0]", "roots"], ["cvec", "const std::vector<Node> &p", "p[0]", "roots"],
  ["it", "It p", "(*p)", "roots.begin()"], ["w", "W p", "p.s[0]", "W(Sp(roots))"], ["wref", "const W &p", "p.s[0]", "w"],
  ["front", "Sp p", "p.front()", "Sp(roots)"], ["sub", "Sp p", "p.subspan(0)[0]", "Sp(roots)"],
];
// [id, result type, the result built from Node glvalue N, how main reads r]
const RESULTS: [string, string, string, string][] = [
  ["kids", "Sp", "Sp(N.children)", "r[0].value"], ["ckids", "CSp", "CSp(N.children)", "r[0].value"],
  ["grand", "Sp", "Sp(N.children[0].children)", "r[0].value"], ["kid_ref", "Node &", "N.children[0]", "r.value"],
  ["ckid_ref", "const Node &", "N.children[0]", "r.value"], ["kid_int", "int &", "N.children[0].value", "r"],
  ["ckid_int", "const int &", "N.children[0].value", "r"], ["name", "std::string_view", "std::string_view(N.name)", "r[0]"],
  ["name_ref", "const std::string &", "N.name", "r[0]"], ["kid_it", "It", "N.children.begin()", "r->value"],
  ["next", "Leaf &", "*N.next", "r.value"], ["next_int", "const int &", "N.next->value", "r"],
  ["opt", "std::span<int>", "std::span<int>(*N.opt)", "r[0]"], ["opt_ref", "int &", "(*N.opt)[0]", "r"],
  ["arr", "std::span<int>", "std::span<int>(N.arr)", "r[0]"], ["kidsvec", "std::vector<Node> &", "N.children", "r[0].value"],
  ["kid_name", "std::string_view", "std::string_view(N.children[0].name)", "r[0]"], ["w", "W", "W(Sp(N.children))", "r.s[0].value"],
];
const SETUP = `std::vector<Node> roots(1); fill(roots[0]); Sp a(roots); W w{Sp(roots)};`;
const MUTS: [string, string][] = [
  ["grow_kids", `roots[0].children.reserve(${BIG});`], ["grow_grand", `roots[0].children[0].children.reserve(${BIG});`],
  ["assign_elem", `roots[0] = Node{};`], ["clear", `roots.clear(); roots.shrink_to_fit();`],
  ["name", `roots[0].name = std::string(300, 'y');`], ["next", `roots[0].next = std::make_unique<Leaf>();`],
  ["opt", `roots[0].opt.reset();`], ["via_a", `a[0].children.reserve(${BIG});`], ["via_w", `w.s[0].children.reserve(${BIG});`],
  ["swap_kids", `std::vector<Node> other(1); roots[0].children.swap(other); other.clear(); other.shrink_to_fit();`],
  ["move_out", `std::vector<Node> other = std::move(roots[0].children); other.clear(); other.shrink_to_fit();`],
  ["move_elem", `Node other = std::move(roots[0]); other.children.clear(); other.children.shrink_to_fit();`],
];
const AUTO = new Set(["Sp", "CSp", "It", "std::string_view", "std::span<int>", "W"]);
const main = (pre: string, mut: string, use: string) => `int main() { ${pre} ${mut} std::printf("%d\\n", (int)${use}); }\n`;
for (const [pn, pt, reach, arg] of PARAMS)
  for (const [rn, rt, rexpr, use] of RESULTS) {
    const f = `${rt} f(${pt}) { return ${rexpr.replaceAll("N", reach)}; }\n`;
    const pre = `${SETUP} ${AUTO.has(rt) ? "auto" : rt} r = f(${arg});`;
    for (const [mn, mut] of MUTS)
      progs.push({ id: `user-r-${pn}-${rn}-${mn}`, part: "user", src: HEAD + W + f + main(pre, mut, use), control: HEAD + W + f + main(pre, "", use) });
  }
// The function stores the borrow in the caller's variable.
const OUTS: [string, string, string, string, string][] = [
  ["osp", "Sp &out", "out = Sp(N.children);", "Sp r;", "r[0].value"], ["osv", "std::string_view &out", "out = N.name;", "std::string_view r;", "r[0]"],
  ["ovec", "std::vector<Sp> &out", "out.push_back(Sp(N.children));", "std::vector<Sp> r;", "r[0][0].value"],
  ["oit", "It &out", "out = N.children.begin();", "It r = roots.begin();", "r->value"],
];
for (const [pn, pt, reach, arg] of PARAMS)
  for (const [on, ot, ost, odecl, use] of OUTS) {
    const f = `void f(${pt} [[clang::lifetime_capture_by(out)]], ${ot}) { ${ost.replaceAll("N", reach)} }\n`;
    const pre = `${SETUP} ${odecl} f(${arg}, r);`;
    for (const [mn, mut] of MUTS)
      progs.push({ id: `user-o-${pn}-${on}-${mn}`, part: "user", src: HEAD + W + f + main(pre, mut, use), control: HEAD + W + f + main(pre, "", use) });
  }
{
  // The function re-points the caller's own view deeper.
  const f = `void f(Sp &out) { out = Sp(out[0].children); }\n`;
  const pre = `${SETUP} Sp r(roots); f(r);`;
  for (const [mn, mut] of MUTS)
    progs.push({ id: `user-o-self-${mn}`, part: "user", src: HEAD + W + f + main(pre, mut, "r[0].value"), control: HEAD + W + f + main(pre, "", "r[0].value") });
}

// ---------------------------------------------------------------------------------------------
// Part "library": owner x way to a Node x what is taken from the Node x change.

// [id, declaration of the owner `o`, ways to a Node glvalue from `o`, changes to the owner itself]
const OWNERS: [string, string, string[], string[]][] = [
  ["vector", `std::vector<Node> o(2); for (Node &n : o) fill(n);`,
    ["o[0]", "o.front()", "o.at(0)", "*o.begin()", "o.back()", "*std::next(o.begin(), 1)", "*o.rbegin()", "Sp(o)[0]", "Sp(o).front()", "Sp(o).first(1)[0]", "Sp(o).subspan(1)[0]", "*Sp(o).begin()", "std::as_const(o)[0]"],
    [`o.reserve(${BIG});`, "o.clear(); o.shrink_to_fit();", "o.resize(64);", "o.erase(o.begin());", "o.insert(o.begin(), Node{});", "o.emplace_back();o.emplace_back();o.emplace_back();", "o.pop_back(); o.pop_back(); o.shrink_to_fit();", "o = std::vector<Node>(1);", "std::vector<Node> t = std::move(o); t.clear(); t.shrink_to_fit();", "std::vector<Node> t(1); o.swap(t); t.clear(); t.shrink_to_fit();", "o.assign(3, Node{});"]],
  ["deque", `std::deque<Node> o(2); for (Node &n : o) fill(n);`, ["o[0]", "o.front()", "o.at(1)", "o.back()"],
    ["o.clear(); o.shrink_to_fit();", "o.pop_front(); o.pop_back();", "o = std::deque<Node>(1);", "o.erase(o.begin());", "o.resize(0);"]],
  ["array", `std::array<Node, 2> o; for (Node &n : o) fill(n);`, ["o[0]", "o.front()", "o.at(1)", "*o.begin()", "Sp(o)[0]", "std::get<0>(o)"],
    ["o = std::array<Node, 2>{};", "o.fill(Node{});", "std::array<Node, 2> t; o.swap(t);"]],
  ["map", `std::map<int, Node> o; fill(o[0]); fill(o[1]);`, ["o[0]", "o.at(0)", "o.find(0)->second", "o.begin()->second"],
    ["o.clear();", "o.erase(0);", "o = std::map<int, Node>();", "std::map<int, Node> t = std::move(o); t.clear();", "o.extract(0);"]],
  ["optional", `std::optional<Node> o; o.emplace(); fill(*o);`, ["*o", "o.value()"],
    ["o.reset();", "o.emplace();", "o = std::nullopt;", "o = Node{};", "std::optional<Node> t = std::move(o); t.reset(); o.reset();"]],
  ["unique_ptr", `std::unique_ptr<Node> o = std::make_unique<Node>(); fill(*o);`, ["*o"],
    ["o.reset();", "o = std::make_unique<Node>();", "std::unique_ptr<Node> t = std::move(o); t.reset();", "o.reset(nullptr);"]],
  ["shared_ptr", `std::shared_ptr<Node> o = std::make_shared<Node>(); fill(*o);`, ["*o"],
    ["o.reset();", "o = std::make_shared<Node>();", "std::shared_ptr<Node> t = std::move(o); t.reset();"]],
  ["variant", `std::variant<Node, int> o; fill(std::get<Node>(o));`, ["std::get<Node>(o)", "std::get<0>(o)"],
    ["o = 3;", "o.emplace<int>(3);", "o.emplace<Node>();", "o = std::variant<Node, int>();"]],
  ["pair", `std::pair<Node, Node> o; fill(o.first); fill(o.second);`, ["o.first", "o.second", "std::get<0>(o)"],
    ["o = std::pair<Node, Node>();", "o.first = Node{};", "std::pair<Node, Node> t; o.swap(t);"]],
  ["tuple", `std::tuple<Node, int> o; fill(std::get<0>(o));`, ["std::get<0>(o)", "std::get<Node>(o)"],
    ["o = std::tuple<Node, int>();", "std::get<0>(o) = Node{};"]],
  ["nested", `std::vector<std::vector<Node>> o(2); for (auto &v : o) { v.resize(2); for (Node &n : v) fill(n); }`,
    ["o[0][0]", "o.front().front()", "Sp(o[0])[0]", "*o[0].begin()", "o.back().back()"],
    [`o.reserve(${BIG});`, `o[0].reserve(${BIG});`, "o[0].clear(); o[0].shrink_to_fit();", "o.clear(); o.shrink_to_fit();", "o[0] = std::vector<Node>(1);", "std::swap(o[0], o[1]); o[1].clear(); o[1].shrink_to_fit();", "o.erase(o.begin());"]],
  ["refwrap", `std::vector<Node> v(1); fill(v[0]); std::reference_wrapper<Node> o(v[0]);`, ["o.get()"],
    [`v.reserve(${BIG});`, "v.clear(); v.shrink_to_fit();"]],
];
// What is taken from a Node glvalue @: [id, declaration of r, use]. A reference result's own storage is the Node.
const TAKES: [string, string, string][] = [
  ["node", "Node &r = @;", "r.value"], ["cnode", "const Node &r = @;", "r.value"], ["int", "int &r = @.value;", "r"],
  ["kid", "Node &r = @.children[0];", "r.value"], ["kid_front", "Node &r = @.children.front();", "r.value"],
  ["kid_int", "const int &r = @.children.at(1).value;", "r"], ["kids", "Sp r(@.children);", "r[0].value"],
  ["kids_first", "auto r = Sp(@.children).first(1);", "r[0].value"], ["kids_it", "auto r = @.children.begin();", "r->value"],
  ["kids_next", "auto r = std::next(@.children.begin(), 1);", "r->value"], ["kids_rit", "auto r = @.children.rbegin();", "r->value"],
  ["kids_end", "auto r = @.children.end() - 1;", "r->value"], ["kidsvec", "std::vector<Node> &r = @.children;", "r[0].value"],
  ["grand", "Node &r = @.children[0].children[1];", "r.value"], ["grands", "Sp r(@.children[0].children);", "r[0].value"],
  ["name", "std::string_view r(@.name);", "r[0]"], ["name_sub", "auto r = std::string_view(@.name).substr(1, 8);", "r[0]"],
  ["name_ref", "const std::string &r = @.name;", "r[0]"], ["name_ch", "char &r = @.name[0];", "r"], ["name_front", "const char &r = @.name.front();", "r"],
  ["name_it", "auto r = @.name.begin();", "*r"], ["next", "Leaf &r = *@.next;", "r.value"], ["next_int", "int &r = @.next->value;", "r"],
  ["opt", "std::vector<int> &r = *@.opt;", "r[0]"], ["opt_val", "int &r = @.opt.value()[0];", "r"], ["opt_arrow", "int &r = @.opt->front();", "r"],
  ["opt_span", "std::span<int> r(*@.opt);", "r[0]"], ["arr", "std::span<int> r(@.arr);", "r[0]"], ["arr_int", "int &r = @.arr[1];", "r"],
  ["arr_sub", "auto r = std::span<int>(@.arr).subspan(1);", "r[0]"],
];
// Changes made through a Node glvalue @.
const NODE_MUTS: [string, string][] = [
  ["grow_kids", `@.children.reserve(${BIG});`], ["clear_kids", "@.children.clear(); @.children.shrink_to_fit();"],
  ["grow_grand", `@.children[0].children.reserve(${BIG});`], ["kid_assign", "@.children[0] = Node{};"], ["assign", "@ = Node{};"],
  ["name", "@.name = std::string(300, 'y');"], ["name_append", "@.name.append(300, 'y');"], ["name_clear", "@.name.clear(); @.name.shrink_to_fit();"],
  ["next_reset", "@.next = std::make_unique<Leaf>();"], ["opt_reset", "@.opt.reset();"], ["opt_emplace", "@.opt.emplace(64, 2);"],
  ["opt_grow", `@.opt->reserve(${BIG});`], ["move_out", "Node t = std::move(@); t.children.clear(); t.children.shrink_to_fit(); t.name = std::string(); t.name.shrink_to_fit(); t.next.reset(); t.opt.reset();"],
  ["swap", "Node t; std::swap(@, t);"], ["kids_erase", "@.children.erase(@.children.begin());"], ["kids_pop", "@.children.pop_back(); @.children.pop_back(); @.children.shrink_to_fit();"],
];
for (const [on, decl, ways, omuts] of OWNERS)
  ways.forEach((way, wi) => {
    for (const [tn, take, use] of TAKES) {
      // A const way cannot bind the non-const takes: plain C++ refuses those and they drop out as invalid.
      const pre = `${decl} ${take.replaceAll("@", way)}`;
      const add = (mn: string, mut: string) =>
        progs.push({ id: `lib-${on}-w${wi}-${tn}-${mn}`, part: "library", src: HEAD + main(pre, mut, use), control: "" });
      omuts.forEach((m, mi) => add(`o${mi}`, m));
      // The change goes through the same way, and through the owner's first way (another spelling of one place).
      for (const [mn, mut] of NODE_MUTS) {
        add(mn, mut.replaceAll("@", way));
        if (wi > 0) add(`${mn}-via0`, mut.replaceAll("@", ways[0]));
      }
    }
  });

// ---------------------------------------------------------------------------------------------
// Run.

let list = progs.filter(p => (!PART || p.part === PART) && (!FILTER || FILTER.test(p.id))).filter(p => Number(Bun.hash(p.id) % BigInt(EVERY)) === 0);
if (argv.includes("--list")) {
  for (const p of list) console.log(p.id);
  process.exit(0);
}
rmSync(OUT, { recursive: true, force: true });
mkdirSync(OUT, { recursive: true });
const SDK = process.platform === "darwin" ? (await Bun.$`xcrun --show-sdk-path`.text()).trim() : "";
const env = { ...process.env, ...(SDK ? { SDKROOT: SDK } : {}), ASAN_OPTIONS: "symbolize=0:detect_leaks=0" };
async function run(cmd: string[], ms = 60000) {
  const p = Bun.spawn(cmd, { env, stdout: "pipe", stderr: "pipe" });
  const t = setTimeout(() => p.kill(9), ms);
  const [o, e] = await Promise.all([new Response(p.stdout).text(), new Response(p.stderr).text()]);
  const code = await p.exited;
  clearTimeout(t);
  return { code, out: o + e };
}
const checker = async (file: string) => {
  const r = await run([CXX, "-fsafe-cxx", "-std=c++23", "-fsyntax-only", file]);
  if (r.code > 1 || /Assertion|Stack dump|PLEASE submit/.test(r.out)) return "CRASH";
  // An error with no Safe C++ code is a plain C++ error: the generator made an invalid program.
  if (!/error: /.test(r.out)) return "";
  return r.out.match(/error: .*?\[(SCX\d+)\]/)?.[1] ?? "INVALID";
};
type Res = { p: Prog; verdict: "refused" | "invalid" | "ok" | "HOLE" | "CRASH"; why: string };
const results: Res[] = [];
const controlCache = new Map<string, Promise<string>>();
async function one(p: Prog): Promise<Res> {
  const file = join(OUT, `${p.id}.cpp`);
  writeFileSync(file, p.src);
  const why = await checker(file);
  if (why === "CRASH") return { p, verdict: "CRASH", why };
  if (why === "INVALID") return { p, verdict: "invalid", why: "plain C++ refuses it" };
  if (p.part === "user") {
    // The control (no change) says whether this function and call are accepted at all.
    if (!controlCache.has(p.control)) {
      const cf = join(OUT, `control-${controlCache.size}.cpp`);
      writeFileSync(cf, p.control);
      controlCache.set(p.control, checker(cf));
    }
    if ((await controlCache.get(p.control)!) !== "") return { p, verdict: "invalid", why: "control refused" };
  }
  if (why) return { p, verdict: "refused", why };
  const bin = join(OUT, p.id);
  const b = await run([ASAN_CXX, "-w", "-std=c++23", "-g", "-O0", "-fsanitize=address", file, "-o", bin], 120000);
  if (b.code !== 0) return { p, verdict: "invalid", why: "plain C++ refuses it" };
  const r = await run([bin], 20000);
  rmSync(bin, { force: true });
  rmSync(`${bin}.dSYM`, { recursive: true, force: true });
  const a = r.out.match(/AddressSanitizer: ([a-z-]+)/);
  return { p, verdict: a ? "HOLE" : "ok", why: a ? a[1] : "" };
}
const queue = [...list];
await Promise.all(
  Array.from({ length: JOBS }, async () => {
    for (let p; (p = queue.shift()); ) results.push(await one(p));
  }),
);

let fail = false;
for (const part of ["user", "library"] as const) {
  const rs = results.filter(r => r.p.part === part);
  if (!rs.length) continue;
  const n = (v: string) => rs.filter(r => r.verdict === v).length;
  console.log(`${part}: ${rs.length} programs: ${n("refused")} refused, ${n("ok")} accepted and clean, ${n("HOLE")} HOLE, ${n("invalid")} invalid, ${n("CRASH")} crash`);
  const bad = rs.filter(r => r.verdict === "HOLE" || r.verdict === "CRASH" || (part === "user" && r.verdict === "ok"));
  for (const r of bad.slice(0, 40)) console.log(`  ${r.verdict === "ok" ? "LOOSER-THAN-MODEL" : r.verdict} ${r.p.id} ${r.why}`);
  if (bad.length > 40) console.log(`  ... ${bad.length - 40} more`);
  if (bad.length) fail = true;
  const by = new Map<string, number>();
  for (const r of rs) if (r.verdict === "refused") by.set(r.why, (by.get(r.why) ?? 0) + 1);
  console.log(`  refused by: ${[...by].sort((a, b) => b[1] - a[1]).slice(0, 8).map(([k, v]) => `${k} ${v}`).join(", ")}`);
  // A run that checks almost nothing must not pass: the generator or the compiler flags broke.
  if (CHECK && !FILTER) {
    const floorUser = Math.floor(1500 / EVERY), floorLib = Math.floor(2000 / EVERY);
    if (part === "user" && n("refused") < floorUser) (console.log(`  FAIL: only ${n("refused")} valid user programs (floor ${floorUser})`), (fail = true));
    if (part === "library" && n("ok") < floorLib) (console.log(`  FAIL: only ${n("ok")} accepted library programs reached ASan (floor ${floorLib})`), (fail = true));
  }
}
console.log(fail ? "resultdepth: FAIL" : "resultdepth: ok");
if (CHECK && fail) process.exit(1);

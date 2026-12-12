// matrix.ts: the member matrix, an audit of Safe C++'s lifetime verdicts on
// std library members. For each member that returns a reference, a pointer or
// a [[gsl::Pointer]] class, it generates one function that must compile
// (accept) and one that must be refused (reject), then scores the compiler.
//
//   bun matrix.ts             run and print the report
//   bun matrix.ts --check     gate: fail on a hole or an unlisted wrong error
//   bun matrix.ts --refresh   re-extract members.json from the libc++ headers
//   bun matrix.ts --write-known  rewrite known-wrong-errors.txt from this run
//   --cxx <clang++>  --only <substring of case id>  --dump <dir> (keep TUs)
//
// The expected verdicts come only from classify() below and exceptions.json,
// never from the compiler's own API notes or attributes.

import { mkdtempSync, readFileSync, writeFileSync, existsSync, rmSync } from "fs";
import { tmpdir } from "os";
import { join, resolve } from "path";

const DIR = import.meta.dir;
const REPO = resolve(DIR, "../../../..");
const argv = process.argv.slice(2);
const flag = (f: string) => argv.includes(f);
const opt = (f: string) => { const i = argv.indexOf(f); return i >= 0 ? argv[i + 1] : undefined; };
const CXX = opt("--cxx") ?? process.env.SAFECXX ?? join(REPO, "build.noindex/bin/clang++");
const SDK = Bun.spawnSync(["xcrun", "--show-sdk-path"]).stdout.toString().trim();
const BASE_FLAGS = ["-std=c++20", "-fsyntax-only", "-ferror-limit=0", "-fno-color-diagnostics",
  ...(SDK ? ["-isysroot", SDK, "-isystem", `${SDK}/usr/include/c++/v1`] : [])];
// -fsafe-cxx turns on libc++ hardening and bounded iterators (InitPreprocessor.cpp),
// which changes the iterator classes. Extraction and the plain-clang check use the
// same macros, so they see the classes Safe C++ code sees.
const LIBCXX_AS_SAFE = ["_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST", "_LIBCPP_ABI_BOUNDED_ITERATORS=1",
  "_LIBCPP_ABI_BOUNDED_ITERATORS_IN_STRING=1", "_LIBCPP_ABI_BOUNDED_ITERATORS_IN_VECTOR=1",
  "_LIBCPP_ABI_BOUNDED_ITERATORS_IN_STD_ARRAY=1", "_LIBCPP_ABI_BOUNDED_ITERATORS_IN_OPTIONAL=1"].map(d => "-D" + d);
const HEADERS = ["span", "vector", "string", "string_view", "array", "optional", "map", "memory",
  "utility", "source_location", "deque", "type_traits"];

type Kind = "view" | "owner" | "value";
interface TypeSpec {
  label: string; expr: string; kind: Kind;
  // Reject setup: statements that leave a local named `o` (views view a local `d`).
  data?: string; init: string;
  // Views only: the caller's container, as a parameter, for the self accept case.
  dataParam?: string;
  args?: string[];
}
const TYPES: TypeSpec[] = [
  { label: "span<int>", expr: "std::span<int>", kind: "view", data: "std::vector<int> d{1, 2, 3};", init: "(d)", dataParam: "std::vector<int> &d" },
  { label: "string_view", expr: "std::string_view", kind: "view", data: "std::string d = \"abc\";", init: "(d)", args: ["char"], dataParam: "const std::string &d" },
  { label: "string", expr: "std::string", kind: "owner", init: " = \"abc\"", args: ["char"] },
  { label: "vector<int>", expr: "std::vector<int>", kind: "owner", init: "{1, 2, 3}" },
  { label: "vector<int>::iterator", expr: "std::vector<int>::iterator", kind: "view", data: "std::vector<int> d{1, 2, 3};", init: " = d.begin()", dataParam: "std::vector<int> &d" },
  { label: "vector<int>::const_iterator", expr: "std::vector<int>::const_iterator", kind: "view", data: "std::vector<int> d{1, 2, 3};", init: " = d.cbegin()", dataParam: "const std::vector<int> &d" },
  { label: "array<int,4>", expr: "std::array<int, 4>", kind: "owner", init: "{1, 2, 3, 4}" },
  { label: "optional<int>", expr: "std::optional<int>", kind: "owner", init: " = 1" },
  { label: "optional<string>", expr: "std::optional<std::string>", kind: "owner", init: " = \"abc\"" },
  { label: "map<int,int>", expr: "std::map<int, int>", kind: "owner", init: "{{1, 2}}" },
  { label: "map<int,int>::iterator", expr: "std::map<int, int>::iterator", kind: "view", data: "std::map<int, int> d{{1, 2}};", init: " = d.begin()", dataParam: "std::map<int, int> &d" },
  { label: "unique_ptr<int>", expr: "std::unique_ptr<int>", kind: "owner", init: " = std::make_unique<int>(1)" },
  { label: "shared_ptr<int>", expr: "std::shared_ptr<int>", kind: "owner", init: " = std::make_shared<int>(1)" },
  { label: "pair<int,string>", expr: "std::pair<int, std::string>", kind: "owner", init: "{1, \"abc\"}" },
  { label: "source_location", expr: "std::source_location", kind: "value", init: " = std::source_location::current()" },
  { label: "deque<int>", expr: "std::deque<int>", kind: "owner", init: "{1, 2, 3}" },
];

interface Member {
  type: string; cls: string; base: string; key: string; name: string; sig: string; ret: string;
  retKind: "ref" | "ptr" | "view"; params: { type: string; def: boolean }[];
  isConst: boolean; refq: "" | "&" | "&&"; conv: boolean; template: boolean; targs?: string[]; implicit: boolean;
}

// ---------- extraction (--refresh) ----------

async function run(args: string[], input?: string): Promise<{ out: string; err: string; code: number }> {
  const p = Bun.spawn(args, { stdin: input === undefined ? "ignore" : "pipe", stdout: "pipe", stderr: "pipe" });
  if (input !== undefined) { p.stdin!.write(input); p.stdin!.end(); }
  const [out, err] = await Promise.all([new Response(p.stdout).text(), new Response(p.stderr).text()]);
  return { out, err, code: await p.exited };
}

function headerTU(extra: string): string {
  return HEADERS.map(h => `#include <${h}>`).join("\n") + "\n" + extra;
}

// One -ast-dump-filter run; the output is a series of top-level JSON objects.
async function dump(tu: string, filter: string): Promise<any[]> {
  const r = await run([CXX, ...BASE_FLAGS, ...LIBCXX_AS_SAFE, "-x", "c++", "-", "-Xclang", "-ast-dump=json",
    "-Xclang", `-ast-dump-filter=${filter}`], tu);
  if (r.code !== 0) throw new Error(`ast dump failed for ${filter}:\n${r.err.slice(0, 2000)}`);
  return r.out.split(/^}\n/m).filter(s => s.trim()).map(s => JSON.parse(s + "}"));
}

const norm = (s: string) => s.replace(/\s+/g, "").replace(/std::(__1::)?/g, "");
function splitTop(s: string): string[] {
  const out: string[] = []; let d = 0, cur = "";
  for (const c of s) {
    if (c === "<" || c === "(") d++;
    if (c === ">" || c === ")") d--;
    if (c === "," && d === 0) { out.push(cur.trim()); cur = ""; } else cur += c;
  }
  if (cur.trim()) out.push(cur.trim());
  return out;
}
// "std::__wrap_iter<int *>" -> { base: "__wrap_iter", args: ["int *"] }
function parseClass(t: string): { base: string; args: string[] } {
  t = t.replace(/^(const |volatile )+/, "").replace(/\s*(const|volatile)\s*$/, "").trim();
  const lt = t.indexOf("<");
  const head = lt < 0 ? t : t.slice(0, lt);
  const base = head.split("::").pop()!.trim();
  const args = lt < 0 ? [] : splitTop(t.slice(lt + 1, t.lastIndexOf(">")));
  return { base, args };
}
// "int &(unsigned long) const &&" -> ret, quals
function parseFnType(t: string): { ret: string; quals: string } {
  let d = 0;
  for (let i = 0; i < t.length; i++) {
    const c = t[i];
    if (c === "<") d++; else if (c === ">") d--;
    else if (c === "(" && d === 0 && !/decltype\s*$|__typeof\s*$/.test(t.slice(0, i))) {
      let pd = 0, j = i;
      for (; j < t.length; j++) { if (t[j] === "(") pd++; if (t[j] === ")" && --pd === 0) break; }
      return { ret: t.slice(0, i).trim(), quals: t.slice(j + 1).trim() };
    }
  }
  return { ret: t, quals: "" };
}
// libc++ spells some returns with type-trait aliases (optional::operator-> returns
// add_pointer_t<T>, unique_ptr::operator* __add_lvalue_reference_t<T>).
const TRAIT_ALIASES: [RegExp, (x: string) => string][] = [
  [/(?:std::)?(?:__)?add_pointer_t</, x => `${x} *`],
  [/(?:std::)?(?:__add_lvalue_reference_t|add_lvalue_reference_t)</, x => `${x} &`],
];
function unalias(s: string): string {
  for (const [re, f] of TRAIT_ALIASES) {
    for (let m; (m = re.exec(s)); ) {
      let d = 1, j = m.index + m[0].length;
      for (; j < s.length && d; j++) { if (s[j] === "<") d++; else if (s[j] === ">") d--; }
      s = s.slice(0, m.index) + f(s.slice(m.index + m[0].length, j - 1)) + s.slice(j);
    }
  }
  return s;
}
// Preferred names hide the template a class comes from; the gsl::Pointer lookup needs it.
const PREFERRED: Record<string, string> = { string_view: "basic_string_view", string: "basic_string" };
const tyStr = (n: any) => n?.type?.desugaredQualType ?? n?.type?.qualType ?? "";

function walk(n: any, f: (n: any) => void) { f(n); for (const c of n.inner ?? []) walk(c, f); }

function findRecord(objs: any[], base: string, args: string[]): any {
  const want = args.map(norm);
  let found: any;
  for (const o of objs) walk(o, n => {
    if (found || n.name !== base || !n.inner) return;
    if (n.kind === "ClassTemplateSpecializationDecl") {
      const targs = n.inner.filter((c: any) => c.kind === "TemplateArgument")
        .map((c: any) => norm(c.type?.qualType ?? String(c.value ?? "")));
      if (want.every((a, i) => targs[i] === a)) found = n;
    } else if (n.kind === "CXXRecordDecl" && args.length === 0 && n.completeDefinition) found = n;
  });
  return found;
}

const hasPointerAttr = (n: any) => (n.inner ?? []).some((c: any) => c.kind === "PointerAttr");

async function refresh() {
  // __mm_box<T>'s template argument names the class past its typedefs. Its spelling
  // still uses libc++'s preferred names (basic_string_view<char> prints as
  // string_view), so TypeSpec.args gives those classes' arguments.
  const boxes = TYPES.map((t, i) => `template struct __mm_box${i}<${t.expr}>;`).join("\n");
  const tu = headerTU(TYPES.map((_, i) => `template <class T> struct __mm_box${i} { static_assert(sizeof(T) > 0); };`).join("\n") + "\n" + boxes);
  const top = await dump(tu, "__mm_box");
  const resolved = TYPES.map((t, i) => {
    let ta: any;
    for (const o of top) walk(o, n => {
      if (!ta && n.kind === "ClassTemplateSpecializationDecl" && n.name === `__mm_box${i}`)
        ta = n.inner?.find((c: any) => c.kind === "TemplateArgument");
    });
    let rt: any; if (ta) walk(ta, n => { if (!rt && n.kind === "RecordType") rt = n; });
    if (!rt) throw new Error(`could not resolve ${t.expr}`);
    const cls: string = ta.type.qualType;
    return { base: rt.decl.name as string, args: t.args ?? parseClass(cls).args, cls: rt.type.qualType as string };
  });
  const bases = [...new Set(resolved.map(r => r.base))];
  const dumps = new Map<string, any[]>();
  await Promise.all(bases.map(async b => dumps.set(b, await dump(tu, b))));

  // Member types print with the class's own typedefs (reference, iterator); the JSON
  // gives no desugared form for them, so expand those names from the class's typedefs.
  interface Raw { t: TypeSpec; n: any; tmpl: boolean; access: string; td: Map<string, string>; ntArgs?: string[] }
  const expand = (s: string, td: Map<string, string>) => {
    for (let k = 0; k < 4; k++)
      s = s.replace(/(?<![\w:])([A-Za-z_]\w*)(?![\w])/g, (w, n) => td.get(n) ?? w);
    return unalias(s);
  };
  const raws: Raw[] = [];
  TYPES.forEach((t, i) => {
    const { base, args } = resolved[i];
    const rec = findRecord(dumps.get(base)!, base, args);
    if (!rec) throw new Error(`no definition for ${t.label} (${base}<${args}>)`);
    const td = new Map<string, string>();
    for (const c of rec.inner) if ((c.kind === "TypedefDecl" || c.kind === "TypeAliasDecl") && c.name !== tyStr(c))
      td.set(c.name, tyStr(c));
    let access = rec.tagUsed === "class" ? "private" : "public";
    for (const c of rec.inner) {
      if (c.kind === "AccessSpecDecl") { access = c.access; continue; }
      const isTmpl = c.kind === "FunctionTemplateDecl";
      const fn = isTmpl ? (c.inner ?? []).find((x: any) => x.kind === "CXXMethodDecl" || x.kind === "CXXConversionDecl") : c;
      if (!fn || (fn.kind !== "CXXMethodDecl" && fn.kind !== "CXXConversionDecl")) continue;
      if (access !== "public" || fn.storageClass === "static" || fn.explicitlyDeleted) continue;
      // Reserved names (__as_bytes) are libc++ internals, not API.
      if (fn.name.startsWith("__")) continue;
      const tps = isTmpl ? (c.inner ?? []).filter((x: any) => /^(TemplateTypeParmDecl|NonTypeTemplateParmDecl|TemplateTemplateParmDecl)$/.test(x.kind)) : [];
      const ntArgs = tps.every((x: any) => x.kind === "NonTypeTemplateParmDecl")
        ? tps.filter((x: any) => !x.inner?.length).map(() => "1") : undefined;
      raws.push({ t, n: fn, tmpl: isTmpl, access, td, ntArgs });
    }
  });

  // Which by-value class returns are views or iterators ([[gsl::Pointer]])?
  const valueBases = new Set<string>();
  for (const r of raws) {
    const { ret } = parseFnType(expand(tyStr(r.n), r.td));
    if (!/[&*]$/.test(ret) && /[A-Za-z_]/.test(ret)) valueBases.add(PREFERRED[parseClass(ret).base] ?? parseClass(ret).base);
  }
  const pointerBases = new Set<string>();
  await Promise.all([...valueBases].filter(b => /^[A-Za-z_]\w*$/.test(b)).map(async b => {
    const objs = dumps.get(b) ?? await dump(tu, b);
    for (const o of objs) walk(o, n => { if (n.name === b && hasPointerAttr(n)) pointerBases.add(b); });
  }));

  const members: Member[] = [];
  const seen = new Map<string, number>();
  for (const r of raws) {
    const sig = expand(tyStr(r.n), r.td);
    const { ret, quals } = parseFnType(sig);
    let retKind: Member["retKind"] | undefined;
    if (/&$/.test(ret)) retKind = "ref";
    else if (/\*$/.test(ret)) retKind = "ptr";
    else if (pointerBases.has(PREFERRED[parseClass(ret).base] ?? parseClass(ret).base)) retKind = "view";
    if (!retKind) continue;
    const params = (r.n.inner ?? []).filter((c: any) => c.kind === "ParmVarDecl")
      .map((c: any) => ({ type: expand(tyStr(c), r.td), def: "init" in c }));
    const isConst = /\bconst\b/.test(quals);
    const refq = /&&/.test(quals) ? "&&" : /&/.test(quals) ? "&" : "";
    let key = `${r.t.label}::${r.n.name}(${params.map((p: any) => p.type).join(", ")})${isConst ? " const" : ""}${refq ? " " + refq : ""}${r.tmpl ? " [template]" : ""}`;
    const k = (seen.get(key) ?? 0) + 1; seen.set(key, k);
    if (k > 1) key += ` #${k}`;
    members.push({ type: r.t.label, cls: resolved[TYPES.indexOf(r.t)].cls, base: resolved[TYPES.indexOf(r.t)].base, key, name: r.n.name, sig, ret, retKind, params, isConst, refq,
      conv: r.n.kind === "CXXConversionDecl", template: r.tmpl, ...(r.tmpl && r.ntArgs ? { targs: r.ntArgs } : {}), implicit: !!r.n.isImplicit });
  }
  writeFileSync(join(DIR, "members.json"), JSON.stringify(members, null, 1) + "\n");
  console.log(`members.json: ${members.length} members from ${TYPES.length} types`);
}

// ---------- answer key ----------

type Cat = "self" | "target" | "storage" | "static" | "unknown";
const ACCESSORS = new Set(["front", "back", "operator[]", "operator*", "operator->", "data", "substr",
  "subspan", "first", "last", "begin", "end", "cbegin", "cend", "rbegin", "rend", "crbegin", "crend",
  "at", "c_str", "value", "get", "base"]);
const EXCEPTIONS: Record<string, string> = JSON.parse(readFileSync(join(DIR, "exceptions.json"), "utf8"));
const typeOf = (label: string) => TYPES.find(t => t.label === label)!;

function classify(m: Member): Cat {
  const t = typeOf(m.type);
  const own = parseClass(t.expr).base;
  const retBase = parseClass(m.ret.replace(/\s*[&*]+$/, "")).base;
  // Compare against the resolved class name too (string -> basic_string, iterator -> __wrap_iter).
  const ownNames = new Set([own, m.base, parseClass(m.cls).base]);
  if (m.retKind !== "view" && ownNames.has(retBase)) return "self";
  if (t.kind === "value") return EXCEPTIONS[`${t.expr}::${m.name}`] ? "static" : "unknown";
  if (ACCESSORS.has(m.name) || m.conv || m.retKind === "view") return t.kind === "view" ? "target" : "storage";
  return "unknown";
}

// ---------- generation ----------

interface Case { id: string; m: Member; cat: Cat; side: "accept" | "reject"; code: string; line: number }

const INTEGRAL = /^(const )?(unsigned |signed )?(int|long|long long|short|unsigned|size_t|ptrdiff_t|std::size_t|std::ptrdiff_t)( &| &&)?$/;
function fillArg(p: string, t: TypeSpec, base: string, obj: string): string | null {
  const s = p.trim();
  if (INTEGRAL.test(s)) return "0";
  if (/^(const )?char( &)?$/.test(s)) return "'x'";
  if (s === "const char *") return "\"x\"";
  if (s === "std::nullptr_t") return "nullptr";
  if (/^(std::)?nullopt_t$/.test(s)) return "std::nullopt";
  if (/^std::initializer_list<[^<>]*>$/.test(s)) return `${s}{}`;
  const c = parseClass(s.replace(/\s*&+$/, ""));
  const ownNames = new Set([parseClass(t.expr).base, base]);
  if (ownNames.has(c.base) && !/\*/.test(s)) return `${t.expr}{}`;
  if (c.base === "basic_string" && norm(s).includes("<char")) return "std::string(\"x\")";
  if (c.base === "basic_string_view" && norm(s).includes("<char")) return "std::string_view(\"x\")";
  // An iterator into the owner itself (vector::erase(const_iterator), insert(pos, ...)).
  if (t.kind === "owner" && /iter/.test(c.base)) return `${obj}.begin()`;
  return null;
}

const BINARY = new Set(["=", "+=", "-=", "+", "-"]);
function callExpr(m: Member, t: TypeSpec, obj: string, plain: string): string | null {
  const req = m.params.filter(p => !p.def);
  const args: string[] = [];
  for (const p of req) { const a = fillArg(p.type, t, m.base, plain); if (a === null) return null; args.push(a); }
  const o = m.refq === "&&" ? `std::move(${obj})` : obj;
  if (m.conv) return (PREFERRED[parseClass(m.ret).base] ?? parseClass(m.ret).base) === "basic_string_view" ? `static_cast<std::string_view>(${o})` : null;
  const op = m.name.startsWith("operator") ? m.name.slice(8).trim() : null;
  if (op === "*" && args.length === 0) return `*${o}`;
  if (op === "->" && args.length === 0) return `${o}.operator->()`;
  if (op === "[]" && args.length === 1) return `${o}[${args[0]}]`;
  if ((op === "++" || op === "--") && args.length === 0) return `${op}${o}`;
  if ((op === "++" || op === "--") && args.length === 1) return `${o}${op}`;
  if (op && BINARY.has(op) && args.length === 1) return `(${o} ${op} ${args[0]})`;
  if (m.targs) return `${o}.template ${m.name}<${m.targs.join(", ")}>(${args.join(", ")})`;
  return `${o}.${m.name}(${args.join(", ")})`;
}

function generate(members: Member[]): { cases: Case[]; skipped: { m: Member; cat: Cat; why: string }[] } {
  const cases: Case[] = []; const skipped: { m: Member; cat: Cat; why: string }[] = [];
  let n = 0;
  for (const m of members) {
    const cat = classify(m);
    if (cat === "unknown") continue;
    if (m.template && !m.targs) { skipped.push({ m, cat, why: "member template with type parameters" }); continue; }
    const t = typeOf(m.type);
    const T = t.expr;
    const cT = m.isConst ? `const ${T}` : T;
    const objType = m.refq === "&&" ? `${T} &&` : `${cT} &`;
    const probe = callExpr(m, t, `std::declval<${objType}>()`, `std::declval<${objType}>()`);
    if (probe === null) { skipped.push({ m, cat, why: "argument not fillable: " + m.params.filter(p => !p.def).map(p => p.type).join(", ") }); continue; }
    const R = `__mm_ret<decltype(${probe})>`;
    const e = callExpr(m, t, "o", "o")!;
    const add = (side: Case["side"], sig: string, body: string, tag = "", ret = R) => {
      const id = `${m.key} ${side}${tag}`;
      cases.push({ id, m, cat, side, line: 0, code: `auto __mm_${side[0]}${n++}(${sig}) -> ${ret} { ${body} }` });
    };
    const local = `${t.data ?? ""} ${cT} o${t.init};`;
    switch (cat) {
      case "self":
        // A non-const reference parameter to a view or iterator is banned, so a view's
        // self member is tested on a local view of the caller's container, used in place.
        if (t.kind === "view") add("accept", t.dataParam!, `${cT} o${t.init}; const auto &r = ${e}; auto k = r; (void)k; return 0;`, "", "int");
        else add("accept", `${objType} o`, `return ${e};`);
        add("reject", `${T} o`, `return ${e};`);
        break;
      case "target":
        add("accept", `${cT} o`, `return ${e};`);
        add("accept", `${cT} o`, `${R} r = ${e}; return r;`, " (local)");
        add("reject", "", `${local} return ${e};`);
        break;
      case "storage":
        add("accept", `${objType} o`, `return ${e};`);
        add("accept", `${objType} o`, `${R} r = ${e}; return r;`, " (local)");
        add("reject", "", `${local} return ${e};`);
        break;
      case "static":
        add("accept", `${T} o`, `return ${e};`);
        add("accept", "", `return ${callExpr(m, t, `${T}::current()`, `${T}::current()`)};`, " (temporary)");
        break;
    }
  }
  return { cases, skipped };
}

// ---------- compile and score ----------

interface Diag { file: string; line: number; sev: string; msg: string }
function parseDiags(err: string, tuName: string): Map<number, Diag[]> {
  const byLine = new Map<number, Diag[]>();
  let pending: Diag | null = null;
  for (const l of err.split("\n")) {
    const m = /^(.*?):(\d+):\d+: (error|warning|note): (.*)$/.exec(l);
    if (!m) continue;
    const d = { file: m[1], line: +m[2], sev: m[3], msg: m[4] };
    const inTU = d.file.endsWith(tuName);
    if (d.sev === "error") {
      if (inTU) { (byLine.get(d.line) ?? byLine.set(d.line, []).get(d.line)!).push(d); pending = null; }
      else pending = d;
    } else if (d.sev === "note" && pending && inTU) {
      (byLine.get(d.line) ?? byLine.set(d.line, []).get(d.line)!).push(pending); pending = null;
    }
  }
  return byLine;
}

const PRELUDE = headerTU(`template <class X> using __mm_ret = std::conditional_t<std::is_reference_v<X>, const std::remove_reference_t<X> &, X>;\n`);

async function compileAll(cases: Case[], safe: boolean, dumpDir?: string): Promise<Map<Case, Diag[]>> {
  const BATCH = 200;
  const dir = dumpDir ?? mkdtempSync(join(tmpdir(), "mm-"));
  const res = new Map<Case, Diag[]>();
  const jobs: Promise<void>[] = [];
  for (let b = 0; b * BATCH < cases.length; b++) {
    const chunk = cases.slice(b * BATCH, (b + 1) * BATCH);
    const head = PRELUDE.split("\n").length;
    const lines = chunk.map((c, i) => { c.line = head + i; return c.code; });
    const name = `batch${b}${safe ? "" : "-plain"}.cpp`;
    const path = join(dir, name);
    writeFileSync(path, PRELUDE + lines.join("\n") + "\n");
    jobs.push(run([CXX, ...BASE_FLAGS, ...(safe ? ["-fsafe-cxx"] : LIBCXX_AS_SAFE), path]).then(r => {
      const d = parseDiags(r.err, name);
      for (const c of chunk) res.set(c, d.get(c.line) ?? []);
    }));
  }
  await Promise.all(jobs);
  if (!dumpDir) rmSync(dir, { recursive: true, force: true });
  return res;
}

// A refusal for lifetime reasons, as opposed to an unrelated ban.
const isLifetime = (d: Diag) => /lifetime|stack memory|dangl|borrow|outlive|points into|return-stack-address|temporary whose/i.test(d.msg);

async function main() {
  if (flag("--refresh")) { await refresh(); if (!flag("--check")) return; }
  const t0 = performance.now();
  const members: Member[] = JSON.parse(readFileSync(join(DIR, "members.json"), "utf8"));
  const only = opt("--only");
  const { cases: all, skipped } = generate(members);
  const cases = only ? all.filter(c => c.id.includes(only)) : all;
  const dumpDir = opt("--dump");
  const [plain, safe] = await Promise.all([compileAll(cases, false, dumpDir), compileAll(cases, true, dumpDir)]);

  const dropped: { c: Case; d: Diag[] }[] = [];
  // Clang reports a failed template instantiation once per TU, so a member whose
  // instantiation fails in one case would look valid in the others: drop them all.
  const badMember = new Map<Member, Diag[]>();
  for (const c of cases) { const pe = plain.get(c)!.filter(d => d.sev === "error"); if (pe.length) badMember.set(c.m, pe); }
  const wrong: { c: Case; d: Diag[] }[] = [], holes: Case[] = [], other: { c: Case; d: Diag[] }[] = [];
  const banned: { c: Case; d: Diag[] }[] = [];
  let okAccept = 0, okReject = 0;
  for (const c of cases) {
    const pe = badMember.get(c.m);
    if (pe) { dropped.push({ c, d: pe }); continue; }
    const se = safe.get(c)!.filter(d => d.sev === "error");
    // An accept case refused by any ban is a shape Safe C++ does not allow, not a wrong
    // lifetime verdict, even if a lifetime error comes with it.
    if (c.side === "accept") {
      if (!se.length) okAccept++;
      else if (se.every(isLifetime)) wrong.push({ c, d: se });
      else banned.push({ c, d: se });
    }
    else if (!se.length) holes.push(c);
    else if (se.some(isLifetime)) okReject++;
    else other.push({ c, d: se });
  }
  const unknown = members.filter(m => classify(m) === "unknown");
  const secs = ((performance.now() - t0) / 1000).toFixed(1);

  // Report.
  const cats: Cat[] = ["self", "target", "storage", "static", "unknown"];
  const cnt = (xs: { cat: Cat }[], cat: Cat) => xs.filter(x => x.cat === cat).length;
  const mc = members.map(m => ({ cat: classify(m) }));
  const rows: [string, { cat: Cat }[]][] = [
    ["members extracted", mc],
    ["cases generated", cases],
    ["members skipped", skipped],
    ["generator bugs dropped", dropped.map(x => x.c)],
    ["accept ok", cases.filter(c => c.side === "accept" && !wrong.some(w => w.c === c) && !banned.some(w => w.c === c) && !dropped.some(x => x.c === c))],
    ["reject ok", cases.filter(c => c.side === "reject" && !holes.includes(c) && !other.some(o => o.c === c) && !dropped.some(x => x.c === c))],
    ["banned-shape", banned.map(x => x.c)],
    ["wrong errors", wrong.map(x => x.c)],
    ["holes", holes],
    ["refused-other", other.map(x => x.c)],
  ];
  const out: string[] = [];
  out.push(`| | total | ${cats.join(" | ")} |`, `|---|---|${cats.map(() => "---").join("|")}|`);
  for (const [name, xs] of rows) out.push(`| ${name} | ${xs.length} | ${cats.map(c => cnt(xs, c)).join(" | ")} |`);
  out.push("", `run time: ${secs} s (${cases.length} cases, compiled twice)`, "");
  const first = (d: Diag[]) => d[0].msg.replace(/ \[-W[^\]]*\]$/, "");
  const sec = (title: string, xs: string[]) => { out.push(`## ${title} (${xs.length})`, ...xs.map(x => "- " + x), ""); };
  sec("holes", holes.map(c => `${c.id}\n      ${c.code}`));
  const groups = new Map<string, { c: Case; d: Diag[] }[]>();
  // Group by the first error, with names blanked; lifetime refusals first, then the bans.
  for (const w of wrong) {
    const d = w.d.find(isLifetime) ?? w.d[0];
    const k = first([d]).replace(/'[^']*'/g, "'_'");
    groups.set(k, [...(groups.get(k) ?? []), w]);
  }
  const lt = (k: string) => (k.startsWith("[lifetime]") ? 0 : 1);
  sec("wrong errors by cause", [...groups].sort((a, b) => lt(a[0]) - lt(b[0]) || b[1].length - a[1].length)
    .map(([k, ws]) => `${ws.length}x ${k}\n      e.g. ${ws[0].c.id}\n      ${ws[0].c.code}` +
      ws[0].d.slice(1).map(d => `\n      also: ${first([d])}`).join("")));
  const bg = new Map<string, number>();
  for (const b of banned) { const k = first([b.d.find(d => !isLifetime(d))!]).replace(/'[^']*'/g, "'_'"); bg.set(k, (bg.get(k) ?? 0) + 1); }
  sec("banned-shape by diagnostic", [...bg].sort((a, b) => b[1] - a[1]).map(([k, n]) => `${n}x ${k}`));
  sec("refused-other", other.map(o => `${o.c.id}: ${first(o.d)}`));
  sec("unknown members", unknown.map(m => m.key));
  sec("skipped members", skipped.map(s => `${s.m.key}: ${s.why}`));
  sec("generator bugs dropped", dropped.map(x => `${x.c.id}: ${first(x.d)}`));
  const report = out.join("\n");

  const knownPath = join(DIR, "known-wrong-errors.txt");
  if (flag("--write-known")) {
    const hdr = "# Accept cases Safe C++ refuses today. Delete a line when its case passes; matrix.ts --check fails until you do.\n";
    writeFileSync(knownPath, hdr + wrong.map(w => w.c.id).sort().join("\n") + "\n");
  }
  if (!flag("--check")) { console.log(report); return; }

  const known = new Set(readFileSync(knownPath, "utf8").split("\n").filter(l => l && !l.startsWith("#")));
  const wrongIds = new Set(wrong.map(w => w.c.id));
  const allIds = new Set(cases.map(c => c.id));
  const fails: string[] = [];
  // Fail closed: a generator or parser that stops producing cases must not pass.
  if (!only) {
    if (cases.length <= 600) fails.push(`only ${cases.length} cases generated (want > 600)`);
    const scored = (side: string) => cases.filter(c => c.side === side && !dropped.some(x => x.c === c)).length;
    if (!scored("accept")) fails.push("no accept cases scored");
    if (!scored("reject")) fails.push("no reject cases scored");
    if (!okAccept || !okReject) fails.push(`accept ok ${okAccept}, reject ok ${okReject}: a side passed nothing`);
  }
  for (const h of holes) fails.push(`HOLE: ${h.id}\n    ${h.code}`);
  for (const w of wrong) if (!known.has(w.c.id)) fails.push(`NEW WRONG ERROR: ${w.c.id}: ${first(w.d)}`);
  if (!only) for (const k of known) if (!wrongIds.has(k))
    fails.push(allIds.has(k) ? `FIXED, delete from known-wrong-errors.txt: ${k}` : `STALE, no such case: ${k}`);
  console.log(rows.map(([n, xs]) => `${n}: ${xs.length}`).join(", ") + ` (${secs} s)`);
  if (fails.length) { console.log(fails.join("\n")); console.log(`member matrix: FAIL (${fails.length})`); process.exit(1); }
  console.log("member matrix: ok");
}

await main();

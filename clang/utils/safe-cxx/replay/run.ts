// Replays fixed, public memory safety bugs against Safe C++. Each cases/<id>/ holds bad.cpp (the shape before the
// fix) and good.cpp (the shape after it). A bad.cpp that Safe C++ accepts, that a sanitizer reports in a plain build
// and that does not trap in the Safe C++ build is a FALSE NEGATIVE.
//
//   bun run.ts [--filter=substr] [--jobs=3] [--json=FILE] [--verbose] [--update]
//
// Compares the verdicts with expected.tsv and exits 1 on any difference; --update rewrites expected.tsv.
// CXX_SAFECXX names the compiler under test; CXX_PLAIN the one that builds the sanitizer reference.
import { existsSync, mkdtempSync, readdirSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join, resolve } from "path";

const here = import.meta.dir;
const arg = (n: string) => process.argv.find((a) => a.startsWith(`--${n}=`))?.slice(n.length + 3);
const flag = (n: string) => process.argv.includes(`--${n}`);
const safe = process.env.CXX_SAFECXX ?? resolve(here, "../../../../build.noindex/bin/clang++");
const plain = process.env.CXX_PLAIN ?? "/usr/bin/clang++";
const sdk = process.env.SDKROOT ?? Bun.spawnSync(["xcrun", "--show-sdk-path"]).stdout.toString().trim();
const jobs = Math.min(3, Number(arg("jobs") ?? 3)); // more than 3 sanitizer builds at once swaps on a laptop
const env = {
  ...process.env,
  SDKROOT: sdk,
  // The ASan symbolizer hangs on macOS 26, so reports carry addresses only.
  ASAN_OPTIONS: "symbolize=0:detect_leaks=0:detect_stack_use_after_return=1",
  UBSAN_OPTIONS: "symbolize=0",
};

// Refusals that follow a borrow or a value through the program. Every other code refuses a construct wherever it
// appears (a ban), whether or not this use of it is wrong.
const flowCodes = new Set(
  ["0001", "0002", "0003", "0004", "0005", "0007", "0008", "0009", "0011", "0013", "0034", "0215", "0216", "0217", "0218", "0226"].map(
    (n) => "SCX" + n,
  ),
);

type Run = { code: number | null; signal: string | null; timedOut: boolean; err: string };
async function run(cmd: string[], ms: number): Promise<Run> {
  const p = Bun.spawn(cmd, { env, stdin: "ignore", stdout: "ignore", stderr: "pipe" });
  let timedOut = false;
  const t = setTimeout(() => ((timedOut = true), p.kill("SIGKILL")), ms);
  const err = await new Response(p.stderr).text();
  await p.exited;
  clearTimeout(t);
  return { code: p.exitCode, signal: p.signalCode, timedOut, err };
}
const compile = (cmd: string[]) => run(cmd, 60_000);
const exec = (exe: string) => run([exe], 20_000);

async function sanitize(src: string, exe: string): Promise<string> {
  const c = await compile([plain, "-std=c++20", "-w", "-g", "-fsanitize=address,undefined", src, "-o", exe]);
  if (c.code !== 0) return "NOBUILD " + (c.err.match(/error: .*/)?.[0] ?? "");
  const r = await exec(exe);
  if (r.timedOut) return "TIMEOUT";
  const asan = r.err.match(/AddressSanitizer: (attempting [\w-]+|[\w-]+)/);
  if (asan) return "asan:" + asan[1];
  const ub = r.err.match(/runtime error: (.{0,60})/);
  if (ub) return "ubsan:" + ub[1];
  return r.code === 0 ? "clean" : `EXIT ${r.code ?? r.signal}`;
}

type Check = { ok: boolean; crash: boolean; code: string; kind: string; all: string[]; msg: string };
const safeFlags = ["-fsafe-cxx", "-std=c++20", "-w"];
async function check(src: string): Promise<Check> {
  const c = await compile([safe, ...safeFlags, "-fsyntax-only", src]);
  if (c.code === 0) return { ok: true, crash: false, code: "", kind: "", all: [], msg: "" };
  const errors = [...c.err.matchAll(/error: (.*)/g)].map((m) => m[1]);
  const codes = errors.map((e) => e.match(/\[(SCX\d+)\]/)?.[1] ?? "none");
  const crash = c.timedOut || /PLEASE submit|Assertion|UNREACHABLE/.test(c.err) || errors.length === 0;
  const code = codes[0] ?? "none";
  return { ok: false, crash, code, kind: flowCodes.has(code) ? "flow" : "ban", all: codes, msg: errors[0] ?? c.err.slice(0, 200) };
}

// A Safe C++ check that fails is a silent __builtin_trap (SIGTRAP). macOS malloc also raises SIGTRAP on a double
// free, but prints a line naming malloc first; that is corruption noticed late, not a check.
const stopped = (r: Run) => (r.signal === "SIGTRAP" || (r.signal === "SIGABRT" && /libc\+\+|hardening/i.test(r.err))) && !/malloc/.test(r.err);

type Result = { id: string; badSan: string; goodSan: string; bad: string; badCode: string; badCodes: string[]; badMsg: string; good: string; goodCode: string; goodMsg: string; detail: string };
async function replay(id: string): Promise<Result> {
  const dir = join(here, "cases", id);
  const tmp = mkdtempSync(join(tmpdir(), "replay-"));
  try {
    const [bad, good] = [join(dir, "bad.cpp"), join(dir, "good.cpp")];
    const badSan = await sanitize(bad, join(tmp, "a"));
    const goodSan = await sanitize(good, join(tmp, "b"));
    const cb = await check(bad);
    const cg = await check(good);
    let verdict = cb.crash ? "COMPILER CRASH" : cb.kind === "flow" ? "refused" : "banned";
    let detail = "";
    if (cb.ok) {
      const runs: Run[] = [];
      for (const o of ["-O0", "-O2"]) {
        const exe = join(tmp, "s" + o);
        const c = await compile([safe, ...safeFlags, o, bad, "-o", exe]);
        if (c.code !== 0) detail += `link ${o}: ${c.err.slice(0, 200)} `;
        else runs.push(await exec(exe));
      }
      detail += runs.map((r) => r.signal ?? `exit ${r.code}`).join(" / ");
      const reported = /^(asan|ubsan):/.test(badSan);
      verdict = runs.length === 2 && runs.every(stopped) ? "stopped" : reported ? "FALSE NEGATIVE" : "accepted, no sanitizer report";
    }
    return { id, badSan, goodSan, bad: verdict, badCode: cb.code, badCodes: cb.all, badMsg: cb.msg,
      good: cg.ok ? "accepted" : cg.crash ? "COMPILER CRASH" : "refused", goodCode: cg.code, goodMsg: cg.msg, detail };
  } finally {
    rmSync(tmp, { recursive: true, force: true });
  }
}

if (!existsSync(safe)) throw new Error(`no compiler at ${safe}; set CXX_SAFECXX`);
const filter = arg("filter") ?? "";
const ids = readdirSync(join(here, "cases")).filter((d) => d.includes(filter)).sort();
if (!ids.length) throw new Error("no cases match; nothing was checked");
const results: Result[] = [];
let next = 0;
await Promise.all(
  Array.from({ length: jobs }, async () => {
    while (next < ids.length) {
      const r = await replay(ids[next++]);
      results.push(r);
      const invalid = !/^(asan|ubsan):/.test(r.badSan) || r.goodSan !== "clean" ? "  INVALID CASE" : "";
      console.log(`${r.id.padEnd(34)} bad: ${r.badSan} | ${r.bad} ${r.badCode} ${r.detail} || good: ${r.goodSan} | ${r.good} ${r.goodCode}${invalid}`);
      if (flag("verbose")) {
        if (r.badMsg) console.log(`    bad:  ${r.badMsg}`);
        if (r.goodMsg) console.log(`    good: ${r.goodMsg}`);
      }
    }
  }),
);
results.sort((a, b) => (a.id < b.id ? -1 : 1));
if (arg("json")) writeFileSync(arg("json")!, JSON.stringify(results, null, 1));

const count = (f: (r: Result) => boolean) => results.filter(f).length;
const invalid = count((r) => !/^(asan|ubsan):/.test(r.badSan) || r.goodSan !== "clean");
console.log(`
cases                                   ${results.length}
bad refused by a lifetime/aliasing rule ${count((r) => r.bad === "refused")}
bad refused by a ban                    ${count((r) => r.bad === "banned")}
bad stopped at run time                 ${count((r) => r.bad === "stopped")}
FALSE NEGATIVES                         ${count((r) => r.bad === "FALSE NEGATIVE")}
good accepted                           ${count((r) => r.good === "accepted")}
good refused                            ${count((r) => r.good === "refused")}
compiler crashes                        ${count((r) => r.bad === "COMPILER CRASH" || r.good === "COMPILER CRASH")}
invalid cases (sanitizer disagrees)     ${invalid}`);

const expectedFile = join(here, "expected.tsv");
const line = (r: Result) => [r.id, r.bad, r.badCode || "-", r.good, r.goodCode || "-"].join("\t");
if (flag("update")) {
  if (filter) throw new Error("--update needs a full run, without --filter");
  writeFileSync(expectedFile, "id\tbad\tbad code\tgood\tgood code\n" + results.map(line).join("\n") + "\n");
} else if (existsSync(expectedFile)) {
  const want = new Map(readFileSync(expectedFile, "utf8").trim().split("\n").slice(1).map((l) => [l.split("\t")[0], l]));
  let diffs = 0;
  for (const r of results) if (want.get(r.id) !== line(r)) diffs++, console.log(`CHANGED\n  want ${want.get(r.id) ?? "(no entry)"}\n  got  ${line(r)}`);
  if (!filter) for (const id of want.keys()) if (!ids.includes(id)) diffs++, console.log(`MISSING case ${id}`);
  console.log(diffs ? `${diffs} differences from expected.tsv` : "matches expected.tsv");
  if (diffs) process.exitCode = 1;
}
if (invalid) process.exitCode = 1;

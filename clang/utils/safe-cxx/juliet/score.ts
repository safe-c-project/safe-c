// Scores Safe C++ against the C++ half of NIST Juliet 1.3: ports each case (port.ts), then checks bad and good.
//
//   JULIET_ROOT=~/git/ref/juliet bun score.ts --cc <clang++> [--cwe 415,416] [--limit N] [--seconds S]
//       [--census] [--plain] [--audit-port N] [--cases f] [--only re] [--out r.json] [--jobs 3]
//
// A case is STRICT if its ported good() compiles and exits 0 on every input.
// Only then is bad() judged: refused (an [SCXnnnn] error), typeerr (refused
// with no SCX code: ordinary C++ typing or a porter mistake, never credited to
// the checker), trap (a check compiled into the program, or libc++'s abort),
// or MISSED. Every accepted bad() is rebuilt with /usr/bin/clang++ and
// ASan+UBSan; a report there makes a miss a confirmed false negative. A miss
// that runs clean there is a case whose port no longer misbehaves.
import { readdirSync, readFileSync, mkdirSync, writeFileSync, rmSync, statSync } from "fs";
import { join, basename, dirname } from "path";
import { portCase, type Src } from "./port.ts";

const args = process.argv.slice(2);
const opt = (n: string, d = "") => { const i = args.indexOf("--" + n); return i < 0 ? d : args[i + 1]; };
const has = (n: string) => args.includes("--" + n);
const PLAIN_CC = "/usr/bin/clang++";
// --plain: gate audit. The system compiler stands in for the checker, so bad
// cases must come out MISSED; if they do not, the scorer cannot fail.
const plain = has("plain");
const cc = plain ? PLAIN_CC : opt("cc");
if (!cc) { console.error("usage: see the top of score.ts"); process.exit(2); }
const jobs = Math.min(3, parseInt(opt("jobs", "3")));
const limit = parseInt(opt("limit", "0")) || Infinity;
const seconds = parseInt(opt("seconds", "0")) || Infinity;
const DEFAULT = "762,122,590,121,401,124,127,415,126,457,690,416,761,758,476,675,665,588,843";
const cwes = opt("cwe", DEFAULT).split(",");
const only = opt("only") ? new RegExp(opt("only")) : null;
const auditPort = parseInt(opt("audit-port", "0")); // every Nth refused bad(): does the port still misbehave when built plainly?

const ROOT = process.env.JULIET_ROOT;
if (!ROOT) { console.error("set JULIET_ROOT to the directory holding suite/C"); process.exit(2); }
const TC = join(ROOT, "suite/C/testcases"), SUP = join(ROOT, "suite/C/testcasesupport");
const HERE = import.meta.dir, CDIR = join(HERE, "../../safe-c");
const BUILD = join(ROOT, "build-cxx", String(process.pid));
mkdirSync(BUILD, { recursive: true });
const env: Record<string, string> = { ...(process.env as any), ASAN_OPTIONS: "symbolize=0:alloc_dealloc_mismatch=1", UBSAN_OPTIONS: "symbolize=0" };
if (!env.SDKROOT) { console.error("set SDKROOT"); process.exit(2); }

async function sh(cmd: string[], ms: number, stdin?: string, extraEnv?: Record<string, string>) {
  const p = Bun.spawn(cmd, { cwd: BUILD, env: { ...env, ...extraEnv }, stdin: stdin === undefined ? "ignore" : new TextEncoder().encode(stdin), stdout: "pipe", stderr: "pipe" });
  let timedOut = false;
  const t = setTimeout(() => { timedOut = true; p.kill("SIGKILL"); }, ms);
  const [out, err] = await Promise.all([new Response(p.stdout).text(), new Response(p.stderr).text()]);
  await p.exited; clearTimeout(t);
  return { code: p.exitCode, signal: timedOut ? "TIMEOUT" : (p.signalCode as string | null), out, err };
}

type Case = { cwe: string; key: string; files: string[] };
function walk(d: string, out: string[]) {
  for (const e of readdirSync(d)) { const p = join(d, e); statSync(p).isDirectory() ? walk(p, out) : out.push(p); }
}
function collect(): Case[] {
  const cases: Case[] = [];
  for (const dir of readdirSync(TC)) {
    const m = /^CWE(\d+)_/.exec(dir);
    if (!m || !cwes.includes(m[1])) continue;
    const fs: string[] = []; walk(join(TC, dir), fs);
    const g = new Map<string, string[]>();
    for (const f of fs.sort()) {
      if (!/\.(cpp|h)$/.test(f) || !/^CWE/.test(basename(f))) continue;
      const key = join(dirname(f), basename(f).replace(/\.\w+$/, "").replace(/(_\d\d)(?:[a-z]|_(?:bad|good\w*|base))$/, "$1"));
      (g.get(key) ?? g.set(key, []).get(key)!).push(f);
    }
    for (const [k, v] of g) if (v.some(f => f.endsWith(".cpp"))) cases.push({ cwe: m[1], key: basename(k), files: v });
  }
  return cases;
}

const MODE = (p: boolean) => p ? ["-w", "-DJULIET_PLAIN"] : ["-fsafe-cxx"];
const SAN = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-g1"];
const codes = (err: string) => [...new Set([...err.matchAll(/error: .*\[(SCX\d+)\]/g)].map(m => m[1]))];
const firstErr = (err: string) => (err.split("\n").find(l => /error/.test(l)) ?? err.split("\n").find(l => /ndefined|ld:/.test(l)) ?? "").replace(/^.*?(?=(?:fatal )?error:)/, "").slice(0, 220);

async function support(compiler: string, tag: string, flags: string[]) {
  const objs: string[] = [];
  for (const [src, name] of [[join(SUP, "io.c"), "io"], [join(CDIR, "juliet_rand.c"), "rand"], [join(CDIR, "juliet_trap.c"), "trap"]]) {
    if (tag === "asan" && name === "trap") continue; // ASan installs its own handlers
    const o = join(BUILD, `${tag}-${name}.o`);
    const r = await sh(["/usr/bin/clang", "-w", "-I", SUP, ...flags, "-c", src, "-o", o], 60000);
    if (r.code !== 0) { console.error("support build failed", r.err); process.exit(1); }
    objs.push(o);
  }
  return objs;
}
const supObjs = await support(cc, "main", []);
const asanObjs = await support(PLAIN_CC, "asan", SAN);

async function build(dir: string, files: string[], def: string, compiler: string, mode: string[], san: string[], sup: string[], inc: string[]) {
  const objs: string[] = [];
  for (const [i, f] of files.entries()) {
    const o = join(dir, `${def}${san.length ? "s" : ""}${i}.o`);
    const r = await sh([compiler, ...mode, ...san, "-std=c++20", "-ferror-limit=0", "-DINCLUDEMAIN", "-D" + def, "-isystem", SUP, ...inc.flatMap(d => ["-I", d]), "-c", f, "-o", o], 60000);
    if (r.signal) return { ok: false, stage: r.signal === "TIMEOUT" ? "compile timeout" : "compiler crash", err: r.err };
    if (r.code !== 0) return { ok: false, stage: "compile", err: r.err };
    objs.push(o);
  }
  const exe = join(dir, def + (san.length ? "-san" : ""));
  const r = await sh([compiler, ...san, ...objs, ...sup, "-o", exe], 60000);
  return r.code === 0 ? { ok: true, stage: "", err: "", exe } : { ok: false, stage: "link", err: r.err };
}

// As in ../../safe-c/juliet.ts: a zero divisor or out-of-range index on stdin,
// and one run per list of rand() values where the case reads rand().
function inputs(cwe: string, text: string) {
  const stdin = (cwe === "124" || cwe === "127" ? "-1\n" : "100\n").repeat(64);
  if (!/\b(RAND32|RAND64|rand32|rand|globalReturnsTrueOrFalse)\s*\(/.test(text.replace(/srand\s*\(/g, ""))) return [{ stdin, env: {} }];
  return ["1", "0", "1,0,0,0", "1,0,0,0,0,1", "1,1,0,0,0,1"].map(r => ({ stdin, env: { JULIET_RAND: r } }));
}

type Res = { cwe: string; key: string; verdict: string; why?: string; codes?: string[]; asan?: string; portKeeps?: string; err?: string };
let refusedSeen = 0;

async function asanRun(dir: string, paths: string[], ins: ReturnType<typeof inputs>) {
  const s = await build(dir, paths, "OMITGOOD", PLAIN_CC, MODE(true), SAN, asanObjs, [HERE]);
  if (!s.ok) return "buildfail: " + firstErr(s.err);
  for (const x of ins) {
    const r = await sh([s.exe!], 20000, x.stdin, x.env);
    const line = r.err.split("\n").find(l => /ERROR: \w+Sanitizer|runtime error/.test(l));
    if (line) return line.replace(/^.*?(ERROR: |runtime error)/, "$1").replace(/0x[0-9a-f]+/g, "ADDR").slice(0, 120);
    if (r.signal) return r.signal;
  }
  return "clean";
}

async function doCase(c: Case): Promise<Res> {
  const res: Res = { cwe: c.cwe, key: c.key, verdict: "" };
  const srcs: Src[] = c.files.map(f => ({ name: basename(f), text: readFileSync(f, "latin1") }));
  const dir = join(BUILD, c.key); mkdirSync(dir, { recursive: true });
  try {
    if (has("census")) {
      const one = async (def: string) => {
        const got = new Set<string>(); let refused = false;
        for (const f of c.files.filter(f => f.endsWith(".cpp"))) {
          const r = await sh([cc, ...MODE(plain), "-std=c++20", "-ferror-limit=0", "-fsyntax-only", "-DINCLUDEMAIN", "-D" + def, "-isystem", SUP, f], 60000);
          if (r.code !== 0) { refused = true; for (const k of codes(r.err)) got.add(k); if (!codes(r.err).length) got.add("noSCX"); }
        }
        return { refused, got: [...got] };
      };
      const b = await one("OMITGOOD"), g = await one("OMITBAD");
      res.verdict = `${b.refused ? "R" : "A"}${g.refused ? "R" : "A"}`; res.codes = b.got;
      return res;
    }
    const p = portCase(srcs);
    if ("skip" in p) { res.verdict = "skip"; res.why = p.skip; return res; }
    for (const f of p.files) writeFileSync(join(dir, f.name), f.text);
    const paths = p.files.filter(f => f.name.endsWith(".cpp")).map(f => join(dir, f.name));
    const text = p.files.map(f => f.text).join("\n"), ins = inputs(c.cwe, text);
    const mk = (def: string) => build(dir, paths, def, cc, MODE(plain), [], supObjs, [HERE]);

    const g = await mk("OMITBAD");
    if (!g.ok) { res.verdict = "good-refused"; res.codes = codes(g.err); res.why = g.stage; res.err = firstErr(g.err); return res; }
    for (const x of ins) {
      const r = await sh([g.exe!], 20000, x.stdin, x.env);
      if (r.code !== 0) { res.verdict = "good-runfail"; res.why = r.signal ?? "exit " + r.code; res.err = r.err.slice(-160); return res; }
    }
    const b = await mk("OMITGOOD");
    if (!b.ok) {
      res.codes = codes(b.err);
      res.verdict = b.stage !== "compile" ? "bad-" + b.stage : res.codes.length ? "refused" : "typeerr";
      res.err = firstErr(b.err);
      if (auditPort && refusedSeen++ % auditPort === 0) res.portKeeps = await asanRun(dir, paths, ins);
      return res;
    }
    let last = "";
    for (const x of ins) {
      const r = await sh([b.exe!], 20000, x.stdin, x.env);
      const own = r.err.includes("JULIET-TRAP: program"), lib = /libc\+\+|assertion .* failed/i.test(r.err);
      if ((r.signal === "SIGTRAP" || r.signal === "SIGILL") && own) { res.verdict = "trap"; res.why = r.signal; break; }
      if (r.signal === "SIGABRT" && lib) { res.verdict = "trap"; res.why = "libc++ abort"; break; }
      last ||= r.signal ? (/JULIET-TRAP: library/.test(r.err) ? "platform " : "") + r.signal : "exit " + r.code;
    }
    if (!res.verdict) { res.verdict = "MISSED"; res.why = last; }
    if (res.verdict === "MISSED" || (auditPort && refusedSeen++ % auditPort === 0)) {
      const a = await asanRun(dir, paths, ins);
      if (res.verdict === "MISSED") res.asan = a; else res.portKeeps = a;
    }
    return res;
  } finally { rmSync(dir, { recursive: true, force: true }); }
}

// Order: a slice of every CWE before all of any one. Within a CWE the cases
// are interleaved by functional variant and flow variant with a fixed stride.
const byCwe = new Map<string, Case[]>();
for (const c of collect()) if (!only || only.test(c.key)) (byCwe.get(c.cwe) ?? byCwe.set(c.cwe, []).get(c.cwe)!).push(c);
if (opt("cases")) { const w = new Set(readFileSync(opt("cases"), "utf8").split(/\s+/)); for (const [k, v] of byCwe) byCwe.set(k, v.filter(c => w.has(c.key))); }
const total: Record<string, number> = {};
for (const [k, v] of byCwe) {
  total[k] = v.length;
  const n = v.length; let s = Math.max(1, Math.floor(n * 0.618)); const gcd = (a: number, b: number): number => b ? gcd(b, a % b) : a;
  while (gcd(s, n) !== 1) s++;
  byCwe.set(k, v.map((_, i) => v[(i * s) % n]).slice(0, limit));
}
const queue: Case[] = [];
for (let i = 0, more = true; more; i += 1) { more = false; for (const v of byCwe.values()) if (i < v.length) { queue.push(v[i]); more = true; } }

const t0 = Date.now(), results: Res[] = []; let next = 0;
await Promise.all(Array.from({ length: jobs }, async () => {
  while (next < queue.length && (Date.now() - t0) / 1000 < seconds) {
    results.push(await doCase(queue[next++]));
    if (results.length % 500 === 0) console.error(`${results.length}/${queue.length} ${Math.round((Date.now() - t0) / 1000)}s`);
  }
}));
rmSync(BUILD, { recursive: true, force: true });

const count = (xs: string[]) => Object.entries(xs.reduce((m, x) => (m[x] = (m[x] ?? 0) + 1, m), {} as Record<string, number>)).sort((a, b) => b[1] - a[1]);
const fmt = (e: [string, number][], n = 5) => e.slice(0, n).map(([k, v]) => `${k}:${v}`).join(" ");
const table = (rows: (string | number)[][]) => { for (const r of rows) console.log("| " + r.join(" | ") + " |"); };
if (has("census")) {
  table([["CWE", "cases", "sampled", "both refused", "only bad refused", "only good refused", "both accepted", "top codes, bad"], Array(8).fill("---")]);
  for (const w of cwes) { const r = results.filter(x => x.cwe === w), n = (v: string) => r.filter(x => x.verdict === v).length;
    table([[w, total[w], r.length, n("RR"), n("RA"), n("AR"), n("AA"), fmt(count(r.flatMap(x => x.codes!)))]]); }
} else {
  table([["CWE", "cases", "run", "ported", "strict", "refused", "trap", "type error", "MISSED", "of those, ASan report", "good refused", "good fails", "other"], Array(13).fill("---")]);
  for (const w of [...cwes, "all"]) {
    const r = results.filter(x => w === "all" || x.cwe === w), n = (...v: string[]) => r.filter(x => v.includes(x.verdict)).length;
    const ported = r.length - n("skip"), strict = ported - n("good-refused", "good-runfail");
    table([[w, w === "all" ? Object.values(total).reduce((a, b) => a + b, 0) : total[w], r.length, ported, strict, n("refused"), n("trap"), n("typeerr"), n("MISSED"), r.filter(x => x.verdict === "MISSED" && x.asan !== "clean").length, n("good-refused"), n("good-runfail"), strict - n("refused", "trap", "typeerr", "MISSED")]]);
  }
  console.log("\nnot ported:"); for (const [k, v] of count(results.filter(x => x.verdict === "skip").map(x => `CWE${x.cwe} ${x.why}`))) console.log(`  ${v}  ${k}`);
  console.log("\nbad refused, all codes in the first refused file, per CWE:"); for (const w of cwes) { const r = results.filter(x => x.cwe === w && x.verdict === "refused"); if (r.length) console.log(`  ${w}  ${fmt(count(r.map(x => x.codes!.join("+"))), 6)}`); }
  console.log("\ngood refused, first error:"); for (const [k, v] of count(results.filter(x => x.verdict === "good-refused").map(x => `CWE${x.cwe} ${x.why} ${x.err}`)).slice(0, 40)) console.log(`  ${v}  ${k}`);
  console.log("\ntrap kinds: " + fmt(count(results.filter(x => x.verdict === "trap").map(x => x.why!))));
  console.log("\nport keeps the bug (plain build of refused or trapped bad under ASan+UBSan), by CWE:"); for (const w of cwes) { const r = results.filter(x => x.cwe === w && x.portKeeps); if (r.length) console.log(`  ${w}  ${fmt(count(r.map(x => x.verdict + " " + x.portKeeps!.replace(/ on (unknown )?address.*/, ""))), 8)}`); }
  console.log("\nMISSED and type errors:"); for (const x of results.filter(x => /MISSED|typeerr|bad-/.test(x.verdict)).slice(0, has("list-all") ? 1e9 : 60)) console.log(`  ${x.verdict} ${x.key} ${x.why ?? ""} asan=${x.asan ?? "-"} ${x.err ?? ""}`);
}
console.log(`\n${results.length} cases, ${Math.round((Date.now() - t0) / 1000)} s`);
if (opt("out")) writeFileSync(opt("out"), JSON.stringify(results.sort((a, b) => a.key.localeCompare(b.key)), null, 0).replace(/\},\{/g, "},\n{"));

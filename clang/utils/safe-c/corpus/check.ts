// The acceptance gate: compiles every program in the corpus (about 10,000, written to break Safe C in three red-team runs)
// and compares what the compiler accepts with verdicts.txt. A change that makes the compiler accept a program it used to
// reject has loosened a rule; that is where holes come from, so each one must be listed, with a reason, in accepted.txt,
// which only a maintainer edits. A newly accepted program that also has a memory error under ASan is a hole and fails
// even if listed. New compiler crashes fail. Newly rejected programs are reported (tightening needs no sign-off).
//
//   bun clang/utils/safe-c/corpus/check.ts            check (SAFEC= another compiler)
//   bun clang/utils/safe-c/corpus/check.ts --update   rewrite verdicts.txt after the check passes
//   bun clang/utils/safe-c/corpus/check.ts --only=core/holes/x.c   one program
//   bun clang/utils/safe-c/corpus/check.ts --libc=glibc|musl|picolibc   the same programs against that libc's headers
//     (aarch64, from Ubuntu's packages, fetched by ../libc-headers.sh), at -O0 and -O2: every program rejected on
//     macOS must be rejected there too, and the count accepted on macOS but refused there may only go down
//     (refused.txt). These libcs' headers carry no bounds annotations, so a rule that leans on Apple's headers is a
//     hole there (issues 6 and 7). A program using a header or function the libc lacks is not counted either way.
//     Nothing runs, so there is no ASan step.
//   bun clang/utils/safe-c/corpus/check.ts --linux   on Linux, natively: the same rule, and each program accepted here
//     but rejected on macOS is run (the plain build under ASan, the Safe C build at -O0 and -O2): a memory error the
//     Safe C build does not stop is a hole; any other must be listed in libc-accepted.txt. --audit judges every
//     accepted program the same way.
import { readFileSync, writeFileSync, mkdtempSync, mkdirSync, readdirSync } from "fs";
import { join, dirname } from "path";
import { tmpdir, cpus } from "os";
const here = import.meta.dir, root = join(here, "../../../..");
const cc = process.env.SAFEC || join(root, "build.noindex/bin/clang");
const darwin = process.platform === "darwin";
const sdk = darwin ? Bun.spawnSync(["xcrun", "--show-sdk-path"]).stdout.toString().trim() : "";
// The C library: macOS's SDK, or on Linux the system's own headers and libc.
const sys = darwin ? ["-isysroot", sdk] : [];
const std = join(root, "safe-c-std");
const arg = (k: string) => process.argv.find((a) => a.startsWith(`--${k}`))?.split("=")[1] ?? (process.argv.includes(`--${k}`) ? "" : undefined);

// Bundles: "//// name" starts each program.
const dir = mkdtempSync(join(tmpdir(), "corpus-"));
const progs: string[] = [];
for (const b of readdirSync(here).filter((f) => f.endsWith(".txt") && !["verdicts.txt", "accepted.txt", "libc-accepted.txt", "refused.txt"].includes(f))) {
  const corpus = b.replace(/\.txt$/, "");
  for (const part of readFileSync(join(here, b), "utf8").split(/^\/\/\/\/ /m).slice(1)) {
    const nl = part.indexOf("\n"), name = `${corpus}/${part.slice(0, nl)}`;
    const f = join(dir, name);
    mkdirSync(dirname(f), { recursive: true });
    writeFileSync(f, part.slice(nl + 1));
    progs.push(name);
  }
}
const only = arg("only");
const todo = only ? progs.filter((p) => p === only) : progs;
const libc = arg("libc");
const linux = arg("linux") !== undefined;
if (linux && darwin) { console.log("--linux runs on Linux; on macOS use --libc=glibc"); process.exit(1); }
let target = sys;
if (libc !== undefined) {
  const h = Bun.spawnSync(["bash", join(here, "../libc-headers.sh"), libc]);
  if (h.exitCode !== 0) { console.log(h.stderr.toString()); process.exit(1); }
  const d = h.stdout.toString().trim();
  target = ["-target", "aarch64-linux-gnu", ...(libc === "glibc" ? ["--sysroot", d] : ["-nostdlibinc", "-isystem", d])];
}
// Off macOS: the libc judged against macOS's verdicts.
const here_ = libc ?? (linux ? "linux" : undefined);
const glibc = libc; // the libc mode (any libc, not only glibc)

// MIXED (off macOS): accepted at one optimization level and refused at the other. ABSENT: the program uses a header
// or function this libc does not have (sockets on picolibc, macOS's own functions), so it says nothing about Safe C.
type V = "ACCEPT" | "REJECT" | "CRASH" | "MIXED" | "ABSENT";
async function verdict(name: string, opt = "-O0"): Promise<V> {
  const p = Bun.spawn([cc, "-fsafe-c", "-w", opt, ...target, "-I", std, "-fsyntax-only", join(dir, name)], { stdout: "ignore", stderr: "pipe" });
  const err = await new Response(p.stderr).text();
  const code = await p.exited;
  if (p.signalCode || /Assertion|PLEASE submit|UNREACHABLE/.test(err)) return "CRASH";
  if (code !== 0 && here_ && /^[^\n]*error: (.* file not found|call to undeclared function|#error|"|unknown type name '__)/m.test(err.split("\n").find((l) => l.includes("error:")) ?? ""))
    return "ABSENT";
  return code === 0 ? "ACCEPT" : "REJECT";
}
// glibc's headers change with optimization (inline stdio, fortify), and once refused every <stdio.h> program
// at -O2 only, so off macOS each program is judged at -O0 and -O2: accepted only if both accept.
const levels = glibc !== undefined || linux ? ["-O0", "-O2"] : ["-O0"];
const got = new Map<string, V>();
let next = 0;
await Promise.all(Array.from({ length: cpus().length }, async () => {
  while (next < todo.length) {
    const n = todo[next++];
    const vs = [];
    for (const o of levels) vs.push(await verdict(n, o));
    got.set(n, vs.includes("CRASH") ? "CRASH" : vs.includes("ABSENT") ? "ABSENT" : vs.includes("ACCEPT") ? (vs.every((v) => v === "ACCEPT") ? "ACCEPT" : "MIXED" as V) : "REJECT");
  }
}));
// Off macOS: accepted on macOS and refused here (some level) is a program a user of this libc cannot build. The
// count may only go down; refused.txt holds each libc's ceiling ("glibc 7").
function refusedHere(): number {
  const n = todo.filter((p) => was.get(p) === "ACCEPT" && ["REJECT", "MIXED"].includes(got.get(p)!));
  const limit = Number(read("refused.txt").match(new RegExp(`^${here_} (\\d+)`, "m"))?.[1] ?? "0");
  const absent = todo.filter((p) => got.get(p) === "ABSENT").length;
  console.log(`${here_}: accepted on macOS, refused here at -O0 or -O2: ${n.length} (limit ${limit}, refused.txt); ${absent} use what this libc lacks`);
  if (n.length < limit) console.log(`  lower the ${here_} line in refused.txt to ${n.length}`);
  for (const p of n) console.log(`  ${got.get(p)} ${p}`);
  return n.length > limit ? 1 : 0;
}

const read = (f: string) => { try { return readFileSync(join(here, f), "utf8"); } catch { return ""; } };
const parse = (f: string) => new Map(read(f).split("\n").filter((l) => l && !l.startsWith("#")).map((l) => {
  const [v, ...n] = l.split(" "); return [n.join(" ").split(" # ")[0], v] as [string, string];
}));
const was = parse("verdicts.txt"), allowed = parse("accepted.txt");
if (glibc !== undefined) {
  // A program accepted.txt signs off is judged on macOS; its reason may not hold on glibc, but that is
  // for a maintainer to judge, so it is listed, not failed.
  // libc-accepted.txt: accepted on glibc only, each with a maintainer's reason (as accepted.txt is for macOS).
  const glibcOk = parse("libc-accepted.txt");
  const open = todo.filter((n) => was.get(n) === "REJECT" && !allowed.has(n) && !glibcOk.has(n) && ["ACCEPT", "MIXED"].includes(got.get(n)!));
  const signed = todo.filter((n) => was.get(n) === "REJECT" && allowed.has(n) && got.get(n) === "ACCEPT");
  if (signed.length) console.log(`${here_}: also accepted, signed off on macOS (check the reason holds here): ${signed.join(" ")}`);
  const crashed = todo.filter((n) => got.get(n) === "CRASH");
  console.log(`${here_}: ${todo.length} programs, ${open.length} rejected on macOS but accepted here, ${crashed.length} crashes`);
  for (const n of [...open, ...crashed].slice(0, 200)) console.log(`  ${got.get(n)} ${n}`);
  const fp = refusedHere();
  process.exit(open.length || crashed.length || fp ? 1 : 0);
}
// A program dropped from the corpus would stop being checked, quietly; verdicts.txt is the list that must all still be here.
const have = new Set(progs), gone = [...was.keys()].filter((n) => !have.has(n));
if (gone.length) { console.log(`missing from the corpus (${gone.length}):\n  ${gone.slice(0, 30).join("\n  ")}`); process.exit(1); }

// A plain build with ASan: does the program have a memory error? (ref-flags: the same flags as every hole judge.)
const refFlags = read("../ref-flags").split("\n").filter((l) => !l.startsWith("#")).join(" ").split(/\s+/).filter(Boolean);
if (!refFlags.some((f) => f.startsWith("-fsanitize=address"))) { console.log("ref-flags has no ASan flag"); process.exit(1); }
async function asan(name: string): Promise<string> {
  const f = join(dir, name), exe = f + ".asan";
  const b = Bun.spawn(["/usr/bin/clang", ...refFlags, ...sys,
    "-I", std, "-include", join(std, "safec.h"), f, "-o", exe], { stdout: "ignore", stderr: "ignore" });
  if ((await b.exited) !== 0) return "";
  const r = Bun.spawn(["perl", "-e", "alarm 20; exec @ARGV", exe], { env: { ...process.env, ASAN_OPTIONS: "detect_leaks=0:symbolize=0:allocator_may_return_null=1" }, stdin: "ignore", stdout: "ignore", stderr: "pipe" });
  const err = await new Response(r.stderr).text();
  const k = (err.match(/AddressSanitizer: [a-zA-Z-]+|runtime error: [a-z A-Z0-9.+-]+/) ?? [""])[0];
  return k && !(await safeCBuildSafe(name)) ? k : "";
}
// Safe C stops some memory errors at run time instead of compile time (a bounds or null trap). Such a program is not a hole
// if its Safe C build traps (or is refused at link) at -O0 and at -O2.
// The exact judge: the Safe C build itself, with ASan, at -O0 and -O2. (allocator_may_return_null: an overflowing calloc
// returns NULL, as libc does, instead of ASan reporting it.) The fork has no sanitizer runtime, so its objects
// link against an LLVM whose ASan ABI matches (ASAN_LINK, default Homebrew's). Without one, fall back to traps() above.
const asanLink = process.env.ASAN_LINK || (darwin ? "/opt/homebrew/opt/llvm/bin/clang" : "/usr/bin/clang");
const haveAsanLink = Bun.spawnSync(["test", "-x", asanLink]).exitCode === 0;
async function safeCBuildSafe(name: string): Promise<boolean> {
  if (!haveAsanLink) return traps(name);
  for (const o of ["-O0", "-O2"]) {
    const obj = join(dir, name) + o + ".o", exe = join(dir, name) + o + ".sa";
    const c = Bun.spawn([cc, "-fsafe-c", "-w", "-g", o, "-fsanitize=address", ...sys, "-I", std, "-c", join(dir, name), "-o", obj], { stdout: "ignore", stderr: "ignore" });
    if ((await c.exited) !== 0) return true; // rejected at this level: nothing to run
    const l = Bun.spawn([asanLink, "-fsanitize=address", obj, "-o", exe], { stdout: "ignore", stderr: "ignore" });
    if ((await l.exited) !== 0) return true; // refused at link (the type guard)
    const r = Bun.spawn(["perl", "-e", "alarm 20; exec @ARGV", exe], { env: { ...process.env, ASAN_OPTIONS: "detect_leaks=0:symbolize=0:allocator_may_return_null=1" }, stdin: "ignore", stdout: "ignore", stderr: "pipe" });
    const err = await new Response(r.stderr).text();
    if (/AddressSanitizer/.test(err)) return false;
  }
  return true;
}
async function traps(name: string): Promise<boolean> {
  for (const o of ["-O0", "-O2"]) {
    const exe = join(dir, name) + o;
    const b = Bun.spawn([cc, "-fsafe-c", "-w", o, ...sys, "-I", std, join(dir, name), "-o", exe], { stdout: "ignore", stderr: "ignore" });
    // Refused at link (the type guard on a function declared with another prototype): stopped, nothing to run.
    if ((await b.exited) !== 0) return true;
    const r = Bun.spawn(["perl", "-e", "alarm 20; exec @ARGV", exe], { stdin: "ignore", stdout: "ignore", stderr: "pipe" });
    const err = await new Response(r.stderr).text();
    await r.exited;
    // As trapped.sh: a trap and the panic message (macOS 26 malloc also traps, on a double free).
    if (!["SIGTRAP", "SIGILL"].includes(r.signalCode ?? "") || !/^panicked /m.test(err)) return false;
  }
  return true;
}
const pool = async <T,>(xs: string[], f: (x: string) => Promise<T>) => {
  const out = new Map<string, T>(); let i = 0;
  await Promise.all(Array.from({ length: cpus().length }, async () => { while (i < xs.length) { const x = xs[i++]; out.set(x, await f(x)); } }));
  return out;
};

if (linux) {
  const glibcOk = parse("libc-accepted.txt");
  const onlyHere = todo.filter((n) => was.get(n) === "REJECT" && ["ACCEPT", "MIXED"].includes(got.get(n)!));
  const judgedL = await pool(onlyHere, asan);
  const holesL = onlyHere.filter((n) => judgedL.get(n)).map((n) => `${n}: ${judgedL.get(n)}`);
  const unsigned = onlyHere.filter((n) => !judgedL.get(n) && !allowed.has(n) && !glibcOk.has(n));
  const crashedL = todo.filter((n) => got.get(n) === "CRASH");
  const auditL: string[] = [];
  if (arg("audit") !== undefined)
    for (const [n, k] of await pool(todo.filter((n) => got.get(n) === "ACCEPT" && !onlyHere.includes(n)), asan)) if (k) auditL.push(`${n}: ${k}`);
  const c = (v: V) => [...got.values()].filter((x) => x === v).length;
  console.log(`linux: ${todo.length} programs: ${c("ACCEPT")} accepted, ${c("REJECT")} rejected, ${c("CRASH")} crash; ${onlyHere.length} accepted here but rejected on macOS`);
  const showL = (t: string, xs: string[]) => xs.length && console.log(`${t} (${xs.length}):\n  ${xs.slice(0, 50).join("\n  ")}`);
  showL("HOLE: accepted on Linux, ASan finds a memory error, and the Safe C build does not stop it", holesL);
  showL("HOLE (audit): accepted on both, ASan finds a memory error, and the Safe C build does not stop it", auditL);
  showL("accepted on Linux only, no memory error found: list each in libc-accepted.txt with a reason", unsigned);
  showL("CRASH", crashedL);
  process.exit(holesL.length + auditL.length + unsigned.length + crashedL.length + refusedHere() ? 1 : 0);
}
const loosened: string[] = [], holes: string[] = [], crashes: string[] = [], tightened: string[] = [], fresh: string[] = [];
for (const n of todo) {
  const v = got.get(n)!, old = was.get(n);
  if (!old) { fresh.push(n); continue; }
  if (v === "CRASH" && old !== "CRASH") crashes.push(n);
  if (v === "ACCEPT" && old !== "ACCEPT") loosened.push(n);
  if (v === "REJECT" && old === "ACCEPT") tightened.push(n);
}
// Each newly accepted program is run under ASan: a memory error makes it a hole, which no sign-off excuses.
const judged = await pool(loosened, asan);
for (const [n, k] of judged) if (k) holes.push(`${n}: ${k}`);
loosened.splice(0, loosened.length, ...loosened.filter((n) => !judged.get(n) && !allowed.has(n)));
// --audit: every accepted program, not only the new ones (slow). Exact when an ASan runtime for the fork is found
// (safeCBuildSafe); otherwise candidates, since a Safe C build can end normally and be safe.
const audit: string[] = [];
if (arg("audit") !== undefined)
  for (const [n, k] of await pool(todo.filter((n) => got.get(n) === "ACCEPT"), asan)) if (k) audit.push(`${n}: ${k}`);
const count = (v: V) => [...got.values()].filter((x) => x === v).length;
console.log(`corpus: ${todo.length} programs: ${count("ACCEPT")} accepted, ${count("REJECT")} rejected, ${count("CRASH")} crash`);
const show = (title: string, xs: string[]) => xs.length && console.log(`${title} (${xs.length}):\n  ${xs.slice(0, 30).join("\n  ")}`);
show("HOLE: newly accepted and ASan finds a memory error", holes);
show("NEWLY ACCEPTED, not in accepted.txt (a maintainer must list each, with a reason)", loosened);
show("NEW CRASH", crashes);
show("CANDIDATE HOLE (audit, triage each): accepted today, ASan finds a memory error, and the Safe C build does not trap", audit);
show("newly rejected (fine if meant; then --update)", tightened);
show("not in verdicts.txt (new programs: --update)", fresh);
const bad = holes.length + loosened.length + crashes.length + audit.length;
if (arg("update") !== undefined && !bad && !only)
  writeFileSync(join(here, "verdicts.txt"), "# Written by check.ts --update. Do not edit by hand.\n" + [...got].sort().map(([n, v]) => `${v} ${n}`).join("\n") + "\n");
process.exit(bad ? 1 : 0);

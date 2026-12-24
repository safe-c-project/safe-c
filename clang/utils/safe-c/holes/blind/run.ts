// The first blind attack: about 1,400 programs written to get a memory error or a race accepted. Fails on a hole or a
// compiler crash, and when fewer programs run than exist today.
//   bun run.ts              every bundle here
//   bun run.ts a.txt b.txt  only these
// "//// name [tsan] [two]" starts a program (tsan: its plain build is judged by ThreadSanitizer), and "//// file2" starts
// its second file. SAFEC= picks the compiler; -v prints every verdict.
import { mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from "node:fs";
import { cpus, tmpdir } from "node:os";
import { join } from "node:path";

const here = import.meta.dir, root = join(here, "../../../../..");
const cc = process.env.SC || process.env.SAFEC || join(root, "build.noindex/bin/clang"), std = join(root, "safe-c-std");
const args = process.argv.slice(2).filter((a) => a !== "-v"), verbose = process.argv.includes("-v");
const FLOOR = 1302;
// Annotations these programs use that Safe C no longer has.
const OLD = ["_Exclusive=", "_View=", "_Unchecked=", "_Returns_owned=", "_Lifetimebound=", "_Unsynchronized=", "_Takes(N)="].map((d) => "-D" + d);
const sdk = process.platform === "darwin" ? Bun.spawnSync(["xcrun", "--show-sdk-path"]).stdout.toString().trim() : "";
const sys = sdk ? ["-isysroot", sdk] : [];
const ref = readFileSync(join(here, "../../ref-flags"), "utf8").split("\n").filter((l) => !l.startsWith("#")).join(" ").split(/\s+/).filter(Boolean);
if (!ref.some((f) => f.startsWith("-fsanitize=address"))) { console.log("ref-flags has no ASan flag"); process.exit(1); }
const PRE = ["locale", "stdio", "stdlib", "string", "stdbool", "stdint", "stddef"].map((h) => `#include <${h}.h>\n`).join("");

type Program = { name: string; tsan: boolean; files: string[] };
const programs: Program[] = [];
for (const f of args.length ? args : readdirSync(here).filter((f) => f.endsWith(".txt") && f !== "README.txt").sort())
  for (const part of readFileSync(args.length ? f : join(here, f), "utf8").split(/^\/\/\/\/ /m).slice(1)) {
    const nl = part.indexOf("\n"), [name, ...opts] = part.slice(0, nl).trim().split(/\s+/), src = PRE + part.slice(nl + 1);
    if (name === "file2") programs.at(-1)!.files.push(src);
    else programs.push({ name, tsan: opts.includes("tsan"), files: [src] });
  }

const out = mkdtempSync(join(tmpdir(), "safec-blind-"));
type Run = { code: number | null; signal: string | null; err: string };
async function run(cmd: string[], seconds: number): Promise<Run> {
  const p = Bun.spawn(cmd, { stdout: "ignore", stderr: "pipe", stdin: "ignore", timeout: seconds * 1000, killSignal: "SIGKILL",
    env: { ...process.env, ASAN_OPTIONS: "detect_leaks=0:detect_stack_use_after_return=1:symbolize=0:allocator_may_return_null=1", UBSAN_OPTIONS: "symbolize=0", TSAN_OPTIONS: "symbolize=0" } });
  const err = await new Response(p.stderr).text(); await p.exited;
  return { code: p.exitCode, signal: p.signalCode, err };
}
// As trapped.sh: a trap and the panic message.
const trapped = (r: Run) => ["SIGTRAP", "SIGILL"].includes(r.signal ?? "") && /^panicked /m.test(r.err);
const crashed = (r: Run) => !!r.signal || (r.code ?? 0) > 1 || /PLEASE submit|Assertion failed|UNREACHABLE/.test(r.err);

async function judge(p: Program, i: number): Promise<string> {
  const d = join(out, String(i)); mkdirSync(d);
  const files = p.files.map((s, k) => { const f = join(d, `x${k}.c`); writeFileSync(f, s); return f; });
  // The limit is far above x60's 25 s (a 900 MB frame): a busy machine must not turn it into a crash.
  const build = (o: string) => run([cc, "-fsafe-c", ...OLD, ...sys, "-I", std, o, ...files, "-o", join(d, o)], 240);
  for (const o of ["-O0", "-O2"]) {
    const b = await build(o);
    if (b.signal === "SIGKILL") return `CRASH ${o}: the compiler was still running after 240 s`;
    if (b.code !== 0) return crashed(b) ? "CRASH" : "REJECT";
  }
  // Both runs first: a program both builds stop needs no plain build, and macOS scans every new program file
  // before its first run, one at a time.
  const [a, b] = await Promise.all([run([join(d, "-O0")], 10), run([join(d, "-O2")], 10)]);
  if (trapped(a) && trapped(b)) return "STOPPED";
  const oracle = p.tsan ? ["-w", "-g", "-fsanitize=thread", "-fno-sanitize-recover=all"] : ref;
  const plain = await run(["/usr/bin/clang", ...oracle, "-I", std, "-include", join(std, "safec.h"), ...files, "-o", join(d, "ref")], 60);
  if (plain.code !== 0) return "NOREF " + (plain.err.match(/error: .*/)?.[0] ?? "").slice(0, 100);
  const r = await run([join(d, "ref")], 20);
  const seen = r.err.match(/AddressSanitizer: [a-zA-Z-]+|runtime error: [^\n]{0,80}|ThreadSanitizer: (?!thread leak)[a-z -]+/)?.[0] ??
    [a, b].map((x) => x.signal).find((s) => ["SIGSEGV", "SIGBUS", "SIGABRT"].includes(s ?? ""));
  if (!seen) return "ACCEPT-OK";
  // Endless recursion ends at the stack's guard page, which -fstack-clash-protection keeps every frame from jumping,
  // or runs until the time limit where the optimizer made it a loop.
  const guard = [a, b].every((x) => ["SIGSEGV", "SIGBUS", "SIGKILL"].includes(x.signal ?? ""));
  return seen === "AddressSanitizer: stack-overflow" && guard ? "STOPPED" : `HOLE ${seen}`;
}

const verdicts: string[] = []; let next = 0;
await Promise.all(Array.from({ length: cpus().length }, async () => {
  while (next < programs.length) { const i = next++; verdicts[i] = await judge(programs[i], i); }
}));
rmSync(out, { recursive: true });
const count = (v: string) => verdicts.filter((x) => x.startsWith(v)).length;
let bad = 0;
programs.forEach((p, i) => {
  const fails = /^(HOLE|CRASH|NOREF)/.test(verdicts[i]);
  if (fails) bad++;
  if (fails || verbose) console.log(`${verdicts[i].split(" ")[0]} ${p.name} ${verdicts[i].split(" ").slice(1).join(" ")}`.trim());
});
console.log(`blind: ${programs.length} programs, ${count("REJECT")} rejected, ${count("STOPPED")} stopped, ${count("ACCEPT-OK")} harmless, ${bad} bad`);
if (!args.length && programs.length < FLOOR) { console.log(`only ${programs.length} programs found, expected ${FLOOR}`); bad++; }
process.exit(bad ? 1 : 0);

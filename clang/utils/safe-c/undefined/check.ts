// Gate: every entry of the C23 standard's list of undefined behavior has an answer that a run shows.
//
// programs.txt holds small programs, each for one entry of entries.txt:
//   @@ <entry><letters> <answer> | <what the compiler or the program says>
// The answer is 'refused' (a compile error), 'stops' (it ends with a run-time check) or 'runs'. An id that ends in
// 'ok' is a correct program, which must run. The gate fails when an answer changes, when an entry has no program and no
// reason, and when a program runs and its entry doesn't say what it is defined to do.
//
//   bun clang/utils/safe-c/undefined/check.ts [--update] [--only=41,42]    --update rewrites the answers and the docs page
import { readFileSync, writeFileSync, mkdtempSync, rmSync } from "fs";
import { tmpdir } from "os";
import { dirname, join } from "path";

const here = dirname(new URL(import.meta.url).pathname), root = join(here, "../../../..");
const clang = process.env.SAFEC ?? join(root, "build.noindex/bin/clang");
const update = process.argv.includes("--update");
const only = process.argv.find((a) => a.startsWith("--only="))?.slice(7).split(",").map(Number);
const page = join(root, "safe-c-docs/undefined-behavior.md");

type Answer = "refused" | "stops" | "runs";
type Program = { id: string; entry: number; want: string; says: string; src: string; got?: Answer; said?: string };
type Entry = { n: number; what: string; note: string };

const head = readFileSync(join(here, "entries.txt"), "utf8").split("\n").filter((l) => l && !l.startsWith("#"));
const entries: Entry[] = head.map((l) => { const [n, what, note] = l.split("|"); return { n: +n, what, note: note ?? "" }; });
if (entries.length !== 221 || entries.some((e, i) => e.n !== i + 1)) throw new Error("entries.txt: not entries 1 to 221 in order");

const programs: Program[] = readFileSync(join(here, "programs.txt"), "utf8").split(/^@@ /m).slice(1).map((b) => {
  const at = b.indexOf("\n"), m = b.slice(0, at).match(/^((\d+)[a-z]*) ?(\w*)(?: \| (.*))?$/);
  if (!m) throw new Error("programs.txt: bad line: @@ " + b.slice(0, at));
  return { id: m[1], entry: +m[2], want: m[3], says: m[4] ?? "", src: b.slice(at + 1) };
});
if (new Set(programs.map((p) => p.id)).size !== programs.length) throw new Error("programs.txt: two programs have one id");

const dir = mkdtempSync(join(tmpdir(), "undefined-"));
const text = (s: ReadableStream) => new Response(s).text();
async function run(p: Program) {
  // A line '//// second file' starts a second file.
  const exe = join(dir, p.id), files = p.src.split("//// second file\n").map((s, i) => { const f = join(dir, `${p.id}-${i}.c`); writeFileSync(f, s); return f; });
  const std = /nullptr|unreachable\(\)|unsequenced/.test(p.src) ? ["-std=c23"] : [];
  const c = Bun.spawn([clang, "-fsafe-c", "-fsafe-c-bounds=runtime", "-isystem", join(root, "safe-c-std"), "-O2", ...std, ...files, "-o", exe], { stderr: "pipe" });
  const err = await text(c.stderr), code = await c.exited;
  if (/PLEASE submit a bug report|Stack dump/.test(err)) throw new Error(`${p.id}: the compiler crashed\n${err.slice(0, 300)}`);
  if (code) {
    // The message up to the first name in it: paths and types differ between machines.
    const msg = (err.match(/error: (.*)/)?.[1] ?? err.match(/Undefined symbols|undefined reference/)?.[0] ?? "").trim();
    if (!msg) throw new Error(`${p.id}: failed without an error\n${err.slice(0, 300)}`);
    p.got = "refused"; p.said = msg.match(/\[(SC\d+)\]$/)?.[1] ?? "C error";
    return;
  }
  // perl's alarm outlives exec, so a program that hangs ends too.
  const r = Bun.spawn(["perl", "-e", "alarm 10; exec @ARGV", exe], { stdin: new Blob(["hello there\n"]), stdout: "ignore", stderr: "pipe" });
  const out = await text(r.stderr); await r.exited;
  if (r.signalCode === "SIGALRM") throw new Error(`${p.id}: did not end`);
  p.got = /panicked/.test(out) || r.signalCode === "SIGTRAP" ? "stops" : "runs";
  if (r.signalCode && p.got === "runs") throw new Error(`${p.id}: died of ${r.signalCode}, not of a check`);
  p.said = "";
}
const todo = programs.filter((p) => !only || only.includes(p.entry)), queue = [...todo], failures: string[] = [];
await Promise.all(Array.from({ length: 6 }, async () => {
  for (let p; (p = queue.pop()); ) await run(p).catch((e) => failures.push(e.message));
}));
rmSync(dir, { recursive: true });

for (const p of todo) {
  if (!p.got) continue;
  if (p.id.endsWith("ok") && p.got !== "runs") failures.push(`${p.id}: a correct program, but ${p.got} (${p.said})`);
  if (!update && (p.want !== p.got || p.says !== p.said)) failures.push(`${p.id}: was ${p.want} ${p.says}, is ${p.got} ${p.said}`);
}
const rows: string[] = [], count = { error: 0, stops: 0, defined: 0, open: 0, none: 0 };
for (const e of entries) {
  const mine = programs.filter((p) => p.entry === e.n && !p.id.endsWith("ok")), got = (a: Answer) => mine.filter((p) => (p.got ?? p.want) === a);
  const open = e.note.startsWith("open:"), none = e.note.startsWith("no program:"), note = e.note.replace(/^(open|no program): /, "");
  if (!mine.length && !none) failures.push(`entry ${e.n}: no program and no reason`);
  if (mine.length && none) failures.push(`entry ${e.n}: has a program, but says it has none`);
  if (got("runs").length && !note) failures.push(`entry ${e.n}: ${got("runs").map((p) => p.id)} runs, and nothing says what it is defined to do`);
  if (open && !got("runs").length) failures.push(`entry ${e.n}: says it is open, but every program for it is refused or stops`);
  const codes = [...new Set(got("refused").map((p) => p.said ?? p.says))].sort((a, b) => +(a === "C error") - +(b === "C error") || a.localeCompare(b));
  const parts = [
    codes.length && `compile error (${codes.map((c) => (c === "C error" ? "C rule" : `[${c}](errors-c.md#${c.toLowerCase()})`)).join(", ")})`,
    got("stops").length && "stops at run time",
    !open && got("runs").length && "defined",
    open && "**not handled yet**", none && "no program",
  ].filter(Boolean) as string[];
  count[open ? "open" : none ? "none" : got("runs").length ? "defined" : got("stops").length ? "stops" : "error"]++;
  const cell = parts.join(", "), sentence = note ? note[0].toUpperCase() + note.slice(1) : "";
  rows.push(`| ${e.n} | ${e.what.replace(/\|/g, "\\|")} | ${cell.replace(/[a-z]/, (c) => c.toUpperCase())} | ${sentence} |`);
}
const table = [
  "| Answer | Entries |", "|---|--:|",
  `| Always a compile error | ${count.error} |`, `| Some or all cases stop at run time | ${count.stops} |`,
  `| Some or all cases have a defined result | ${count.defined} |`, `| Not handled yet | ${count.open} |`,
  `| Not about a program | ${count.none} |`, "",
  "| # | What is undefined in C | In Safe C | Notes |", "|--:|---|---|---|", ...rows,
].join("\n");
if (!only) {
  const [a, b] = ["<!-- undefined:begin -->", "<!-- undefined:end -->"], old = readFileSync(page, "utf8");
  const i = old.indexOf(a), j = old.indexOf(b);
  if (i < 0 || j < 0) throw new Error("undefined-behavior.md: the table's markers are gone");
  const next = old.slice(0, i + a.length) + "\n" + table + "\n" + old.slice(j);
  if (update) writeFileSync(page, next); else if (next !== old) failures.push("undefined-behavior.md: the table is out of date; run with --update");
}
if (update) {
  const before = readFileSync(join(here, "programs.txt"), "utf8").split(/^@@ /m)[0];
  writeFileSync(join(here, "programs.txt"), before + programs.map((p) => `@@ ${p.id} ${p.got ?? p.want}${(p.said ?? p.says) ? " | " + (p.said ?? p.says) : ""}\n${p.src}`).join(""));
}
for (const f of failures) console.log(f);
console.log(`undefined: ${todo.length} programs, ${entries.length} entries: ${count.error} refused, ${count.stops} stop, ${count.defined} defined, ${count.open} open, ${count.none} not about a program; ${failures.length} problems`);
process.exit(failures.length ? 1 : 0);

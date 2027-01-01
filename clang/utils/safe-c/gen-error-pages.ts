// Writes "Errors and fixes", one page per language: every error code under the memory safety rule it enforces, with code
// that is refused beside code that is accepted. Both are compiled, so an example that stops giving its error fails here.
//   SAFEC=path/to/clang bun clang/utils/safe-c/gen-error-pages.ts [--check]
// The examples are:
//   errors/SCnnnn.c and errors-fixed/SCnnnn.c   one pair for every C code; "// why:" in the fixed one explains it
//   rewrites/{c,cxx}.txt                         short ones, listed under the code the compiler gives (see c.txt)
//   safe-cxx/spike, by way of gen-errors.ts      for C++ codes with no short one
import { existsSync, mkdtempSync, readFileSync, readdirSync, writeFileSync } from "fs";
import { cpus, tmpdir } from "os";
import { join } from "path";

const root = join(import.meta.dir, "../../..");
const cc = process.env.SAFEC ?? join(root, "build.noindex/bin/clang");
const check = process.argv.includes("--check"), mac = process.platform === "darwin";
const tmp = mkdtempSync(join(tmpdir(), "error-pages-"));
const env = { ...process.env };
if (mac) env.SDKROOT ??= Bun.spawnSync(["xcrun", "--show-sdk-path"]).stdout.toString().trim();
const read = (p: string) => readFileSync(join(root, p), "utf8");
const problems: string[] = [];

const lit = String.raw`((?:"(?:[^"\\]|\\.)*"\s*)+)`;
const cstr = (s: string) => [...s.matchAll(/"((?:[^"\\]|\\.)*)"/g)].map((m) => m[1]).join("").replace(/\\"/g, '"');
// The rule titles before 2027-01-01. A heading's link is made from its title, so each
// rule keeps an anchor spelled the old way and links to it from outside still land.
const FORMER_TITLES: Record<number, string> = {
  1: "Every memory access must be strongly typed",
  2: "A function must have exclusive access to any data it changes",
  3: "Memory must not be freed, moved or reallocated while a borrow of it is in use",
  4: "Lifetimes are enforced: a borrow must not outlive what it points to",
  5: "Every access must be in bounds",
  6: "Memory must be set before it is read",
  7: "Threads must share mutable data only through locks or atomics",
  8: "Every allocation must have one owner, which frees it exactly once",
  9: "Checked code must not break what unchecked code relies on",
  10: "A pointer that may be null must be checked before it is used",
  11: "Undefined behavior must never run",
};
const formerAnchors = (num: number) => {
  const t = FORMER_TITLES[num];
  if (!t) return "";
  const slug = `Rule ${num}: ${t}`.toLowerCase().replace(/[^a-z0-9 -]/g, "").replace(/ /g, "-");
  return `<a id="${slug}"></a>`;
};
const rules = [...read("clang/include/clang/Sema/SafetyRules.def").matchAll(new RegExp(String.raw`^SAFETY_RULE\((\d+),\s*(\w+),\s*${lit},\s*${lit}\)`, "gm"))]
  .map((m) => ({ num: Number(m[1]), name: m[2]!, title: cstr(m[3]!), text: cstr(m[4]!) }));

type Code = { code: string; rule: string; title: string; why?: string; fixes?: string[]; bad?: string; good?: string };
const def = read("clang/include/clang/Sema/SafeCErrors.def");
const cCodes: Code[] = [...def.matchAll(new RegExp(String.raw`^SC\((\d+),\s*(\w+),\s*\w+,\s*${lit}\)`, "gm"))]
  .map((m) => ({ code: "SC" + m[1]!.padStart(4, "0"), rule: m[2]!, title: cstr(m[3]!) }));
// A line that doesn't parse would drop its code from every check below.
const lines = (def.match(/^SC\(/gm) ?? []).length;
if (lines !== cCodes.length || lines < 50) problems.push(`SafeCErrors.def: ${lines} SC( lines, ${cCodes.length} parsed`);
if (new Set(cCodes.map((c) => c.code)).size !== cCodes.length) problems.push("a C code number is used twice");
for (const dir of ["errors", "errors-fixed"]) for (const f of readdirSync(join(import.meta.dir, dir)))
  if (!cCodes.some((c) => c.code + ".c" === f)) problems.push(`${dir}/${f} is for no code`);
for (const c of cCodes) {
  const [bad, good] = ["errors", "errors-fixed"].map((d) => join(import.meta.dir, d, c.code + ".c"));
  if (!existsSync(bad!) || !existsSync(good!)) { problems.push(`${c.code}: needs errors/${c.code}.c and errors-fixed/${c.code}.c`); continue; }
  const [, why, fixed] = readFileSync(good!, "utf8").match(/^\/\/ why: (.*)\n([\s\S]*)$/) ?? [];
  if (!why) problems.push(`errors-fixed/${c.code}.c: must start with "// why: "`);
  Object.assign(c, { bad: readFileSync(bad!, "utf8").trim(), good: fixed?.trim(), why });
}
const cxx = Bun.spawnSync(["bun", join(root, "clang/utils/safe-cxx/gen-errors.ts"), "--json"], { env });
if (cxx.exitCode) { console.log(cxx.stdout.toString()); process.exit(1); }
const cxxCodes: Code[] = JSON.parse(cxx.stdout.toString());

const headers = (hs: string) => hs.split(" ").map((h) => `#include <${h}>\n`).join("");
const pages = [
  { id: "c", ext: "c", title: "Safe C errors and fixes", out: "safe-c-docs/errors-c.md", codes: cCodes,
    args: ["-x", "c", "-fsafe-c", "-iquote", join(root, "safe-c-std"), "-I", join(root, "safe-c-std")],
    pre: headers("stdio.h stdlib.h string.h") + "struct user { char *_Owned _Nullable name; };\nstruct ints { int n; int *_Owned _Nullable __counted_by(n) data; };\n" },
  { id: "cxx", ext: "cpp", title: "Safe C++ errors and fixes", out: "safe-c-docs/errors.md", codes: cxxCodes,
    args: ["--driver-mode=g++", "-fsafe-cxx", "-std=c++20", "-stdlib=libc++", "-isystem", join(root, "safe-cxx-std")],
    pre: headers("algorithm array atomic bit cstddef memory optional span string string_view thread variant vector cstdio cstdlib cstring ctime fstream map mutex random ranges shared_mutex safe/synchronized.hpp") },
];
type Page = (typeof pages)[0];
type Row = { around: string; pre: string; bad: string; good: string; why: string; fn: string; rule: number; code: string; error: string; at: string; own: boolean };

// The snippet gets lines of its own, so a column in an error is a column of the snippet.
const wrap = (around: string, snippet: string) => around.replace("@", () => `\n${snippet}\n`);
let n = 0;
const compile = async (p: Page, code: string, want = "") => {
  const f = join(tmp, `t${n++}.${p.ext}`);
  writeFileSync(f, code + "\n");
  const run = Bun.spawn([cc, ...p.args, "-fsyntax-only", f], { env, stderr: "pipe", stdout: "ignore" });
  // A test program can give several errors: start at the one it is the example of.
  const text = await new Response(run.stderr).text(), start = want ? text.search(new RegExp(`^.*: error: .*\\[${want}\\]$`, "m")) : 0;
  const err = text.slice(Math.max(start, 0)), errors = [...err.matchAll(/: error: (.*)$/gm)].map((m) => m[1]!);
  // Where a later call frees or moves the memory, that call is the mistake to underline, not the borrow it breaks.
  const at = (/ points into .*a later call/.test(errors[0] ?? "") && err.match(/:(\d+):(\d+): note: this call may move or free/)) || err.match(/:(\d+):(\d+): error: /);
  return { ok: (await run.exited) === 0, errors, line: Number(at?.[1]), col: at?.[2] };
};
const jobs: (() => Promise<void>)[] = [];
const all = pages.map((p) => {
  const rows: Row[] = read(`clang/utils/safe-c/rewrites/${p.id}.txt`).split(/\n\s*\n/).map((b) => b.split("\n").filter((l) => l && !l.startsWith("#")))
    .filter((b) => b.length).map((b) => {
      const get = (k: string) => b.filter((l) => l.startsWith(k + " ")).map((l) => l.slice(k.length + 1)).join("\n");
      return { around: get("in"), pre: p.pre, bad: get("-"), good: get("+"), why: get("why"), fn: get("fn"), rule: Number(get("rule")), code: "", error: "", at: "", own: false };
    });
  if (rows.length < 10) problems.push(`${p.id}.txt: only ${rows.length} rewrites parsed`);
  for (const c of p.codes) if (c.bad && c.good)
    rows.push({ around: "@", pre: "", bad: c.bad, good: c.good, fn: "", rule: 0, code: c.code, error: "", at: "", own: true,
      why: p.id === "c" ? c.why! : `${c.fixes![0]![0]!.toUpperCase()}${c.fixes![0]!.slice(1)}.` });
  for (const r of rows) {
    if (!r.around.includes("@") || !r.bad || !r.good || !r.why) { problems.push(`${p.id}: malformed: ${JSON.stringify(r)}`); continue; }
    jobs.push(async () => {
      const [bad, good] = await Promise.all([r.bad, r.good].map((s) => compile(p, r.pre + wrap(r.around, s), p.id === "cxx" && r.own ? r.code : "")));
      const first = bad!.errors[0] ?? "", code = first.match(/\[(SCX?\d{4})\]$/)?.[1] ?? "";
      if (bad!.ok || !first) problems.push(`${p.id}: accepted, should be refused: ${r.bad}`);
      if (!good!.ok) problems.push(`${p.id}: refused, should be accepted: ${r.good}\n       ${good!.errors[0]}`);
      if (r.own && code !== r.code) problems.push(`${r.code}: its example gives ${first}`);
      if (p.id === "c" && r.own && bad!.errors.some((e) => !e.endsWith(`[${r.code}]`))) problems.push(`${r.code}: its example also gives another error`);
      if (r.fn && !r.fn.split(", ").some((f) => first.includes(f))) problems.push(`${p.id}: the error is not about ${r.fn}: ${first}`);
      const line = bad!.line - r.pre.split("\n").length - r.around.slice(0, r.around.indexOf("@")).split("\n").length + 1;
      if (!(line >= 1 && line <= r.bad.split("\n").length)) problems.push(`${p.id}: the error is outside the code shown (line ${line}): ${r.bad} (${first})`);
      const rule = code ? rules.find((x) => x.name === p.codes.find((c) => c.code === code)?.rule)?.num : r.rule;
      if (!rule) problems.push(`${p.id}: no memory rule for: ${r.bad} (${first})`);
      if (code && r.rule) problems.push(`${p.id}: ${code} already says the rule: ${r.bad}`);
      Object.assign(r, { rule: rule || 0, code, error: first.replace(/ on line \d+/, ""), at: `${line}:${bad!.col}` });
    });
  }
  return { p, rows };
});
await Promise.all(Array.from({ length: Math.min(6, cpus().length) }, async () => { for (let j; (j = jobs.shift()); ) await j(); }));
if (problems.length) { for (const x of problems.sort()) console.log("FAIL " + x); process.exit(1); }

const esc = (s: string) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
const prose = (s: string) => esc(s).replace(/`([^`]+)`/g, "<code>$1</code>");
// The website underlines the code an error points at, from the position in the error's text. An empty line would end the
// HTML block in Markdown, so it holds a space.
const block = (l: string, s: string) => `<pre><code class="language-${l}">${esc(s).replace(/\n(?=\n)/g, "\n ")}\n</code></pre>`;
const row = (p: Page, r: Row) => {
  const lang = p.id === "c" ? "c" : "cpp", 
    // The functions a row is about get a row of their own, so the two code blocks start level.
    names = r.fn ? `<tr class="fn"><td colspan="2"><p>${r.fn.split(", ").map((x) => `<code>${x}</code>`).join(", ")}</p></td></tr>\n` : "";
  return `${names}<tr><td>${block(lang, r.bad)}${block("text", `example.${p.ext}:${r.at}: error: ${r.error}`)}</td><td>${block(lang, r.good)}<p>${prose(r.why)}</p></td></tr>`;
};
const table = (rows: string[]) => ['<table class="instead">', "<tr><th>Instead of</th><th>Write</th></tr>", ...rows, "</table>", ""];
const head = (id: string, text: string) => `<tr class="code"><th colspan="2"${id && ` id="${id.toLowerCase()}"`}>${text}</th></tr>`;
const cell = (s: string) => s.replaceAll("|", "\\|").replace(/\n/g, " ");

for (const { p, rows } of all) {
  const out = [`# ${p.title}`, "", "<!-- Generated by clang/utils/safe-c/gen-error-pages.ts; do not edit. -->", "",
    "An error ends in a code, and each code enforces one of the 11 [memory safety rules](memory-safety.md). Every example is compiled",
    "when this page is built: the left side is refused with the error shown, and the right side is accepted.", "",
    ...rules.map((r) => `${r.num}. [${r.title}](#rule-${r.num})`), ""];
  for (const rule of rules) {
    const body: string[] = [], more: Code[] = [];
    for (const c of p.codes.filter((c) => c.rule === rule.name).sort((a, b) => a.code.localeCompare(b.code))) {
      const short = rows.filter((r) => r.code === c.code && !r.own && !r.fn), own = rows.filter((r) => r.code === c.code && r.own);
      // In C++ the code's own example is a test program, so a short one replaces it.
      const mine = p.id === "c" ? [...own, ...short] : short.length ? short : own;
      if (mine.length) body.push(head(c.code, `${c.code}: ${esc(c.title)}`), ...mine.map((r) => row(p, r)));
      else more.push(c);
    }
    const uncoded = rows.filter((r) => !r.code && r.rule === rule.num);
    if (uncoded.length) body.push(head("", "From Clang's own checks, without a code"), ...uncoded.map((r) => row(p, r)));
    out.push(`<a id="rule-${rule.num}"></a>${formerAnchors(rule.num)}`, "", `## Rule ${rule.num}: ${rule.title}`, "", `${rule.text} [The rule, with examples](memory-safety.md#${p.id === "c" ? "c" : "cxx"}-${rule.num}).`, "", ...(body.length ? table(body) : []));
    if (more.length) out.push("| Code | Error | Fix |", "|---|---|---|",
      ...more.map((c) => `| <a id="${c.code.toLowerCase()}"></a>${c.code} | ${cell(c.title)}${c.why ? `; ${cell(c.why)}` : ""} | ${c.fixes!.map(cell).join("<br>or ")} |`), "");
  }
  const fns = rows.filter((r) => r.fn);
  if (fns.length) out.push("## Refused library functions", "",
    "Safe C++ allows only the library functions and classes it has rules for, so anything else is refused. These are the common ones.", "", ...table(fns.map((r) => row(p, r))));
  out.push(read(`clang/utils/safe-c/rewrites/${p.id}-more.md`).trimEnd(), "");
  const text = out.join("\n"), path = join(root, p.out);
  if (!check) writeFileSync(path, text);
  // Some messages name the system's headers, so the text is compared on macOS only. The examples are compiled everywhere.
  else if (mac && readFileSync(path, "utf8") !== text) { console.log(`FAIL ${p.out} is stale: run bun clang/utils/safe-c/gen-error-pages.ts`); process.exitCode = 1; }
  console.log(`${p.out}: ${p.codes.length} codes, ${rows.length} examples`);
}

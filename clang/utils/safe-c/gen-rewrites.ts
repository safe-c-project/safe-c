// Writes the "Instead of this, write this" pages from rewrites/{c,cxx}.txt. Both sides of every row are compiled: the left one
// must be refused and the right one accepted. The compiler's error code picks the memory rule a row is listed under.
//   SAFEC=path/to/clang bun clang/utils/safe-c/gen-rewrites.ts [--check]
import { mkdtempSync, readFileSync, writeFileSync } from "fs";
import { cpus, tmpdir } from "os";
import { join } from "path";

if (process.argv.includes("--check") && process.platform !== "darwin") {
  console.log("rewrites: checked on macOS only (the C examples use its library, and the messages name its headers)");
  process.exit(0);
}
const root = join(import.meta.dir, "../../..");
const cc = process.env.SAFEC ?? join(root, "build.noindex/bin/clang");
const tmp = mkdtempSync(join(tmpdir(), "rewrites-"));
const env = { ...process.env };
if (process.platform === "darwin") env.SDKROOT ??= Bun.spawnSync(["xcrun", "--show-sdk-path"]).stdout.toString().trim();
const read = (p: string) => readFileSync(join(root, p), "utf8");
const lit = String.raw`((?:"(?:[^"\\]|\\.)*"\s*)+)`;
const cstr = (s: string) => [...s.matchAll(/"((?:[^"\\]|\\.)*)"/g)].map((m) => m[1]).join("").replace(/\\"/g, '"');
const rules = [...read("clang/include/clang/Sema/SafetyRules.def").matchAll(new RegExp(String.raw`^SAFETY_RULE\((\d+),\s*(\w+),\s*${lit},\s*${lit}\)`, "gm"))]
  .map((m) => ({ num: Number(m[1]), name: m[2], title: cstr(m[3]) }));
// Both .def files list the rule of each code: SC(Num, Rule, ...) and SCX(Num, Rule, ...).
const ruleOf = (file: string, prefix: string) => new Map([...read(`clang/include/clang/Sema/${file}`).matchAll(/^\w+\((\d+),\s*(\w+),/gm)]
  .map((m) => [prefix + m[1].padStart(4, "0"), rules.find((r) => r.name === m[2])?.num] as const));
const headers = (hs: string) => hs.split(" ").map((h) => `#include <${h}>\n`).join("");
const pages = [
  { id: "c", ext: "c", title: "Instead of this, write this: Safe C", out: "safe-c-docs/write-c.md", errors: "errors-c.md",
    codes: ruleOf("SafeCErrors.def", "SC"), args: ["-x", "c", "-fsafe-c"],
    pre: headers("stdio.h stdlib.h string.h") + "struct user { char *_Owned _Nullable name; };\nstruct ints { int n; int *_Owned _Nullable __counted_by(n) data; };\n" },
  { id: "cxx", ext: "cpp", title: "Instead of this, write this: Safe C++", out: "safe-c-docs/write-cxx.md", errors: "errors.md",
    codes: ruleOf("SafeCXXErrors.def", "SCX"), args: ["--driver-mode=g++", "-fsafe-cxx", "-std=c++20", "-stdlib=libc++", "-isystem", join(root, "safe-cxx-std")],
    pre: headers("algorithm array atomic bit cstddef memory optional span string string_view thread variant vector cstdio cstdlib cstring ctime fstream map mutex random ranges shared_mutex safe/synchronized.hpp") },
];
const problems: string[] = [];
const jobs: (() => Promise<void>)[] = [];
// The snippet gets lines of its own, so a column in an error is a column of the snippet.
const wrap = (around: string, snippet: string) => around.replace("@", () => `\n${snippet}\n`);
const compile = async (p: (typeof pages)[0], name: string, code: string) => {
  const f = join(tmp, `${name}.${p.ext}`);
  writeFileSync(f, p.pre + code + "\n");
  const run = Bun.spawn([cc, ...p.args, "-fsyntax-only", f], { env, stderr: "pipe", stdout: "ignore" });
  const err = await new Response(run.stderr).text();
  // Where a later call frees or moves the memory, that call is the mistake to underline, not the borrow it breaks.
  const at = (/ points into .*a later call/.test(err.match(/: error: .*/)?.[0] ?? "") && err.match(/:(\d+):(\d+): note: this call may move or free/)) || err.match(/:(\d+):(\d+): error: /);
  return { ok: (await run.exited) === 0, error: err.match(/: error: (.*)/)?.[1] ?? "", line: Number(at?.[1]), col: at?.[2] };
};
const all = pages.map((p) => {
  const rows = read(`clang/utils/safe-c/rewrites/${p.id}.txt`).split(/\n\s*\n/).map((b) => b.split("\n").filter((l) => l && !l.startsWith("#")))
    .filter((b) => b.length).map((b) => {
      const get = (k: string) => b.filter((l) => l.startsWith(k + " ")).map((l) => l.slice(k.length + 1)).join("\n");
      return { in: get("in"), bad: get("-"), good: get("+"), fn: get("fn"), why: get("why"), rule: Number(get("rule")), code: "", error: "", at: "" };
    });
  if (rows.length < 10) problems.push(`${p.id}.txt: only ${rows.length} rewrites parsed`);
  rows.forEach((r, i) => {
    if (!r.in.includes("@") || !r.bad || !r.good || !r.why) return void problems.push(`${p.id}.txt: malformed block: ${JSON.stringify(r)}`);
    jobs.push(async () => {
      const [bad, good] = [await compile(p, `${p.id}${i}bad`, wrap(r.in, r.bad)), await compile(p, `${p.id}${i}good`, wrap(r.in, r.good))];
      if (bad.ok || !bad.error) problems.push(`${p.id}: accepted, should be refused: ${r.bad}`);
      if (!good.ok) problems.push(`${p.id}: refused, should be accepted: ${r.good}\n       ${good.error}`);
      r.code = bad.error.match(/\[(SCX?\d{4})\]$/)?.[1] ?? "";
      // The part before the first ';' that is not in quoted code says what is wrong.
      r.error = bad.error.replace(/ \[\S+\]$/, "").match(/^(?:'[^']*'|[^;'])*/)![0].replace(/ on line \d+/, "");
      const line = bad.line - p.pre.split("\n").length - r.in.slice(0, r.in.indexOf("@")).split("\n").length + 1;
      if (!(line >= 1 && line <= r.bad.split("\n").length)) problems.push(`${p.id}: the error is outside the code shown (line ${line}): ${r.bad} (${bad.error})`);
      r.at = `${line}:${bad.col}`;
      if (r.fn && !r.fn.split(", ").some((f) => bad.error.includes(f))) problems.push(`${p.id}: the error is not about ${r.fn}: ${bad.error}`);
      const rule = r.code ? p.codes.get(r.code) : r.rule;
      if (!rule) problems.push(`${p.id}: no memory rule for: ${r.bad} (${bad.error})`);
      if (r.code && r.rule) problems.push(`${p.id}: ${r.code} already says the rule: ${r.bad}`);
      r.rule = rule || 0;
    });
  });
  return { p, rows };
});
await Promise.all(Array.from({ length: Math.min(6, cpus().length) }, async () => { for (let j; (j = jobs.shift()); ) await j(); }));
if (problems.length) { for (const x of problems.sort()) console.log("FAIL " + x); process.exit(1); }

const esc = (s: string) => s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
// The website underlines the code an error points at, from the position in the error's text. No blank lines: they end an
// HTML block in Markdown.
const table = (p: (typeof pages)[0], rows: (typeof all)[0]["rows"]) => {
  const lang = p.id === "c" ? "c" : "cpp", block = (l: string, s: string) => `<pre><code class="language-${l}">${esc(s)}\n</code></pre>`;
  return ['<table class="instead">', "<tr><th>Instead of</th><th>Write</th></tr>", ...rows.map((r) => {
    const names = r.fn ? `<p>${r.fn.split(", ").map((n) => `<code>${n}</code>`).join(", ")}</p>` : "";
    const code = r.code ? `<p><a href="${p.errors}#${r.code.toLowerCase()}">${r.code}</a></p>` : "";
    return `<tr><td>${names}${block(lang, r.bad)}${block("text", `example.${p.ext}:${r.at}: error: ${r.error}`)}${code}</td><td>${block(lang, r.good)}<p>${esc(r.why).replace(/`([^`]+)`/g, "<code>$1</code>")}</p></td></tr>`;
  }), "</table>", ""];
};
for (const { p, rows } of all) {
  const out = [`# ${p.title}`, "", "<!-- Generated by clang/utils/safe-c/gen-rewrites.ts from clang/utils/safe-c/rewrites; do not edit. -->", "",
    "Common code that is refused, and what to write instead, under the [memory safety rule](memory-safety.md) it breaks.",
    "Both sides of every row are compiled each time this page is built.", ""];
  for (const rule of rules) {
    const mine = rows.filter((r) => r.rule === rule.num && !r.fn);
    if (!mine.length) continue;
    out.push(`## Rule ${rule.num}: ${rule.title}`, "", ...table(p, mine));
  }
  const fns = rows.filter((r) => r.fn);
  if (fns.length) out.push("## Refused library functions", "",
    "Safe C++ allows only the library functions and classes it has rules for, so anything else is refused. These are the common ones.", "",
    ...table(p, fns));
  out.push(read(`clang/utils/safe-c/rewrites/${p.id}-more.md`).trimEnd(), "");
  const text = out.join("\n"), path = join(root, p.out);
  if (!process.argv.includes("--check")) writeFileSync(path, text);
  else if (await Bun.file(path).text().catch(() => "") !== text) { console.log(`FAIL ${p.out} is stale: run bun clang/utils/safe-c/gen-rewrites.ts`); process.exitCode = 1; }
  console.log(`${p.out}: ${rows.length} rewrites, rules ${[...new Set(rows.map((r) => r.rule))].sort((a, b) => a - b).join(" ")}`);
}

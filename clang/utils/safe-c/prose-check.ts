// Fails on prose that puts the negation in the object ("overlaps none of", "frees nothing", "has no X",
// "do nothing", "take no X", "with no X") in README.md, safe-c-docs/*.md and rewrites/*.md. Write
// "doesn't overlap", "doesn't free anything", "doesn't have X", "without X" instead. "There is/are no X" passes.
// Code blocks and `code spans` are skipped, since diagnostics and code are quoted as they are.
import { readFileSync, readdirSync } from "node:fs";
import { join } from "node:path";
const root = join(import.meta.dir, "../../..");
const PLAIN = "take|leave|give|return|keep|need|make|write|read|add|carry|hold|store|check|free|change|cost|find|see|get|use|contain|produce|report|allow|require";
const OTHER = "has|have|had|having|do|does|did|took|left|gave|kept|made|wrote|held|found|saw|got|with";
// A sentence may wrap between the verb and "no", but not across a blank line.
const GAP = "(?:[ \\t]+|[ \\t]*\\n[ \\t>]*)";
const RE = new RegExp(`\\b(${PLAIN}|${OTHER}|[a-z]+(?:s|es|ed))${GAP}(none of|nothing|no one|no(?=${GAP}(?!longer\\b|matter\\b)[\\w\`*_\\["']))\\b`, "gi");
const SKIP = /^(is|was|goes|says|as|this|its|yes|less|unless|across|process|access|class|address|pass|miss|press|bus|plus|thus|gas|always|sometimes|perhaps|whereas|towards|means)$/i;
const BASE: Record<string, string> = { has: "have", had: "have", having: "have", does: "do", did: "do", took: "take", left: "leave", gave: "give", kept: "keep", made: "make", wrote: "write", held: "hold", found: "find", saw: "see", got: "get" };
const plain = new RegExp(`^(${PLAIN})$`);
function hint(verb: string): string {
  const v = verb.toLowerCase();
  if (v === "with") return `write "without ..." instead`;
  const base = BASE[v] ?? [v, v.replace(/s$/, ""), v.replace(/es$/, ""), v.replace(/d$/, ""), v.replace(/ed$/, "")].find((s) => plain.test(s)) ?? v.replace(/s$/, "");
  return `write "doesn't ${base} ..." instead`;
}
const mdIn = (d: string) => readdirSync(join(root, d)).filter((f) => f.endsWith(".md")).map((f) => `${d}/${f}`);
const files = ["README.md", ...mdIn("safe-c-docs"), ...mdIn("clang/utils/safe-c/rewrites")];
// Compiler messages are quoted as they are: the generated lists in rules.md, and the code titles and code table rows of the error pages.
function quoted(f: string, text: string): string {
  const blank = (m: string) => m.replace(/[^\n]/g, "");
  if (f === "safe-c-docs/rules.md") return text.replace(/<!-- generated:rules -->[\s\S]*?<!-- end generated:rules -->/, blank);
  if (/^safe-c-docs\/errors(-c)?\.md$/.test(f)) return text.replace(/^(<tr class="code">.*>SCX?\d{4}:|\| <a id="scx?\d{4}").*$/gm, blank);
  return text;
}
let bad = 0;
for (const f of files) {
  let inCode = false;
  const prose = quoted(f, readFileSync(join(root, f), "utf8")).replace(/<pre>[\s\S]*?<\/pre>/g, (m) => m.replace(/[^\n]/g, "")).split("\n").map((line) => {
    if (/^\s*```/.test(line)) { inCode = !inCode; return ""; }
    return inCode ? "" : line.replace(/`[^`]*`/g, "``");
  }).join("\n");
  for (const m of prose.matchAll(RE))
    if (!SKIP.test(m[1])) { bad++; console.log(`${f}:${prose.slice(0, m.index).split("\n").length}: "${m[0].replace(/\s+/g, " ")}": ${hint(m[1])}`); }
}
if (files.length < 10) { console.log(`prose: only ${files.length} files found`); process.exit(1); }
console.log(`prose: ${files.length} files, ${bad} negated objects`);
process.exit(bad ? 1 : 0);

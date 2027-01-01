// Gate: the set of attributes Safe C and Safe C++ accept is the checked-in lists, accepted-c.txt and
// accepted.txt.
//
// Every GNU-style spelling in Attr.td is tried under -fsafe-c and -fsafe-cxx on each kind of declaration
// and statement, and with each common argument form. A spelling is "accepted" when some form compiles with no error and no
// warning. An attribute the compiler gains (an upstream merge, a new rule) shows up here as a
// difference, so nobody has to remember to think about it: accepting it is a line in accepted.txt
// that a reviewer sees.
//
//   bun clang/utils/safe-cxx/attrs/check.ts [--clang PATH] [--update]
import { readFileSync, writeFileSync, mkdtempSync, rmSync } from "fs";
import { tmpdir } from "os";
import { join, dirname } from "path";

const here = dirname(new URL(import.meta.url).pathname);
const root = join(here, "../../../..");
const arg = (n: string) => { const i = process.argv.indexOf(n); return i < 0 ? undefined : process.argv[i + 1]; };
const clang = arg("--clang") ?? join(root, "build.noindex/bin/clang");
const listFiles = { cxx: join(here, "accepted.txt"), c: join(here, "accepted-c.txt") };
type Lang = keyof typeof listFiles;

const td = readFileSync(join(root, "clang/include/clang/Basic/Attr.td"), "utf8");
const names = [...new Set([...td.matchAll(/(?:GNU|GCC|Clang)<"([A-Za-z_0-9]+)"/g)].map((m) => m[1]))].sort();

// One line per form; no two share a name, so one form's error cannot hide another's.
// Safe C++ wants a member initializer, which C does not have.
const shapes: ((a: string, k: number, zero: string) => string)[] = [
  (a, k, zero) => `struct S${k} { int x${zero}; }; ${a} struct S${k} *f${k}(struct S${k} *p, int n);`,
  (a, k, zero) => `${a} int f${k}(int n) { return n; }`,
  (a, k, zero) => `int f${k}(${a} int *p);`,
  (a, k, zero) => `struct ${a} T${k} { int x${zero}; };`,
  (a, k, zero) => `int f${k}(int n) { ${a} int v = n; return v; }`,
  (a, k, zero) => `struct U${k} { ${a} int x${zero}; };`,
  (a, k, zero) => `typedef int ${a} t${k};`,
  (a, k, zero) => `int *${a} f${k}(int n);`,
  (a, k, zero) => `int f${k}(int n) { ${a} return n; }`,
  (a, k, zero) => `int f${k}(int n) { if (n > 1) ${a} { n--; } return n; }`,
  (a, k, zero) => `int f${k}(int n) { ${a} for (; n > 1; n--) { } return n; }`,
  (a, k, zero) => `int f${k}(int n) { goto l; l: ${a}; return n; }`,
];
const args = ["", "(1)", '("x")', "(1, 2)", "(int)", "(f)"];
const triples = ["arm64-apple-macos14", "x86_64-linux-gnu"];

const dir = mkdtempSync(join(tmpdir(), "attrs-"));
const accepted = { cxx: new Set<string>(), c: new Set<string>() };
const flags = {
  cxx: ["-std=c++20", "-fsafe-cxx"],
  c: ["-std=c23", "-fsafe-c", "-fbounds-safety"],
};
let forms = 0;
async function one(name: string, triple: string, lang: Lang) {
  const lines: string[] = [];
  for (const shape of shapes) for (const a of args) lines.push(shape(`__attribute__((${name}${a}))`, lines.length, lang === "c" ? "" : " = 0"));
  forms += lines.length;
  const file = join(dir, `${name}.${triple}.${lang === "c" ? "c" : "cpp"}`);
  writeFileSync(file, lines.join("\n") + "\n");
  const p = Bun.spawn([clang, "-cc1", "-triple", triple, ...flags[lang], "-fsyntax-only", "-ferror-limit", "0", "-fno-caret-diagnostics", file], { stderr: "pipe", stdout: "ignore" });
  const err = await new Response(p.stderr).text();
  const code = await p.exited;
  // A crash or a message with no line would make every form look accepted.
  if (code > 1 || code < 0) throw new Error(`${name} (${triple}, ${lang}): compiler exited ${code}\n${err.slice(0, 400)}`);
  const bad = new Set<number>();
  for (const m of err.matchAll(/\.c(?:pp)?:(\d+):\d+: (?:fatal error|error|warning)/g)) bad.add(+m[1]);
  if (/fatal error/.test(err)) throw new Error(`${name} (${triple}): fatal error stops the file\n${err.slice(0, 400)}`);
  if (bad.size < lines.length) accepted[lang].add(name);
}
const queue = names.flatMap((n) => triples.flatMap((t) => [[n, t, "cxx"], [n, t, "c"]] as [string, string, Lang][]));
await Promise.all(Array.from({ length: 8 }, async () => { for (let j; (j = queue.pop()); ) await one(...j); }));
rmSync(dir, { recursive: true });

// The gate must be able to fail: these answers are known, and the counts cannot be zero.
const sane = names.length > 300 && forms > 40000 && (["c", "cxx"] as const).every((l) => accepted[l].has("noinline") && !accepted[l].has("returns_nonnull") && !accepted[l].has("address_space") && !accepted[l].has("swiftasynccall"));
if (!sane) { console.error(`attrs: the census itself is broken (${names.length} spellings, ${forms} forms, ${accepted.cxx.size} and ${accepted.c.size} accepted)`); process.exit(1); }

let bad = false;
for (const lang of ["cxx", "c"] as const) {
  const got = [...accepted[lang]].sort(), file = listFiles[lang];
  if (process.argv.includes("--update")) { writeFileSync(file, got.join("\n") + "\n"); console.log(`attrs: wrote ${got.length} to ${file}`); continue; }
  const want = readFileSync(file, "utf8").split("\n").filter(Boolean);
  const extra = got.filter((n) => !want.includes(n)), gone = want.filter((n) => !got.includes(n));
  if (extra.length) console.error(`attrs: accepted, and not in ${file}: ${extra.join(" ")}\n  Each needs a row in SafeCAttrs.def that says why; then --update.`);
  if (gone.length) console.error(`attrs: in ${file}, and now refused: ${gone.join(" ")}\n  If that is intended, --update.`);
  bad ||= extra.length + gone.length > 0;
}
if (bad) process.exit(1);
console.log(`attrs: ${forms} forms of ${names.length} attributes, ${accepted.c.size} accepted in Safe C and ${accepted.cxx.size} in Safe C++, as checked in`);

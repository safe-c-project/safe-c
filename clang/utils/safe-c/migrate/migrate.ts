// safec-migrate: add Safe C annotations to C source, from facts ClangIR proves.
//
//   bun migrate.ts [--dry-run] [--no-verify] [--cc <clang>] <compile flags> file.c ...
//   bun migrate.ts [--dry-run] [--no-verify] [--cc <clang>] -p <build dir or compile_commands.json>
//
// With -p, every C file in the compilation database is migrated, each with
// its own flags, run in its own directory.
//
// 1. Facts: each file is compiled as plain C with -mllvm -safe-c-infer-bounds
//    (clang/lib/CIR/FrontendAction/SafeCInferBounds.cpp, which documents the
//    lines it prints).
// 2. Solve: pick a count for each pointer parameter and field, carry it
//    through calls, and leave alone any a call cannot satisfy.
// 3. Verify: compile every file under -fsafe-c before and after. An
//    annotation behind a new error is taken back and the rest solved again,
//    so the result adds no errors. (--no-verify skips this.)
//
// The edits are applied in place (run it on a clean tree and review the
// diff), and every edited file gets a fallback so other compilers see
// nothing: #ifndef __counted_by / #define __counted_by(N) / #endif. Under
// -fsafe-c, safec.h is included first and defines the real one.
import { readFileSync, writeFileSync } from "fs";
import { resolve } from "path";
import { cpus } from "os";

// bun drops a bare "--", so options are told apart by name, not position.
const args = process.argv.slice(2).filter(a => a !== "--");
const dry = args.includes("--dry-run");
const verify = !args.includes("--no-verify");
const ccAt = args.indexOf("--cc");
const CC = ccAt >= 0 ? args[ccAt + 1] : resolve(import.meta.dir, "../../../../build.noindex/bin/clang");
const pAt = args.indexOf("-p");
const rest = args.filter((a, i) => a !== "--dry-run" && a !== "--no-verify" && a !== "--cc" && a !== "-p" &&
  !(ccAt >= 0 && i === ccAt + 1) && !(pAt >= 0 && i === pAt + 1));
// Each file with the flags and directory to compile it in.
type Unit = { file: string; flags: string[]; dir: string };
let units: Unit[];
if (pAt >= 0) {
  let db = resolve(args[pAt + 1]);
  if (!db.endsWith(".json")) db += "/compile_commands.json";
  // A command's own words: drop the compiler, -c, -o <out>, and the source.
  const words = (c: string) => c.match(/(?:[^\s"']+|"(?:\\.|[^"])*"|'[^']*')+/g)!.map(w => w.replace(/^"(.*)"$/s, "$1").replace(/\\"/g, '"'));
  units = (JSON.parse(readFileSync(db, "utf8")) as any[]).flatMap(e => {
    const file = resolve(e.directory, e.file);
    if (!/\.c$/.test(file)) return [];
    const argv: string[] = e.arguments ?? words(e.command);
    const flags: string[] = [];
    for (let i = 1; i < argv.length; i++) {
      const a = argv[i];
      if (a === "-c" || resolve(e.directory, a) === file) continue;
      if (a === "-o" || a === "-MF" || a === "-MT" || a === "-MQ") { i++; continue; }
      if (/^-o.|^-M[DMG]?$|^-MMD$|^-MP$/.test(a)) continue;
      flags.push(a);
    }
    return [{ file, flags: [...flags, ...rest], dir: e.directory }];
  });
  // One entry per file: the first, as a build may compile a file twice.
  units = units.filter((u, i) => units.findIndex(v => v.file === u.file) === i);
} else {
  const flags = rest.filter(a => !/\.c$/.test(a));
  units = rest.filter(a => /\.c$/.test(a)).map(f => ({ file: resolve(f), flags, dir: process.cwd() }));
}
const files = units.map(u => u.file);
if (!files.length) {
  console.error("usage: bun migrate.ts [--dry-run] [--no-verify] [--cc clang] (<flags> file.c ... | -p <build dir>)");
  process.exit(2);
}

async function pool<T, R>(xs: T[], f: (x: T) => Promise<R>): Promise<R[]> {
  const out: R[] = new Array(xs.length);
  let next = 0;
  await Promise.all(Array.from({ length: Math.min(cpus().length, xs.length) }, async () => {
    while (next < xs.length) { const i = next++; out[i] = await f(xs[i]); }
  }));
  return out;
}
async function run(argv: string[], cwd = process.cwd()) {
  const p = Bun.spawn(argv, { stdout: "pipe", stderr: "pipe", cwd });
  const [o, e] = await Promise.all([new Response(p.stdout).text(), new Response(p.stderr).text()]);
  return { code: await p.exited, out: o, err: e };
}

// ---- 1. facts ----
type Place = { file: string; line: number; col: number; name: string; names: string[] };
const places = new Map<string, Map<string, Place>>(); // "fn i" -> each declaration
const ownConst = new Map<string, number>();
const exact = new Set<string>(); // ownConst is an index actually used
const ownParams = new Map<string, Set<number>>();
const defined = new Set<string>();
const addressTaken = new Set<string>();
type Call = { caller: string; callee: string; at: string; toks: string[] };
const calls: Call[] = [];
const fieldPlace = new Map<string, Place>(); // "record field"
const fint = new Set<string>();
const fuses = new Map<string, string[][]>(); // "record field" -> bounds of each access

const outs = await pool(units, u => run([CC, "-fsyntax-only", "-mllvm", "-safe-c-infer-bounds", ...u.flags, u.file], u.dir));
outs.forEach((p, i) => {
  if (p.code !== 0) {
    console.error(`skipped ${files[i]}: it does not compile as plain C\n${p.err.split("\n").slice(0, 3).join("\n")}`);
    return;
  }
  for (const l of p.out.split("\n")) {
    const w = l.split(" ");
    const at = (s: string) => { const m = /^(.+):(\d+):(\d+)$/.exec(s)!; return { file: resolve(units[i].dir, m[1]), line: +m[2], col: +m[3] }; };
    switch (w[0]) {
      case "safec-param:": {
        const k = `${w[1]} ${w[2]}`;
        const pl = { ...at(w[3]), name: w[4], names: (w[5] ?? "").split(",") };
        if (!places.has(k)) places.set(k, new Map());
        places.get(k)!.set(`${pl.file}:${pl.line}:${pl.col}`, pl);
        break;
      }
      case "safec-need:": {
        const k = `${w[1]} ${w[2]}`;
        if (+w[3] > (ownConst.get(k) ?? 0)) { ownConst.set(k, +w[3]); if (w[4] === "exact") exact.add(k); else exact.delete(k); }
        break;
      }
      case "safec-needp:": {
        const k = `${w[1]} ${w[2]}`;
        if (!ownParams.has(k)) ownParams.set(k, new Set());
        ownParams.get(k)!.add(+w[3]);
        break;
      }
      case "safec-call:": calls.push({ caller: w[1], callee: w[2], at: w[3], toks: w.slice(4) }); break;
      case "safec-defined:": defined.add(w[1]); break;
      case "safec-address-taken:": addressTaken.add(w[1]); break;
      case "safec-field:": fieldPlace.set(`${w[1]} ${w[2]}`, { ...at(w[3]), name: w[2], names: [] }); break;
      case "safec-fint:": fint.add(`${w[1]} ${w[2]}`); break;
      case "safec-fuse:": {
        const k = `${w[1]} ${w[2]}`;
        fuses.set(k, [...(fuses.get(k) ?? []), w.slice(3)]);
        break;
      }
    }
  }
});

// ---- 2. solve ----
type Count = { c: number } | { p: number };
const fnOf = (k: string) => k.slice(0, k.lastIndexOf(" "));
const short = (fn: string) => fn.slice(fn.indexOf("#") + 1);
const sameCount = (a: Count, b: Count) => ("c" in a && "c" in b) ? a.c === b.c : ("p" in a && "p" in b) && a.p === b.p;

function solve(blocked: Set<string>, fblocked: Set<string>) {
  const writable = (k: string) => places.has(k) && !addressTaken.has(fnOf(k)) && !blocked.has(k);
  const bugs = new Map<string, string>();
  for (;;) {
    const count = new Map<string, Count>();
    for (const k of places.keys()) {
      if (!writable(k)) continue;
      const c = ownConst.get(k), ps = ownParams.get(k);
      // A constant is checked at compile time at every call; prefer it.
      if (c !== undefined && c > 0) count.set(k, { c });
      else if (ps?.size) count.set(k, { p: Math.min(...ps) });
    }
    const block = (k: string) => { blocked.add(k); count.delete(k); };
    // Merge what a parameter must have; a clash leaves it alone.
    const want = (k: string, w: Count) => {
      const cur = count.get(k);
      if (!cur) { count.set(k, w); return true; }
      if (sameCount(cur, w)) return false;
      if ("c" in cur && "c" in w) { if (w.c > cur.c) { count.set(k, w); return true; } return false; }
      block(k);
      return true;
    };
    // Counts flow from callee to caller: a parameter passed on as one that
    // is counted needs that count, in the caller's own terms.
    for (let changed = true; changed;) {
      changed = false;
      for (const call of calls)
        call.toks.forEach((t, j) => {
          const m = /^P(\d+)$/.exec(t);
          if (!m) return;
          const ck = `${call.caller} ${m[1]}`, cc = `${call.callee} ${j}`;
          if (!writable(ck)) return;
          if (!defined.has(call.callee)) { block(ck); changed = true; return; }
          const X = writable(cc) ? count.get(cc) : undefined;
          if (!X) {
            // A count that may be 0 cannot become a single pointer.
            if (count.get(ck) && "p" in count.get(ck)!) { block(ck); changed = true; }
            return;
          }
          if ("c" in X) { changed = want(ck, X) || changed; return; }
          const a = call.toks[X.p];
          const pm = /^p(\d+)$/.exec(a ?? ""), cm = /^c(-?\d+)$/.exec(a ?? "");
          if (pm) changed = want(ck, { p: +pm[1] }) || changed;
          else if (cm && +cm[1] > 0) changed = want(ck, { c: +cm[1] }) || changed;
          else { block(ck); changed = true; }
        });
    }
    // Every call must be able to pass that many elements.
    let grew = false;
    for (const [k, X] of count) {
      if ("c" in X && X.c < 2) continue;
      const fn = fnOf(k), i = +k.slice(k.lastIndexOf(" ") + 1);
      for (const call of calls) {
        if (call.callee !== fn) continue;
        const t = call.toks[i] ?? "-";
        let ok = false;
        const need = "c" in X ? X.c : (/^c(\d+)$/.exec(call.toks[X.p] ?? "")?.[1] ?? null);
        if (/^P(\d+)$/.test(t)) {
          const Y = count.get(`${call.caller} ${t.slice(1)}`);
          if (Y && "c" in X) ok = "c" in Y && Y.c >= X.c;
          else if (Y && "p" in X) {
            const a = call.toks[X.p] ?? "";
            ok = /^p\d+$/.test(a) ? ("p" in Y && Y.p === +a.slice(1)) : (/^c\d+$/.test(a) && "c" in Y && Y.c >= +a.slice(1));
          }
        } else if (/^a(\d+)$/.test(t)) {
          const n = +t.slice(1);
          ok = need === null || n >= +need;
          // Only an index the code actually uses is evidence of a bug.
          if (!ok && "c" in X && exact.has(k) && ownConst.get(k) === X.c)
            bugs.set(call.at, `${short(fn)} reads its parameter at index ${X.c - 1}, but is passed an array of ${n}`);
        } else if (t === "l") ok = true;
        if (!ok) { block(k); grew = true; break; }
      }
    }
    // A count names a parameter: every declaration must name it too.
    for (const [k, X] of count)
      if ("p" in X && [...places.get(k)!.values()].some(pl => !pl.names[X.p] || pl.names[X.p] === "_")) { block(k); grew = true; }
    if (grew) continue;

    // Fields: every access bounded by one sibling field (or one constant),
    // and the pointer never used any other way.
    const fcount = new Map<string, Count | string>();
    for (const [k, uses] of fuses) {
      if (!fieldPlace.has(k) || fblocked.has(k) || uses.some(u => u.includes("bad"))) continue;
      const rec = k.slice(0, k.indexOf(" "));
      const common = uses.map(u => new Set(u.filter(b => b[0] === "f" && fint.has(`${rec} ${b.slice(1)}`)).map(b => b.slice(1))))
        .reduce((a, b) => new Set([...a].filter(x => b.has(x))));
      if (common.size) { fcount.set(k, [...common][0]); continue; }
      const cs = uses.map(u => u.find(b => b[0] === "c"));
      if (cs.every(Boolean)) {
        const c = Math.max(...cs.map(b => +b!.slice(1)));
        if (c >= 2) fcount.set(k, { c });
      }
    }
    return { count, fcount, bugs, writable };
  }
}

// ---- edits ----
type Edit = { file: string; line: number; col: number; name: string; text: string; key: string; what: string };
function editsOf(s: ReturnType<typeof solve>): Edit[] {
  const es: Edit[] = [];
  for (const [k, X] of s.count) {
    if ("c" in X && X.c < 2) continue;
    for (const pl of places.get(k)!.values())
      es.push({ ...pl, key: k, what: `${short(fnOf(k))}(${pl.name})`, text: `__counted_by(${"c" in X ? X.c : pl.names[X.p]})` });
  }
  for (const [k, X] of s.fcount) {
    const pl = fieldPlace.get(k)!;
    es.push({ ...pl, key: "field " + k, what: k.replace(" ", "."), text: `__counted_by(${typeof X === "string" ? X : "c" in X ? X.c : "?"})` });
  }
  return es;
}

const GUARD = "#ifndef __counted_by\n#define __counted_by(N)\n#endif\n";
const original = new Map<string, string>();
const read = (f: string) => { if (!original.has(f)) original.set(f, readFileSync(f, "utf8")); return original.get(f)!; };
function render(es: Edit[]) {
  const byFile = new Map<string, Edit[]>();
  for (const e of es) byFile.set(e.file, [...(byFile.get(e.file) ?? []), e]);
  const out = new Map<string, string>();
  const done: Edit[] = [];
  for (const [file, fes] of byFile) {
    const lines = read(file).split("\n");
    // Right to left, so earlier columns on the same line stay valid.
    fes.sort((a, b) => b.line - a.line || b.col - a.col);
    for (const e of fes) {
      const L = lines[e.line - 1];
      // The column is in bytes; the name must be there, or the file changed.
      if (L === undefined || L.slice(e.col - 1, e.col - 1 + e.name.length) !== e.name) continue;
      lines[e.line - 1] = L.slice(0, e.col - 1) + e.text + " " + L.slice(e.col - 1);
      done.push(e);
    }
    let text = lines.join("\n");
    if (!text.includes("#ifndef __counted_by")) text = GUARD + text;
    out.set(file, text);
  }
  return { out, done };
}
// Lines the guard pushed down, to compare diagnostics with the original.
const shift = (file: string, text: string | undefined) =>
  text !== undefined && !read(file).includes("#ifndef __counted_by") ? 3 : 0;

// ---- 3. verify ----
type Diag = { key: string; locs: string[]; text: string };
async function safeCErrors(contents: Map<string, string>): Promise<Diag[]> {
  // Ownership is checked on ClangIR only once a file has no other errors,
  // so fixing bounds uncovers ownership errors that were there all along.
  // Bounds annotations cannot change ownership: compare without it.
  const res = await pool(units, u => run([CC, "-fsafe-c", "-mllvm", "-safe-c-ownership=false", "-fsyntax-only",
    "-ferror-limit=0", "-fno-color-diagnostics", ...u.flags, u.file], u.dir));
  const diags: Diag[] = [];
  const at = (file: string, line: number) => `${file}:${line - shift(file, contents.get(file))}`;
  for (const [ri, r] of res.entries()) {
    let cur: Diag | null = null;
    for (const l of r.err.split("\n")) {
      const m = /^(.+?):(\d+):\d+: (error|note): (.*)$/.exec(l);
      if (!m) continue;
      const file = resolve(units[ri].dir, m[1]), loc = at(file, +m[2]);
      if (m[3] === "error") {
        // Types in messages change with the annotations; compare without them.
        const kind = m[4].replace(/'[^']*'/g, "X").replace(/\(aka [^)]*\)/g, "").replace(/\d+/g, "N");
        cur = { key: `${loc} ${kind}`, locs: [loc], text: m[4] };
        diags.push(cur);
      } else if (cur) {
        cur.locs.push(loc);
        cur.text += "\n" + m[4];
      }
    }
  }
  return diags;
}
async function writeAll(contents: Map<string, string>) {
  for (const f of original.keys()) writeFileSync(f, contents.get(f) ?? original.get(f)!);
}

const blocked = new Set<string>(), fblocked = new Set<string>();
let sol = solve(blocked, fblocked);
let { out, done } = render(editsOf(sol));
let left: Diag[] = [];
if (verify && !dry) {
  for (const f of files) read(f);
  const base = await safeCErrors(new Map());
  const baseCount = new Map<string, number>();
  for (const d of base) baseCount.set(d.key, (baseCount.get(d.key) ?? 0) + 1);
  for (let round = 0; round < 6; round++) {
    await writeAll(out);
    const after = await safeCErrors(out);
    const seen = new Map(baseCount);
    const fresh = after.filter(d => { const n = seen.get(d.key) ?? 0; seen.set(d.key, n - 1); return n <= 0; });
    left = [];
    let took = 0;
    for (const d of fresh) {
      // Behind an error: an annotation at a line it or a note points to, or
      // a field it names.
      // Or a field the error's own source line uses: a message about '&b->p'
      // may only name the parameter it is passed to.
      const [ef, el] = [d.locs[0].slice(0, d.locs[0].lastIndexOf(":")), +d.locs[0].slice(d.locs[0].lastIndexOf(":") + 1)];
      const src = original.has(ef) ? original.get(ef)!.split("\n")[el - 1] ?? "" : "";
      const hit = done.filter(e => d.locs.includes(`${e.file}:${e.line}`) ||
        (e.key.startsWith("field ") && (new RegExp(`(->|\\.)${e.name}'`).test(d.text) ||
          new RegExp(`(->|\\.)${e.name}\\b`).test(src))));
      for (const e of hit) {
        if (e.key.startsWith("field ")) fblocked.add(e.key.slice(6)); else blocked.add(e.key);
        took++;
      }
      if (!hit.length) left.push(d);
    }
    if (!took) break;
    sol = solve(blocked, fblocked);
    ({ out, done } = render(editsOf(sol)));
  }
  await writeAll(out);
} else if (!dry) {
  await writeAll(out);
}

for (const [at, why] of sol.bugs) console.log(`possible bug: ${at}: ${why}`);
done.sort((a, b) => a.file.localeCompare(b.file) || a.line - b.line);
for (const e of done) console.log(`${e.file}:${e.line}: ${e.what}: ${e.text}`);
for (const d of left) console.log(`new error not traced to an annotation: ${d.key}`);
const nfields = done.filter(e => e.key.startsWith("field ")).length;
console.log(`${done.length} annotations (${nfields} on fields) in ${new Set(done.map(e => e.file)).size} files${dry ? " (dry run, nothing written)" : ""}` +
  (verify && !dry ? `; ${blocked.size + fblocked.size} taken back or left alone after the compiler check, ${left.length} new errors left` : ""));

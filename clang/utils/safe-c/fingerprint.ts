// Shows every program two compilers treat differently: any error or warning that appears, disappears, moves or is
// reworded, and any accepted C program whose generated code changed. A cleanup of the checker must show none. The other
// gates can't tell: the corpus gate records accepted or refused, so a program refused for a new reason still passes.
//
//   bun clang/utils/safe-c/fingerprint.ts --old=<clang> [--new=<clang>]    new defaults to build.noindex/bin/clang
//     --only=<text>       programs whose name contains the text
//     --codes             compare the error code (or the text, if it has none) and the place, not the wording
//     --no-ir             don't compare generated code (use it across an LLVM merge)
//     --jobs=<n>          default: half the cores
//     --new-flags="..."   extra flags for the new compiler
//   bun clang/utils/safe-c/fingerprint.ts --selftest    a compiler against itself shows no change, and against itself
//                                                       with the ownership rules off, or with other code generation, shows some
//
// To keep the old compiler: copy bin/clang-NN to X/bin/clang and lib/clang to X/lib/clang (it finds its headers there).
// Results are cached by compiler, flags and program sources, so the old compiler is only measured once.
import { readFileSync, writeFileSync, mkdirSync, existsSync, realpathSync, rmSync, readdirSync, statSync } from "fs";
import { join, dirname, resolve, basename } from "path";
import { tmpdir, cpus } from "os";
import { createHash } from "crypto";
const root = join(import.meta.dir, "../../..");
const opt = (k: string) => process.argv.find((a) => a.startsWith(`--${k}=`))?.slice(k.length + 3);
const has = (k: string) => process.argv.includes(`--${k}`);
const newCC = resolve(opt("new") ?? join(root, "build.noindex/bin/clang"));
const only = opt("only") ?? "", codes = has("codes"), ir = !has("no-ir");
const jobs = Number(opt("jobs") ?? Math.max(1, cpus().length >> 1));
const darwin = process.platform === "darwin";
const sdk = darwin ? Bun.spawnSync(["xcrun", "--show-sdk-path"]).stdout.toString().trim() : "";

// The fewest programs each source must give: a renamed directory must not pass by comparing nothing.
const floors: Record<string, number> = { corpus: 10400, c: 2056, "c++": 2850, lit: 390 };
type Prog = { name: string; kind: string; file: string; cxx: boolean; flags: string[] };
const work = join(tmpdir(), `safec-fingerprint-${process.getuid?.() ?? 0}`);
const cache = join(work, "cache");
mkdirSync(cache, { recursive: true });
const sources = createHash("sha256");
const progs: Prog[] = [];
const add = (name: string, kind: string, file: string, text: string) => progs.push({ name, kind, file, cxx: /\.cpp$/.test(file),
  flags: text.match(/^\/\/ flags: (.*)$/m)?.[1].split(/\s+/).filter(Boolean) ?? [] });

const files = Bun.spawnSync(["git", "ls-files", "clang/utils/safe-c", "clang/utils/safe-cxx", "safe-c-std", "safe-cxx-std", "safe-c-types", "clang/test"],
  { cwd: root }).stdout.toString().split("\n").filter((f) => f && (!f.startsWith("clang/test/") || /\/safe-(c|cxx)-[^/]*\.(c|cpp)$/.test(f)) && existsSync(join(root, f)));
const texts = files.map((f) => [f, readFileSync(join(root, f), "utf8")] as const);
for (const [f, text] of texts) if (!/\.(ts|sh|md|json)$/.test(f)) sources.update(f).update("\0").update(text).update("\0");
const sourcesHash = sources.digest("hex");
// A folder per set of sources, never emptied while it may be in use: two runs can go at once. Old ones go after a day.
const src = join(work, `src-${sourcesHash.slice(0, 16)}`);
for (const d of readdirSync(work)) if (d.startsWith("src-") && join(work, d) !== src && Date.now() - statSync(join(work, d)).mtimeMs > 86400e3) rmSync(join(work, d), { recursive: true, force: true });
const put = (f: string, text: string) => { if (existsSync(f) && readFileSync(f, "utf8") === text) return; mkdirSync(dirname(f), { recursive: true }); writeFileSync(f, text); };
for (const [f, text] of texts) {
  const corpus = f.match(/^clang\/utils\/safe-c\/corpus\/(.*)\.txt$/);
  if (corpus) {
    for (const part of text.split(/^\/\/\/\/ /m).slice(1)) {
      const nl = part.indexOf("\n"), name = `corpus/${corpus[1]}/${part.slice(0, nl)}`;
      put(join(src, name), part.slice(nl + 1));
      add(name, "corpus", join(src, name), part);
    }
  } else if (f.startsWith("clang/test/")) {
    // A split-file test is several programs, each beside the headers it includes.
    const parts = text.includes("split-file") ? text.split(/^\/\/--- /m).slice(1) : [];
    for (const part of parts) {
      const nl = part.indexOf("\n"), name = `${f}/${part.slice(0, nl).trim()}`;
      put(join(src, name), part.slice(nl + 1));
      if (/\.(c|cpp)$/.test(name)) add(name, "lit", join(src, name), part);
    }
    if (!parts.length) add(f, "lit", join(root, f), text);
  } else if (/\.(c|cpp)$/.test(f)) add(f, f.endsWith("cpp") ? "c++" : "c", join(root, f), text);
}
for (const [k, n] of Object.entries(floors)) {
  const got = progs.filter((p) => p.kind === k).length;
  if (got < n) { console.log(`only ${got} ${k} programs found, expected at least ${n}`); process.exit(1); }
}
const todo = progs.filter((p) => p.name.includes(only));
if (!todo.length) { console.log(`no program matches '${only}'`); process.exit(1); }

type Print = { verdict: string; diags: string[]; code: string };
async function print(cc: string, p: Prog, extra: string[]): Promise<Print> {
  const lang = p.cxx
    ? ["--driver-mode=g++", "-std=c++23", "-fsafe-cxx", "-isystem", join(root, "clang/utils/safe-cxx/spike/include"), "-isystem", join(root, "safe-cxx-std"),
       ...(darwin ? ["-isystem", `${sdk}/usr/include/c++/v1`] : ["-stdlib=libc++"])]
    : ["-fsafe-c", "-I", join(root, "safe-c-std"), "-I", join(root, "clang/utils/safe-c/holes")];
  const emit = ir && !p.cxx ? ["-S", "-emit-llvm", "-o", "-"] : ["-fsyntax-only"];
  const r = Bun.spawn([cc, ...lang, ...(darwin ? ["-isysroot", sdk] : []), "-O0", "-ferror-limit=0", "-fno-caret-diagnostics", "-fno-color-diagnostics",
    ...p.flags, ...extra, ...emit, p.file], { cwd: dirname(p.file), stdout: "pipe", stderr: "pipe" });
  const [out, err] = await Promise.all([new Response(r.stdout).text(), new Response(r.stderr).text()]);
  const exit = await r.exited;
  const crash = r.signalCode || /Assertion|PLEASE submit|UNREACHABLE/.test(err);
  const diags = crash ? [] : err.split("\n").filter((l) => /(^|: )(fatal error|error|warning): /.test(l)).map((l) => {
    const m = l.match(/^(?:(.*?):(\d+:\d+): )?(?:.*?: )??(fatal error|error|warning): (.*)$/)!;
    const code = m[4].match(/\[(SCX?\d+)\]$/)?.[1];
    return `${m[1] && m[1] !== p.file ? basename(m[1]) + ":" : ""}${m[2] ?? "-"} ${m[3]}: ${codes && code ? code : m[4]}`;
  }).sort();
  // The compiler's own version is in the output: not a change.
  const code = exit === 0 && ir && !p.cxx ? createHash("sha256").update(out.replace(/^!.*"[^"]*clang version.*$/gm, "")).digest("hex") : "";
  return { verdict: crash ? "CRASH" : exit === 0 ? "ACCEPT" : "REJECT", diags, code };
}
async function measure(cc: string, extra: string[]): Promise<Map<string, Print>> {
  const real = realpathSync(cc);
  const headers = join(dirname(cc), "../lib/clang");
  const h = createHash("sha256").update(readFileSync(real)).update(sourcesHash).update(JSON.stringify([extra, codes, ir, sdk, only]));
  if (!existsSync(headers)) { console.log(`${cc}: no headers at ${headers}`); process.exit(1); }
  for (const f of [...new Bun.Glob("**/*").scanSync(headers)].sort()) h.update(f).update(readFileSync(join(headers, f)));
  const at = join(cache, `${h.digest("hex")}.json`);
  if (existsSync(at)) return new Map(JSON.parse(readFileSync(at, "utf8")));
  const got = new Map<string, Print>(); let i = 0;
  await Promise.all(Array.from({ length: jobs }, async () => { while (i < todo.length) { const p = todo[i++]; got.set(p.name, await print(cc, p, extra)); } }));
  writeFileSync(at, JSON.stringify([...got]));
  return got;
}
function compare(a: Map<string, Print>, b: Map<string, Print>): string[] {
  const out: string[] = [];
  for (const p of todo) {
    const x = a.get(p.name)!, y = b.get(p.name)!;
    const minus = (l: string[], r: string[]) => { const left = [...r]; return l.filter((d) => { const k = left.indexOf(d); if (k < 0) return true; left.splice(k, 1); return false; }); };
    const lines = [...minus(x.diags, y.diags).map((d) => `  old ${d}`), ...minus(y.diags, x.diags).map((d) => `  new ${d}`)];
    if (x.verdict !== y.verdict) lines.unshift(`  ${x.verdict} -> ${y.verdict}`);
    else if (x.code !== y.code) lines.push("  generated code differs");
    if (lines.length) out.push([p.name, ...lines].join("\n"));
  }
  return out;
}
const summary = (m: Map<string, Print>) => ["ACCEPT", "REJECT", "CRASH"].map((v) => `${[...m.values()].filter((p) => p.verdict === v).length} ${v}`).join(", ");

if (has("selftest")) {
  const base = await measure(newCC, []), v = summary(base);
  if (!/^[1-9]\d* ACCEPT, [1-9]/.test(v)) { console.log(`selftest: expected accepted and refused programs, got ${v}`); process.exit(1); }
  // Measured again, not read from the cache: a compiler whose output varies from run to run would drown real changes.
  const again = compare(base, await measure(newCC, ["-DSAFEC_FINGERPRINT_AGAIN"]));
  const rule = compare(base, await measure(newCC, ["-mllvm", "-safe-c-ownership=false"]));
  const trap = ir ? compare(base, await measure(newCC, ["-fstack-protector-all"])) : ["-"];
  const ok = !again.length && rule.some((l) => l.includes("REJECT -> ACCEPT")) && trap.length;
  console.log(`selftest: ${todo.length} programs (${v}); itself: ${again.length} differ; ownership off: ${rule.length}; other code generation: ${trap.length}: ${ok ? "ok" : "FAIL"}`);
  if (again.length) console.log(again.slice(0, 10).join("\n"));
  process.exit(ok ? 0 : 1);
}
const old = opt("old");
if (!old) { console.log("--old=<clang> is required (or --selftest)"); process.exit(2); }
const a = await measure(resolve(old), []), b = await measure(newCC, opt("new-flags")?.split(/\s+/).filter(Boolean) ?? []);
const diff = compare(a, b);
if (diff.length) console.log(diff.join("\n"));
console.log(`fingerprint: ${todo.length} programs, ${diff.length} differ (old: ${summary(a)}; new: ${summary(b)})`);
process.exit(diff.length ? 1 : 0);

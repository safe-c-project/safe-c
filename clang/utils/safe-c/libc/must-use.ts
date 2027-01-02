// Gate: the C library functions whose result Safe C says must be used (MustUseResult in the API notes)
// are the ones glibc itself annotates, plus a short list glibc leaves out.
//
// glibc declares about 170 functions warn_unused_result, but only under _FORTIFY_SOURCE, and musl,
// picolibc and macOS declare almost none. So whether `write(fd, p, n);` warns depended on the libc.
// The notes give every libc glibc's list. The list is read from the pinned glibc headers with the
// compiler's own AST dump, so nobody copies it by hand and a new glibc shows up here as a difference.
//
//   bun clang/utils/safe-c/libc/must-use.ts [--clang PATH] [--update]
import { readFileSync, writeFileSync } from "fs";
import { join, dirname } from "path";

const here = dirname(new URL(import.meta.url).pathname);
const root = join(here, "../../../..");
const arg = (n: string) => { const i = process.argv.indexOf(n); return i < 0 ? undefined : process.argv[i + 1]; };
const clang = arg("--clang") ?? join(root, "build.noindex/bin/clang");
const fail = (m: string): never => { console.log(`mustuse: FAIL ${m}`); process.exit(1); };

// What glibc leaves out. Each is the only report that data did not reach the disk, or that a
// privilege was not dropped; a program that drops the result reports success after the failure.
const extra: Record<string, string> = {
  fclose: "writes what is left in the buffer; on a full disk this is where the error shows",
  fflush: "the same, without closing",
  fsync: "its result is its whole purpose",
  fdatasync: "its result is its whole purpose",
  rename: "the usual last step of replacing a file; on failure the old content stays",
  renameat: "as rename",
  setgroups: "a failed drop of groups leaves the old ones, as with setuid, which glibc lists",
  initgroups: "as setgroups",
};

const headers = ["stdio.h", "stdlib.h", "string.h", "unistd.h", "fcntl.h", "sys/stat.h", "sys/types.h", "sys/socket.h", "sys/mman.h", "sys/uio.h",
  "sys/wait.h", "signal.h", "grp.h", "pwd.h", "dirent.h", "time.h", "wchar.h", "pthread.h"];
function glibcList(): string[] {
  const s = Bun.spawnSync(["bash", join(root, "clang/utils/safe-c/libc-headers.sh"), "glibc"]);
  if (s.exitCode !== 0) fail(`libc-headers.sh: ${s.stderr.toString().slice(0, 300)}`);
  const src = "#define _GNU_SOURCE 1\n" + headers.map((h) => `#include <${h}>\n`).join("");
  const p = Bun.spawnSync([clang, "-target", "aarch64-linux-gnu", "--sysroot", s.stdout.toString().trim(), "-D_FORTIFY_SOURCE=2", "-O1", "-fsyntax-only", "-w",
    "-Xclang", "-ast-dump", "-x", "c", "-"], { stdin: Buffer.from(src), maxBuffer: 1 << 30 });
  if (p.exitCode !== 0) fail(`the AST dump of glibc's headers failed: ${p.stderr.toString().slice(0, 300)}`);
  const out = new Set<string>();
  let cur = "", depth = -1;
  for (const l of p.stdout.toString().split("\n")) {
    const m = /^([|` -]*)FunctionDecl .* (\w+) '[^']*'/.exec(l);
    if (m) { cur = m[2]; depth = m[1].length; continue; }
    const ind = /^([|` -]*)/.exec(l)![1].length;
    if (cur && ind <= depth) cur = "";
    if (cur && ind === depth + 2 && l.includes("WarnUnusedResultAttr")) out.add(cur);
  }
  return [...out].filter((n) => !n.startsWith("_"));
}

const want = new Set([...glibcList(), ...Object.keys(extra)]);
// Sanity: the dump is what the gate stands on. These three are in glibc's list since 2.x.
for (const n of ["write", "setuid", "realloc"]) if (!want.has(n)) fail(`glibc's list lacks ${n}: the AST dump changed shape`);
if (want.size < 150) fail(`only ${want.size} functions found`);

// A notes file as its head and its entries, in order.
function load(file: string) {
  const text = readFileSync(join(root, "clang/lib/Headers", file), "utf8");
  const at = text.indexOf("Functions:\n") + "Functions:\n".length;
  const entries = text.slice(at).split(/^(?=  - Name: )/m).filter(Boolean).map((e) => ({ name: /Name: (\S+)/.exec(e)![1], body: e }));
  return { head: text.slice(0, at), entries };
}
const flag = "    MustUseResult: true\n";
const marked = (file: string) => new Set(load(file).entries.filter((e) => e.body.includes(flag)).map((e) => e.name));
function rewrite(file: string) {
  const { head, entries } = load(file);
  const seen = new Set<string>();
  const out = entries.map((e) => {
    seen.add(e.name);
    const body = e.body.replace(flag, "");
    return want.has(e.name) ? body.replace(/^(  - Name: \S+\n)/, `$1${flag}`) : body;
  }).filter((b) => b.trim().split("\n").length > 1); // an entry left with a name only is dropped
  for (const n of [...want].sort()) if (!seen.has(n)) out.push(`  - Name: ${n}\n${flag}`);
  writeFileSync(join(root, "clang/lib/Headers", file), head + out.join(""));
}

const files = ["safec-libc.apinotes", "safec-libc-darwin.apinotes"];
if (process.argv.includes("--update")) files.forEach(rewrite);
let bad = 0;
for (const f of files) {
  const have = marked(f);
  const missing = [...want].filter((n) => !have.has(n)).sort(), surplus = [...have].filter((n) => !want.has(n)).sort();
  if (missing.length) { console.log(`${f}: no MustUseResult for ${missing.join(" ")}`); bad++; }
  if (surplus.length) { console.log(`${f}: MustUseResult on ${surplus.join(" ")}, which neither glibc nor the list in must-use.ts has`); bad++; }
}
if (bad) fail("run it with --update, or add the function and its reason to the list in must-use.ts");
console.log(`mustuse: ${want.size} functions (${want.size - Object.keys(extra).length} from glibc's headers, ${Object.keys(extra).length} listed here) have MustUseResult in both notes files`);

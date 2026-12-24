// Builds every corpus program and fails if the compiler crashes. The corpus check only uses -fsyntax-only, so a crash
// while generating code went unseen, and so did a pointer that was never set.
//   bun clang/utils/safe-c/crash-check.ts --cc=<clang> [--jobs=N]
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";

const arg = (k: string) => process.argv.find((a) => a.startsWith(`--${k}=`))?.slice(k.length + 3);
const cc = arg("cc"), jobs = Number(arg("jobs") ?? 6), root = join(import.meta.dir, "../../..");
if (!cc) { console.log("usage: crash-check.ts --cc=<clang> [--jobs=N]"); process.exit(2); }
const out = mkdtempSync(join(tmpdir(), "safec-crash-")), files: string[] = [];
for (const list of ["attack4", "core", "spatial", "issues"])
  for (const part of readFileSync(join(import.meta.dir, "corpus", `${list}.txt`), "utf8").split(/^\/\/\/\/ /m).slice(1)) {
    const nl = part.indexOf("\n"), name = part.slice(0, nl).trim(), path = join(out, list, name);
    mkdirSync(dirname(path), { recursive: true });
    writeFileSync(path, part.slice(nl + 1));
    if (name.endsWith(".c")) files.push(join(list, name));
  }
let next = 0, built = 0;
const crashes: string[] = [];
await Promise.all(Array.from({ length: jobs }, async () => {
  while (next < files.length) {
    const f = files[next++];
    const p = Bun.spawn([cc, "-fsafe-c", "-w", "-O0", "-I", join(root, "safe-c-std"), "-fno-crash-diagnostics", "-c", join(out, f), "-o", "/dev/null"], { stdout: "ignore", stderr: "pipe" });
    const err = await new Response(p.stderr).text(), code = await p.exited;
    if (code === 0) built++;
    // 1 is an ordinary error; anything above it is a crash.
    if (code > 1 || p.signalCode) crashes.push(`${f}: ${(err.match(/Assertion failed.*|UNREACHABLE.*/)?.[0] ?? `exit ${code}`).slice(0, 160)}`);
  }
}));
rmSync(out, { recursive: true });
for (const c of crashes.sort()) console.log(`CRASH ${c}`);
console.log(`crash check: ${files.length} programs, ${built} built, ${crashes.length} crashed the compiler`);
// Too few programs built means the check stopped testing anything.
process.exit(crashes.length || files.length < 10000 || built < 900 ? 1 : 0);

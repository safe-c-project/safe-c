// Compiles every example with the wasm clang in Node, using the page's own arguments (args.js),
// and checks the first error line. Needs clang.js and clang.wasm (or clang.wasm.gz) next to this
// file, or in the directory given as the first argument:
//   gh release download safe-c-playground-latest -R safe-c-project/safe-c -p clang.js -p clang.wasm.gz
//   node test.mjs [dir]
import { readFileSync, existsSync, readdirSync } from 'node:fs';
import { createRequire } from 'node:module';
import { gunzipSync } from 'node:zlib';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const here = dirname(fileURLToPath(import.meta.url));
const dir = process.argv[2] || here;
const require = createRequire(import.meta.url);
const { LANGS, compileArgs, findResourceDir } = require('./args.js');

// Expected first diagnostic line with -fsafe-c; null means it must compile with no errors.
const expected = {
  'move.c': "input.c:9:6: error: 's' is used after it was passed to 'consume' on line 8 [SC0001]",
  'vec.c': "input.c:12:11: error: 'first' is tested after the call to 'push' on line 11 [SC0001]",
  'use_after_free.c': "input.c:8:13: error: 'n' is used after it was freed on line 7 [SC0001]",
  'leak.c': "input.c:7:5: error: 'p' still owns memory when the function returns; free it first, or give it away [SC0004]",
  'double_free.c': "input.c:6:3: error: 's' is freed after it was freed on line 5 [SC0001]",
  'text.c': null,
  'text_stale.c': "input.c:9:28: error: 's.p' is used after the call to 'text_add' on line 8 [SC0001]",
  'vec_std.c': "input.c:11:11: error: 'first' is tested after the call to 'ints_add' on line 10 [SC0001]",
  'json.c': null,
  'vector_ref.cpp': "input.cpp:8:16: error: 'first' points into 'v', which a later call may move or free before 'first' is used [SCX0004]",
  'iterator_erase.cpp': "input.cpp:6:13: error: 'it' points into 'v', which a later call may move or free before 'it' is used [SCX0004]",
  'use_after_move.cpp': "input.cpp:10:10: error: 'name' is used after it was moved from; assign it a new value first [SCX0217]",
  'dangling_view.cpp': "input.cpp:8:10: error: stack memory associated with local variable 's' is returned [SCX0215]",
  'new_delete.cpp': "input.cpp:8:13: error: 'new' is not allowed; a raw owning pointer could be freed twice or used after it is freed [SCX0048]",
  'bounds_proven.cpp': "input.cpp:8:10: error: Safe C++ cannot prove 'i < a.size()' for 'a[i]' [SCX0228]",
  'owners.cpp': null,
  'sort_mixed.cpp': "input.cpp:10:28: error: this range's two iterators may come from different containers; a loop from one to the other could run off the end [SCX0003]",
};

// Every example the page offers must be listed above, so a new one cannot go untested.
const unlisted = readdirSync(join(here, 'examples')).filter((n) => /\.(c|cpp)$/.test(n) && !(n in expected));
if (unlisted.length) {
  console.log(`FAIL examples not in expected: ${unlisted.join(', ')}`);
  process.exit(1);
}

const wasmPath = join(dir, 'clang.wasm');
const bytes = existsSync(wasmPath) ? readFileSync(wasmPath) : gunzipSync(readFileSync(wasmPath + '.gz'));
const wasmModule = await WebAssembly.compile(bytes);
const clangSrc = readFileSync(join(dir, 'clang.js'), 'utf8');
const clangPath = join(dir, 'clang.js');

// A fresh instance per compile, as the page does with one worker per compile.
function compile(code, safe, lang, bounds = 'runtime') {
  return new Promise((resolve) => {
    const out = [];
    const Module = {
      noInitialRun: true,
      print: (t) => out.push(t),
      printErr: (t) => out.push(t),
      instantiateWasm(imports, done) {
        WebAssembly.instantiate(wasmModule, imports).then((inst) => done(inst, wasmModule));
        return {};
      },
    };
    let getFS;
    Module.onRuntimeInitialized = () => {
      const FS = getFS();
      FS.writeFile(LANGS[lang].file, code);
      let exitCode;
      try {
        exitCode = Module.callMain(compileArgs(findResourceDir(FS), safe, lang, bounds));
      } catch (err) {
        exitCode = typeof err?.status === 'number' ? err.status : -1;
      }
      resolve({ exitCode, output: out.join('\n') });
    };
    getFS = new Function('Module', 'require', '__filename', '__dirname',
      clangSrc + '\n;return () => FS;')(Module, require, clangPath, dir);
  });
}

let failures = 0;
const firstError = (s) => s.split('\n').find((l) => /\berror:/.test(l)) ?? null;
for (const [name, want] of Object.entries(expected)) {
  const code = readFileSync(join(here, 'examples', name), 'utf8');
  const lang = name.endsWith('.cpp') ? 'cpp' : 'c';
  const safe = await compile(code, true, lang);
  const got = firstError(safe.output);
  const okSafe = want === null ? safe.exitCode === 0 && got === null : got === want && safe.exitCode !== 0;
  const plain = await compile(code, false, lang);
  const okPlain = plain.exitCode === 0 && firstError(plain.output) === null;
  console.log(`${okSafe && okPlain ? 'PASS' : 'FAIL'} ${name}`);
  console.log(`  ${LANGS[lang].safeFlag} (exit ${safe.exitCode}): ${got ?? 'no errors'}`);
  console.log(`  plain    (exit ${plain.exitCode}): ${firstError(plain.output) ?? 'no errors'}`);
  if (!okSafe) console.log(`  expected: ${want ?? 'no errors'}\n  output:\n${safe.output}`);
  if (!okPlain) console.log(`  plain output:\n${plain.output}`);
  if (!okSafe || !okPlain) failures++;
}
// The bounds switch: one program per language that compiles when indexes are checked at run time
// and is refused when they must be proven. If the switch stopped reaching the compiler, both
// runs would agree and this fails.
const switched = {
  cpp: { code: '#include <vector>\nint third(const std::vector<int> &v) { return v[2]; }\n',
         want: "input.cpp:2:47: error: Safe C++ cannot prove '2 < v.size()' for 'v[2]' [SCX0228]" },
  c: { code: 'int third(int *__counted_by(n) a, int n) { return a[2]; }\n', want: null },
};
for (const [lang, t] of Object.entries(switched)) {
  const rt = await compile(t.code, true, lang, 'runtime');
  const pr = await compile(t.code, true, lang, 'proven');
  const got = firstError(pr.output);
  const ok = rt.exitCode === 0 && firstError(rt.output) === null && pr.exitCode !== 0 && got !== null && (t.want === null || got === t.want);
  console.log(`${ok ? 'PASS' : 'FAIL'} bounds switch (${lang})`);
  console.log(`  runtime (exit ${rt.exitCode}): ${firstError(rt.output) ?? 'no errors'}`);
  console.log(`  proven  (exit ${pr.exitCode}): ${got ?? 'no errors'}`);
  if (!ok) failures++;
}
console.log(failures ? `${failures} failed` : 'all passed');
process.exitCode = failures ? 1 : 0;

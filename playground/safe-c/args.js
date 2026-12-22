// Compiler arguments for both panels and both languages. Shared by worker.js (importScripts),
// playground.js (which shows them as the exact command) and test.mjs, so the test runs exactly
// what the page runs and the page shows exactly what it runs.
const LANGS = {
  c: { file: 'input.c', safeFlag: '-fsafe-c', driver: 'clang' },
  cpp: { file: 'input.cpp', safeFlag: '-fsafe-cxx', driver: 'clang++' },
};

function compileArgs(resourceDir, safe, lang = 'c') {
  const L = LANGS[lang];
  const common = [
    '--target=wasm32-unknown-emscripten',
    // clang wraps diagnostics at 80 columns here; the page wraps them itself.
    '-fmessage-length=0',
    '-resource-dir', resourceDir,
  ];
  if (lang === 'cpp') {
    // The wasm build is one binary named clang, so C++ is selected with -x c++ (what clang++ does).
    // libc++ headers come first, as the clang++ driver orders them.
    return [
      '-fsyntax-only',
      // Stock C++ has none of these. safec.h defines them away for plain C, below.
      ...(safe ? [L.safeFlag] : ['-D__unsafe=', '-D__bounds_proven=', '-D__bounds_unproven=']),
      '-x', 'c++', '-std=c++20',
      ...common,
      '-isystem', '/include/c++/v1',
      '-isystem', '/include',
      '-isystem', '/include/compat',
      L.file,
    ];
  }
  return [
    '-fsyntax-only',
    ...(safe ? [L.safeFlag] : ['-include', 'safec.h']),
    ...common,
    // ClangIR (where the ownership checker runs) has no C++ ABI for the WebAssembly kind yet and
    // stops with "createCXXABI: C++ ABI kind" NYI. C code has no C++ ABI, so Itanium changes
    // nothing else here.
    '-fc++-abi=itanium',
    '-isystem', '/include',
    '-isystem', '/include/compat',
    '-iquote', '/safe-c-std',
    L.file,
  ];
}

// The resource dir is embedded at /lib/clang/<major version>/; the version changes with LLVM.
function findResourceDir(FS) {
  try {
    const vers = FS.readdir('/lib/clang').filter((d) => d !== '.' && d !== '..');
    if (vers.length > 0) return `/lib/clang/${vers[0]}`;
  } catch (e) {}
  return '/lib/clang/23';
}

if (typeof module !== 'undefined') module.exports = { LANGS, compileArgs, findResourceDir };

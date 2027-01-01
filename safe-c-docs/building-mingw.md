# Building Safe C for Windows with MinGW

The safe-c branch can build a complete x86_64 or AArch64 Windows toolchain
without using llvm-mingw's build scripts. The only llvm-mingw input is a
**bootstrap compiler and runtime prefix** for the selected architecture;
CMake and Ninja perform the Safe C and runtime builds.

## Prerequisites

- Windows PowerShell 5.1 or newer.
- CMake and Ninja on `PATH`.
- An llvm-mingw/UCRT installation for the selected architecture containing
  `bin/<arch>-w64-mingw32-clang.exe` and
  `bin/<arch>-w64-mingw32-clang++.exe`, where `<arch>` is `x86_64` or
  `aarch64`. Its compiler-rt builtins and host DLLs are also reused; no
  llvm-mingw build scripts are invoked.
- Enough disk space for two LLVM build trees and a copy of the bootstrap
  toolchain.

No Visual Studio or MSVC C++ runtime is required.

## Build

From a Windows PowerShell prompt in the safe-c checkout:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass `
  -File clang/utils/safe-c/build-mingw.ps1 `
  -BootstrapPrefix C:\path\to\llvm-mingw `
  -BuildRoot C:\path\to\safe-c-mingw-build `
  -Arch x86_64
```

The package is written to `C:\path\to\safe-c-mingw-build\package` by default.
Use `-Arch aarch64` for an AArch64 bootstrap and runner. The build is native
to the bootstrap architecture; it does not cross-compile from x86_64 to
AArch64. Use `-PackagePrefix` to choose another destination and `-Jobs` to
control Ninja parallelism. `-Clean` removes the package and the two build
directories before starting. `-ConfigureOnly` writes the generated CMake initial-cache
files without building. `-SkipSmokeTests` skips the final C and C++ compile,
link, and run checks.

For an incremental repackaging of an already built and installed tree,
`-PackageOnly` skips both build stages. It expects the runtime to have already
been installed into `PackagePrefix` and the compiler to be in
`BuildRoot\compiler`.

The script performs these stages:

1. Copy the bootstrap llvm-mingw layout into the package.
2. Build and install static, hardened libc++, libc++abi, and libunwind with
   fast hardening and Safe C++'s bounded-iterator ABI macros.
3. Build Safe C Clang with CIR enabled.
4. Install the Safe C resource headers, compiler-rt builtins, Safe C standard
   headers, and `safecc.cmd`/`safec++.cmd` launchers.
5. Compile, link, and run small Safe C and Safe C++ programs.

The host tools retain the bootstrap shared DLLs. User programs link the
hardened static C++ runtime, avoiding a bounded-iterator/shared-libc++ ABI
mismatch. The resulting programs use the MinGW/UCRT runtime, not the MSVC C++
runtime.

The runtime uses `clang/utils/safe-c/cmake/safe-c-assertion-handler` as its
`LIBCXX_ASSERTION_HANDLER_FILE`. A failed hardening check prints the assertion
to `stderr`, flushes buffered output, and then traps. Thus `v[5]` produces a
useful bounds diagnostic without changing the immediate-termination behavior;
`v.at(5)` continues to throw `std::out_of_range`.

## Use the package

```bat
set "PATH=C:\path\to\safe-c-mingw-build\package\bin;%PATH%"
safecc hello.c -o hello.exe
safec++ hello.cpp -o hello.exe
```

The launchers add `-fsafe-c` or `-fsafe-cxx`, C++20 and libc++ options, and the
Safe C header paths. With `-fsyntax-only`, they require an explicit
`-fsafe-c-bounds=proven` or `-fsafe-c-bounds=runtime` option.

## GitHub Actions

`.github/workflows/safe-c-mingw.yml` runs the pipeline on `windows-2022` for
x86_64 and `windows-11-arm` for AArch64. It downloads the pinned llvm-mingw
`20261215` UCRT bootstrap package, builds and tests the package, and uploads
`safe-c-mingw-x86_64.zip` or `safe-c-mingw-aarch64.zip` as a workflow artifact.

The workflow runs on Safe C release tags and manual dispatches. Pull requests
run it when labelled `full-ci`, avoiding a multi-hour build on every change.

## Upstream notes

This pipeline supports x86_64 and AArch64 Windows. The MinGW CIR fixes are in
`CIRGenModule.cpp`, `CIRGenCall.cpp`, and `CGExpr.cpp`; they should be reviewed
with focused MinGW tests. The assertion-handler smoke test checks both the
diagnostic text and the nonzero exit. `libcxx/CMakeLists.txt` emits conditional
ABI definitions so Safe C++ can predefine the same macros without redefinition
errors.

The MSVC check-only package in `clang/utils/safe-cxx/package-windows.ps1` is a
separate use case and is intentionally not replaced by this pipeline. Before
publishing a release, run the Safe C gates that are meaningful on Windows in
addition to the script's smoke tests.

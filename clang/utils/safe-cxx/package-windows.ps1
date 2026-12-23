param(
    [Parameter(Mandatory)] [string] $BuildRoot,
    [string] $Python = 'python'
)

$ErrorActionPreference = 'Stop'
$source = (Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
$build = New-Item -ItemType Directory -Force $BuildRoot
$compilerBuild = Join-Path $build.FullName 'compiler'
$headersBuild = Join-Path $build.FullName 'headers'
$package = Join-Path $build.FullName 'package'

function Invoke-CMake([string[]] $Arguments) {
    cmake @Arguments
    if ($LASTEXITCODE -ne 0) { throw "CMake failed (exit $LASTEXITCODE)." }
}

$pythonExecutable = (Get-Command $Python -CommandType Application).Source
Invoke-CMake @('-S', "$source/llvm", '-B', $compilerBuild, '-G', 'Ninja',
    '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_TRY_COMPILE_CONFIGURATION=Release',
    '-DLLVM_ENABLE_PROJECTS=clang;lld', '-DCLANG_ENABLE_CIR=OFF',
    '-DLLVM_TARGETS_TO_BUILD=X86', '-DLLVM_INCLUDE_TESTS=OFF',
    '-DLLVM_INCLUDE_BENCHMARKS=OFF', '-DLLVM_ENABLE_ZLIB=OFF',
    '-DLLVM_ENABLE_ZSTD=OFF', "-DPython3_EXECUTABLE=$pythonExecutable")
Invoke-CMake @('--build', $compilerBuild, '--target', 'clang', 'lld')

$clang = Join-Path $compilerBuild 'bin/clang.exe'
Invoke-CMake @('-S', "$source/runtimes", '-B', $headersBuild, '-G', 'Ninja',
    '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_TRY_COMPILE_CONFIGURATION=Release',
    '-DLLVM_ENABLE_RUNTIMES=libcxx',
    '-DLLVM_ENABLE_PER_TARGET_RUNTIME_DIR=OFF', '-DLIBCXX_CXX_ABI=vcruntime',
    '-DLIBCXX_INCLUDE_TESTS=OFF',
    '-DLIBCXX_INSTALL_LIBRARY=OFF', "-DCMAKE_C_COMPILER=$clang",
    "-DCMAKE_CXX_COMPILER=$clang", '-DCMAKE_CXX_COMPILER_ARG1=--driver-mode=g++',
    '-DCMAKE_C_COMPILER_TARGET=x86_64-pc-windows-msvc',
    '-DCMAKE_CXX_COMPILER_TARGET=x86_64-pc-windows-msvc',
    "-DPython3_EXECUTABLE=$pythonExecutable")
Invoke-CMake @('--build', $headersBuild, '--target', 'generate-cxx-headers')
Invoke-CMake @('--install', $headersBuild, '--component', 'cxx-headers', '--prefix', $package)

$bin = New-Item -ItemType Directory -Force (Join-Path $package 'bin')
$lib = New-Item -ItemType Directory -Force (Join-Path $package 'lib')
Copy-Item $clang, "$PSScriptRoot/safec++.cmd" $bin.FullName
Copy-Item (Join-Path $compilerBuild 'lib/clang') $lib.FullName -Recurse -Force
Copy-Item (Join-Path $source 'LICENSE.TXT') $package

$checker = Join-Path $bin.FullName 'safec++.cmd'
& $checker --version
if ($LASTEXITCODE -ne 0) { throw 'Could not start the packaged checker.' }
& $checker -fsafe-c-bounds=runtime (Join-Path $source 'clang/utils/safe-c/smoke/hello.cpp')
if ($LASTEXITCODE -ne 0) { throw 'The positive Safe C++ smoke check failed.' }
$out = & $checker (Join-Path $source 'clang/utils/safe-c/smoke/hello.cpp') 2>&1
if ($LASTEXITCODE -eq 0 -or ($out -join "`n") -notmatch 'say how indexes are checked') {
    throw "The checker did not ask for a bounds mode: $out"
}
$diagnostic = & $checker -fsafe-c-bounds=runtime (Join-Path $PSScriptRoot 'spike/bad/b01-push-back.cpp') 2>&1
if ($LASTEXITCODE -eq 0 -or ($diagnostic -join "`n") -notmatch "points into 'v', which a later call may move or free") {
    throw "The negative Safe C++ smoke check returned an unexpected result: $diagnostic"
}

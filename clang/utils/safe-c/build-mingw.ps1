<#
.SYNOPSIS
Build a self-contained Safe C Windows toolchain using llvm-mingw as a
bootstrap compiler.

.EXAMPLE
powershell -NoProfile -ExecutionPolicy Bypass -File clang/utils/safe-c/build-mingw.ps1 `
  -BootstrapPrefix C:\path\to\llvm-mingw `
  -BuildRoot C:\path\to\safe-c-mingw-build
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$BootstrapPrefix,
    [Parameter(Mandatory = $true)][string]$BuildRoot,
    [string]$SourceDir = '',
    [string]$PackagePrefix = '',
    [int]$Jobs = [Environment]::ProcessorCount,
    [ValidateSet('x86_64', 'aarch64')][string]$Arch = 'x86_64',
    [switch]$Clean,
    [switch]$ConfigureOnly,
    [switch]$PackageOnly,
    [switch]$SkipSmokeTests
)

$ErrorActionPreference = 'Stop'

if ($ConfigureOnly -and $PackageOnly) {
    throw 'ConfigureOnly and PackageOnly cannot be used together.'
}
if ($PackageOnly -and $Clean) {
    throw 'PackageOnly and Clean cannot be used together.'
}

if ([string]::IsNullOrEmpty($SourceDir)) {
    $scriptDirectory = $PSScriptRoot
    if ([string]::IsNullOrEmpty($scriptDirectory)) {
        $scriptDirectory = Split-Path -Parent $MyInvocation.MyCommand.Path
    }
    $SourceDir = (Resolve-Path (Join-Path $scriptDirectory '../../..')).Path
}

function Resolve-PathFull([string]$Path) {
    if ([System.IO.Path]::IsPathRooted($Path)) {
        return [System.IO.Path]::GetFullPath($Path)
    }
    return [System.IO.Path]::GetFullPath((Join-Path (Get-Location).Path $Path))
}

function Format-Path([string]$Path) {
    return $Path.Replace('\', '/')
}

function Invoke-External([string]$FilePath, [string[]]$Arguments) {
    & $FilePath @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed ($LASTEXITCODE): $FilePath $Arguments"
    }
}

function Write-CmakeCache([string]$Path, [hashtable]$Values) {
    $lines = foreach ($key in $Values.Keys) {
        $value = ([string]$Values[$key]).Replace('"', '\"')
        'set({0} "{1}" CACHE STRING "")' -f $key, $value
    }
    Set-Content -Path $Path -Value $lines -Encoding ASCII
}

$SourceDir = Resolve-PathFull $SourceDir
$BootstrapPrefix = Resolve-PathFull $BootstrapPrefix
$BuildRoot = Resolve-PathFull $BuildRoot
if ([string]::IsNullOrEmpty($PackagePrefix)) {
    $PackagePrefix = Join-Path $BuildRoot 'package'
} else {
    $PackagePrefix = Resolve-PathFull $PackagePrefix
}

$toolPrefix = "$Arch-w64-mingw32"
$targetTriple = "$Arch-w64-windows-gnu"
$llvmTarget = 'X86'
if ($Arch -eq 'aarch64') {
    $llvmTarget = 'AArch64'
}
$builtinName = "libclang_rt.builtins-$Arch.a"

$bootstrapClang = Join-Path $BootstrapPrefix "bin/$toolPrefix-clang.exe"
$bootstrapCxx = Join-Path $BootstrapPrefix "bin/$toolPrefix-clang++.exe"
foreach ($required in @($bootstrapClang, $bootstrapCxx)) {
    if (-not (Test-Path $required)) {
        throw "Bootstrap compiler not found: $required"
    }
}
$cmake = (Get-Command cmake -ErrorAction Stop).Source
$ninja = (Get-Command ninja -ErrorAction Stop).Source

$compilerBuild = Join-Path $BuildRoot 'compiler'
$runtimeBuild = Join-Path $BuildRoot 'runtime'
$runtimeCache = Join-Path $BuildRoot 'runtime-params.cmake'
$compilerCache = Join-Path $BuildRoot 'compiler-params.cmake'
if ($PackageOnly -and -not (Test-Path $PackagePrefix)) {
    throw "PackageOnly requires an existing package: $PackagePrefix"
}

if ($Clean) {
    foreach ($path in @($PackagePrefix, $compilerBuild, $runtimeBuild)) {
        if (Test-Path $path) {
            Remove-Item -Path $path -Recurse -Force
        }
    }
}
foreach ($path in @($BuildRoot, $PackagePrefix, $compilerBuild, $runtimeBuild)) {
    New-Item -ItemType Directory -Force -Path $path | Out-Null
}

# Start with the complete llvm-mingw layout. Its host tools remain usable with
# the bootstrap DLLs; user programs will use the hardened static C++ runtime.
if (-not $PackageOnly -and -not $ConfigureOnly) {
    Copy-Item -Path (Join-Path $BootstrapPrefix '*') -Destination $PackagePrefix -Recurse -Force
}
$env:PATH = "$(Format-Path $PackagePrefix)/bin;$env:PATH"

$windowsFlags = '-D_WIN32_WINNT=0x0A00 -DNTDDI_VERSION=0x0A000010'
$runtimeFlags = "$windowsFlags -D__USE_MINGW_ANSI_STDIO=1"
$targetLib = Join-Path $PackagePrefix "$toolPrefix/lib"

# Build only static runtimes. Keeping the bootstrap shared DLLs for host tools
# avoids mixing their ABI with the hardened bounded-iterator libc++ ABI.
$runtimeValues = @{
    CMAKE_BUILD_TYPE = 'Release'
    CMAKE_INSTALL_PREFIX = (Format-Path $PackagePrefix)
    CMAKE_C_COMPILER = (Format-Path (Join-Path $PackagePrefix "bin/$toolPrefix-clang.exe"))
    CMAKE_CXX_COMPILER = (Format-Path (Join-Path $PackagePrefix "bin/$toolPrefix-clang++.exe"))
    CMAKE_ASM_COMPILER = (Format-Path (Join-Path $PackagePrefix "bin/$toolPrefix-clang.exe"))
    CMAKE_C_COMPILER_WORKS = 'TRUE'
    CMAKE_CXX_COMPILER_WORKS = 'TRUE'
    CMAKE_RC_COMPILER = (Format-Path (Join-Path $PackagePrefix "bin/$toolPrefix-windres.exe"))
    CMAKE_AR = (Format-Path (Join-Path $PackagePrefix 'bin/llvm-ar.exe'))
    CMAKE_RANLIB = (Format-Path (Join-Path $PackagePrefix 'bin/llvm-ranlib.exe'))
    CMAKE_C_FLAGS = $runtimeFlags
    CMAKE_CXX_FLAGS = $runtimeFlags
    CMAKE_ASM_FLAGS = $runtimeFlags
    LLVM_ENABLE_PROJECTS = ''
    LLVM_ENABLE_RUNTIMES = 'libunwind;libcxxabi;libcxx'
    LLVM_INCLUDE_TOOLS = 'ON'
    LLVM_INCLUDE_TESTS = 'OFF'
    LLVM_TARGETS_TO_BUILD = $llvmTarget
    LIBUNWIND_INCLUDE_TESTS = 'OFF'
    LIBCXXABI_INCLUDE_TESTS = 'OFF'
    LIBCXX_INCLUDE_TESTS = 'OFF'
    LIBUNWIND_USE_COMPILER_RT = 'ON'
    LIBUNWIND_ENABLE_SHARED = 'OFF'
    LIBUNWIND_ENABLE_STATIC = 'ON'
    LIBCXX_USE_COMPILER_RT = 'ON'
    LIBCXX_ENABLE_SHARED = 'OFF'
    LIBCXX_ENABLE_STATIC = 'ON'
    LIBCXX_ENABLE_STATIC_ABI_LIBRARY = 'ON'
    LIBCXX_CXX_ABI = 'libcxxabi'
    LIBCXX_LIBDIR_SUFFIX = ''
    LIBCXX_INSTALL_MODULES = 'ON'
    LIBCXX_INSTALL_MODULES_DIR = (Format-Path (Join-Path $PackagePrefix 'share/libc++/v1'))
    LIBCXX_ENABLE_ABI_LINKER_SCRIPT = 'OFF'
    LIBCXXABI_USE_COMPILER_RT = 'ON'
    LIBCXXABI_USE_LLVM_UNWINDER = 'ON'
    LIBCXXABI_ENABLE_SHARED = 'OFF'
    LIBCXXABI_ENABLE_STATIC_UNWINDER = 'ON'
    LIBCXXABI_STATICALLY_LINK_UNWINDER_IN_STATIC_LIBRARY = 'ON'
    LIBCXXABI_LIBDIR_SUFFIX = ''
    LIBCXX_HARDENING_MODE = 'fast'
    LIBCXX_ASSERTION_HANDLER_FILE = (Format-Path (Join-Path $SourceDir 'clang/utils/safe-c/cmake/safe-c-assertion-handler'))
    LIBCXX_ABI_DEFINES = '_LIBCPP_ABI_BOUNDED_ITERATORS;_LIBCPP_ABI_BOUNDED_ITERATORS_IN_STRING;_LIBCPP_ABI_BOUNDED_ITERATORS_IN_VECTOR;_LIBCPP_ABI_BOUNDED_ITERATORS_IN_STD_ARRAY;_LIBCPP_ABI_BOUNDED_ITERATORS_IN_OPTIONAL'
}
Write-CmakeCache $runtimeCache $runtimeValues

# The compiler itself uses the bootstrap C++ runtime. It only needs to parse
# the hardened headers; user programs link the hardened static runtime below.
$compilerValues = @{
    CMAKE_BUILD_TYPE = 'Release'
    CMAKE_C_COMPILER = (Format-Path $bootstrapClang)
    CMAKE_CXX_COMPILER = (Format-Path $bootstrapCxx)
    CMAKE_C_COMPILER_WORKS = 'TRUE'
    CMAKE_CXX_COMPILER_WORKS = 'TRUE'
    CMAKE_RC_COMPILER = (Format-Path (Join-Path $BootstrapPrefix "bin/$toolPrefix-windres.exe"))
    CMAKE_AR = (Format-Path (Join-Path $BootstrapPrefix 'bin/llvm-ar.exe'))
    CMAKE_RANLIB = (Format-Path (Join-Path $BootstrapPrefix 'bin/llvm-ranlib.exe'))
    CMAKE_C_FLAGS = $windowsFlags
    CMAKE_CXX_FLAGS = $windowsFlags
    LLVM_ENABLE_ASSERTIONS = 'ON'
    LLVM_ENABLE_PROJECTS = 'clang'
    CLANG_ENABLE_CIR = 'ON'
    LLVM_TARGETS_TO_BUILD = $llvmTarget
    LLVM_INCLUDE_TESTS = 'OFF'
    CLANG_INCLUDE_TESTS = 'OFF'
    LLVM_INCLUDE_EXAMPLES = 'OFF'
    LLVM_INCLUDE_BENCHMARKS = 'OFF'
}
Write-CmakeCache $compilerCache $compilerValues

if ($ConfigureOnly) {
    Write-Host "CMake initial-cache files written to $BuildRoot"
    return
}

if (-not $PackageOnly) {
    Invoke-External $cmake @('-G', 'Ninja', '-C', (Format-Path $runtimeCache),
        '-S', (Format-Path (Join-Path $SourceDir 'llvm')), '-B', (Format-Path $runtimeBuild),
        '-DLLVM_ENABLE_PROJECTS=')
    Invoke-External $ninja @('-C', (Format-Path $runtimeBuild), 'runtimes', '-j', [string]$Jobs)
    Invoke-External $ninja @('-C', (Format-Path $runtimeBuild), 'install-runtimes', '-j', [string]$Jobs)

    Invoke-External $cmake @('-G', 'Ninja', '-C', (Format-Path $compilerCache),
        '-S', (Format-Path (Join-Path $SourceDir 'llvm')), '-B', (Format-Path $compilerBuild))
    Invoke-External $ninja @('-C', (Format-Path $compilerBuild), 'clang', '-j', [string]$Jobs)
}

# libc++ installs in the prefix lib directory with this configuration. Also
# populate llvm-mingw's target-specific lib directory, which is searched first.
New-Item -ItemType Directory -Force -Path $targetLib | Out-Null
foreach ($name in @('libc++.a', 'libc++abi.a', 'libc++experimental.a', 'libunwind.a')) {
    $source = Join-Path $PackagePrefix "lib/$name"
    if (Test-Path $source) {
        Copy-Item -Path $source -Destination $targetLib -Force
    }
}
if (-not (Test-Path (Join-Path $targetLib 'libc++.a'))) {
    throw 'The hardened static libc++ was not installed.'
}

# Do not let the linker select the bootstrap shared C++ import libraries.
foreach ($directory in @((Join-Path $PackagePrefix 'lib'), $targetLib)) {
    foreach ($name in @('libc++.dll.a', 'libunwind.dll.a')) {
        $path = Join-Path $directory $name
        if (Test-Path $path) {
            Remove-Item -Path $path -Force
        }
    }
}

# llvm-mingw uses a small driver wrapper and a versioned backend. Replace the
# backend so both clang.exe and the target-prefixed wrappers use Safe C.
$safeClang = Join-Path $compilerBuild 'bin/clang.exe'
$backend = Get-ChildItem -Path (Join-Path $PackagePrefix 'bin') -File |
    Where-Object { $_.Name -match '^clang-[0-9]+\.exe$' } | Select-Object -First 1
if ($null -ne $backend) {
    Copy-Item -Path $safeClang -Destination $backend.FullName -Force
} else {
    Copy-Item -Path $safeClang -Destination (Join-Path $PackagePrefix 'bin/clang.exe') -Force
    Copy-Item -Path $safeClang -Destination (Join-Path $PackagePrefix 'bin/clang++.exe') -Force
}

# Install the Safe C resource headers and retain the bootstrap builtins under
# the resource layout expected by the newly built compiler.
$safeResource = Join-Path $compilerBuild 'lib/clang'
$packageResource = Join-Path $PackagePrefix 'lib/clang'
if (Test-Path $safeResource) {
    New-Item -ItemType Directory -Force -Path $packageResource | Out-Null
    Get-ChildItem -Path $safeResource -Directory | ForEach-Object {
        Copy-Item -Path $_.FullName -Destination $packageResource -Recurse -Force
    }
}
$bootstrapResource = & $bootstrapClang '--print-resource-dir'
if ($LASTEXITCODE -ne 0) {
    throw 'Could not query the bootstrap resource directory.'
}
$builtin = Get-ChildItem -Path $bootstrapResource -Recurse -Filter $builtinName |
    Where-Object { $_.FullName -match 'lib[\\/]windows[\\/]' } |
    Select-Object -First 1
if ($null -eq $builtin) {
    throw "No $Arch compiler-rt builtins found below $bootstrapResource"
}
$resourceDir = Get-ChildItem -Path $packageResource -Directory |
    Where-Object { $_.Name -match '^[0-9]+' } | Sort-Object Name -Descending | Select-Object -First 1
if ($null -eq $resourceDir) {
    throw 'The Safe C resource directory was not installed.'
}
$builtinDir = Join-Path $resourceDir.FullName "lib/$targetTriple"
New-Item -ItemType Directory -Force -Path $builtinDir | Out-Null
Copy-Item -Path $builtin.FullName -Destination (Join-Path $builtinDir 'libclang_rt.builtins.a') -Force
Copy-Item -Path $builtin.FullName -Destination (Join-Path $builtinDir $builtinName) -Force

$share = Join-Path $PackagePrefix 'share'
New-Item -ItemType Directory -Force -Path $share | Out-Null
foreach ($name in @('safe-c-std', 'safe-cxx-std', 'safe-c-types')) {
    Copy-Item -Path (Join-Path $SourceDir $name) -Destination $share -Recurse -Force
}
Copy-Item -Path (Join-Path $SourceDir 'LICENSE.TXT') -Destination $PackagePrefix -Force

$safeccCommand = @'
@echo off
setlocal
set "SAFEC_ROOT=%~dp0.."
set "args=%*"
echo(%args% | findstr /C:"-fsyntax-only" >nul
if not errorlevel 1 (
  echo(%args% | findstr /C:"-fsafe-c-bounds=" >nul
  if errorlevel 1 (
    echo safecc: error: with -fsyntax-only, add -fsafe-c-bounds=proven or -fsafe-c-bounds=runtime
    exit /b 2
  )
)
"%~dp0clang.exe" -fsafe-c -iquote "%SAFEC_ROOT%\share\safe-c-std" -I "%SAFEC_ROOT%\share\safe-c-types" %*
'@
$safecxxCommand = @'
@echo off
setlocal
set "SAFEC_ROOT=%~dp0.."
set "args=%*"
echo(%args% | findstr /C:"-fsyntax-only" >nul
if not errorlevel 1 (
  echo(%args% | findstr /C:"-fsafe-c-bounds=" >nul
  if errorlevel 1 (
    echo safec++: error: with -fsyntax-only, add -fsafe-c-bounds=proven or -fsafe-c-bounds=runtime
    exit /b 2
  )
)
"%~dp0clang++.exe" -fsafe-cxx -std=c++20 -stdlib=libc++ -isystem "%SAFEC_ROOT%\share\safe-cxx-std" %*
'@
Set-Content -Path (Join-Path $PackagePrefix 'bin/safecc.cmd') -Value $safeccCommand -Encoding ASCII
Set-Content -Path (Join-Path $PackagePrefix 'bin/safec++.cmd') -Value $safecxxCommand -Encoding ASCII

if (-not $SkipSmokeTests) {
    $smoke = Join-Path $BuildRoot 'smoke'
    New-Item -ItemType Directory -Force -Path $smoke | Out-Null
    $cSource = Join-Path $smoke 'safe.c'
    $cxxSource = Join-Path $smoke 'safe.cpp'
    $cExe = Join-Path $smoke 'safe-c.exe'
    $cxxExe = Join-Path $smoke 'safe-cxx.exe'
    Set-Content -Path $cSource -Encoding ASCII -Value 'int main(void) { return 0; }'
    Set-Content -Path $cxxSource -Encoding ASCII -Value '#include <vector>
int main() { std::vector<int> v = {1, 2, 3}; return v[1] == 2 ? 0 : 1; }'
    Invoke-External (Join-Path $PackagePrefix 'bin/safecc.cmd') @($cSource, '-o', $cExe)
    Invoke-External $cExe @()
    Invoke-External (Join-Path $PackagePrefix 'bin/safec++.cmd') @($cxxSource, '-o', $cxxExe)
    Invoke-External $cxxExe @()

    $assertSource = Join-Path $smoke 'assert.cpp'
    $assertExe = Join-Path $smoke 'assert.exe'
    Set-Content -Path $assertSource -Encoding ASCII -Value '#include <vector>
#include <stdio.h>
int main() {
  std::vector<int> v = {10, 20, 30};
  int x = v[5];
  printf("%d\n", x);
  return 0;
}'
    Invoke-External (Join-Path $PackagePrefix 'bin/safec++.cmd') @($assertSource, '-o', $assertExe)
    $previousErrorActionPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        $assertOutput = & $assertExe 2>&1
        $assertStatus = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $previousErrorActionPreference
    }
    $assertText = ($assertOutput | ForEach-Object {
        if ($_ -is [System.Management.Automation.ErrorRecord]) {
            $_.Exception.Message
        } else {
            [string]$_
        }
    }) -join "`n"
    if ($assertStatus -eq 0) {
        throw 'The out-of-bounds smoke test did not terminate.'
    }
    if ($assertText -notmatch 'Hardening assertion') {
        throw "The out-of-bounds smoke test did not print its assertion diagnostic: $assertText"
    }
}

Write-Host "Safe C MinGW package: $PackagePrefix"

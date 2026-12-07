@echo off
setlocal
set "bin=%~dp0"
if not exist "%bin%clang.exe" (
    >&2 echo safec++: clang.exe is missing from the package bin directory.
    exit /b 2
)
if not exist "%bin%..\include\c++\v1\__config_site" (
    >&2 echo safec++: libc++ headers are missing from the package include directory.
    exit /b 2
)
"%bin%clang.exe" --driver-mode=g++ --target=x86_64-pc-windows-msvc -fsafe-cxx -std=c++20 -fsyntax-only -nostdinc++ -isystem "%bin%..\include\c++\v1" %*
exit /b %errorlevel%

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
rem This package only checks, so no run-time check exists: the choice is explicit, as in safec++.
rem The version and the help don't check a file, so they don't need the choice.
if "%~1"=="--version" goto run
if "%~1"=="--help" goto run
echo(%* | findstr /C:"-fsafe-c-bounds" >nul
if errorlevel 1 (
    >&2 echo safec++: error: say how indexes are checked. Add one of:
    >&2 echo   -fsafe-c-bounds=proven    an index that can't be proven in bounds is an error; use this if you build with another compiler
    >&2 echo   -fsafe-c-bounds=runtime   indexes are left to the run-time checks, which only a program built with safec++ has
    exit /b 2
)
:run
"%bin%clang.exe" --driver-mode=g++ --target=x86_64-pc-windows-msvc -fsafe-cxx -std=c++20 -fsyntax-only -nostdinc++ -isystem "%bin%..\include\c++\v1" %*
exit /b %errorlevel%

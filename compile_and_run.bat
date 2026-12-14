@echo off
cd /d "%~dp0"

if "%~1"=="" goto usage

gcc src\compiler.c -o src\compiler.exe
if errorlevel 1 goto failed

src\compiler.exe "%~1"
if errorlevel 1 goto failed

gcc out.s -o out.exe
if errorlevel 1 goto failed

out.exe
set RESULT=%errorlevel%
echo.
echo Program exit code: %RESULT%
pause
exit /b 0

:usage
echo Drag a .c file onto this file to compile and run it.
pause
exit /b 1

:failed
echo.
echo Something went wrong. Read the message above.
pause
exit /b 1
@echo off
cd /d "%~dp0"

if "%~1"=="" goto ask
set SOURCE=%~1
goto build

:ask
set /p SOURCE=Type the path of a .c file (for example tests\nested_call.c): 
if "%SOURCE%"=="" goto ask

:build
gcc src\compiler.c -o src\compiler.exe
if errorlevel 1 goto failed

src\compiler.exe "%SOURCE%"
if errorlevel 1 goto failed

gcc out.s -o out.exe
if errorlevel 1 goto failed

out.exe
set RESULT=%errorlevel%
echo.
echo Program exit code: %RESULT%
pause
exit /b 0

:failed
echo.
echo Something went wrong. Read the message above.
pause
exit /b 1
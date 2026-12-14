# C Compiler in C

A small C compiler for 64-bit Windows, written in C. It reads a `.c` file, writes x64 assembly to `out.s`, and uses GCC to build a program you can run.

## Requirements

- Windows 10 or 11
- GCC (installed in Step 1)

## Step 1: Install GCC (one time)

Open Command Prompt and run:

```
winget install -e --id BrechtSanders.WinLibs.POSIX.UCRT
```

Close Command Prompt, open a new one, and run:

```
gcc --version
```

If it prints a version number, you're done. If it says `'gcc' is not recognized`, add the folder that contains `gcc.exe` to your PATH. Press Start, search for "environment variables", choose **Edit the environment variables for your account**, select **Path**, click **Edit**, then **New**, and paste the folder path.

## Step 2: Run the tests

Double-click `run_tests.bat`. You should see nine PASS lines and `Passed: 9   Failed: 0`.

## Step 3: Compile and run your own program

Double-click compile_and_run.bat, type the path of a .c file (for example tests\nested_call.c), and press Enter. The compiler writes out.s, GCC builds out.exe, the program runs, and its exit code is shown at the end. The value that main returns becomes the exit code.

## Supported C

- `int` variables, with or without an initial value
- `+`, `-`, `*`, `/` with normal precedence, and unary `-`
- `==`, `!=`, `<`, `>`, `<=`, `>=`
- `if` / `else`, `while`, and `{ }` blocks
- Functions with `int` parameters, called with any number of arguments

## Not supported yet

- Types other than `int`
- `printf`, strings, arrays, and pointers
- Global variables

## Files

- `src/compiler.c`: the compiler
- `tests/`: test programs and `expected.txt`, which lists each test and its expected exit code
- `run_tests.ps1`: builds the compiler and runs every test
- `run_tests.bat`: double-click wrapper for `run_tests.ps1`
- `compile_and_run.bat`: compiles and runs one file
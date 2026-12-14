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

Double-click `run_tests.bat`. You should see ten PASS lines and `Passed: 10   Failed: 0`.

## Step 3: Compile and run your own program

Double-click `compile_and_run.bat`, type the path of a `.c` file (for example `tests\nested_call.c`), and press Enter. The compiler writes `out.s`, GCC builds `out.exe`, the program runs, and its exit code is shown at the end. The value that `main` returns becomes the exit code.

If the compiler finds a problem, it prints the line number, for example `Line 3: unexpected ;`.

## Supported C

- `int` variables, with or without an initial value
- `+`, `-`, `*`, `/`, `%` with normal precedence, and unary `-`
- `==`, `!=`, `<`, `>`, `<=`, `>=`
- `if` / `else`, `while`, and `{ }` blocks. Variables declared inside a block are removed at its closing brace.
- Functions with `int` parameters and any number of arguments

## Not supported yet

- Types other than `int`
- `printf`, strings, arrays, and pointers
- Global variables
- `for`, `break`, `continue`, and `switch`
- `!`, `&&`, and `||`
- Comments

## Known limits

- A source file can be up to 9,999 characters long.
- A variable name or number can be up to 31 characters long.
- At most 64 variables (including parameters) can be in scope at one time.
- Division or `%` by zero crashes the compiled program.
- The compiler only targets 64-bit Windows and needs GCC.

## Files

- `src/compiler.c`: the compiler
- `tests/`: test programs and `expected.txt`, which lists each test and its expected exit code. `line_error.c` is not in `expected.txt`. It's an example of an error message.
- `run_tests.ps1`: builds the compiler and runs every test
- `run_tests.bat`: double-click wrapper for `run_tests.ps1`
- `compile_and_run.bat`: compiles and runs one file
- `.gitignore`: stops build outputs such as `.exe` and `out.s` from being saved to Git

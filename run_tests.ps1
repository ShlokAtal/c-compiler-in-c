gcc src\compiler.c -o src\compiler.exe
if ($LASTEXITCODE -ne 0)
{
    Write-Host "Could not build the compiler"
    exit 1
}

$passed = 0
$failed = 0
$lines = Get-Content tests\expected.txt

foreach ($line in $lines)
{
    $parts = $line -split " "
    $name = $parts[0]
    $expected = [int]$parts[1]

    Remove-Item out.s -ErrorAction SilentlyContinue
    Remove-Item out.exe -ErrorAction SilentlyContinue

    & .\src\compiler.exe "tests\$name.c"
    if ($LASTEXITCODE -ne 0)
    {
        Write-Host "FAIL  $name (compiler error)"
        $failed = $failed + 1
        continue
    }

    gcc out.s -o out.exe
    & .\out.exe
    $actual = $LASTEXITCODE

    if ($actual -eq $expected)
    {
        Write-Host "PASS  $name (exit code $actual)"
        $passed = $passed + 1
    }
    else
    {
        Write-Host "FAIL  $name (expected $expected, got $actual)"
        $failed = $failed + 1
    }
}

Write-Host "Passed: $passed   Failed: $failed"
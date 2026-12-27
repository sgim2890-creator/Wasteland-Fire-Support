$ErrorActionPreference = "Stop"
Push-Location (Join-Path $PSScriptRoot "..")
try {
    ctest --test-dir build -C Release --output-on-failure
    if ($LASTEXITCODE) { throw "Native checks failed" }
    foreach ($test in Get-ChildItem -Filter "*test.cjs") {
        node $test.FullName
        if ($LASTEXITCODE) { throw $test.Name }
    }
} finally { Pop-Location }

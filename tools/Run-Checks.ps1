# Keep the original verification entry point and run the current fixtures.
[CmdletBinding()]
param([string]$BuildDir = "build")
$ErrorActionPreference = "Stop"
ctest --test-dir $BuildDir -C Release --output-on-failure
if ($LASTEXITCODE) { exit $LASTEXITCODE }

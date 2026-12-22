# Run the original checks.exe in a private test directory, without shipping audio.
[CmdletBinding()]
param([string]$BuildDir = "build")
$ErrorActionPreference = "Stop"
$release = (Resolve-Path -LiteralPath (Join-Path $BuildDir 'Release')).Path
$exe = (Resolve-Path -LiteralPath (Join-Path $release 'checks.exe')).Path
$dll = (Resolve-Path -LiteralPath (Join-Path $release 'WastelandFireSupport.dll')).Path
$work = Join-Path $release ("fixture-" + [guid]::NewGuid().ToString('N'))
$audio = Join-Path $work 'sound'
[void][IO.Directory]::CreateDirectory($audio)
$frames = @{ Request=115872; Received=117008; Coordinates=109056; Approved=77248 }
foreach ($key in $frames.Keys) {
    $path = Join-Path $audio ($key + '.wav')
    $size = [int]($frames[$key] * 2)
    $w = [IO.BinaryWriter]::new([IO.File]::Open($path,[IO.FileMode]::CreateNew))
    try {
        $w.Write([Text.Encoding]::ASCII.GetBytes('RIFF'))
        $w.Write([int](36 + $size))
        $w.Write([Text.Encoding]::ASCII.GetBytes('WAVEfmt '))
        $w.Write([int]16)
        $w.Write([int16]1)
        $w.Write([int16]1)
        $w.Write([int]44100)
        $w.Write([int]88200)
        $w.Write([int16]2)
        $w.Write([int16]16)
        $w.Write([Text.Encoding]::ASCII.GetBytes('data'))
        $w.Write($size)
        $w.Write([byte[]]::new($size))
    } finally { $w.Dispose() }
}
Push-Location -LiteralPath $work
try {
    & $exe $dll
    if ($LASTEXITCODE -ne 0) { throw "checks.exe failed ($LASTEXITCODE)" }
} finally {
    Pop-Location
    foreach ($key in $frames.Keys) {
        [IO.File]::Delete((Join-Path $audio ($key + '.wav')))
    }
    [IO.Directory]::Delete($audio)
    [IO.Directory]::Delete($work)
}

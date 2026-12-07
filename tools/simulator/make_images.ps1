param([string]$OutputDirectory = "")
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
if (!$OutputDirectory) { $OutputDirectory = Join-Path $projectRoot 'docs/images' }
$buildDirectory = Join-Path $PSScriptRoot 'build'
cmake -S $PSScriptRoot -B $buildDirectory
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
cmake --build $buildDirectory --config Release
if ($LASTEXITCODE -ne 0) { throw 'Simulator build failed.' }
& (Join-Path $buildDirectory 'Release/globe_sim.exe') $OutputDirectory
if ($LASTEXITCODE -ne 0) { throw 'Simulator failed.' }
if (Get-Command magick -ErrorAction SilentlyContinue) {
    Get-ChildItem -LiteralPath $OutputDirectory -Filter '*.gif' | ForEach-Object {
        magick $_.FullName -layers Optimize $_.FullName
        if ($LASTEXITCODE -ne 0) { throw 'GIF optimization failed.' }
    }
    Get-ChildItem -LiteralPath $OutputDirectory -Filter '*.png' | ForEach-Object {
        magick $_.FullName -define png:compression-level=9 $_.FullName
        if ($LASTEXITCODE -ne 0) { throw 'PNG optimization failed.' }
    }
}

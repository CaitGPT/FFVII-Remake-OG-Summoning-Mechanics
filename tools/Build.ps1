# Builds the DLL and runs the offline tests; the patterns are checked against the executables named in build-config.local.json.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$config = Get-Content -LiteralPath "$PSScriptRoot\build-config.local.json" -Raw | ConvertFrom-Json
& $config.cmake -S $root -B "$root\build\native" -G 'Visual Studio 17 2022' -A x64 | Out-Host
if ($LASTEXITCODE) { throw 'configure failed' }
& $config.cmake --build "$root\build\native" --config Release -- /m:2 /nodeReuse:false /v:minimal | Out-Host
if ($LASTEXITCODE) { throw 'build failed' }
$exes = @($config.remakeExes | Where-Object { Test-Path -LiteralPath $_ })
Push-Location $root; & "$root\build\native\Release\ogsm_test.exe" @exes; Pop-Location
if ($LASTEXITCODE) { throw 'tests failed' }
Get-FileHash "$root\build\native\Release\OGSummoningMechanics.dll" | Select-Object -ExpandProperty Hash

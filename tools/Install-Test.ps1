param([Parameter(Mandatory)][string]$GameRoot, [switch]$Uninstall)
# Puts the test build into a Remake copy that has UE4SS, or takes it out. Only ue4ss\Mods\OGSummoningMechanics is touched;
# its log is copied to build\logs first. Refuses while the game runs.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$mods = Join-Path $GameRoot 'End\Binaries\Win64\ue4ss\Mods'
if (-not (Test-Path -LiteralPath $mods)) { throw "No UE4SS in $GameRoot" }
if (Get-Process -Name 'ff7remake_' -ErrorAction SilentlyContinue) { throw 'Remake is running: close it first' }
$to = Join-Path $mods 'OGSummoningMechanics'
if (Test-Path -LiteralPath $to) {
    $log = Join-Path $to 'Scripts\OGSummoningMechanics.log'
    if (Test-Path -LiteralPath $log) {
        New-Item -ItemType Directory -Force "$root\build\logs" | Out-Null
        Copy-Item -LiteralPath $log "$root\build\logs\$(Get-Date -Format yyyyMMdd-HHmmss).log"
    }
    Remove-Item -LiteralPath $to -Recurse -Force
}
if ($Uninstall) { "removed $to"; return }
Copy-Item -LiteralPath "$root\package\End\Binaries\Win64\ue4ss\Mods\OGSummoningMechanics" -Destination $mods -Recurse
Copy-Item -LiteralPath "$root\build\native\Release\OGSummoningMechanics.dll" -Destination "$to\Scripts"
Get-ChildItem -LiteralPath $to -Recurse -File | ForEach-Object { "$($_.FullName.Substring($to.Length + 1)) $((Get-FileHash -LiteralPath $_.FullName).Hash.Substring(0, 16))" }

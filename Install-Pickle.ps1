$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot 'Pickle.vst3'
$dest = Join-Path $env:CommonProgramFiles 'VST3\Pickle.vst3'
if (-not (Test-Path -LiteralPath $source)) { throw 'Pickle.vst3 is missing. Extract the complete ZIP before running this installer.' }
try {
    New-Item -ItemType Directory -Path (Split-Path -Parent $dest) -Force | Out-Null
    Copy-Item -LiteralPath $source -Destination $dest -Recurse -Force
    Write-Host 'Pickle is installed. Rescan plugins in FL Studio if it is not listed yet.'
} catch {
    Write-Error 'Windows did not allow the install. Right-click Install Pickle.bat and choose Run as administrator.'
    throw
}

# Packs the DLL as System\Autorun\CinematicPaths.dll inside CinematicPaths.vdf
param([string]$Dll, [string]$BuildDirectory)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force -Path "$BuildDirectory/vdf/System/Autorun" | Out-Null
Copy-Item $Dll "$BuildDirectory/vdf/System/Autorun/"
Copy-Item "$PSScriptRoot/plugin.vs" $BuildDirectory
Remove-Item "$BuildDirectory/CinematicPaths.vdf" -ErrorAction SilentlyContinue
Start-Process -FilePath "$PSScriptRoot/GothicVDFS.exe" -ArgumentList '/B', 'plugin.vs' -WorkingDirectory $BuildDirectory -Wait
if (-not (Test-Path "$BuildDirectory/CinematicPaths.vdf")) { throw 'CinematicPaths.vdf was not created' }

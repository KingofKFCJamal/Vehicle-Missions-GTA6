$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$mods=Join-Path $env:LOCALAPPDATA 'AmericasLauncher\sources\vodka-rdna\target\release\mods'
$dest=Join-Path $mods 'VehicleMissions.asi'
$src='build/Release/VehicleMissions.asi'
if(!(Test-Path (Join-Path $mods 'ViceHook.dll'))){throw "AmericasLauncher ViceHook missing in $mods"}
& ./build.ps1
$hash=(Get-FileHash $src).Hash
if((Test-Path $dest) -and (Get-FileHash $dest).Hash -ne $hash){
    $backup="build/VehicleMissions-Americas-$(Get-Date -Format yyyyMMdd-HHmmssfff).bak"
    Copy-Item -LiteralPath $dest -Destination $backup
    if((Get-FileHash $backup).Hash -ne (Get-FileHash $dest).Hash){throw 'Backup mismatch'}
}
if(!(Test-Path $dest) -or (Get-FileHash $dest).Hash -ne $hash){Copy-Item $src $dest -Force}
if((Get-FileHash $dest).Hash -ne $hash){throw 'Deployment mismatch'}
Write-Output "Verified $dest"

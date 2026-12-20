$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$cmake=(Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
if(!$cmake){
    $vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
    $cmake=& $vswhere -latest -products '*' -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' | Select-Object -First 1
}
if(!$cmake){throw 'Install CMake or Visual Studio CMake tools'}
& $cmake -S . -B build -A x64
if($LASTEXITCODE){throw 'Configure failed'}
& $cmake --build build --config Release
if($LASTEXITCODE){throw 'Build failed'}
& ./build/Release/checks.exe
if($LASTEXITCODE){throw 'Checks failed'}

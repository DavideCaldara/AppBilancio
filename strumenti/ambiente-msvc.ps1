# Attiva nella sessione PowerShell corrente l'ambiente MSVC x64 (VS 2026, toolset v145)
# e aggiunge al PATH le DLL di Qt 6.12.0 msvc2022_64, per configurare, compilare e
# avviare la build desktop da riga di comando.
# Uso:  . .\strumenti\ambiente-msvc.ps1

$vs = 'C:\Program Files\Microsoft Visual Studio\18\Community'
$qt = 'C:\Qt\6.12.0\msvc2022_64'

$env:PATH = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer;$env:PATH"   # vswhere.exe
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
$cartellaCorrente = Get-Location
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64 -vcvars_ver=14.52' | Out-Null
Set-Location $cartellaCorrente

$env:PATH = "C:\Qt\Tools\CMake_64\bin;$qt\bin;$env:PATH"
Write-Host "Ambiente MSVC 14.52 x64 e Qt 6.12.0 attivo." -ForegroundColor Green

# Attiva nella sessione PowerShell corrente l'ambiente MSVC x64 e aggiunge al PATH
# Qt 6.12.0 msvc2022_64, il suo CMake e Ninja, per configurare, compilare e avviare
# l'app da riga di comando.
# Uso:  . .\strumenti\ambiente-msvc.ps1
#
# Visual Studio si trova da solo: si usa l'edizione più recente installata con gli
# strumenti C++. Se Qt non è in C:\Qt, su quel PC imposta una volta la variabile
# d'ambiente utente BILANCIO_QT con la cartella di Qt (per esempio D:\Qt).

$radiceQt = if ($env:BILANCIO_QT) { $env:BILANCIO_QT } else { 'C:\Qt' }
$qt = Join-Path $radiceQt '6.12.0\msvc2022_64'
if (-not (Test-Path "$qt\bin")) {
    Write-Host "Qt 6.12.0 (msvc2022_64) non trovato in $qt. Se Qt è altrove imposta BILANCIO_QT." -ForegroundColor Red
    return
}

$installatore = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer"
$vs = if (Test-Path "$installatore\vswhere.exe") {
    & "$installatore\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
}
if (-not $vs) {
    Write-Host "Visual Studio con gli strumenti C++ (MSVC x64) non trovato." -ForegroundColor Red
    return
}

$env:PATH = "$installatore;$env:PATH"   # vswhere.exe
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
$cartellaCorrente = Get-Location
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
Set-Location $cartellaCorrente

$ninja = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja'
$env:PATH = "$radiceQt\Tools\CMake_64\bin;$radiceQt\Tools\QtCreator\bin\jom;$qt\bin;$ninja;$env:PATH"
Write-Host "Ambiente MSVC $env:VCToolsVersion x64 ($vs) e Qt 6.12.0 attivo." -ForegroundColor Green

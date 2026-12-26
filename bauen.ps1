# Baut dist\multichat-obs.dll. Braucht nur Visual Studio 2022 mit C++, keine OBS- oder Qt-Pakete.
param([string]$Version = '1.2.1', [string]$Extra = '')
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * `
  -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'Visual Studio mit C++-Werkzeugen fehlt' }
New-Item -ItemType Directory -Force build, dist | Out-Null
$rc = "1 VERSIONINFO`r`nFILEVERSION $($Version -replace '\.', ','),0`r`nBEGIN`r`nBLOCK ""StringFileInfo""`r`nBEGIN`r`nBLOCK ""040904b0""`r`nBEGIN`r`nVALUE ""FileDescription"", ""MultiChat OBS Tools""`r`nVALUE ""ProductName"", ""MultiChat""`r`nVALUE ""FileVersion"", ""$Version""`r`nEND`r`nEND`r`nBLOCK ""VarFileInfo""`r`nBEGIN`r`nVALUE ""Translation"", 0x409, 1200`r`nEND`r`nEND"
Set-Content build\version.rc $rc -Encoding ascii
$cmd = "call ""$vs\VC\Auxiliary\Build\vcvars64.bat"" >nul && rc /nologo /fo build\version.res build\version.rc && " +
  "cl /nologo /std:c++17 /utf-8 /W3 /O2 /MD /EHa /LD /DUNICODE /DMULTICHAT_OBS_VERSION=\""$Version\"" $Extra src\plugin.cpp build\version.res " +
  "/Fobuild\ /Fedist\multichat-obs.dll /link winhttp.lib advapi32.lib user32.lib comctl32.lib /IMPLIB:build\x.lib"
# Eigener PATH: vcvars64.bat scheitert an Anfuehrungszeichen im PATH des Systems.
$path = "$env:SystemRoot\System32;$env:SystemRoot;${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer"
Set-Content build\bau.cmd "@echo off`r`nset ""PATH=$path""`r`n$cmd" -Encoding ascii
cmd /c build\bau.cmd
if ($LASTEXITCODE) { throw 'Bauen fehlgeschlagen' }
Copy-Item data\start.html, data\*.obt dist\
Get-FileHash dist\multichat-obs.dll

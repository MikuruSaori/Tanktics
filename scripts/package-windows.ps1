param(
 [Parameter(Mandatory=$true)][string]$Runtime,
 [Parameter(Mandatory=$true)][string]$Manifest,
 [Parameter(Mandatory=$true)][string]$Executable,
 [Parameter(Mandatory=$true)][string]$Libraries,
 [Parameter(Mandatory=$true)][string]$Licenses,
 [Parameter(Mandatory=$true)][string]$Compiler,
 [Parameter(Mandatory=$true)][string]$Output
)
$ErrorActionPreference='Stop'
$Project=Split-Path -Parent $PSScriptRoot
$Output=[IO.Path]::GetFullPath($Output)
if(Test-Path -LiteralPath $Output){throw 'Choose a new, empty package output folder.'}
$Runtime=(Resolve-Path -LiteralPath $Runtime).Path
$Index=Get-Content -LiteralPath $Manifest -Raw | ConvertFrom-Json
if($Index.schema -ne 1 -or $Index.count -ne $Index.files.Count){throw 'Invalid runtime manifest'}
$Full=Join-Path $Output 'windows-full'
$Update=Join-Path $Output 'windows-update'
$Bin=Join-Path $Full 'native-prototype/bin'
New-Item -ItemType Directory -Path $Bin,$Update -Force | Out-Null
foreach($File in $Index.files){
 $Relative=$File.path.Replace('/',[IO.Path]::DirectorySeparatorChar)
 if($Relative -match '(^|[\\/])\.\.([\\/]|$)|(^|[\\/])(saves|play-logs|crash-reports)([\\/]|$)' -or [IO.Path]::IsPathRooted($Relative)){throw 'Unsafe runtime manifest path'}
 $Source=Join-Path $Runtime $Relative
 if((Get-Item -LiteralPath $Source).Length -ne $File.bytes -or (Get-FileHash -LiteralPath $Source).Hash.ToLowerInvariant() -ne $File.sha256){throw "Runtime mismatch: $Relative"}
 $Destination=Join-Path $Full $Relative
 New-Item -ItemType Directory -Path (Split-Path -Parent $Destination) -Force | Out-Null
 Copy-Item -LiteralPath $Source -Destination $Destination
}
foreach($Folder in @($Bin,$Update)){
 Copy-Item -LiteralPath $Executable -Destination (Join-Path $Folder 'tanktics-menu.exe')
 foreach($Name in @('SDL3.dll','libc++.dll','libunwind.dll')){Copy-Item -LiteralPath (Join-Path $Libraries $Name) -Destination $Folder}
 foreach($Name in @('SDL3-LICENSE.txt','LLVM-MinGW-LICENSE.txt')){Copy-Item -LiteralPath (Join-Path $Licenses $Name) -Destination $Folder}
}
& $Compiler -std=c++17 -O2 -static -municode -mwindows (Join-Path $PSScriptRoot 'windows-portable-launcher.cpp') -o (Join-Path $Full 'Tanktics.exe') -luser32
if($LASTEXITCODE -ne 0){throw 'Portable launcher compilation failed'}
[IO.File]::WriteAllText((Join-Path $Full 'START-HERE.txt'),"Tanktics for Windows`r`n`r`nExtract the entire ZIP into a writable folder, then open Tanktics.exe.`r`nIncludes all game data, movies and music. No building or separate download is needed.`r`nRequires 64-bit Windows 10 or 11. Saves and settings stay inside this folder.`r`nKeep the native-prototype and game folders beside Tanktics.exe.`r`n")
[IO.File]::WriteAllText((Join-Path $Update 'UPDATE.txt'),"Updating Tanktics for Windows`r`n`r`nClose Tanktics and back up your existing installation first.`r`nExtract this ZIP into that installation's native-prototype/bin folder and replace matching files.`r`nKeep your existing game data and launch with your usual shortcut.`r`nThis update does not include or replace your saves or settings.`r`nNew players should download the full Tanktics-Windows.zip instead.`r`n")
Add-Type -AssemblyName System.IO.Compression.FileSystem
foreach($Pair in @(@($Full,'Tanktics-Windows.zip'),@($Update,'Tanktics-Windows-Update.zip'))){
 [IO.Compression.ZipFile]::CreateFromDirectory($Pair[0],(Join-Path $Output $Pair[1]),[IO.Compression.CompressionLevel]::Optimal,$false)
}
Get-FileHash -LiteralPath (Join-Path $Output 'Tanktics-Windows.zip'),(Join-Path $Output 'Tanktics-Windows-Update.zip') -Algorithm SHA256

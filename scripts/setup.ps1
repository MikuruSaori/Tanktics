param(
 [Parameter(Mandatory=$true)][string]$GamePath,
 [string]$MediaPack='',
 [string]$Compiler='',
 [string]$SDLRoot='',
 [switch]$PrepareOnly
)
$ErrorActionPreference='Stop'
$ProjectRoot=Split-Path -Parent $PSScriptRoot
$GamePath=(Resolve-Path -LiteralPath $GamePath).Path
if(!(Get-Command node -ErrorAction SilentlyContinue)){throw 'Install Node.js LTS, reopen PowerShell, and try again: https://nodejs.org/'}
$Deps=Join-Path $ProjectRoot 'native-prototype/deps'
New-Item -ItemType Directory -Force $Deps | Out-Null
function Fetch-Verified([string]$Url,[string]$File,[string]$Sha){
 if(!(Test-Path -LiteralPath $File)){
  Write-Host "Downloading $([IO.Path]::GetFileName($File))"
  $Pending=$File+'.pending'
  Invoke-WebRequest -UseBasicParsing -Uri $Url -OutFile $Pending
  if((Get-FileHash -LiteralPath $Pending -Algorithm SHA256).Hash -ne $Sha){throw "Download checksum mismatch: $Url"}
  Move-Item -LiteralPath $Pending -Destination $File
 }
 if((Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -ne $Sha){throw "Cached file checksum mismatch: $File"}
}
if(!$MediaPack){
 $MediaPack=Join-Path $Deps 'Tanktics-Media.zip'
 Fetch-Verified 'https://github.com/MikuruSaori/Tanktics/releases/download/media-v1/Tanktics-Media.zip' $MediaPack '81C78FBD7A065AD631FEF005AC150B0CE9DF3A7A95E16CADF150913C89B07B6C'
}else{
 $MediaPack=(Resolve-Path -LiteralPath $MediaPack).Path
 if((Get-FileHash -LiteralPath $MediaPack -Algorithm SHA256).Hash -ne '81C78FBD7A065AD631FEF005AC150B0CE9DF3A7A95E16CADF150913C89B07B6C'){throw 'Media pack checksum mismatch'}
}
$MediaFolder=Join-Path $Deps 'media-v1'
if(!(Test-Path -LiteralPath (Join-Path $MediaFolder 'media-manifest.json'))){
 Write-Host 'Extracting movies and CD soundtrack'
 Expand-Archive -LiteralPath $MediaPack -DestinationPath $MediaFolder -Force
}
& node (Join-Path $PSScriptRoot 'prepare-owned-game.cjs') import $GamePath $MediaFolder
if($LASTEXITCODE -ne 0){throw 'Original game import failed'}
& node (Join-Path $PSScriptRoot 'prepare-owned-game.cjs') prepare
if($LASTEXITCODE -ne 0){throw 'Original-data preparation failed'}
if($PrepareOnly){Write-Host "Prepared runtime: $ProjectRoot";return}
if(!$Compiler){
 $Compiler=Join-Path $Deps 'llvm/llvm-mingw-20261006-ucrt-x86_64/bin/clang++.exe'
 if(!(Test-Path -LiteralPath $Compiler)){
  $Archive=Join-Path $Deps 'llvm-mingw-20261006-ucrt-x86_64.zip'
  Fetch-Verified 'https://github.com/mstorsjo/llvm-mingw/releases/download/20261006/llvm-mingw-20261006-ucrt-x86_64.zip' $Archive '317492C456AA27EE607A5919F1D2D38DCDC1112516A24D0BF4B00D078F52D17A'
  Expand-Archive -LiteralPath $Archive -DestinationPath (Join-Path $Deps 'llvm') -Force
 }
}
if(!$SDLRoot){
 $SDLRoot=Join-Path $Deps 'sdl/SDL3-3.4.18/x86_64-w64-mingw32'
 if(!(Test-Path -LiteralPath (Join-Path $SDLRoot 'bin/SDL3.dll'))){
  $Archive=Join-Path $Deps 'SDL3-devel-3.4.18-mingw.tar.gz'
  Fetch-Verified 'https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-devel-3.4.18-mingw.tar.gz' $Archive '049B9DD711E3FB3F8D84FEB998DFEC54A75E17CF539C4A80FF4D058D839771CF'
  $SDLFolder=Join-Path $Deps 'sdl'
  New-Item -ItemType Directory -Force $SDLFolder | Out-Null
  & tar -xzf $Archive -C $SDLFolder
  if($LASTEXITCODE -ne 0){throw 'SDL extraction failed; Windows tar is required'}
 }
}
& (Join-Path $ProjectRoot 'native-prototype/build.ps1') -Compiler $Compiler -SDLRoot $SDLRoot
if($LASTEXITCODE -ne 0){throw 'Windows build failed'}
Write-Host 'Build complete. From the project folder, run:'
Write-Host '.\native-prototype\bin\tanktics-menu.exe --lock-campaign'

param([Parameter(Mandatory=$true)][string]$Compiler,[Parameter(Mandatory=$true)][string]$SDLRoot,[string]$Python="python")
$ErrorActionPreference='Stop'
if(!(Test-Path -LiteralPath (Join-Path $PSScriptRoot 'generated-presentation.h'))){throw 'Run prepare-presentation.py with the accepted menu experiment folder before building; see docs/BUILD.md.'}
$Compiler=(Resolve-Path -LiteralPath $Compiler).Path
$SDLRoot=(Resolve-Path -LiteralPath $SDLRoot).Path
Set-Location -LiteralPath $PSScriptRoot
foreach($clip in @('inter','dmaman','intro','dragon','heli','saucer','exit')){if(!(Test-Path -LiteralPath ("../game/media-enhanced/real-esrgan-1280x960/"+$clip+".mp4"))){throw "Missing supplied enhanced movie: $clip.mp4"}}

node .\prepare-assets.cjs
if($LASTEXITCODE -ne 0){throw 'Asset preparation failed'}
node .\prepare-audio.cjs | Out-Null
if($LASTEXITCODE -ne 0){throw 'Audio preparation failed'}
node .\prepare-sound-options.cjs
if($LASTEXITCODE -ne 0){throw 'Sound Options preparation failed'}
node .\prepare-campaign-credits.cjs
if($LASTEXITCODE -ne 0){throw 'Campaign/Credits preparation failed'}
New-Item -ItemType Directory -Force -Path .\bin | Out-Null
& $Compiler '-std=c++17' '-O2' '-Wall' '-Wextra' '-mwindows' '-DTANKTICS_WORLD_LIBRARY' 'main.cpp' 'world-preview.cpp' "-I$SDLRoot\include" "-L$SDLRoot\lib" '-lSDL3' '-lmfplat' '-lmfreadwrite' '-lmfuuid' '-lole32' '-lwindowscodecs' '-luuid' '-o' 'bin\tanktics-menu.exe'
if($LASTEXITCODE -ne 0){throw 'Compilation failed'}
Copy-Item -LiteralPath "$SDLRoot\bin\SDL3.dll" -Destination .\bin\SDL3.dll
# LLVM-MinGW dynamically links these C++/exception runtimes by default.
# Use target DLLs, not host compiler DLLs (which may have another architecture).
$triple=(& $Compiler -dumpmachine).Trim()
if($LASTEXITCODE -ne 0){throw 'Cannot determine compiler target'}
if($triple -match '^x86_64-.*(mingw|windows-gnu)'){
    $toolchainRoot=Split-Path -Parent (Split-Path -Parent $Compiler)
    $runtimeDir=Join-Path $toolchainRoot 'x86_64-w64-mingw32\bin'
    foreach($runtime in @('libc++.dll','libunwind.dll')){
        $runtimePath=Join-Path $runtimeDir $runtime
        if(Test-Path -LiteralPath $runtimePath){Copy-Item -LiteralPath $runtimePath -Destination (Join-Path "$PSScriptRoot\bin" $runtime)}
    }
}
# Piping waits for GUI-subsystem executables too, preserving the actual exit code.
& .\bin\tanktics-menu.exe --self-test | Out-Host
$testExit=$LASTEXITCODE
if($testExit -ne 0){
    $hex=[BitConverter]::ToUInt32([BitConverter]::GetBytes([int]$testExit),0).ToString('X8')
    throw "Native self-test failed: exit $testExit (0x$hex). 0xC0000135 indicates a missing runtime DLL, before behavior checks execute."
}

param(
 [string]$Compiler="$PSScriptRoot\deps\llvm\llvm-mingw-20261006-ucrt-x86_64\bin\clang++.exe",
 [string]$SDLRoot="$PSScriptRoot\deps\sdl\SDL3-3.4.18\x86_64-w64-mingw32"
)
$ErrorActionPreference='Stop'
$Compiler=(Resolve-Path -LiteralPath $Compiler).Path
$SDLRoot=(Resolve-Path -LiteralPath $SDLRoot).Path
Push-Location -LiteralPath $PSScriptRoot
try {
 node .\prepare-level.cjs L:0
 if($LASTEXITCODE -ne 0){throw 'Original level preparation failed'}
 foreach($asset in @('stoneage1.bin','stoneage1-water.bin','stoneage1-scenery.bin','stoneage1-scenery-depths.bin','stoneage1-level.bin','stoneage1-meshes.bin')){
  Copy-Item -LiteralPath (Join-Path 'world-assets' $asset) -Destination (Join-Path 'bin/world-assets' $asset)
 }
 # Uses existing menu/Training caches. Never replaces an accepted executable.
 & $Compiler '-std=c++17' '-O2' '-Wall' '-Wextra' '-mwindows' '-DTANKTICS_WORLD_LIBRARY' 'main.cpp' 'world-preview.cpp' "-I$SDLRoot\include" "-L$SDLRoot\lib" '-lSDL3' '-o' 'bin\tanktics-stoneage-review.exe'
 if($LASTEXITCODE -ne 0){throw 'Review compilation failed'}
 & .\bin\tanktics-stoneage-review.exe --level-loading-test | Out-Host
 if($LASTEXITCODE -ne 0){throw 'Original level runtime checks failed'}
 Get-FileHash -LiteralPath .\bin\tanktics-stoneage-review.exe -Algorithm SHA256
} finally {Pop-Location}

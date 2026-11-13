param(
 [string]$Compiler="$PSScriptRoot\deps\llvm\llvm-mingw-20261006-ucrt-x86_64\bin\clang++.exe",
 [string]$SDLRoot="$PSScriptRoot\deps\sdl\SDL3-3.4.18\x86_64-w64-mingw32"
)
$ErrorActionPreference='Stop'
$Compiler=(Resolve-Path -LiteralPath $Compiler).Path
$SDLRoot=(Resolve-Path -LiteralPath $SDLRoot).Path
Push-Location -LiteralPath $PSScriptRoot
try {
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-future65-models.bin')){node -e "require('./prepare-source-combat.cjs').prepareFutureWeaponModels({weapon65:true})";if($LASTEXITCODE -ne 0){throw 'Original Future weapon65 animation preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-liquid-materials.bin')){node .\prepare-world.cjs --native-liquid-materials;if($LASTEXITCODE -ne 0){throw 'Original native liquid-material preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-liquid-regions.bin')){node .\prepare-world.cjs --native-liquid-regions;if($LASTEXITCODE -ne 0){throw 'Original native liquid-region preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-terrain-lookup.bin')){node .\prepare-world.cjs --native-terrain-lookup;if($LASTEXITCODE -ne 0){throw 'Original native terrain lookup preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-terrain-startup.bin')){node .\prepare-world.cjs --native-terrain-startup;if($LASTEXITCODE -ne 0){throw 'Original native terrain startup preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-overlay-frames.bin')){node .\prepare-destruction-effects.cjs --native-overlay-frames;if($LASTEXITCODE -ne 0){throw 'Original native overlay frame preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-sprite-frames.bin')){node .\prepare-destruction-effects.cjs --native-sprite-frames;if($LASTEXITCODE -ne 0){throw 'Original native sprite frame preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-sprite-pixels.bin')){node .\prepare-destruction-effects.cjs --native-sprite-pixels;if($LASTEXITCODE -ne 0){throw 'Original native sprite pixel preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-cached-sprites.bin')){node .\prepare-destruction-effects.cjs --native-cached-sprites;if($LASTEXITCODE -ne 0){throw 'Original native cached sprite preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-graphic-models.bin')){node .\prepare-destruction-effects.cjs --native-graphic-models;if($LASTEXITCODE -ne 0){throw 'Original native graphic model preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-polygon-models.bin') -or [BitConverter]::ToUInt32([IO.File]::ReadAllBytes((Join-Path (Get-Location) 'bin/world-assets/shared-native-polygon-models.bin')),4) -ne 2){node .\prepare-destruction-effects.cjs --native-polygon-models;if($LASTEXITCODE -ne 0){throw 'Original packed polygon model preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-graphic-bounds.bin')){node .\prepare-destruction-effects.cjs --native-graphic-bounds;if($LASTEXITCODE -ne 0){throw 'Original native graphic bounds preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-terrain-pixels.bin')){node .\prepare-world.cjs --native-terrain-pixels;if($LASTEXITCODE -ne 0){throw 'Original native terrain pixel preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-terrain-thresholds.bin')){node .\prepare-world.cjs --native-terrain-thresholds;if($LASTEXITCODE -ne 0){throw 'Original native terrain threshold preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-sprite-clocks.bin')){node .\prepare-destruction-effects.cjs --native-sprite-clocks;if($LASTEXITCODE -ne 0){throw 'Original native sprite clock preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-model-banks.bin')){node .\prepare-destruction-effects.cjs --native-model-banks;if($LASTEXITCODE -ne 0){throw 'Original scenario model-bank preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-model-clocks.bin')){node .\prepare-destruction-effects.cjs --native-model-clocks;if($LASTEXITCODE -ne 0){throw 'Original native model clock preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-shading.bin')){node .\prepare-native-shading.cjs;if($LASTEXITCODE -ne 0){throw 'Original native shading preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-timed-powerups.bin')){node .\prepare-destruction-effects.cjs --timed-powerups;if($LASTEXITCODE -ne 0){throw 'Original timed powerup artwork preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-powerup.bin')){node .\prepare-destruction-effects.cjs --powerup;if($LASTEXITCODE -ne 0){throw 'Original powerup ring artwork preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-damage-shade.bin')){node -e "require('./prepare-health.cjs').prepareDamageShade({quiet:true})";if($LASTEXITCODE -ne 0){throw 'Original damage shade preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-minimap-art.bin')){
  node .\prepare-minimap.cjs
  if($LASTEXITCODE -ne 0){throw 'Original shared minimap preparation failed'}
 }
 node .\prepare-world.cjs
 if($LASTEXITCODE -ne 0){throw 'World asset preparation failed'}
 node .\prepare-scenery.cjs
 if($LASTEXITCODE -ne 0){throw 'Scenery asset preparation failed'}
 node .\prepare-idle.cjs
 if($LASTEXITCODE -ne 0){throw 'Idle asset preparation failed'}
 node .\prepare-components.cjs
 if($LASTEXITCODE -ne 0){throw 'Component asset preparation failed'}
 node .\prepare-interactions.cjs
 if($LASTEXITCODE -ne 0){throw 'Interaction asset preparation failed'}
 node .\prepare-training.cjs
 if($LASTEXITCODE -ne 0){throw 'Training preparation failed'}
 node .\prepare-crane.cjs
 if($LASTEXITCODE -ne 0){throw 'Crane preparation failed'}
 node .\prepare-health.cjs
 if($LASTEXITCODE -ne 0){throw 'Health preparation failed'}
 node .\prepare-gameplay-sidebar.cjs
 if($LASTEXITCODE -ne 0){throw 'Gameplay sidebar preparation failed'}
 node .\prepare-outcomes.cjs
 if($LASTEXITCODE -ne 0){throw 'Outcome preparation failed'}
 node .\prepare-training-font.cjs
 if($LASTEXITCODE -ne 0){throw 'Training font preparation failed'}
 node .\prepare-command-markers.cjs
 if($LASTEXITCODE -ne 0){throw 'Command marker preparation failed'}
 node .\prepare-highlights.cjs
 if($LASTEXITCODE -ne 0){throw 'Highlight preparation failed'}
 node .\prepare-forcefields.cjs
 if($LASTEXITCODE -ne 0){throw 'Forcefield preparation failed'}
 node .\prepare-part-meshes.cjs
 if($LASTEXITCODE -ne 0){throw 'Part mesh preparation failed'}
 node .\prepare-contact.cjs
 if($LASTEXITCODE -ne 0){throw 'Contact preparation failed'}
 node .\prepare-world-drive.cjs
 if($LASTEXITCODE -ne 0){throw 'Driving preparation failed'}
 node .\prepare-world-audio.cjs
 if($LASTEXITCODE -ne 0){throw 'World audio preparation failed'}
 New-Item -ItemType Directory -Force -Path .\bin\world-assets | Out-Null
 Copy-Item -LiteralPath .\world-assets\shared-health.bin -Destination .\bin\world-assets\shared-health.bin
 & $Compiler '-std=c++17' '-O2' '-Wall' '-Wextra' '-mwindows' 'world-preview.cpp' "-I$SDLRoot\include" "-L$SDLRoot\lib" '-lSDL3' '-o' 'bin\tanktics-world.exe'
 if($LASTEXITCODE -ne 0){throw 'World compilation failed'}
 Copy-Item -LiteralPath .\world-assets\training1.bin -Destination .\bin\world-assets\training1.bin
 Copy-Item -LiteralPath .\world-assets\training1-water.bin -Destination .\bin\world-assets\training1-water.bin
 Copy-Item -LiteralPath .\world-assets\training1-scenery.bin -Destination .\bin\world-assets\training1-scenery.bin
 Copy-Item -LiteralPath .\world-assets\training1-scenery-state.bin -Destination .\bin\world-assets\training1-scenery-state.bin
 Copy-Item -LiteralPath .\world-assets\training1-idle-front.bin -Destination .\bin\world-assets\training1-idle-front.bin
 Copy-Item -LiteralPath .\world-assets\training1-idle-back.bin -Destination .\bin\world-assets\training1-idle-back.bin
 Copy-Item -LiteralPath .\world-assets\training1-idle-blink.bin -Destination .\bin\world-assets\training1-idle-blink.bin
 Copy-Item -LiteralPath .\world-assets\training1-components.bin -Destination .\bin\world-assets\training1-components.bin
 Copy-Item -LiteralPath .\world-assets\training1-interactions.bin -Destination .\bin\world-assets\training1-interactions.bin
 Copy-Item -LiteralPath .\world-assets\training1-triggers.bin -Destination .\bin\world-assets\training1-triggers.bin
 Copy-Item -LiteralPath .\world-assets\training1-crane.bin -Destination .\bin\world-assets\training1-crane.bin
 Copy-Item -LiteralPath .\world-assets\training1-carrier-contact.bin -Destination .\bin\world-assets\training1-carrier-contact.bin
 Copy-Item -LiteralPath .\world-assets\shared-carrier-input.bin -Destination .\bin\world-assets\shared-carrier-input.bin
 Copy-Item -LiteralPath .\world-assets\training1-carrier-spawn.bin -Destination .\bin\world-assets\training1-carrier-spawn.bin
 Copy-Item -LiteralPath .\world-assets\training1-bird-meshes.bin -Destination .\bin\world-assets\training1-bird-meshes.bin
 Copy-Item -LiteralPath .\world-assets\training1-gameplay-sidebar.bin -Destination .\bin\world-assets\training1-gameplay-sidebar.bin
 Copy-Item -LiteralPath .\world-assets\training1-gameplay-border.bin -Destination .\bin\world-assets\training1-gameplay-border.bin
 foreach ($eraPrefix in @('medieval','industrial','future')) {
  foreach ($suffix in @('gameplay-sidebar','gameplay-border','sidebar-miniature')) {
   Copy-Item -LiteralPath ('.\world-assets\'+$eraPrefix+'-'+$suffix+'.bin') -Destination ('.\bin\world-assets\'+$eraPrefix+'-'+$suffix+'.bin')
  }
 }
 Copy-Item -LiteralPath .\world-assets\training1-sidebar-miniature.bin -Destination .\bin\world-assets\training1-sidebar-miniature.bin
 Copy-Item -LiteralPath .\world-assets\training1-sidebar-health-lookup.bin -Destination .\bin\world-assets\training1-sidebar-health-lookup.bin
 Copy-Item -LiteralPath .\world-assets\training1-font.bin -Destination .\bin\world-assets\training1-font.bin
 Copy-Item -LiteralPath .\world-assets\gameplay-hud-font.bin -Destination .\bin\world-assets\gameplay-hud-font.bin
 Copy-Item -LiteralPath .\world-assets\training1-command-markers.bin -Destination .\bin\world-assets\training1-command-markers.bin
 Copy-Item -LiteralPath .\world-assets\shared-range-indicator.bin -Destination .\bin\world-assets\shared-range-indicator.bin
 Copy-Item -LiteralPath .\world-assets\shared-hover-names.bin -Destination .\bin\world-assets\shared-hover-names.bin
 Copy-Item -LiteralPath .\world-assets\shared-tank-groups.bin -Destination .\bin\world-assets\shared-tank-groups.bin
 Copy-Item -LiteralPath .\world-assets\training1-highlights.bin -Destination .\bin\world-assets\training1-highlights.bin
 Copy-Item -LiteralPath .\world-assets\training1-forcefield-mesh.bin -Destination .\bin\world-assets\training1-forcefield-mesh.bin
 Copy-Item -LiteralPath .\world-assets\training1-forcefield-shading.bin -Destination .\bin\world-assets\training1-forcefield-shading.bin
 Copy-Item -LiteralPath .\world-assets\training1-forcefield-chrome.bin -Destination .\bin\world-assets\training1-forcefield-chrome.bin
 Copy-Item -LiteralPath .\world-assets\training1-part-meshes.bin -Destination .\bin\world-assets\training1-part-meshes.bin
 Copy-Item -LiteralPath .\world-assets\training1-audio.bin -Destination .\bin\world-assets\training1-audio.bin
 Copy-Item -LiteralPath .\world-assets\training1-contact.bin -Destination .\bin\world-assets\training1-contact.bin
 node .\prepare-world.cjs --sky-coverage-all .\bin\world-assets
 if($LASTEXITCODE -ne 0){throw 'Optional sky coverage preparation failed'}
 Copy-Item -LiteralPath "$SDLRoot\bin\SDL3.dll" -Destination .\bin\SDL3.dll
 $toolchainRoot=Split-Path -Parent (Split-Path -Parent $Compiler)
 foreach($runtime in @('libc++.dll','libunwind.dll')){
  $runtimePath=Join-Path $toolchainRoot "x86_64-w64-mingw32\bin\$runtime"
  if(Test-Path -LiteralPath $runtimePath){Copy-Item -LiteralPath $runtimePath -Destination (Join-Path "$PSScriptRoot\bin" $runtime)}
 }
 & .\bin\tanktics-world.exe --self-test | Out-Host
 if($LASTEXITCODE -ne 0){throw 'World native checks failed'}
} finally {Pop-Location}

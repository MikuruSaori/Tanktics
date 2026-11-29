param(
 [switch]$PrepareAssets,
 [switch]$PrepareOnly,
 [switch]$PrepareContacts,
 [switch]$PrepareStartup,
 [string]$Python="python",
 [string]$Compiler="$PSScriptRoot\deps\llvm\llvm-mingw-20261006-ucrt-x86_64\bin\clang++.exe",
 [string]$SDLRoot="$PSScriptRoot\deps\sdl\SDL3-3.4.18\x86_64-w64-mingw32"
)
$ErrorActionPreference='Stop'
if(!$PrepareOnly){
 $Compiler=(Resolve-Path -LiteralPath $Compiler).Path
 $SDLRoot=(Resolve-Path -LiteralPath $SDLRoot).Path
}
Push-Location -LiteralPath $PSScriptRoot
try {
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
 if($PrepareStartup){
  & $Python .\prepare-startup.py
  if($LASTEXITCODE -ne 0){throw 'Startup movie preparation failed; provide Python with PyAV16.0.1 using -Python'}
 }
 if($PrepareAssets -or !(Test-Path -LiteralPath 'bin/world-assets/shared-outcomes.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/outcomes/futlose.wav')){
  node .\prepare-outcomes.cjs
  if($LASTEXITCODE -ne 0){throw 'Original mission outcome preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-tank-groups.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-range-indicator.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-hover-names.bin')){
  node .\prepare-command-markers.cjs
  if($LASTEXITCODE -ne 0){throw 'Original tank group artwork preparation failed'}
  Copy-Item -LiteralPath 'world-assets/shared-tank-groups.bin' -Destination 'bin/world-assets/shared-tank-groups.bin' -Force
  Copy-Item -LiteralPath 'world-assets/shared-range-indicator.bin' -Destination 'bin/world-assets/shared-range-indicator.bin' -Force
  Copy-Item -LiteralPath 'world-assets/shared-hover-names.bin' -Destination 'bin/world-assets/shared-hover-names.bin' -Force
 }
 $training2Companions=@('.bin','-scenery.bin','-scenery-depths.bin','-scenery-state.bin','-level.bin','-meshes.bin','-sprites.bin','-water-layers.bin','-structures.bin','-structure-poses.bin','-contact.bin','-activation.bin','-mission.bin','-actor-ledger.bin','-mission-text.bin')
 # Keep legacy Training1 contact-v2 fixtures separate from the normal shared
 # loader's source-bound contact cache. The terrain/scenery bytes are identical.
 $training1Companions=$training2Companions | Where-Object { $_ -ne '-contact.bin' }
 $training1Missing=$training1Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/training1'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $training1Missing -or !(Test-Path -LiteralPath 'bin/world-assets/training1-shared-contact.bin')){
  node .\prepare-level.cjs L:24 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Training1 shared foundation preparation failed'}
  New-Item -ItemType Directory -Path 'bin/world-assets' -Force > $null
  foreach($suffix in $training1Companions){Copy-Item -LiteralPath ('world-assets/training1'+$suffix) -Destination ('bin/world-assets/training1'+$suffix) -Force}
  Copy-Item -LiteralPath 'world-assets/training1-contact.bin' -Destination 'bin/world-assets/training1-shared-contact.bin' -Force
 }
 $training2Missing=$training2Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/training2'+$_)) }
 if($training2Missing){
  node .\prepare-level.cjs L:25 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Training2 source foundation preparation failed'}
  New-Item -ItemType Directory -Path 'bin/world-assets' -Force > $null
  foreach($training2Suffix in $training2Companions){Copy-Item -LiteralPath ('world-assets/training2'+$training2Suffix) -Destination ('bin/world-assets/training2'+$training2Suffix) -Force}
 }
 $finaleCompanions=$training2Companions+@('-powerups.bin','-powerup-meshes.bin','-factory.bin','-factory-outputs.bin','-factory-meshes.bin','-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin')
 $finaleMissing=$finaleCompanions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/stoneage6'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $finaleMissing -or !(Test-Path -LiteralPath 'bin/world-assets/shared-socket-switch-art.bin')){
  node .\prepare-level.cjs L:5 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Stone Age finale foundation preparation failed'}
  foreach($finaleSuffix in $finaleCompanions){Copy-Item -LiteralPath ('world-assets/stoneage6'+$finaleSuffix) -Destination ('bin/world-assets/stoneage6'+$finaleSuffix) -Force}
 }
 $training3Companions=$finaleCompanions
 $training3Missing=$training3Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/training3'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $training3Missing){
  node .\prepare-level.cjs L:26 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Training3 source foundation preparation failed'}
  foreach($training3Suffix in $training3Companions){Copy-Item -LiteralPath ('world-assets/training3'+$training3Suffix) -Destination ('bin/world-assets/training3'+$training3Suffix) -Force}
 }
 $training4Companions=$training2Companions+@('-powerups.bin','-powerup-meshes.bin')
 $training4Missing=$training4Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/training4'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $training4Missing){
  node .\prepare-level.cjs L:27 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Training4 source foundation preparation failed'}
  foreach($training4Suffix in $training4Companions){Copy-Item -LiteralPath ('world-assets/training4'+$training4Suffix) -Destination ('bin/world-assets/training4'+$training4Suffix) -Force}
 }
 # Defense courses reuse shared constructors; Training8 also contains an original powerup.
 $defenseCompanions=$training2Companions+@('-factory.bin','-factory-outputs.bin','-factory-meshes.bin','-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin','-receiver-models.bin')
 foreach($defenseSpec in @(@{Selector='L:28';Name='training5'},@{Selector='L:29';Name='training6'},@{Selector='L:30';Name='training7'},@{Selector='L:31';Name='training8'})){
  $courseCompanions=$defenseCompanions
  if($defenseSpec.Selector -eq 'L:31'){$courseCompanions+=@('-powerups.bin','-powerup-meshes.bin')}
  $defenseMissing=$courseCompanions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/'+$defenseSpec.Name+$_)) }
  if($PrepareAssets -or $PrepareContacts -or $defenseMissing){
   node .\prepare-level.cjs $defenseSpec.Selector --foundation
   if($LASTEXITCODE -ne 0){throw ('Original '+$defenseSpec.Name+' source foundation preparation failed')}
   foreach($defenseSuffix in $courseCompanions){Copy-Item -LiteralPath ('world-assets/'+$defenseSpec.Name+$defenseSuffix) -Destination ('bin/world-assets/'+$defenseSpec.Name+$defenseSuffix) -Force}
  }
 }
 $stoneage2Companions=$finaleCompanions+@('-receiver-models.bin')
 $stoneage2Missing=$stoneage2Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/stoneage2'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $stoneage2Missing){
  node .\prepare-level.cjs L:1 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Stone Age2 foundation preparation failed'}
  foreach($stoneage2Suffix in $stoneage2Companions){Copy-Item -LiteralPath ('world-assets/stoneage2'+$stoneage2Suffix) -Destination ('bin/world-assets/stoneage2'+$stoneage2Suffix) -Force}
 }
 $stoneage3Companions=$stoneage2Companions
 $stoneage3Missing=$stoneage3Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/stoneage3'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $stoneage3Missing){
  node .\prepare-level.cjs L:2 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Stone Age3 source foundation preparation failed'}
  foreach($stoneage3Suffix in $stoneage3Companions){Copy-Item -LiteralPath ('world-assets/stoneage3'+$stoneage3Suffix) -Destination ('bin/world-assets/stoneage3'+$stoneage3Suffix) -Force}
 }
 $stoneage4Companions=$stoneage2Companions
 $stoneage4Missing=$stoneage4Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/stoneage4'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $stoneage4Missing){
  node .\prepare-level.cjs L:3 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Stone Age4 source foundation preparation failed'}
  foreach($stoneage4Suffix in $stoneage4Companions){Copy-Item -LiteralPath ('world-assets/stoneage4'+$stoneage4Suffix) -Destination ('bin/world-assets/stoneage4'+$stoneage4Suffix) -Force}
 }
 $stoneage5Companions=$stoneage2Companions
 $stoneage5Missing=$stoneage5Companions | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/stoneage5'+$_)) }
 if($PrepareAssets -or $PrepareContacts -or $stoneage5Missing){
  node .\prepare-level.cjs L:4 --foundation
  if($LASTEXITCODE -ne 0){throw 'Original Stone Age5 source foundation preparation failed'}
  foreach($suffix in $stoneage5Companions){Copy-Item -LiteralPath ('world-assets/stoneage5'+$suffix) -Destination ('bin/world-assets/stoneage5'+$suffix) -Force}
 }
 foreach($scenerySpec in @(@('L:0','stoneage1','stoneage1-content'),@('L:24','training1','training1'),@('L:25','training2','training2'))){
  if(!(Test-Path -LiteralPath ('bin/world-assets/'+$scenerySpec[2]+'-scenery-state.bin'))){
   node -e "require('./prepare-scenery.cjs').prepareScenery({level:'$($scenerySpec[0])',quiet:true})"
   if($LASTEXITCODE -ne 0){throw 'Original grid scenery state preparation failed'}
   Copy-Item -LiteralPath ('world-assets/'+$scenerySpec[1]+'-scenery-state.bin') -Destination ('bin/world-assets/'+$scenerySpec[2]+'-scenery-state.bin') -Force
  }
 }
 foreach($missionTextSetup in @(@{Selector='L:0';Source='stoneage1';Target='stoneage1-content'},@{Selector='L:24';Source='training1';Target='training1'},@{Selector='L:25';Source='training2';Target='training2'})){
  if(!(Test-Path -LiteralPath ('bin/world-assets/'+$missionTextSetup.Target+'-mission-text.bin'))){
   node .\prepare-training.cjs $missionTextSetup.Selector --mission-text
   if($LASTEXITCODE -ne 0){throw 'Original mission text preparation failed'}
   New-Item -ItemType Directory -Path 'bin/world-assets' -Force > $null
   Copy-Item -LiteralPath ('world-assets/'+$missionTextSetup.Source+'-mission-text.bin') -Destination ('bin/world-assets/'+$missionTextSetup.Target+'-mission-text.bin') -Force
  }
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/training1-font.bin')){
  node .\prepare-training-font.cjs
  if($LASTEXITCODE -ne 0){throw 'Original shared mission font preparation failed'}
  New-Item -ItemType Directory -Path 'bin/world-assets' -Force > $null
  Copy-Item -LiteralPath 'world-assets/training1-font.bin' -Destination 'bin/world-assets/training1-font.bin' -Force
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/gameplay-hud-font.bin')){
  node .\prepare-training-font.cjs
  if($LASTEXITCODE -ne 0){throw 'Original HUD font preparation failed'}
  New-Item -ItemType Directory -Path 'bin/world-assets' -Force > $null
  Copy-Item -LiteralPath 'world-assets/gameplay-hud-font.bin' -Destination 'bin/world-assets/gameplay-hud-font.bin' -Force
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/gameplay-score-sprites.bin')){
  node .\prepare-training-font.cjs
  if($LASTEXITCODE -ne 0){throw 'Original score sprite preparation failed'}
  New-Item -ItemType Directory -Path 'bin/world-assets' -Force > $null
  Copy-Item -LiteralPath 'world-assets/gameplay-score-sprites.bin' -Destination 'bin/world-assets/gameplay-score-sprites.bin' -Force
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/training1-highlights.bin')){
  node .\prepare-highlights.cjs
  if($LASTEXITCODE -ne 0){throw 'Original shared mission arrow preparation failed'}
  New-Item -ItemType Directory -Path 'bin/world-assets' -Force > $null
  Copy-Item -LiteralPath 'world-assets/training1-highlights.bin' -Destination 'bin/world-assets/training1-highlights.bin' -Force
 }
 if(!(Test-Path -LiteralPath 'assets/newhead-glyphs.bin') -or !(Test-Path -LiteralPath 'assets/newhead-pixels.idx')){
  node .\prepare-assets.cjs
  if($LASTEXITCODE -ne 0){throw 'Original menu font preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-actor-ledger.bin')){
  node -e "require('./prepare-level-activation.cjs').prepareActorLedger()"
  if($LASTEXITCODE -ne 0){throw 'Original actor startup preparation failed'}
  Copy-Item -LiteralPath 'world-assets/stoneage1-actor-ledger.bin' -Destination 'bin/world-assets/stoneage1-content-actor-ledger.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-damage-shade.bin')){node -e "require('./prepare-health.cjs').prepareDamageShade({quiet:true})";if($LASTEXITCODE -ne 0){throw 'Original damage shade preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-receiver-effects.bin')){
  node .\prepare-level.cjs L:0 --receiver-effects
  if($LASTEXITCODE -ne 0){throw 'Original receiver destruction preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-transmitter-models.bin')){
  node .\prepare-level.cjs L:0 --transmitters
  if($LASTEXITCODE -ne 0){throw 'Original transmitter model preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-switch-art.bin')){
  node .\prepare-level.cjs L:0 --switch-art
  if($LASTEXITCODE -ne 0){throw 'Shared original switch art preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-receiver-models.bin')){
  node .\prepare-level.cjs L:0 --receivers
  if($LASTEXITCODE -ne 0){throw 'Original receiver model sequence preparation failed'}
  Copy-Item -LiteralPath 'world-assets/stoneage1-receiver-models.bin' -Destination 'bin/world-assets/stoneage1-content-receiver-models.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/training1-forcefield-mesh.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/training1-forcefield-shading.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/training1-forcefield-chrome.bin')){
  node -e "require('./prepare-forcefields.cjs').prepareForcefields({quiet:true})"
  if($LASTEXITCODE -ne 0){throw 'Shared original item protection preparation failed'}
  foreach($fieldAsset in @('mesh','shading','chrome')){Copy-Item -LiteralPath ('world-assets/training1-forcefield-'+$fieldAsset+'.bin') -Destination ('bin/world-assets/training1-forcefield-'+$fieldAsset+'.bin')}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-minimap-art.bin')){
  node .\prepare-minimap.cjs
  if($LASTEXITCODE -ne 0){throw 'Original shared minimap preparation failed'}
 }
 if($PrepareAssets -or !(Test-Path -LiteralPath "bin/world-assets/stoneage1-content-level.bin")){
 node .\prepare-level.cjs L:0
 if($LASTEXITCODE -ne 0){throw 'Original level preparation failed'}
 foreach($suffix in @('.bin','-water-layers.bin','-sprites.bin','-scenery.bin','-scenery-depths.bin','-scenery-state.bin','-level.bin','-meshes.bin')){
  Copy-Item -LiteralPath (Join-Path 'world-assets' ('stoneage1'+$suffix)) -Destination (Join-Path 'bin/world-assets' ('stoneage1-content'+$suffix))
 }
 }
 # Shared component assets and original reinforcement template recipes.
 foreach($templateSpec in @(@('L:0','stoneage1','stoneage1-content'),@('L:24','training1','training1'))){
  $templateMissing=$PrepareAssets
  foreach($templateSuffix in @('-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin')){if(!(Test-Path -LiteralPath (Join-Path 'bin/world-assets' ($templateSpec[2]+$templateSuffix)))){$templateMissing=$true}}
  if($templateMissing){
   node -e "require('./prepare-factory.cjs').prepareTankTemplates({level:'$($templateSpec[0])'})"
   if($LASTEXITCODE -ne 0){throw 'Original tank template asset preparation failed'}
   foreach($templateSuffix in @('-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin')){Copy-Item -LiteralPath (Join-Path 'world-assets' ($templateSpec[1]+$templateSuffix)) -Destination (Join-Path 'bin/world-assets' ($templateSpec[2]+$templateSuffix))}
  }
 }
 # Prepare genuine later-map liquid resources without enabling their gameplay.
 foreach($liquidLevel in @(1,3,6)){
  $campaignLiquidName='original-l'+$liquidLevel+'-water-layers.bin'
  $campaignLiquidPath=Join-Path 'bin/world-assets' $campaignLiquidName
  $campaignLiquidCurrent=$false
  if(Test-Path -LiteralPath $campaignLiquidPath){$campaignLiquidBytes=[IO.File]::ReadAllBytes((Join-Path $PSScriptRoot $campaignLiquidPath));$campaignLiquidCurrent=$campaignLiquidBytes.Length -ge 28 -and [BitConverter]::ToUInt32($campaignLiquidBytes,24) -eq 4}
  if($PrepareAssets -or !$campaignLiquidCurrent){
   node .\prepare-level.cjs ('L:'+$liquidLevel) --water-assets
   if($LASTEXITCODE -ne 0){throw 'Original campaign liquid asset preparation failed'}
   Copy-Item -LiteralPath (Join-Path 'world-assets' $campaignLiquidName) -Destination $campaignLiquidPath
  }
 }
 # Refresh liquid coverage independently of unchanged terrain, meshes and contacts.
 $liquidCache='bin/world-assets/stoneage1-content-water-layers.bin'
 $liquidCurrent=$false
 if(Test-Path -LiteralPath $liquidCache){
  $liquidHeader=[IO.File]::ReadAllBytes((Join-Path $PSScriptRoot $liquidCache));$liquidCurrent=$liquidHeader.Length -ge 12 -and [BitConverter]::ToUInt32($liquidHeader,4) -eq 2 -and [BitConverter]::ToUInt32($liquidHeader,8) -eq 4
  $liquidOffset=12;$acidBlendCurrent=$false
  if($liquidCurrent){for($liquidIndex=0;$liquidIndex -lt 4;$liquidIndex++){
   if($liquidOffset+40 -gt $liquidHeader.Length){$liquidCurrent=$false;break}
   $liquidType=[BitConverter]::ToUInt32($liquidHeader,$liquidOffset);$liquidLength=[BitConverter]::ToUInt32($liquidHeader,$liquidOffset+4)
   if($liquidLength -gt $liquidHeader.Length-$liquidOffset-8){$liquidCurrent=$false;break}
   if($liquidType -eq 3){$acidBlendCurrent=[BitConverter]::ToUInt32($liquidHeader,$liquidOffset+12) -eq 4}
   $liquidCurrent=$liquidCurrent -and [BitConverter]::ToUInt32($liquidHeader,$liquidOffset+12) -eq 4
   $liquidOffset+=8+$liquidLength
  }}
  $liquidCurrent=$liquidCurrent -and $acidBlendCurrent -and $liquidOffset -eq $liquidHeader.Length
 }
 if(!$liquidCurrent){
  node .\prepare-level.cjs L:0 --liquids
  if($LASTEXITCODE -ne 0){throw 'Original liquid preparation failed'}
  foreach($suffix in @('-water-layers.bin','-level.bin')){Copy-Item -LiteralPath ('world-assets/stoneage1'+$suffix) -Destination ('bin/world-assets/stoneage1-content'+$suffix)}
 }
 if($PrepareAssets -or !(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-structures.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-structure-poses.bin')){
  node .\prepare-level.cjs L:0 --structures
  if($LASTEXITCODE -ne 0){throw 'Original gate/wall structure preparation failed'}
  Copy-Item -LiteralPath 'world-assets/stoneage1-structures.bin' -Destination 'bin/world-assets/stoneage1-content-structures.bin'
  Copy-Item -LiteralPath 'world-assets/stoneage1-structure-poses.bin' -Destination 'bin/world-assets/stoneage1-content-structure-poses.bin'
 }
 $contactCurrent=$false
 if(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-contact.bin'){$contactHeader=[IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'bin/world-assets/stoneage1-content-contact.bin'));$contactCurrent=$contactHeader.Length -ge 48 -and [BitConverter]::ToUInt32($contactHeader,4) -eq 7}
 if($PrepareAssets -or $PrepareContacts -or !$contactCurrent -or !(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-activation.bin')){
  node .\prepare-level-contact.cjs L:0
  if($LASTEXITCODE -ne 0){throw 'Level contact preparation failed'}
  Copy-Item -LiteralPath 'world-assets/stoneage1-contact.bin' -Destination 'bin/world-assets/stoneage1-content-contact.bin'
  node .\prepare-level-activation.cjs L:0
  if($LASTEXITCODE -ne 0){throw 'Level activation setup preparation failed'}
  Copy-Item -LiteralPath 'world-assets/stoneage1-activation.bin' -Destination 'bin/world-assets/stoneage1-content-activation.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-factory.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-factory-outputs.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-factory-meshes.bin')){
  node .\prepare-factory.cjs L:0
  if($LASTEXITCODE -ne 0){throw 'Original factory queue preparation failed'}
  foreach($suffix in @('-factory.bin','-factory-outputs.bin','-factory-meshes.bin')){Copy-Item -LiteralPath ('world-assets/stoneage1'+$suffix) -Destination ('bin/world-assets/stoneage1-content'+$suffix)}
 }
 foreach($missionLevel in @(@('L:0','stoneage1','stoneage1-content'),@('L:24','training1','training1'))){
  $missionCache='bin/world-assets/'+$missionLevel[2]+'-mission.bin'
  $missionCurrent=$false
  if(Test-Path -LiteralPath $missionCache){$missionHeader=[IO.File]::ReadAllBytes((Join-Path $PSScriptRoot $missionCache));$missionCurrent=$missionHeader.Length -ge 28 -and [BitConverter]::ToUInt32($missionHeader,4) -eq 4}
  if(!$missionCurrent){
   node -e "require('./prepare-level-activation.cjs').prepareMission({level:process.argv[1]})" ($missionLevel[0])
   if($LASTEXITCODE -ne 0){throw 'Original mission data preparation failed'}
   Copy-Item -LiteralPath ('world-assets/'+$missionLevel[1]+'-mission.bin') -Destination ('bin/world-assets/'+$missionLevel[2]+'-mission.bin')
  }
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-scenery-puff-palette.bin')){
  node .\prepare-scenery.cjs --puff-palette
  if($LASTEXITCODE -ne 0){throw 'Original plant puff palette preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-scenery-animations.bin') -or [BitConverter]::ToUInt32([IO.File]::ReadAllBytes((Join-Path (Get-Location) 'bin/world-assets/shared-scenery-animations.bin')),4) -ne 2){
  node .\prepare-scenery.cjs --animations
  if($LASTEXITCODE -ne 0){throw 'Original shared scenery animation preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-track-animations.bin')){
  node -e "require('./prepare-factory.cjs').prepareTrackAnimations()"
  if($LASTEXITCODE -ne 0){throw 'Original track animation preparation failed'}
  Copy-Item -LiteralPath 'world-assets/shared-track-animations.bin' -Destination 'bin/world-assets/shared-track-animations.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-sheep-animations.bin')){
  node -e "require('./prepare-factory.cjs').prepareSheepAnimations()"
  if($LASTEXITCODE -ne 0){throw 'Original complete sheep animation preparation failed'}
  Copy-Item -LiteralPath 'world-assets/shared-sheep-animations.bin' -Destination 'bin/world-assets/shared-sheep-animations.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-sheep-worker-meshes.bin')){
  node -e "require('./prepare-factory.cjs').prepareFactoryWorker()"
  if($LASTEXITCODE -ne 0){throw 'Original worker animation preparation failed'}
  Copy-Item -LiteralPath 'world-assets/shared-sheep-worker-meshes.bin' -Destination 'bin/world-assets/shared-sheep-worker-meshes.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-carrier-input.bin')){
  node -e "require('./prepare-crane.cjs').prepareCarrierInput()"
  if($LASTEXITCODE -ne 0){throw 'Carrier input preparation failed'}
  Copy-Item -LiteralPath 'world-assets/shared-carrier-input.bin' -Destination 'bin/world-assets/shared-carrier-input.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-carrier-shadow.bin') -or (Get-FileHash -LiteralPath 'bin/world-assets/shared-carrier-shadow.bin' -Algorithm SHA256).Hash -ne 'F4700757118A75D6F7BF26816F4A0E0041A9A22DA7E7D0683A5D195EC29A32B4'){
  node .\prepare-crane.cjs --shadow
  if($LASTEXITCODE -ne 0){throw 'Original shared carrier shadow preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/training1-carrier-contact.bin')){
  node .\prepare-crane.cjs
  if($LASTEXITCODE -ne 0){throw 'Shared carrier contact preparation failed'}
  Copy-Item -LiteralPath 'world-assets/training1-carrier-contact.bin' -Destination 'bin/world-assets/training1-carrier-contact.bin'
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-health.bin')){
  node .\prepare-health.cjs
  if($LASTEXITCODE -ne 0){throw 'Shared health preparation failed'}
  Copy-Item -LiteralPath 'world-assets/shared-health.bin' -Destination 'bin/world-assets/shared-health.bin'
 }
 # Era0 sidebar art is shared source resource0:0, independent of Training data.
 if(!(Test-Path -LiteralPath 'bin/world-assets/training1-gameplay-sidebar.bin')){
  node .\prepare-gameplay-sidebar.cjs
  if($LASTEXITCODE -ne 0){throw 'Shared era0 sidebar preparation failed'}
  Copy-Item -LiteralPath 'world-assets/training1-gameplay-sidebar.bin' -Destination 'bin/world-assets/training1-gameplay-sidebar.bin'
 }
 $borderPrefixes=@('training1','medieval','industrial','future')
 if(@($borderPrefixes | Where-Object { !(Test-Path -LiteralPath ('bin/world-assets/'+$_+'-gameplay-border.bin')) }).Count -gt 0){
  node .\prepare-gameplay-sidebar.cjs
  if($LASTEXITCODE -ne 0){throw 'Original hidden-border preparation failed'}
  foreach ($eraPrefix in $borderPrefixes) {
   $borderFile=$eraPrefix+'-gameplay-border.bin'
   Copy-Item -LiteralPath (Join-Path 'world-assets' $borderFile) -Destination (Join-Path 'bin/world-assets' $borderFile)
  }
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-projectiles.bin')){
  node .\prepare-projectiles.cjs
  if($LASTEXITCODE -ne 0){throw 'Original projectile table preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-meshes.bin')){
  node .\prepare-source-combat.cjs
  if($LASTEXITCODE -ne 0){throw 'Original weapon/trajectory preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-scenery-flame-impact.bin')){
  node .\prepare-destruction-effects.cjs --scenery-flame-impact
  if($LASTEXITCODE -ne 0){throw 'Original scenery flame impact preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-burning-effects.bin')){
  node .\prepare-destruction-effects.cjs --burning
  if($LASTEXITCODE -ne 0){throw 'Original persistent fire artwork preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-native-shading.bin')){node .\prepare-native-shading.cjs;if($LASTEXITCODE -ne 0){throw 'Original native shading preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-timed-powerups.bin')){node .\prepare-destruction-effects.cjs --timed-powerups;if($LASTEXITCODE -ne 0){throw 'Original timed powerup artwork preparation failed'}}
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-powerup.bin')){
  node .\prepare-destruction-effects.cjs --powerup
  if($LASTEXITCODE -ne 0){throw 'Original powerup ring artwork preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-deployment.bin')){
  node .\prepare-destruction-effects.cjs --deployment
  if($LASTEXITCODE -ne 0){throw 'Original tank deployment artwork preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-liquids.bin')){
  node .\prepare-destruction-effects.cjs --liquids
  if($LASTEXITCODE -ne 0){throw 'Original liquid effect preparation failed'}
 }
 $weapon20Ready=$false
 if(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon20.bin'){
  $weapon20Header=[System.IO.File]::ReadAllBytes((Resolve-Path 'bin/world-assets/shared-source-combat-weapon20.bin').Path)
  $weapon20Ready=$weapon20Header.Length -ge 8 -and [System.Text.Encoding]::ASCII.GetString($weapon20Header,0,4) -eq 'TN20' -and [System.BitConverter]::ToUInt32($weapon20Header,4) -eq 2
 }
 if(!$weapon20Ready){
  node .\prepare-source-combat.cjs --weapon20
  if($LASTEXITCODE -ne 0){throw 'Original weapon20 catalog preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-actor-transforms.bin')){
  node .\prepare-source-combat.cjs --actor-transforms
  if($LASTEXITCODE -ne 0){throw 'Original actor transform initialization failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-liquid-drip-bounds.bin')){
  node .\prepare-source-combat.cjs --liquid-drip-bounds
  if($LASTEXITCODE -ne 0){throw 'Original physical liquid droplet bounds preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-switch-bounds.bin')){
  node .\prepare-source-combat.cjs --switch-bounds
  if($LASTEXITCODE -ne 0){throw 'Original switch bounds preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-resource-bounds.bin')){
  node .\prepare-source-combat.cjs --resource-bounds
  if($LASTEXITCODE -ne 0){throw 'Original resource bounds preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-actor-mass.bin')){
  node .\prepare-source-combat.cjs --actor-mass
  if($LASTEXITCODE -ne 0){throw 'Original actor mass preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-sheep-death.bin')){
  node .\prepare-source-combat.cjs --sheep-death
  if($LASTEXITCODE -ne 0){throw 'Original sheep projectile retirement preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-medieval-models.bin')){
  node .\prepare-source-combat.cjs --medieval-models
  if($LASTEXITCODE -ne 0){throw 'Original Medieval weapon model preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon9-models.bin')){
  node .\prepare-source-combat.cjs --weapon9-models
  if($LASTEXITCODE -ne 0){throw 'Weapon9 original model preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-ballistic-models.bin')){
  node .\prepare-source-combat.cjs --ballistic-models
  if($LASTEXITCODE -ne 0){throw 'Original ballistic weapon model preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon64.bin')){
  node .\prepare-source-combat.cjs --weapon64
  if($LASTEXITCODE -ne 0){throw 'Original weapon64 preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon7.bin')){
  node .\prepare-source-combat.cjs --weapon7
  if($LASTEXITCODE -ne 0){throw 'Original weapon7 preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon21.bin')){
  node .\prepare-source-combat.cjs --weapon21
  if($LASTEXITCODE -ne 0){throw 'Original weapon21 preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon18.bin')){
  node .\prepare-source-combat.cjs --weapon18
  if($LASTEXITCODE -ne 0){throw 'Original weapon18 preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon27.bin')){
  node .\prepare-source-combat.cjs --weapon27
  if($LASTEXITCODE -ne 0){throw 'Original weapon27 preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon3.bin')){
  node .\prepare-source-combat.cjs --weapon3
  if($LASTEXITCODE -ne 0){throw 'Original weapon3 preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-sheep.bin')){
  node .\prepare-source-combat.cjs --sheep
  if($LASTEXITCODE -ne 0){throw 'Original sheep projectile preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon16-sprites.bin')){
  node .\prepare-source-combat.cjs --weapon16
  if($LASTEXITCODE -ne 0){throw 'Original weapon16 preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-source-combat-weapon-models.bin')){
  node .\prepare-source-combat.cjs --models
  if($LASTEXITCODE -ne 0){throw 'Original weapon model sequence preparation failed'}
 }
 if(!(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-meshes.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-sprites.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-ground.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-model-programs.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-sheep.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-muzzle-blend.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-destruction-effects-heat.bin')){
  node .\prepare-destruction-effects.cjs
  if($LASTEXITCODE -ne 0){throw 'Original destruction-effect preparation failed'}
 }
 # Uses existing menu/Training caches. Never replaces an accepted executable.
 if(!(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-powerups.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/stoneage1-content-powerup-meshes.bin') -or !(Test-Path -LiteralPath 'bin/world-assets/shared-powerup-art.bin')){
  node .\prepare-scene-powerups.cjs
  if($LASTEXITCODE -ne 0){throw 'Original scene powerup preparation failed'}
 }
 # Reviewed original timed courses retain their own data and constructor identities.
 $trialCompanions=@('.bin','-scenery.bin','-scenery-depths.bin','-scenery-state.bin','-level.bin','-meshes.bin','-sprites.bin','-water-layers.bin','-structures.bin','-structure-poses.bin','-contact.bin','-activation.bin','-mission.bin','-actor-ledger.bin','-mission-text.bin','-tank-templates.bin','-tank-template-components.bin','-tank-template-meshes.bin','-sky-coverage.bin')
 foreach($trialNumber in 1..8){
  $trialName="timetrial$trialNumber"
  $trialLevel="L:$($trialNumber+31)"
  $requiredTrialCompanions=$trialCompanions
  if($trialNumber -eq 5 -or $trialNumber -eq 7){$requiredTrialCompanions+=@('-factory.bin','-factory-outputs.bin','-factory-meshes.bin')}
  if($trialNumber -eq 7){$requiredTrialCompanions+=@('-powerups.bin','-powerup-meshes.bin')}
  $missingTrial=@($requiredTrialCompanions | Where-Object { !(Test-Path -LiteralPath ("world-assets/"+$trialName+$_)) })
  if($PrepareAssets -or $missingTrial.Count){node .\prepare-level.cjs $trialLevel --foundation;if($LASTEXITCODE -ne 0){throw "Original $trialName preparation failed"}}
  foreach($suffix in $requiredTrialCompanions){Copy-Item -LiteralPath ("world-assets/"+$trialName+$suffix) -Destination ("bin/world-assets/"+$trialName+$suffix) -Force}
 }
 if($PrepareOnly){Write-Output 'Original level runtime assets prepared.'; return}
 & $Compiler '-std=c++17' '-O2' '-Wall' '-Wextra' '-mwindows' '-DTANKTICS_WORLD_LIBRARY' 'main.cpp' 'world-preview.cpp' "-I$SDLRoot\include" "-L$SDLRoot\lib" '-lSDL3' '-lmfplat' '-lmfreadwrite' '-lmfuuid' '-lole32' '-o' 'bin\tanktics-stoneage-contact-review.exe'
 if($LASTEXITCODE -ne 0){throw 'Review compilation failed'}
 & .\bin\tanktics-stoneage-contact-review.exe --level-loading-test | Out-Host
 if($LASTEXITCODE -ne 0){throw 'Original level runtime checks failed'}
 node .\test-stoneage-world.cjs --review-capture
 if($LASTEXITCODE -ne 0){throw 'World content/source and native water readback checks failed'}
 node .\test-level-contact.cjs
 if($LASTEXITCODE -ne 0){throw 'Level contact source checks failed'}
 Get-FileHash -LiteralPath .\bin\tanktics-stoneage-contact-review.exe -Algorithm SHA256
} finally {Pop-Location}

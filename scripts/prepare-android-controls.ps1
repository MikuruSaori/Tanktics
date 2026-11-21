param([string]$SourceImage = '', [string]$RuntimeRoot = '')
$ErrorActionPreference='Stop'
$ProjectRoot=Split-Path -Parent $PSScriptRoot
if(!$RuntimeRoot){$RuntimeRoot=[IO.Path]::GetFullPath((Join-Path $ProjectRoot '../..'))}
$SourceFolder=Join-Path $RuntimeRoot 'game/media-original/mobile-controls'
$RetainedSource=Join-Path $SourceFolder 'stoneage1-spawn.jpg'
if($SourceImage){
    $InputPath=(Resolve-Path -LiteralPath $SourceImage).Path
    New-Item -ItemType Directory -Path $SourceFolder -Force | Out-Null
    if($InputPath -ne $RetainedSource){Copy-Item -LiteralPath $InputPath -Destination $RetainedSource}
}
if(!(Test-Path -LiteralPath $RetainedSource)){throw 'Controls preview source is missing. Run scripts/prepare-android-controls.ps1 -SourceImage with a Stone Age 1 spawn screenshot.'}
$OutputFolder=Join-Path $ProjectRoot 'android/app/build/shared-ui-assets'
New-Item -ItemType Directory -Path $OutputFolder -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $ProjectRoot 'native-prototype/menu-pasture-layout.txt') -Destination (Join-Path $OutputFolder 'menu-pasture-layout.txt')
Add-Type -AssemblyName System.Drawing
$PreviewImage=[System.Drawing.Image]::FromFile($RetainedSource)
try {$PreviewImage.Save((Join-Path $OutputFolder 'controls-preview.bmp'),[System.Drawing.Imaging.ImageFormat]::Bmp)} finally {$PreviewImage.Dispose()}

# Supplemental original profile data is copied only when absent by Android bootstrap.
$ScoreSeed=Join-Path $RuntimeRoot 'game/data/hstable'
if(!(Test-Path -LiteralPath $ScoreSeed) -or (Get-Item -LiteralPath $ScoreSeed).Length -lt 360000){throw 'Original high-score seed is missing or truncated'}
Copy-Item -LiteralPath $ScoreSeed -Destination (Join-Path $OutputFolder 'original-hstable.bin')

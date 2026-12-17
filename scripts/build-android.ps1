param([string]$RuntimeRoot = '', [switch]$SkipAssets, [switch]$UpdateOnly, [switch]$CoopLan, [string]$CoopInviteOrigin = '', [string]$CoopMediaBuild = '')
$ErrorActionPreference='Stop'
$SourceRoot=Split-Path -Parent $PSScriptRoot
if(!$RuntimeRoot){$RuntimeRoot=[IO.Path]::GetFullPath((Join-Path $SourceRoot '../..'))}
$RuntimeRoot=[IO.Path]::GetFullPath($RuntimeRoot)
$ToolsRoot=Join-Path $RuntimeRoot 'native-prototype/deps/android'
$SdkRoot=Join-Path $ToolsRoot 'sdk'
$SDLSource=Join-Path $ToolsRoot 'SDL3-3.4.18'
$CoopProperties=@()
if($CoopInviteOrigin){
    if($CoopInviteOrigin -cnotmatch '^https://[a-zA-Z0-9.-]+(?::[0-9]{1,5})?/?$'){
        throw 'The invite origin must be an HTTPS address without a path'
    }
    $CoopLan=$true
}
if($CoopLan){
    $EnetRoot=Join-Path $RuntimeRoot 'native-prototype/deps/enet-1.3.18'
    $EnetLibrary=Join-Path $RuntimeRoot 'native-prototype/deps/enet-build/android/libenet.a'
    if(!(Test-Path -LiteralPath (Join-Path $EnetRoot 'include/enet/enet.h')) -or
       !(Test-Path -LiteralPath $EnetLibrary)){throw 'The pinned ARM64 ENet dependency is missing'}
    $CoopProperties=@('-PtankticsCoopLan=true',
        "-PtankticsEnetRoot=$($EnetRoot.Replace('\','/'))",
        "-PtankticsEnetLibrary=$($EnetLibrary.Replace('\','/'))")
}
if($CoopInviteOrigin){
    $CoopDeps=Join-Path $RuntimeRoot 'native-prototype/deps'
    $CoopProperties+=@("-PtankticsCoopInviteOrigin=$CoopInviteOrigin",
        "-PtankticsCoopDeps=$($CoopDeps.Replace('\','/'))")
}
if($CoopMediaBuild){
    if(!$CoopInviteOrigin){throw 'The optional media transport requires an invite origin'}
    $CoopMediaBuild=(Resolve-Path -LiteralPath $CoopMediaBuild).Path
    if(!(Test-Path -LiteralPath (Join-Path $CoopMediaBuild 'deps/libsrtp/libsrtp2.a'))){
        throw 'The media-enabled ARM64 WebRTC build is missing its SRTP library'
    }
    $CoopProperties+="-PtankticsCoopMediaBuild=$($CoopMediaBuild.Replace('\','/'))"
}
& node (Join-Path $PSScriptRoot 'prepare-android-audio.cjs') $SDLSource
if($LASTEXITCODE -ne 0){throw 'Android audio resume preparation failed'}
$JdkRoot=(Get-ChildItem -LiteralPath (Join-Path $ToolsRoot 'jdk17') -Directory | Select-Object -First 1).FullName
if(!$JdkRoot){throw 'Isolated JDK17 is missing'}
if(!$SkipAssets){& node (Join-Path $PSScriptRoot 'prepare-android.cjs') $RuntimeRoot;if($LASTEXITCODE -ne 0){throw 'Asset staging failed'}}
& node (Join-Path $PSScriptRoot 'prepare-android-icon.cjs') $RuntimeRoot (Join-Path $SourceRoot 'android/app/build/generated-icon-res')
if($LASTEXITCODE -ne 0){throw 'Android icon preparation failed'}
& (Join-Path $PSScriptRoot 'prepare-android-controls.ps1') -RuntimeRoot $RuntimeRoot
$Revision=& git -C $SourceRoot rev-parse HEAD
if($LASTEXITCODE -ne 0){throw 'Cannot identify Android source revision'}
$BuildIdentity=@{schema=1;sourceRevision=$Revision.Trim();builtAtUtc=[DateTime]::UtcNow.ToString('o')}
[IO.File]::WriteAllText((Join-Path $SourceRoot 'android/app/build/shared-ui-assets/android-build.json'),($BuildIdentity | ConvertTo-Json -Compress))
$localProperties='sdk.dir='+($SdkRoot.Replace('\','/'))+[Environment]::NewLine
[IO.File]::WriteAllText((Join-Path $SourceRoot 'android/local.properties'),$localProperties)
$env:JAVA_HOME=$JdkRoot
$env:ANDROID_HOME=$SdkRoot
$env:ANDROID_USER_HOME=Join-Path $ToolsRoot 'user-home'
$env:GRADLE_USER_HOME=Join-Path $ToolsRoot 'gradle-cache'
$UpdateProperty='-PtankticsUpdateOnly=false'
if($UpdateOnly){
    $VersionFile=Join-Path $SourceRoot 'android/app/build/runtime-assets/runtime/version.txt'
    $VersionText=[IO.File]::ReadAllText($VersionFile)
    if($VersionText -notmatch '^[a-f0-9]{64}\r?\n?$'){throw 'Invalid staged game data version'}
    $UpdateAssets=Join-Path $SourceRoot 'android/app/build/update-only-assets/runtime'
    New-Item -ItemType Directory -Path $UpdateAssets -Force | Out-Null
    [IO.File]::WriteAllText((Join-Path $UpdateAssets 'version.txt'),$VersionText)
    [IO.File]::WriteAllText((Join-Path $UpdateAssets 'update-only.marker'),'Requires matching app-private game data.')
    $UpdateProperty='-PtankticsUpdateOnly=true'
}
# Android's incremental ZIP packager retains deleted payload bytes when modes change.
$PackageMode=if($UpdateOnly){'update'}else{'full'}
$BuildRoot=[IO.Path]::GetFullPath((Join-Path $SourceRoot 'android/app/build'))
$ModeFile=Join-Path $BuildRoot 'package-mode.txt'
$PreviousMode=if(Test-Path -LiteralPath $ModeFile){[IO.File]::ReadAllText($ModeFile)}else{''}
if($PreviousMode -ne $PackageMode){
    foreach($Relative in @('intermediates/incremental/packageDebug','outputs/apk/debug/app-debug.apk')){
        $GeneratedPath=[IO.Path]::GetFullPath((Join-Path $BuildRoot $Relative))
        if(!$GeneratedPath.StartsWith($BuildRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Package cleanup escaped generated build directory'}
        if(Test-Path -LiteralPath $GeneratedPath){
            $GeneratedItem=Get-Item -LiteralPath $GeneratedPath -Force
            if($GeneratedItem.Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Refusing linked package-cache cleanup'}
            Remove-Item -LiteralPath $GeneratedPath -Recurse -Force
        }
    }
}
$Wrapper=Join-Path $SDLSource 'android-project/gradle/wrapper/gradle-wrapper.jar'
& (Join-Path $JdkRoot 'bin/java.exe') '-classpath' $Wrapper 'org.gradle.wrapper.GradleWrapperMain' '-p' (Join-Path $SourceRoot 'android') "-PsdlSource=$($SDLSource.Replace('\','/'))" $UpdateProperty @CoopProperties '--console=plain' '--max-workers=2' ':app:assembleDebug'
if($LASTEXITCODE -ne 0){throw 'Android prototype build failed; see Gradle output'}
[IO.File]::WriteAllText($ModeFile,$PackageMode)
Get-Item -LiteralPath (Join-Path $SourceRoot 'android/app/build/outputs/apk/debug/app-debug.apk') | Select-Object FullName,Length

param([string]$RuntimeRoot = '', [switch]$SkipAssets)
$ErrorActionPreference='Stop'
$SourceRoot=Split-Path -Parent $PSScriptRoot
if(!$RuntimeRoot){$RuntimeRoot=[IO.Path]::GetFullPath((Join-Path $SourceRoot '../..'))}
$RuntimeRoot=[IO.Path]::GetFullPath($RuntimeRoot)
$ToolsRoot=Join-Path $RuntimeRoot 'native-prototype/deps/android'
$SdkRoot=Join-Path $ToolsRoot 'sdk'
$SDLSource=Join-Path $ToolsRoot 'SDL3-3.4.18'
$JdkRoot=(Get-ChildItem -LiteralPath (Join-Path $ToolsRoot 'jdk17') -Directory | Select-Object -First 1).FullName
if(!$JdkRoot){throw 'Isolated JDK17 is missing'}
if(!$SkipAssets){& node (Join-Path $PSScriptRoot 'prepare-android.cjs') $RuntimeRoot;if($LASTEXITCODE -ne 0){throw 'Asset staging failed'}}
& node (Join-Path $PSScriptRoot 'prepare-android-icon.cjs') $RuntimeRoot (Join-Path $SourceRoot 'android/app/build/generated-icon-res')
if($LASTEXITCODE -ne 0){throw 'Android icon preparation failed'}
$localProperties='sdk.dir='+($SdkRoot.Replace('\','/'))+"`n"
[IO.File]::WriteAllText((Join-Path $SourceRoot 'android/local.properties'),$localProperties)
$env:JAVA_HOME=$JdkRoot
$env:ANDROID_HOME=$SdkRoot
$env:ANDROID_USER_HOME=Join-Path $ToolsRoot 'user-home'
$env:GRADLE_USER_HOME=Join-Path $ToolsRoot 'gradle-cache'
$Wrapper=Join-Path $SDLSource 'android-project/gradle/wrapper/gradle-wrapper.jar'
& (Join-Path $JdkRoot 'bin/java.exe') '-classpath' $Wrapper 'org.gradle.wrapper.GradleWrapperMain' '-p' (Join-Path $SourceRoot 'android') "-PsdlSource=$($SDLSource.Replace('\','/'))" '--console=plain' '--max-workers=2' ':app:assembleDebug'
if($LASTEXITCODE -ne 0){throw 'Android prototype build failed; see Gradle output'}
Get-Item -LiteralPath (Join-Path $SourceRoot 'android/app/build/outputs/apk/debug/app-debug.apk') | Select-Object FullName,Length

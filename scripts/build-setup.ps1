$ErrorActionPreference='Stop'
$ProjectRoot=Split-Path -Parent $PSScriptRoot
$OutputFolder=Join-Path $ProjectRoot 'native-prototype/bin/setup'
New-Item -ItemType Directory -Force $OutputFolder | Out-Null
$Compiler=Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
if(!(Test-Path -LiteralPath $Compiler)){throw 'The Windows .NET Framework C# compiler is required to package setup.'}
$Output=Join-Path $OutputFolder 'Tanktics-Setup.exe'
$Dirty=& git -C $ProjectRoot status --porcelain -- scripts/install-windows.ps1 scripts/setup-launcher.cs scripts/build-setup.ps1
if($LASTEXITCODE -ne 0 -or $Dirty){throw 'Commit the setup launcher source before packaging so its source identity is accurate.'}
$Revision=(& git -C $ProjectRoot rev-parse HEAD).Trim()
if($LASTEXITCODE -ne 0 -or $Revision -notmatch '^[a-f0-9]{40}$'){throw 'Cannot identify setup source'}
$RevisionFile=Join-Path $OutputFolder 'source-revision.txt'
[IO.File]::WriteAllText($RevisionFile,$Revision)
& $Compiler /nologo /target:winexe /optimize+ /reference:System.Windows.Forms.dll ("/out:"+$Output) ("/resource:"+(Join-Path $PSScriptRoot 'install-windows.ps1')+',Tanktics.Install') ("/resource:"+$RevisionFile+',Tanktics.Revision') (Join-Path $PSScriptRoot 'setup-launcher.cs')
if($LASTEXITCODE -ne 0){throw 'Setup launcher compilation failed'}
Get-FileHash -LiteralPath $Output -Algorithm SHA256

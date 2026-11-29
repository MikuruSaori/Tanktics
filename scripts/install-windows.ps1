param([string]$PreviewImage='',[string]$SourceRevision='codex/setup-from-owned-copy')
# User-facing bootstrap. The original game is read as data, never executed.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$Form=New-Object Windows.Forms.Form
$Form.Text='Set up Tanktics'
$Form.ClientSize=New-Object Drawing.Size(640,390)
$Form.StartPosition='CenterScreen'
$Form.FormBorderStyle='FixedDialog'
$Form.MaximizeBox=$false
$Form.Font=New-Object Drawing.Font('Segoe UI',10)
function Label([string]$Text,[int]$X,[int]$Y,[int]$Width,[int]$Height){
 $Item=New-Object Windows.Forms.Label;$Item.Text=$Text;$Item.SetBounds($X,$Y,$Width,$Height);$Form.Controls.Add($Item);return $Item
}
function Button([string]$Text,[int]$X,[int]$Y,[int]$Width){
 $Item=New-Object Windows.Forms.Button;$Item.Text=$Text;$Item.SetBounds($X,$Y,$Width,32);$Form.Controls.Add($Item);return $Item
}
$Heading=Label 'Bring your copy of Tanktics to modern Windows' 22 18 596 32
$Heading.Font=New-Object Drawing.Font('Segoe UI',13,[Drawing.FontStyle]::Bold)
$Intro=Label 'Choose your extracted English game folder or RIP ZIP. Setup downloads the port, build tools, upscaled movies and CD music, then creates a desktop shortcut. The finished game works offline.' 22 58 596 66
$SourceLabel=Label 'Original game folder or RIP ZIP' 22 132 390 24
$Source=New-Object Windows.Forms.TextBox;$Source.SetBounds(22,158,410,28);$Form.Controls.Add($Source)
$FolderButton=Button 'Folder...' 442 155 82
$ZipButton=Button 'ZIP...' 534 155 84
$DestinationLabel=Label 'Install to (choose an empty folder)' 22 202 550 24
$Destination=New-Object Windows.Forms.TextBox;$Destination.Text=Join-Path $env:LOCALAPPDATA 'Tanktics';$Destination.SetBounds(22,228,502,28);$Form.Controls.Add($Destination)
$DestinationButton=Button 'Browse...' 534 225 84
$Status=Label 'Have a CD or ISO? Install or extract it first, then choose its game folder.' 22 275 596 44
$Progress=New-Object Windows.Forms.ProgressBar;$Progress.SetBounds(22,324,464,24);$Form.Controls.Add($Progress)
$Install=Button 'Install Tanktics' 498 319 120
$script:Busy=$false
$Form.Add_FormClosing({param($Sender,$Event);if($script:Busy){$Event.Cancel=$true}})
function Pick-Folder([Windows.Forms.TextBox]$Target){$Dialog=New-Object Windows.Forms.FolderBrowserDialog;try{if($Dialog.ShowDialog($Form) -eq 'OK'){$Target.Text=$Dialog.SelectedPath}}finally{$Dialog.Dispose()}}
$FolderButton.Add_Click({Pick-Folder $Source})
$DestinationButton.Add_Click({Pick-Folder $Destination})
$ZipButton.Add_Click({$Dialog=New-Object Windows.Forms.OpenFileDialog;try{$Dialog.Filter='Game RIP ZIP (*.zip)|*.zip';if($Dialog.ShowDialog($Form) -eq 'OK'){$Source.Text=$Dialog.FileName}}finally{$Dialog.Dispose()}})
function Set-Status([string]$Text){$Status.Text=$Text;$Form.Refresh();[Windows.Forms.Application]::DoEvents()}
function Download([string]$Url,[string]$File){
 Set-Status ('Downloading '+[IO.Path]::GetFileName($File)+'...')
 $Client=New-Object Net.WebClient
 try{$Task=$Client.DownloadFileTaskAsync([Uri]$Url,$File);while(!$Task.IsCompleted){[Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 60};$Task.GetAwaiter().GetResult()}finally{$Client.Dispose()}
}
function Find-Original([string]$Folder){
 $Matches=@(Get-ChildItem -LiteralPath $Folder -Filter tanktics.exe -File -Recurse | Where-Object {Test-Path -LiteralPath (Join-Path $_.DirectoryName 'data/tankdata.bin')})
 if($Matches.Count -ne 1){throw 'Select a folder or RIP ZIP containing one tanktics.exe and data/tankdata.bin. For an installer disc image, install or extract the original game first.'}
 if((Get-FileHash -LiteralPath $Matches[0].FullName).Hash -ne 'EFB9650FA28756D04A8D6CBBBD6844C5AD6B32B4DFFFB8AF6672AA96E83D4D10' -or (Get-FileHash -LiteralPath (Join-Path $Matches[0].DirectoryName 'data/tankdata.bin')).Hash -ne '65E90B5F90706821A297B86010D70D7EABF01B66109F24F3026B83B275CA9F6F'){throw 'This original game edition is not supported. See the English-version hashes in the setup guide.'}
 return $Matches[0].DirectoryName
}
$Install.Add_Click({
 try{
  if(!(Test-Path -LiteralPath $Source.Text)){throw 'Choose your original game folder or RIP ZIP first.'}
  $Target=[IO.Path]::GetFullPath($Destination.Text)
  if((Test-Path -LiteralPath $Target) -and @(Get-ChildItem -LiteralPath $Target -Force).Count){throw 'Choose an empty installation folder. Setup will not replace an existing game or its saves.'}
  $script:Busy=$true;$Install.Enabled=$false;$FolderButton.Enabled=$false;$ZipButton.Enabled=$false;$DestinationButton.Enabled=$false;$Source.ReadOnly=$true;$Destination.ReadOnly=$true;$Progress.Style='Marquee'
  New-Item -ItemType Directory -Force $Target | Out-Null
  $Cache=Join-Path $Target 'setup-downloads';New-Item -ItemType Directory -Force $Cache | Out-Null
  # Packaged launchers supply their exact reviewed source commit.
  $Archive=Join-Path $Cache 'source.zip'
  Download ('https://github.com/MikuruSaori/Tanktics/archive/'+$SourceRevision+'.zip') $Archive
  Set-Status 'Extracting the native port source...'
  Expand-Archive -LiteralPath $Archive -DestinationPath $Cache
  $Project=@(Get-ChildItem -LiteralPath $Cache -Directory | Where-Object {Test-Path -LiteralPath (Join-Path $_.FullName 'scripts/setup.ps1')})
  if($Project.Count -ne 1){throw 'The setup source archive is incomplete.'}
  $ProjectRoot=$Project[0].FullName
  $Original=$Source.Text
  if(!(Get-Item -LiteralPath $Original).PSIsContainer){
   if([IO.Path]::GetExtension($Original) -ne '.zip'){throw 'Choose an extracted game folder or RIP ZIP.'}
   Set-Status 'Extracting your game RIP...'
   $Original=Join-Path $Cache 'original-game';Expand-Archive -LiteralPath $Source.Text -DestinationPath $Original
  }
  $Original=Find-Original $Original
  # Portable Node stays inside this installation; no system-wide install needed.
  $NodeFolder=Join-Path $Cache 'node';New-Item -ItemType Directory -Force $NodeFolder | Out-Null
  $Sums=Join-Path $Cache 'node-checksums.txt';Download 'https://nodejs.org/dist/latest-v24.x/SHASUMS256.txt' $Sums
  $NodeEntry=@(Get-Content -LiteralPath $Sums | Where-Object {$_ -match '^([a-f0-9]{64})\s+(node-v24\.[0-9]+\.[0-9]+-win-x64\.zip)$'})
  if($NodeEntry.Count -ne 1){throw 'Could not identify the official Node.js Windows LTS package.'}
  $Fields=$NodeEntry[0] -split '\s+';$NodeZip=Join-Path $Cache $Fields[1]
  Download ('https://nodejs.org/dist/latest-v24.x/'+$Fields[1]) $NodeZip
  if((Get-FileHash -LiteralPath $NodeZip).Hash -ne $Fields[0]){throw 'Node.js checksum verification failed.'}
  Expand-Archive -LiteralPath $NodeZip -DestinationPath $NodeFolder
  $Node=(Get-ChildItem -LiteralPath $NodeFolder -Directory | Select-Object -First 1).FullName
  $PriorPath=$env:PATH;$env:PATH=$Node+';'+$env:PATH
  $OutputLog=Join-Path $Target 'setup.log';$ErrorLog=Join-Path $Target 'setup-errors.log'
  Set-Status 'Preparing and building Tanktics. The first setup can take a while; progress is saved in setup.log.'
  try{
   $Arguments=@('-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+(Join-Path $ProjectRoot 'scripts/setup.ps1')+'"'),'-GamePath',('"'+$Original.TrimEnd('\')+'"'))
   $Job=Start-Process -FilePath (Join-Path $PSHOME 'powershell.exe') -ArgumentList $Arguments -WindowStyle Hidden -RedirectStandardOutput $OutputLog -RedirectStandardError $ErrorLog -PassThru
   $null=$Job.Handle
   while(!$Job.HasExited){[Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 100;$Job.Refresh()}
   $Job.WaitForExit()
   if($Job.ExitCode -ne 0){throw ('Setup failed. Details are saved in '+$OutputLog+' and '+$ErrorLog)}
  }finally{$env:PATH=$PriorPath}
  $Exe=Join-Path $ProjectRoot 'native-prototype/bin/tanktics-menu.exe'
  if(!(Test-Path -LiteralPath $Exe)){throw 'The build did not produce the game executable.'}
  $Shell=New-Object -ComObject WScript.Shell
  $ShortcutPath=Join-Path ([Environment]::GetFolderPath('Desktop')) 'Tanktics.lnk'
  if(Test-Path -LiteralPath $ShortcutPath){$ShortcutPath=Join-Path ([Environment]::GetFolderPath('Desktop')) 'Tanktics (Native).lnk';if(Test-Path -LiteralPath $ShortcutPath){throw 'Tanktics built, but an existing desktop shortcut was preserved. Launch the executable listed in setup.log.'}}
  $Link=$Shell.CreateShortcut($ShortcutPath);$Link.TargetPath=$Exe;$Link.Arguments='--lock-campaign';$Link.WorkingDirectory=$ProjectRoot;$Link.IconLocation=(Join-Path $ProjectRoot 'game/tanktics.exe')+',0';$Link.Save()
  $Progress.Style='Continuous';$Progress.Value=100
  Set-Status 'Tanktics is ready. Use the new desktop shortcut to play. You no longer need an internet connection.'
  $Install.Text='Finished';$Install.Enabled=$false
 }catch{
  $Progress.Style='Continuous';$Progress.Value=0
  Set-Status $_.Exception.Message
  [Windows.Forms.MessageBox]::Show($Form,$_.Exception.Message,'Tanktics setup','OK','Error') | Out-Null
  $Install.Enabled=$true;$FolderButton.Enabled=$true;$ZipButton.Enabled=$true;$DestinationButton.Enabled=$true;$Source.ReadOnly=$false;$Destination.ReadOnly=$false
 }finally{$script:Busy=$false}
})
if($PreviewImage){$Form.CreateControl();$Form.Show();$Form.Refresh();$Bitmap=New-Object Drawing.Bitmap($Form.Width,$Form.Height);try{$Form.DrawToBitmap($Bitmap,(New-Object Drawing.Rectangle(0,0,$Form.Width,$Form.Height)));$Bitmap.Save($PreviewImage,[Drawing.Imaging.ImageFormat]::Png)}finally{$Bitmap.Dispose();$Form.Close()}}else{[void]$Form.ShowDialog()}
$Form.Dispose()

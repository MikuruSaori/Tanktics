param([string]$Git='git')
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$gitCommand=Get-Command $Git -ErrorAction Stop
$Git=$gitCommand.Source
& $Git --version
if($LASTEXITCODE -ne 0){throw 'Git is not usable'}
if(!(Test-Path -LiteralPath (Join-Path $root '.git'))){
    # Refuse initialization if this path is already part of a parent repository.
    $previousPreference=$ErrorActionPreference
    $ErrorActionPreference='Continue'
    $parentRepo=& $Git -C $root rev-parse --show-toplevel 2>$null
    $parentExit=$LASTEXITCODE
    $ErrorActionPreference=$previousPreference
    if($parentExit -eq 0){throw "Project is inside another repository: $parentRepo"}
    & $Git -C $root init --initial-branch=main
    if($LASTEXITCODE -ne 0){throw 'Git initialization failed'}
}
$current=& $Git -C $root config --get remote.origin.url
if($LASTEXITCODE -ne 0){& $Git -C $root remote add origin 'https://github.com/MikuruSaori/Tanktics.git'}
elseif($current -ne 'https://github.com/MikuruSaori/Tanktics.git'){& $Git -C $root remote set-url origin 'https://github.com/MikuruSaori/Tanktics.git'}
if($LASTEXITCODE -ne 0){throw 'Remote configuration failed'}
& $Git -C $root remote -v
& $Git -C $root status --short --untracked-files=all
# Intentionally does not stage, commit, fetch, authenticate, or push.

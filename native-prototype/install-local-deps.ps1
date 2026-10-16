# Run from a PowerShell session with internet access. User approved local installation.
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
$deps=Join-Path $PSScriptRoot 'deps'
New-Item -ItemType Directory -Force -Path $deps | Out-Null
$headers=@{'User-Agent'='Tanktics-native-prototype-setup'}
$selection=@(
    @{repo='mstorsjo/llvm-mingw';pattern='^llvm-mingw-.*-ucrt-x86_64\.zip$';folder='llvm'},
    @{repo='libsdl-org/SDL';pattern='^SDL3-devel-.*-mingw\.(zip|tar\.gz)$';folder='sdl'}
)
$installed=@()
foreach($item in $selection){
    $release=Invoke-RestMethod -Headers $headers -Uri "https://api.github.com/repos/$($item.repo)/releases/latest"
    $asset=@($release.assets | Where-Object name -Match $item.pattern | Sort-Object name | Select-Object -First 1)
    if($asset.Count -ne 1){throw "No matching official asset for $($item.repo)"}
    $asset=$asset[0]
    $url=[Uri]$asset.browser_download_url
    if($url.Scheme -ne 'https' -or $url.Host -ne 'github.com' -or !$url.AbsolutePath.StartsWith("/$($item.repo)/releases/download/")){throw 'Unexpected download origin'}
    if($asset.name -ne [IO.Path]::GetFileName($asset.name)){throw 'Invalid asset name'}
    if($asset.digest -notmatch '^sha256:[0-9a-fA-F]{64}$'){throw 'Release asset has no published SHA256 digest; stop for manual verification'}
    $archive=Join-Path $deps $asset.name
    if(!(Test-Path -LiteralPath $archive)){
        $partial="$archive.partial"
        Invoke-WebRequest -UseBasicParsing -Headers $headers -Uri $url.AbsoluteUri -OutFile $partial
        if((Get-FileHash -LiteralPath $partial -Algorithm SHA256).Hash.ToLowerInvariant() -ne $asset.digest.Substring(7).ToLowerInvariant()){throw "Hash mismatch: $partial"}
        Move-Item -LiteralPath $partial -Destination $archive
    }
    if((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant() -ne $asset.digest.Substring(7).ToLowerInvariant()){throw "Hash mismatch: $archive"}
    $target=Join-Path $deps $item.folder
    if(Test-Path -LiteralPath $target){throw "Extraction directory already exists: $target. Existing dependencies will not be overwritten."}
    $listing=& tar -tf $archive
    if($LASTEXITCODE -ne 0){throw 'Cannot inspect archive'}
    foreach($member in $listing){if($member -match '(^[/\\]|^[A-Za-z]:|(^|[/\\])\.\.([/\\]|$))'){throw 'Unsafe archive path'}}
    New-Item -ItemType Directory -Path $target | Out-Null
    & tar -xf $archive -C $target
    if($LASTEXITCODE -ne 0){throw 'Extraction failed'}
    $installed+=@{repository=$item.repo;release=$release.tag_name;asset=$asset.name;url=$url.AbsoluteUri;sha256=$asset.digest.Substring(7)}
}
$installed | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $deps 'installed-releases.json')
$compiler=Get-ChildItem -LiteralPath (Join-Path $deps 'llvm') -Recurse -Filter clang++.exe | Where-Object { $_.Directory.Name -eq 'bin' } | Select-Object -First 1
$sdl=Get-ChildItem -LiteralPath (Join-Path $deps 'sdl') -Recurse -Filter SDL3.dll | Where-Object { $_.FullName -match 'x86_64-w64-mingw32[\\/]bin[\\/]' } | Select-Object -First 1
if(!$compiler -or !$sdl){throw 'Expected x64 development package layout not found'}
$sdlRoot=$sdl.Directory.Parent.FullName
& (Join-Path $PSScriptRoot 'build.ps1') -Compiler $compiler.FullName -SDLRoot $sdlRoot
if($LASTEXITCODE -ne 0){throw 'Build failed'}
Write-Output 'Dependencies installed locally and build checks passed.'

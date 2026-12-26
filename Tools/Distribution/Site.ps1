#requires -Version 7.2
<#
.SYNOPSIS
    Create an entirely local release page from the packages and the four real game captures.
.EXAMPLE
    .\Tools\Distribution\Site.ps1 -ReleaseDir .\Builds\Release -Gallery .\Saved\FirstDrive
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$ReleaseDir,
    [Parameter(Mandatory)][string]$Gallery,
    [string]$Concept='D:\桌面文件\游戏\上海 · 极速之境 - 开场提案\片头概念稿.png'
)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$release=(Get-Item -LiteralPath $ReleaseDir).FullName
$shots=(Get-Item -LiteralPath $Gallery).FullName
$media=Join-Path $release 'media'
function Format-ReleaseSize([long]$Bytes) {
    if ($Bytes -ge 1GB) { return ('{0:0.00} GiB' -f ($Bytes/1GB)) }
    return ('{0:0.0} MiB' -f ($Bytes/1MB))
}
$info=@{}
$hashes=Get-Content -LiteralPath "$release\SHA256SUMS.txt" -Encoding ascii
foreach ($line in $hashes) {
    if ($line -notmatch '^([a-fA-F0-9]{64})  (Shanghai-(\d+\.\d+\.\d+(?:-[A-Za-z0-9]+)?)-Win64(?:-Setup\.exe|\.zip))$') {
        throw "Unexpected checksum entry: $line"
    }
    $digest=$Matches[1]; $name=$Matches[2]; $version=$Matches[3].Replace('-',' ')
    $path=Join-Path $release $name
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $digest) { throw "Checksum mismatch: $name" }
    if ($info['version'] -and $info['version'] -ne $version) { throw 'Mismatched game build numbers.' }
    $info['version']=$version
    $kind=[IO.Path]::GetExtension($name).Substring(1)
    $info[$kind]=$name
    $info["$kind-size"]=Format-ReleaseSize (Get-Item -LiteralPath $path).Length
    $info["$kind-hash"]=$digest
}
if (!$info['exe'] -or !$info['zip']) { throw 'The release must contain a ZIP and an installer.' }
$archive=[IO.Compression.ZipFile]::OpenRead((Join-Path $release $info['zip']))
try {
    $unpacked=($archive.Entries | Measure-Object -Property Length -Sum).Sum
    $info['disk']=Format-ReleaseSize $unpacked
} finally { $archive.Dispose() }
$assets=[ordered]@{
    'Concept.png'=$Concept
    'Logo.png'="$root\Content\Brand\Logo.png"
    'Icon.png'="$root\Content\Brand\Logo-Icon.png"
    'Select.png'="$shots\Select.png"
    'Cockpit.png'="$shots\Cockpit.png"
    'Track.png'="$shots\Track.png"
    'Service.png'="$shots\Service.png"
}
$info['trailer-button']=''
$info['trailer-dialog']=''
if (Test-Path -LiteralPath "$shots\Trailer.mp4" -PathType Leaf) {
    $assets['Trailer.mp4']="$shots\Trailer.mp4"
    $info['trailer-button']='<a class="play" data-open-video href="media/Trailer.mp4"><svg aria-hidden="true" viewBox="0 0 24 24"><path fill="currentColor" d="M5 3v18l16-9z"/></svg>观看短片</a>'
    $info['trailer-dialog']='<dialog id="trailer" aria-label="游戏短片"><form method="dialog"><button class="close" aria-label="关闭短片">×</button></form><video controls playsinline preload="none" poster="media/Track.png" src="media/Trailer.mp4"></video></dialog>'
}
[IO.Directory]::CreateDirectory($media) | Out-Null
foreach ($entry in $assets.GetEnumerator()) {
    $src=Get-Item -LiteralPath $entry.Value
    $dest=Join-Path $media $entry.Key
    if (!$src.Length) { throw "Empty asset: $src" }
    if ($src.FullName -ine $dest) { Copy-Item -LiteralPath $src.FullName -Destination $dest -Force }
}
$html=Get-Content -Raw -Encoding utf8 -LiteralPath "$PSScriptRoot\Release.html"
foreach ($key in $info.Keys) { $html=$html.Replace("@@$key@@",$info[$key]) }
if ($html -match '@@[a-z\-]+@@') { throw "Unresolved page token $($Matches[0])" }
[IO.File]::WriteAllText("$release\index.html",$html,[Text.UTF8Encoding]::new($false))
Write-Output "Offline download page: $release\index.html"

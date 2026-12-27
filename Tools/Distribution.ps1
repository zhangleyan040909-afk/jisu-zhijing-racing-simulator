#requires -Version 7.2
<#
.SYNOPSIS
    Build the portable ZIP and per-user offline installer from a cooked Win64 Shipping folder.
.EXAMPLE
    .\Tools\Distribution.ps1 -StageDir .\Builds\Shipping\Windows
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$StageDir,
    [ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version='14.0.0',
    [ValidatePattern('^([A-Za-z0-9]+)?$')][string]$Channel='',
    [string]$OutputDir=(Join-Path $PSScriptRoot '..\Builds\Release'),
    [string]$RedistPath='E:\EpicGames\UE_5.9\Engine\Extras\Redist\en-us\vc_redist.x64.exe',
    [string]$MakeNSIS,
    [string]$Proxy,
    [switch]$Offline
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
if (!$IsWindows) { throw 'The Shanghai distribution tool requires Windows.' }
$root=Split-Path -Parent $PSScriptRoot
$cache=Join-Path $root '.local\distribution'
$art=Join-Path $PSScriptRoot 'Distribution'
$stage=Get-Item -LiteralPath $StageDir
$label=if ($Channel) { "$Version $Channel" } else { $Version }
$stem='Shanghai-'+$label.Replace(' ','-')+'-Win64'
if (!$stage.PSIsContainer) { throw 'StageDir must be the cooked Windows folder.' }

# Use a private, hash-pinned NSIS toolchain. No software is installed globally.
function Get-DistributionCompiler {
    if ($MakeNSIS) { return (Get-Item -LiteralPath $MakeNSIS).FullName }
    $compiler=Join-Path $cache 'nsis-3.13\Bin\makensis.exe'
    if (Test-Path -LiteralPath $compiler -PathType Leaf) { return $compiler }
    $archive=Join-Path $cache 'nsis.zip'
    if (!(Test-Path -LiteralPath $archive)) {
        if ($Offline) { throw "NSIS is not cached. Place nsis-3.13.zip at $archive or specify -MakeNSIS." }
        $web=@{
            Uri='https://downloads.sourceforge.net/project/nsis/NSIS%203/3.13/nsis-3.13.zip'
            OutFile=$archive
            TimeoutSec=120
            MaximumRetryCount=2
        }
        if ($Proxy) { $web.Proxy=$Proxy }
        Invoke-WebRequest @web
    }
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne 'BA63DFFC4410EE89193E1CB5A41989991BD77C61068DA17E3156D136B7B0B3D8') {
        throw 'NSIS compiler archive integrity check failed.'
    }
    Expand-Archive -LiteralPath $archive -DestinationPath $cache -Force
    return (Get-Item -LiteralPath $compiler).FullName
}

function Assert-ShippingFile([string]$FilePath) {
    $item=Get-Item -LiteralPath $FilePath
    if (!$item.Length) { throw "Empty release file: $FilePath" }
    if ($item.Extension -ieq '.exe') {
        $stream=$item.OpenRead()
        try {
            if ($stream.ReadByte() -ne 77 -or $stream.ReadByte() -ne 90) { throw "Invalid executable: $FilePath" }
        } finally { $stream.Dispose() }
    }
}

$required=@('Shanghai.exe','Shanghai\Content\Survey\Anting.sic','Shanghai\Content\Survey\Attribution.txt','Shanghai\Binaries\Win64\Shanghai-Win64-Shipping.exe',
            'Shanghai\Content\Brand\Logo.png','Shanghai\Content\Brand\Wordmark-A.png','Shanghai\Content\Brand\Wordmark-B.png',
            'Shanghai\Content\Brand\Shade.png','Shanghai\Content\Brand\SoftEdge.png','Shanghai\Content\Brand\Chassis.png',
            'Shanghai\Content\Brand\Location.png','Shanghai\Content\Brand\FirstLight.png')
foreach ($i in 0..17) { $required+="Shanghai\Content\Radio\$i.wav" }
foreach ($path in $required) { Assert-ShippingFile (Join-Path $stage.FullName $path) }
$pakDir=Join-Path $stage.FullName 'Shanghai\Content\Paks'
if (!(Get-ChildItem -LiteralPath $pakDir -Filter '*.pak' -File)) { throw 'Cooked .pak is missing.' }
if (!(Get-ChildItem -LiteralPath $pakDir -Filter '*.ucas' -File) -or !(Get-ChildItem -LiteralPath $pakDir -Filter '*.utoc' -File)) {
    throw 'Cooked IoStore container or table of contents is missing.'
}
Assert-ShippingFile $RedistPath
$signature=Get-AuthenticodeSignature -LiteralPath $RedistPath
if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch '(^|, )CN=Microsoft Corporation(,|$)') {
    throw "Expected a valid Microsoft-signed VC++ runtime at $RedistPath"
}
$vcInfo=(Get-Item -LiteralPath $RedistPath).VersionInfo
$vcVer='{0}.{1}.{2}.{3}' -f $vcInfo.FileMajorPart,$vcInfo.FileMinorPart,$vcInfo.FileBuildPart,$vcInfo.FilePrivatePart
New-Item -ItemType Directory -Path $cache -Force | Out-Null
$compiler=Get-DistributionCompiler
$destination=[IO.Path]::GetFullPath($OutputDir,(Get-Location).ProviderPath)
if ($destination.StartsWith($stage.FullName+'\',[StringComparison]::OrdinalIgnoreCase) -or $destination -ieq $stage.FullName) {
    throw 'OutputDir must be outside the staging tree.'
}
if ($cache.StartsWith($stage.FullName+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Choose the staged Windows subfolder.' }
$session=Join-Path $cache ('pkg-'+[guid]::NewGuid().ToString('N').Substring(0,10))
$payload=Join-Path $session 'Shanghai'
$setup=Join-Path $session "$stem-Setup.exe"
$zip=Join-Path $session "$stem.zip"
$manifest=Join-Path $session 'uninstall.nsh'
New-Item -ItemType Directory -Path $payload -Force | Out-Null
Write-Host "Creating $stem from $($stage.FullName)"
try {
    # Only cook output belongs here. Never alter the original staging tree or ship local saves.
    foreach ($file in Get-ChildItem -LiteralPath $stage.FullName -Recurse -File -Force) {
        $rel=[IO.Path]::GetRelativePath($stage.FullName,$file.FullName)
        if ($rel -match '(^|\\)(Saved|Intermediate|DerivedDataCache|\.git|\.local)(\\|$)' -or
            $rel -match '^(Manifest_.*\.txt|UECommandLine\.txt)$' -or
            $rel -match '\.(pdb|obj|ilk|log|dmp|suo|tmp|bak|env)$') { continue }
        if ($rel -match '[\x00-\x1f"$]' -or $file.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
            throw "Unsupported release path: $rel"
        }
        if ($rel -match '^Engine\\Extras\\Redist\\en-us\\(vc_redist.x64.exe|GameInputRedist.msi)$') {continue}
        if ($rel -match '(^|\\)Source\\|\.(h|cpp|uproject|cs|ps1|py)$') {throw "Unexpected project file $rel"}
        $to=Join-Path $payload $rel
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($to)) | Out-Null
        [IO.File]::Copy($file.FullName,$to)
    }
    $prereq=New-Item -Path "$payload\Prerequisites" -ItemType Directory -Force
    $inputRedist=Join-Path (Split-Path -Parent $RedistPath) 'GameInputRedist.msi'
    if (Test-Path -LiteralPath $inputRedist) { Copy-Item -LiteralPath $inputRedist -Destination $prereq.FullName }
    Copy-Item -LiteralPath $RedistPath -Destination "$prereq\vc_redist.x64.exe" -Force
    $license=New-Item -Path "$payload\Licenses" -ItemType Directory -Force
    Copy-Item -LiteralPath "$root\ThirdParty\f1-circuits\LICENSE.md" -Destination "$license\Circuit.md"
    $copying=Join-Path (Split-Path -Parent (Split-Path -Parent $compiler)) 'COPYING'
    if (Test-Path -LiteralPath $copying) { Copy-Item -LiteralPath $copying -Destination "$license\NSIS.txt" }
    $guide=(Get-Content -LiteralPath "$art\DriverGuide.txt" -Raw -Encoding utf8).Replace('@VERSION@',$label)
    [IO.File]::WriteAllText("$payload\驾驶指南.txt",$guide,[Text.UTF8Encoding]::new($true))

    $files=@(Get-ChildItem -LiteralPath $payload -Recurse -File -Force | Sort-Object FullName)
    $dirs=@(Get-ChildItem -LiteralPath $payload -Recurse -Directory -Force | Sort-Object { $_.FullName.Length } -Descending)
    $kb=[int][Math]::Ceiling(($files | Measure-Object -Property Length -Sum).Sum/1KB)
    $lines=@(
        foreach ($file in $files) { 'Delete "$INSTDIR\'+[IO.Path]::GetRelativePath($payload,$file.FullName)+'"' }
        foreach ($dir in $dirs) { 'RMDir "$INSTDIR\'+[IO.Path]::GetRelativePath($payload,$dir.FullName)+'"' }
    )
    Set-Content -LiteralPath $manifest -Value $lines -Encoding utf8BOM
    Write-Host "Bundling $($files.Count) files, $kb KiB, VC++ x64 $vcVer"
    $options=@('/V2','/WX',"/DSETUP=$setup","/DVERSION=$Version","/DDISPVER=$label","/DVCVER=$vcVer",
               "/DPAYLOAD=$payload","/DSIZEKB=$kb","/DREMOVE_MANIFEST=$manifest","$art\Shanghai.nsi")
    & $compiler @options
    if ($LASTEXITCODE) { throw "NSIS build failed ($LASTEXITCODE)" }
    Assert-ShippingFile $setup
    [IO.Compression.ZipFile]::CreateFromDirectory($payload,$zip,[IO.Compression.CompressionLevel]::Fastest,$true,[Text.Encoding]::UTF8)
    $check=[IO.Compression.ZipFile]::OpenRead($zip)
    try {
        if ($check.Entries.Count -ne $files.Count) { throw 'Unexpected ZIP entry count.' }
        foreach ($file in $files) {
            $entry=$check.GetEntry('Shanghai/'+[IO.Path]::GetRelativePath($payload,$file.FullName).Replace('\','/'))
            if (!$entry -or $entry.Length -ne $file.Length) { throw "ZIP validation failed for $file" }
        }
    } finally { $check.Dispose() }
    $hashes=foreach ($path in @($setup,$zip)) {
        (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()+'  '+[IO.Path]::GetFileName($path)
    }
    Set-Content -LiteralPath "$session\SHA256SUMS.txt" -Value $hashes -Encoding ascii
    [IO.Directory]::CreateDirectory($destination) | Out-Null
    foreach ($item in @($setup,$zip,"$session\SHA256SUMS.txt")) {
        $published=Join-Path $destination ([IO.Path]::GetFileName($item))
        [IO.File]::Copy($item,$published,$true)
        Get-Item -LiteralPath $published | Select-Object FullName,Length
    }
    foreach ($line in $hashes) {
        $parts=$line -split '  ',2
        if ((Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $destination $parts[1])).Hash -ne $parts[0]) {
            throw "Delivery checksum failed for $($parts[1])"
        }
    }
} finally {
    # The sole cleanup target is this invocation's random, private packaging folder.
    $actual=(Get-Item -LiteralPath $session -Force).FullName
    if ((Split-Path -Parent $actual) -ieq (Get-Item -LiteralPath $cache).FullName -and
        (Split-Path -Leaf $actual) -match '^pkg-[a-f0-9]{10}$' -and
        !(Get-Item -LiteralPath $actual -Force).LinkType) {
        Remove-Item -LiteralPath $actual -Force -Recurse
    }
}

param([string]$Version='1.0.0',[string]$EngineRoot='E:\EpicGames\UE_5.9')
$ErrorActionPreference='Stop'
if ($Version -notmatch '^\d+\.\d+\.\d+(-[a-z0-9]+)?$') {throw 'Unexpected version label'}
$root=& "$PSScriptRoot\ProjectRoot.ps1"
$folder="$root\Builds\UE-Shipping\Windows"
$dest="$root\Builds\Shanghai-$Version-Win64.zip"
if (!(Test-Path -LiteralPath "$folder\Shanghai.exe")) {throw 'Build the Win64 release before archiving.'}
if (Test-Path -LiteralPath $dest) {throw "Already archived at $dest"}
Copy-Item -LiteralPath "$root\Docs\FirstDrive.md" -Destination "$folder\FirstDrive.md"
Copy-Item -LiteralPath "$root\ThirdParty\f1-circuits\LICENSE.md" -Destination "$folder\Circuit-LICENSE.md"
$redist=Join-Path $EngineRoot 'Engine\Extras\Redist\en-us'
$prereqs=Join-Path $folder 'Engine\Extras\Redist\en-us'
New-Item -ItemType Directory -Force -Path $prereqs | Out-Null
foreach ($file in 'vc_redist.x64.exe','GameInputRedist.msi') {
    Copy-Item -LiteralPath "$redist\$file" -Destination "$prereqs\$file"
}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$work=Join-Path $root ".local\archive-$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $work | Out-Null
$zip=Join-Path $work 'Win64.zip'
$pack=[IO.Compression.ZipFile]::Open($zip,[IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($file in Get-ChildItem -LiteralPath $folder -Recurse -File) {
        $relative=$file.FullName.Substring($folder.Length+1).Replace('\','/')
        if ($relative -match '(^|/)Saved/|\.(pdb|log|dmp)$') { continue }
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($pack,$file.FullName,"Windows/$relative",[IO.Compression.CompressionLevel]::Fastest) | Out-Null
    }
} finally {
    $pack.Dispose()
}
[IO.Compression.ZipFile]::ExtractToDirectory($zip,"$work\portable")
& "$PSScriptRoot\SmokeWin64.ps1" -Archive "$work\portable\Windows" -Width 1280 -Height 720 -Launcher
Move-Item -LiteralPath $zip -Destination $dest
$hash=(Get-FileHash -LiteralPath $dest -Algorithm SHA256).Hash
Set-Content -LiteralPath "$dest.sha256" -Value "$hash  $([IO.Path]::GetFileName($dest))" -Encoding ascii
Write-Host "$dest verified. SHA256 $hash"

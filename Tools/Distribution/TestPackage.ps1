#requires -Version 7.2
<#
.SYNOPSIS
    Test the installer against an isolated fixture. Explicitly pass -ReleaseDir to test a real package.
.DESCRIPTION
    Temporarily registers the app for this user and verifies shortcuts, ZIP parity and save retention.
    Launches only the test copy when -Launch is set. Refuses existing installations. No elevation or network access.
#>
[CmdletBinding()]
param([string]$ReleaseDir,[switch]$Launch)
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$work=Join-Path $root '.local\distribution'
$tag=[guid]::NewGuid().ToString('N').Substring(0,10)
$testFolder=Join-Path $work ("qa-$tag")
$install=Join-Path $testFolder '上海 试装'
$key='HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\ShanghaiFirstDrive'
$links=@(
    (Join-Path ([Environment]::GetFolderPath([Environment+SpecialFolder]::DesktopDirectory)) '上海 · 极速之境.lnk'),
    (Join-Path ([Environment]::GetFolderPath([Environment+SpecialFolder]::Programs)) '上海 · 极速之境.lnk')
)
foreach ($path in @($key)+$links) {
    if (Test-Path -LiteralPath $path) { throw "A registration or shortcut already exists. Refusing to touch it: $path" }
}
New-Item -ItemType Directory -Path $testFolder | Out-Null
if (!$ReleaseDir) {
    Write-Host 'Running fixture test. No real game package will be opened.'
    $stage=Join-Path $testFolder 'stage'
    New-Item -ItemType Directory -Path "$stage\Shanghai\Binaries\Win64","$stage\Shanghai\Content\Paks","$stage\Shanghai\Saved","$stage\Shanghai\Content\Radio" | Out-Null
    foreach ($file in @('Shanghai.exe','Shanghai\Binaries\Win64\Shanghai-Win64-Shipping.exe','Shanghai\Saved\excluded.txt')) {
        [IO.File]::WriteAllText("$stage\$file",'MZ test fixture')
    }
    foreach ($ext in 'pak','utoc','ucas') { [IO.File]::WriteAllText("$stage\Shanghai\Content\Paks\sample.$ext",'mock asset') }
    foreach ($index in 0..17) { [IO.File]::WriteAllText("$stage\Shanghai\Content\Radio\$index.wav",'mock radio') }
    Copy-Item -LiteralPath "$root\Content\Brand" -Destination "$stage\Shanghai\Content" -Recurse
    $ReleaseDir=Join-Path $testFolder 'out'
    & "$root\Tools\Distribution.ps1" -StageDir $stage -OutputDir $ReleaseDir -Offline | Out-Host
}
$release=(Get-Item -LiteralPath $ReleaseDir).FullName
$hashes=Get-Content -LiteralPath "$release\SHA256SUMS.txt" -Encoding ascii
$verified=@{}
foreach ($line in $hashes) {
    if ($line -notmatch '^([0-9a-fA-F]{64})  (Shanghai-[A-Za-z0-9.\-]+-Win64(?:-Setup\.exe|\.zip))$') { throw "Unexpected SHA256SUMS entry: $line" }
    $name=$Matches[2]
    $expected=$Matches[1]
    $file=Join-Path $release $name
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $expected) { throw "Wrong SHA-256: $name" }
    $verified[[IO.Path]::GetExtension($name)]=$file
}
if (!$verified['.exe'] -or !$verified['.zip']) { throw 'Both ZIP and installer must be listed.' }
$setup=$verified['.exe']
$archive=$verified['.zip']
$marker=[IO.Path]::Combine($install,'Shanghai','Saved','SaveGames','保留测试.sav')
$extra=Join-Path $install '本地文件.txt'
$payloadCount=0
$done=$false
try {
    $proc=Start-Process -FilePath $setup -WindowStyle Hidden -ArgumentList "/S /D=$install" -PassThru -Wait
    if ($proc.ExitCode) { throw "Install failed with exit code $($proc.ExitCode). Verify the VC++ x64 runtime is already installed." }
    if ((Get-ItemProperty -LiteralPath $key).InstallLocation -ine $install) { throw 'Registration does not point to the isolated test folder.' }
    $shell=New-Object -ComObject WScript.Shell
    foreach ($link in $links) {
        if (!(Test-Path -LiteralPath $link)) { throw "Missing shortcut: $link" }
        $actual=$shell.CreateShortcut($link).TargetPath
        if ($actual -ine "$install\Shanghai.exe") { throw "Unexpected shortcut target: $actual" }
    }
    $zip=[IO.Compression.ZipFile]::OpenRead($archive)
    try {
        foreach ($entry in $zip.Entries) {
            if (!$entry.FullName.StartsWith('Shanghai/') -or $entry.FullName.Contains('..') -or $entry.FullName -match '/Saved/') { throw "Invalid ZIP entry: $($entry.FullName)" }
            $name=$entry.FullName.Substring(9).Replace('/','\')
            $target=Join-Path $install $name
            $file=Get-Item -LiteralPath $target
            if ($file.Length -ne $entry.Length) { throw "Length mismatch: $name" }
            $stream=$entry.Open()
            try { $hash=(Get-FileHash -InputStream $stream -Algorithm SHA256).Hash } finally { $stream.Dispose() }
            if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $hash) { throw "File mismatch: $name" }
            $payloadCount++
        }
    } finally { $zip.Dispose() }
    if ((Get-ChildItem -LiteralPath $install -Recurse -File -Force | Measure-Object).Count -ne ($payloadCount+1)) {
        throw 'Unexpected files in installed copy.'
    }
    if ($Launch) {
        & "$root\Tools\ReviewOpening.ps1" -StageDir $install -Width 1920 -Height 1080 -Tag "installed-$tag"
        # Wait for the child process and the system to release the file handles.
        foreach ($binary in @("$install\Shanghai.exe","$install\Shanghai\Binaries\Win64\Shanghai-Win64-Shipping.exe")) {
            $until=[DateTime]::UtcNow.AddSeconds(15)
            do {
                Start-Sleep -Milliseconds 300
                try { $handle=[IO.File]::Open($binary,'Open','Write','None'); $handle.Dispose(); break }
                catch [IO.IOException] { if ([DateTime]::UtcNow -ge $until) {throw} }
            } while ($true)
        }
    }
    New-Item -ItemType Directory -Path ([IO.Path]::GetDirectoryName($marker)) -Force | Out-Null
    [IO.File]::WriteAllText($marker,$tag)
    [IO.File]::WriteAllText($extra,$tag)
    $done=$true
} finally {
    $uninstall=Join-Path $install 'Uninstall.exe'
    if ((Test-Path -LiteralPath $uninstall) -and (Test-Path -LiteralPath $key) -and
        (Get-ItemProperty -LiteralPath $key).InstallLocation -ieq $install) {
        $removed=Start-Process -FilePath $uninstall -WindowStyle Hidden -ArgumentList '/S' -Wait -PassThru
        if ($removed.ExitCode) { throw "Uninstall failed: $($removed.ExitCode)" }
    }
}
$until=[DateTime]::UtcNow.AddSeconds(10)
while ((Test-Path -LiteralPath $key) -and [DateTime]::UtcNow -lt $until) {Start-Sleep -Milliseconds 250}
foreach ($path in @($key)+$links) { if (Test-Path -LiteralPath $path) { throw "Residue after uninstall: $path" } }
if (!$done -or [IO.File]::ReadAllText($marker) -ne $tag -or [IO.File]::ReadAllText($extra) -ne $tag) { throw 'User data was not preserved.' }
if ((Get-ChildItem -LiteralPath $install -Recurse -File -Force | Measure-Object).Count -ne 2) { throw 'Residual packaged files after uninstall.' }
$testPath=(Get-Item -LiteralPath $testFolder).FullName
if ((Split-Path -Parent $testPath) -ieq (Get-Item -LiteralPath $work).FullName -and
    (Split-Path -Leaf $testPath) -eq "qa-$tag" -and !(Get-Item -LiteralPath $testPath -Force).LinkType) {
    Remove-Item -LiteralPath $testPath -Recurse -Force
}
Write-Output "PASS | $payloadCount files matched by SHA-256 | Chinese path | 2 shortcuts | uninstall | save and local file retained"

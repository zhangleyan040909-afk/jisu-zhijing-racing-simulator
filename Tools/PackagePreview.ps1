# Package only the native preview, then boot it from a fresh folder.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$zip = Join-Path $root 'Builds\Shanghai-Preview-win64.zip'
$files = @('Shanghai.exe','raylib.dll','glyphs.txt','radio','raylib-LICENSE.txt','circuit-LICENSE.md')
$source = $files | ForEach-Object { Join-Path "$root\Builds" $_ }
if ((Get-ChildItem "$root\Builds\radio" -File -Filter '*.wav').Count -ne 9) {
    throw 'Build all nine radio calls before packaging.'
}
Compress-Archive -LiteralPath $source -DestinationPath $zip -Force
$target = Join-Path $root ('.local\checks\package-' + [guid]::NewGuid().ToString('N'))
Expand-Archive -LiteralPath $zip -DestinationPath $target
$process = Start-Process -FilePath "$target\Shanghai.exe" -WorkingDirectory $target -ArgumentList '--smoke' -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$target\out.log" -RedirectStandardError "$target\err.log"
if ($process.ExitCode -ne 0) { throw "Preview exited with $($process.ExitCode)" }
if (Select-String -Path "$target\*.log" -Pattern 'ERROR:|WARNING: (FILEIO|SHADER|FONT|TEXTURE)') { throw "Review the logs under $target" }
foreach ($frame in 1..7) {
    if ((Get-Item -LiteralPath "$target\smoke-$frame.png").Length -lt 50000) { throw "Bad frame $frame" }
}
Write-Output "Package $zip"
Write-Output "Smoke test passed for 7 frames in $target"
Get-FileHash -LiteralPath $zip -Algorithm SHA256 | Format-List Hash

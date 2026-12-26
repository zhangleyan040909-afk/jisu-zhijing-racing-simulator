param([string]$Archive,[int]$Width=1920,[int]$Height=1080)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if (!$Archive) { $Archive=Join-Path $root 'Builds\UE-Shipping\Windows' }
$binary=Join-Path $Archive 'Shanghai\Binaries\Win64\Shanghai-Win64-Shipping.exe'
if (!(Test-Path -LiteralPath $binary)) {throw "Missing $binary"}
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$check=Join-Path $root ".local\ship-checks\$stamp"
New-Item -ItemType Directory -Path $check -Force | Out-Null
$params=@('-ShanghaiCapture','-RenderOffscreen','-Windowed',"-ResX=$Width","-ResY=$Height",
          '-muteaudio','-unattended','-nosplash','-corelimit=4','-NoScreenMessages',('-UserDir="'+$check+'"'))
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $binary -WorkingDirectory (Split-Path $binary) -ArgumentList $params -PassThru -WindowStyle Hidden
if(!$p.WaitForExit(240000)) {
    $p.Kill()
    throw "The offscreen QA child did not exit. See $check"
}
if($p.ExitCode -ne 0) {throw "Win64 QA exited with $($p.ExitCode)"}
$reports=@("$check\Saved\ShanghaiCapture\Acceptance.txt","$Archive\Shanghai\Saved\ShanghaiCapture\Acceptance.txt",
    "$env:LOCALAPPDATA\Shanghai\Saved\ShanghaiCapture\Acceptance.txt")
$report=$reports | Where-Object { (Test-Path -LiteralPath $_) -and (Get-Item -LiteralPath $_).LastWriteTimeUtc -gt $start } | Select-Object -First 1
if(!$report -or !(Select-String -Quiet -LiteralPath $report -Pattern '^PASS cars=6')) {
    throw "Missing or invalid fresh shipping result. Inspect $check"
}
$csv=Get-ChildItem -LiteralPath (Join-Path (Split-Path (Split-Path $report)) 'Telemetry') -Filter '*.csv' |
    Where-Object LastWriteTimeUtc -gt $start | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
if(!$csv){throw "No telemetry recorded"}
$data=@(Import-Csv -LiteralPath $csv.FullName)
if($data.Count -lt 2 -or $data[0].PSObject.Properties.Name.Count -ne 33){throw "Bad telemetry data"}
Write-Host "$Width x $Height. Win64 Shipping, exit 0, telemetry rows $($data.Count)"
Write-Host "Report $report"
Get-Content -LiteralPath $report

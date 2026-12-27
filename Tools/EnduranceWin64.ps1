#requires -Version 7.2
param([string]$Archive)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive="$root\Builds\UE-Shipping\Windows"}
$bin=Join-Path $Archive 'Shanghai.exe'
$dest="$root\.local\endurance\$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')"
New-Item -ItemType Directory -Path $dest | Out-Null
$params=@('-ShanghaiCapture','-ShanghaiLongRun','-RenderOffscreen','-Windowed','-ResX=1920','-ResY=1080','-muteaudio','-unattended','-nosplash','-NoScreenMessages','-noP4',('-UserDir="'+$dest+'"'))
$proc=Start-Process -FilePath $bin -ArgumentList $params -PassThru -WorkingDirectory $Archive -WindowStyle Hidden
Write-Host "Endurance pid $($proc.Id) in $dest"
if(!$proc.WaitForExit(900000)){throw "Endurance exceeded 15 minutes. Inspect $($proc.Id)"}
if($proc.ExitCode){throw "Game exit $($proc.ExitCode)"}
$result=Get-Content -Raw -LiteralPath "$dest\Saved\ShanghaiCapture\Endurance.txt"
if($result -notmatch '^PASS cars=6 laps=3 ' -or $result -notmatch 'samples=(\d+)' -or [int]$Matches[1] -lt 4900){throw $result}
$rivals=@(Import-Csv -LiteralPath "$dest\Saved\ShanghaiCapture\Opponents.csv")
if($rivals.Count -ne 5){throw 'Missing rival data'}
foreach($r in $rivals){
    if(!([double]$r.wear -gt 0 -and [double]$r.wear -le 1 -and [double]$r.distance_m -gt 14000 -and
         [double]$r.load_N -gt 100 -and [double]$r.speed_ms -gt 1 -and [Math]::Abs([double]$r.offset_m) -lt 10)){
        throw "Rival check failed $($r.car)"
    }
}
Write-Host $result

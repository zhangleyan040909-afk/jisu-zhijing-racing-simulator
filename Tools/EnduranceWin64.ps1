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
Write-Host $result

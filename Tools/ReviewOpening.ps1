#requires -Version 7.2
param([string]$StageDir,[int]$Width=1280,[int]$Height=720,[string]$Tag=(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if (!$StageDir) {$StageDir="$root\Builds\UE-Shipping\Windows"}
$dest="$root\.local\opening-checks\$Tag"
New-Item -ItemType Directory -Path $dest -Force | Out-Null
$start=[DateTime]::UtcNow
$bin=Join-Path $StageDir 'Shanghai.exe'
$params=@('-ShanghaiOpeningReview','-unattended','-RenderOffscreen','-Windowed',"-ResX=$Width","-ResY=$Height",'-nosplash','-NoScreenMessages','-muteaudio','-noP4','-corelimit=4',('-UserDir="'+$dest+'"'))
$p=Start-Process -FilePath $bin -ArgumentList $params -WindowStyle Hidden -PassThru -WorkingDirectory (Split-Path $bin)
if (!$p.WaitForExit(240000)){throw "Review exceeded four minutes. PID $($p.Id)"}
if ($p.ExitCode -ne 0){throw "Opening review error $($p.ExitCode)"}
$gallery="$dest\Saved\OpeningReview"
$result=Get-Item -LiteralPath "$gallery\Result.txt"
if($result.LastWriteTimeUtc -lt $start -or (Get-Content -Raw $result.FullName) -notmatch '^PASS'){throw 'Opening / six-car transition failed'}
foreach($n in 'Title','Grandstand','Garage','Select','W15','SF24','Walk','Power','Radio','Release','Weekend','Grid','Modes','Tyre','Intake','Grip','Peel','Crew','Reach','Brace','Seat','Sill','Halo','LeadBoot','Step','TrailBoot','Belt','Unhook','RimLift','Hands','Couple','Qualifying'){
    $img=Get-Item -LiteralPath "$gallery\$n.png"
    if($img.Length -lt 5000 -or $img.LastWriteTimeUtc -lt $start){throw "Missing or stale $n"}
}
# All six transfer frames must come from different poses. Frozen cameras
# can still write fresh, non-empty files on each capture request.
$stages='Sill','LeadBoot','Step','TrailBoot','RimLift','Couple'
$poses=foreach($name in $stages){(Get-FileHash -LiteralPath "$gallery\$name.png" -Algorithm SHA256).Hash}
if(($poses | Sort-Object -Unique).Count -ne $stages.Count){throw 'Repeated ingress frame'}
& "$PSScriptRoot\TestOpeningArt.ps1" -Gallery $gallery
Get-Content -LiteralPath $result.FullName
Write-Host "Verified $gallery"

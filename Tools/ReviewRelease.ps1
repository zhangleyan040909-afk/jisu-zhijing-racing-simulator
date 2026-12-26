#requires -Version 7.2
param([string]$StageDir, [ValidateSet('Review','Film','Bench')][string]$Mode='Review',
 [int]$Width=1280, [int]$Height=720, [string]$Tag='current', [switch]$Editor, [string]$EngineRoot='E:\EpicGames\UE_5.9')
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if (!$StageDir) {$StageDir="$root\Builds\Shipping\Windows"}
$dest="$root\.local\review\$Tag"
New-Item -ItemType Directory -Path $dest -Force | Out-Null
$start=[DateTime]::UtcNow
$old=[Environment]::GetEnvironmentVariable('UE-LocalDataCachePath')
try {
 [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$root\.local\DDC")
 $bin="$StageDir\Shanghai.exe"
 $params=@("-FirstDrive$Mode",'-unattended','-RenderOffscreen','-Windowed',"-ResX=$Width","-ResY=$Height",'-nosplash','-NoScreenMessages','-muteaudio','-noP4','-corelimit=4',('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\runtime.log"'))
 if ($Editor){
    $bin="$EngineRoot\Engine\Binaries\Win64\UnrealEditor.exe"
    $params=@(('"'+$root+'\Shanghai.uproject"'),'-game','-NoLiveCoding')+$params
 }
 $p=Start-Process -FilePath $bin -ArgumentList $params -WindowStyle Hidden -PassThru -WorkingDirectory (Split-Path $bin)
 Write-Host "Started $Mode ($($p.Id)) in $dest"
 if (!$p.WaitForExit(900000)){throw "Capture exceeded 15 minutes. PID $($p.Id)"}
 if ($p.ExitCode -ne 0){throw "$Mode error $($p.ExitCode)"}
 $gallery="$dest\Saved\FirstDriveReview"
 if ($Mode -eq 'Review') {
    $result=Get-Content -LiteralPath "$gallery\result.txt" -Raw
    if($result -notmatch '^PASS'){throw $result}
    foreach($n in 'Title','Grandstand','Nose','Select','Boarding','Power','Radio','Release','Menu','Settings','Records','Track','Cockpit','Pit','Service','Pause'){
       $img=Get-Item -LiteralPath "$gallery\$n.png"
       if($img.Length -lt 5000 -or $img.LastWriteTimeUtc -lt $start){throw "Missing or stale $n"}
    }
    Write-Host "$result | All frames in $gallery"
 }
 if ($Mode -eq 'Bench') {
    $result=Get-Content -LiteralPath "$dest\Saved\FirstDriveBench.txt" -Raw
    if($result -notmatch '^PASS'){throw $result}
    Write-Host $result
 }
 if ($Mode -eq 'Film') {
    $frames="$dest\Saved\OpeningFilm"
    if(@(Get-ChildItem -LiteralPath $frames -Filter "Frame*.png" | Where-Object LastWriteTimeUtc -ge $start).Count -ne 1200){throw 'Expected 1200 current frames'}
    $ffmpeg=python -c "import imageio_ffmpeg; print(imageio_ffmpeg.get_ffmpeg_exe())"
    & $ffmpeg -hide_banner -loglevel warning -y -framerate 24 -i "$frames\Frame%04d.png" -i "$root\Builds\Trailer.wav" -c:v libx264 -threads 4 -crf 17 -preset fast -pix_fmt yuv420p -c:a aac -b:a 160k -movflags +faststart -shortest "$root\Builds\Trailer.mp4"
    if($LASTEXITCODE){throw 'Film encoding failed'}
 }
}finally{[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$old)}

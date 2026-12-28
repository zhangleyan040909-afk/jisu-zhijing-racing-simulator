#requires -Version 7.2
[CmdletBinding()]
param([string]$Archive,[ValidateSet('Study','Film','Timing')][string]$Mode='Study',
      [string]$Encoder,[string]$Prefix='line')
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive=Join-Path $root 'Builds\UE-Shipping\Windows'}
if($Prefix -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Use a short directory name'}
$stage=(Resolve-Path -LiteralPath $Archive).Path
$save=Join-Path $root ('.local\v200\'+$Prefix+'-'+$Mode+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$flag=@{Study='-ShanghaiStudy';Film='-ShanghaiPass';Timing='-ShanghaiPassPerf'}[$Mode]
if($Mode -eq 'Film' -and $Encoder){
    if(!(Test-Path -LiteralPath $Encoder -PathType Leaf)){throw 'Provide a local FFmpeg executable or leave Encoder empty to get PNG sequences'}
    if((Get-PSDrive -Name ([IO.Path]::GetPathRoot($root).Substring(0,1))).Free -lt 9GB){throw 'Not enough room for PNG sequences'}
}
New-Item -ItemType Directory -Path $save|Out-Null
$argsList=@('-ShanghaiCapture','-ShanghaiGallery',$flag,'-RenderOffscreen','-Windowed','-ResX=1920',
    '-ResY=1080','-muteaudio','-unattended','-nosplash','-NoScreenMessages','-noP4','-corelimit=4',
    '-UseFixedTimeStep','-fps=30',('-UserDir="'+$save+'"'))
$proc=Start-Process -FilePath "$stage\Shanghai.exe" -ArgumentList $argsList -PassThru -WorkingDirectory $stage -WindowStyle Hidden
Write-Host "$Mode pid $($proc.Id) in $save"
if(!$proc.WaitForExit(900000)){throw "Review timed out. Inspect $($proc.Id)"}
if($proc.ExitCode){throw "Review failed $($proc.ExitCode)"}
$folder=Join-Path $save 'Saved\ShanghaiCapture'
if($Mode -eq 'Study'){
    $cases='Pair','Garage','Work','Canopy','Bridge','Portrait','Avenue','Bank','Surface','Blue','Sunlight','Mist','Nose','Belt','Roof'
    foreach($key in $cases){
        if((Get-Item -LiteralPath "$folder\$key.png").Length -lt 50000){throw "Missing frame $key"}
    }
    Write-Host "PASS 15 camera stations $folder"
    return
}
$rows=@(Import-Csv -LiteralPath "$folder\Pass.csv" -Header 'pass','frame','station_m','kmh','lateral_m','film','p50_ms','p95_ms')
if($rows.Count -ne 27){throw 'Missing run'}
foreach($i in 0..8){
    $weather=@('Day','Sun','Wet')[[math]::Floor($i/3)]
    $camera=@('Cockpit','Chase','Trackside')[$i%3]
    $first=3*$i
    foreach($j in 0..2){
        $r=$rows[$first+$j]
        foreach($v in $r.PSObject.Properties){if(!$v.Value -or ![double]::IsFinite([double]$v.Value)){throw "Invalid run $i"}}
        if([int]$r.pass -ne $i -or [int]$r.frame -ne 60*$j -or
           [math]::Abs([double]$r.station_m-100.*($j-1)) -gt 2 -or
           [math]::Abs([double]$r.kmh-180) -gt 2 -or [math]::Abs([double]$r.lateral_m) -gt .4 -or
           [math]::Abs([double]$r.film-$(if($i -ge 6){.7}else{0.})) -gt .001){throw "Drive $i $j failed"}
        $reference=$rows[$first-3*($i%3)+$j]
        foreach($field in 'station_m','kmh','lateral_m','film'){
            if($r.$field -ne $reference.$field){throw "View changed run $i $field"}
        }
    }
    if($Mode -eq 'Timing'){
        if([double]$r.p50_ms -le 0 -or [double]$r.p95_ms -lt [double]$r.p50_ms){throw "Invalid timing $i"}
        Write-Host "$weather $camera P50 $($r.p50_ms) ms P95 $($r.p95_ms) ms"
    }else{
        $frames=@(Get-ChildItem -LiteralPath $folder -Filter "Pass$i-*.png")
        if($frames.Count -ne 120 -or ($frames|Where-Object Length -lt 50000)){throw "Missing sequence $i"}
        if($Encoder){
            $dest="$folder\$weather-$camera.mp4"
            & $Encoder -hide_banner -loglevel error -n -framerate 30 -start_number 0 -i "$folder\Pass$i-%03d.png" -an -frames:v 120 -c:v libx264 -preset fast -threads 5 -crf 15 -pix_fmt yuv420p -movflags +faststart $dest
            if($LASTEXITCODE -or (Get-Item -LiteralPath $dest).Length -lt 100000){throw "Encode failed $dest"}
            Write-Host "Encoded $weather $camera"
        }
    }
}
Write-Host "PASS $Mode 9 control-line traversals $folder"

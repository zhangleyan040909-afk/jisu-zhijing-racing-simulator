#requires -Version 7.2
[CmdletBinding()]
param([string]$Archive,[ValidateSet('Study','Timing','Probe','Boundary','Atlas','Sward')][string]$Mode='Study',
      [string]$Prefix='garden')
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive=Join-Path $root 'Builds\UE-Shipping\Windows'}
if($Prefix -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Use a short directory name'}
$stage=(Resolve-Path -LiteralPath $Archive).Path
$save=Join-Path $root ('.local\v200\'+$Prefix+'-'+$Mode+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$flag=@{Sward='-ShanghaiSward';Atlas='-ShanghaiAtlas';Study='-ShanghaiGarden';Timing='-ShanghaiGardenTiming';Probe='-ShanghaiVergeProbe';Boundary='-ShanghaiBankCheck'}[$Mode]
New-Item -ItemType Directory -Path $save|Out-Null
$argsList=@('-ShanghaiCapture','-ShanghaiGallery',$flag,'-RenderOffscreen','-Windowed','-ResX=1920',
    '-ResY=1080','-muteaudio','-unattended','-nosplash','-NoScreenMessages','-noP4','-corelimit=4',
    '-UseFixedTimeStep','-fps=30',('-UserDir="'+$save+'"'))
$proc=Start-Process -FilePath "$stage\Shanghai.exe" -ArgumentList $argsList -PassThru -WorkingDirectory $stage -WindowStyle Hidden
Write-Host "$Mode pid $($proc.Id) in $save"
if(!$proc.WaitForExit(900000)){throw "Review timed out. Inspect $($proc.Id)"}
if($proc.ExitCode){throw "Review failed $($proc.ExitCode)"}
$folder=Join-Path $save 'Saved\ShanghaiCapture'
if($Mode -ne 'Timing'){
    $stops='Blade','Rake','Bend','Inside','Outer','Exit','Verge','Canopy','Reeds','T11','Trees','River','Damp','Low','Cloud','Contact','Track'
    if($Mode -eq 'Sward'){$stops='Uncut','WheelPaths','Reset'}
    if($Mode -eq 'Atlas'){$stops='Lawn','Island','Runoff','FarBank','Park','Stand','Boxes','Suite','Friends','PitWalk','GridSun','Apron','Marsh','Gallery','ServiceRow','TyreBench','WingBench','T14Approach','T14Release','T14Rim','T14Hairpin'}
    if($Mode -eq 'Probe'){$stops='Calm','Wind','Pressure','Trail','Return'}
    if($Mode -eq 'Boundary'){$stops='Lip','Bank'}
    foreach($stop in $stops){
        $file=Get-Item -LiteralPath "$folder\$stop.png"
        $stream=$file.OpenRead()
        try{
            $b=[byte[]]::new(24)
            if($file.Length -lt 50000 -or $stream.Read($b,0,24) -ne 24 -or
               [Convert]::ToHexString($b,16,8) -ne '0000078000000438'){throw "Expected 1920 x 1080 $stop"}
        } finally {$stream.Dispose()}
    }
    Write-Host "PASS $($stops.Count) environment shots $folder"
    return
}
$rows=@(Import-Csv "$folder\Garden.csv" -Header pass,n,station,p50,p95,p99,peak,MiB)
if($rows.Count -ne 3){throw 'Incomplete T1-T3 runs'}
foreach($i in 0..2){
    $r=$rows[$i]
    foreach($v in $r.PSObject.Properties){if(!$v.Value -or ![double]::IsFinite([double]$v.Value)){throw "Invalid $i"}}
    if([int]$r.pass -ne $i -or [int]$r.n -ne 1200 -or [math]::Abs([double]$r.station-1093) -gt 1.1 -or
       [double]$r.p50 -le 0 -or [double]$r.p50 -gt [double]$r.p95 -or [double]$r.p95 -gt [double]$r.p99 -or
       [double]$r.peak -lt [double]$r.p99){throw "Drive $i out of bounds"}
    Write-Host "T1-T3 pass $i $($r.station) m P50 $($r.p50) P95 $($r.p95) P99 $($r.p99) ms"
}
Write-Host "PASS 3600 samples $folder"

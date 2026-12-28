#requires -Version 7.2
param([string]$Archive,[switch]$SingleBatch)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive="$root\Builds\UE-Shipping\Windows"}
$bin=Join-Path $Archive 'Shanghai.exe'
# Pin the matching replay before launching. A concurrent later-version
# compilation must not change which opponents this run is compared with.
$reference="$root\.local\drivechecks\GridReference.txt"
$referenceLines=@(if(Test-Path -LiteralPath $reference){Get-Content -LiteralPath $reference})
$dest="$root\.local\endurance\$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')"
New-Item -ItemType Directory -Path $dest | Out-Null
$params=@('-ShanghaiCapture','-ShanghaiLongRun','-RenderOffscreen','-Windowed','-ResX=1920','-ResY=1080','-muteaudio','-unattended','-nosplash','-NoScreenMessages','-noP4',('-UserDir="'+$dest+'"'))
if($SingleBatch){$params+='-ShanghaiSingleBatch'}
$proc=Start-Process -FilePath $bin -ArgumentList $params -PassThru -WorkingDirectory $Archive -WindowStyle Hidden
Write-Host "Endurance pid $($proc.Id) in $dest"
if(!$proc.WaitForExit(900000)){throw "Endurance exceeded 15 minutes. Inspect $($proc.Id)"}
if($proc.ExitCode){throw "Game exit $($proc.ExitCode)"}
if($SingleBatch){
    if(Test-Path "$dest\Saved\Visibility.txt"){throw 'reference must bypass partitioning'}
}elseif(Test-Path "$dest\Saved\Visibility.txt"){
    $stats=Get-Content -Raw "$dest\Saved\Visibility.txt"
    Write-Host $stats
    if($stats -notmatch 'cells=(\d+) sections=(\d+) triangles_in=(\d+) triangles_out=(\d+)' -or
       [int]$Matches[1] -lt 2 -or [int]$Matches[3] -lt 100000 -or $Matches[3] -ne $Matches[4]){throw 'Visibility partition lost geometry'}
}
$result=Get-Content -Raw -LiteralPath "$dest\Saved\ShanghaiCapture\Endurance.txt"
if($result -notmatch '^PASS cars=6 laps=3 ' -or $result -notmatch 'samples=(\d+)' -or [int]$Matches[1] -lt 4900){throw $result}
$rivals=@(Import-Csv -LiteralPath "$dest\Saved\ShanghaiCapture\Opponents.csv")
if($rivals.Count -ne 5){throw 'Missing rival data'}
# The run ends at the player's finish. Slower cars need not have crossed.
# Compare each driver's direct-grid replay with the independent CPU test.
if($result -notmatch 'place=(\d+) .*race_s=([\d.]+)'){throw 'Missing classification'}
$place=[int]$Matches[1]
$elapsed=[double]$Matches[2]
$baseline=@{}
if($referenceLines.Count){
    foreach($line in $referenceLines){
        if($line -match '^GRID car=(\d+) distance_m=([\d.]+) finish_s=([\d.]+)'){
            $baseline[$Matches[1]]=@([double]$Matches[2],[double]$Matches[3])
        }
        if($line -match '^GRID place=(\d+) race_s=([\d.]+)'){
            if([int]$Matches[1] -ne $place -or [Math]::Abs([double]$Matches[2]-$elapsed) -gt .25){throw 'Player replay mismatch'}
        }
    }
    if($baseline.Count -ne 5){throw 'Refresh reference via TestDrive.ps1'}
}
$ahead=0
if(($rivals.car|Sort-Object) -join ',' -ne '0,1,2,3,4'){throw 'Incorrect start list'}
foreach($r in $rivals){
    $distance=[double]$r.distance_m
    $finish=[double]$r.finish_s
    if(!([double]$r.wear -gt 0 -and [double]$r.wear -le 1 -and $distance -gt (5451*2) -and
         [double]$r.load_N -gt 100 -and [double]$r.speed_ms -gt 1 -and [Math]::Abs([double]$r.offset_m) -lt 5.01 -and
         $finish -ge 0 -and $finish -le $elapsed -and (($finish -gt 0) -eq ($distance -ge (5451*3))))){
        throw "Rival check failed $($r.car)"
    }
    if($finish -gt 0){++$ahead}
    if($baseline.Count){
        $ref=$baseline[$r.car]
        if([Math]::Abs($ref[0]-$distance) -gt 3 -or [Math]::Abs($ref[1]-$finish) -gt .25){throw "Replay mismatch $($r.car)"}
    }
}
if($place -ne 1+$ahead){throw 'Classification mismatch'}
Write-Host "Five distinct opponents. $ahead finished ahead of the player. Matched $($baseline.Count) independent replays."
Write-Host $result

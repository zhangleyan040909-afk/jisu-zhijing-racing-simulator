#requires -Version 7.2
param([string]$Archive)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive=Join-Path $root 'Builds\UE-Shipping\Windows'}
$stage=(Resolve-Path -LiteralPath $Archive).Path
$save=Join-Path $root ('.local\v150\dynamics-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $save | Out-Null
$argsList=@('-ShanghaiCapture','-ShanghaiGallery','-ShanghaiTransient','-RenderOffscreen',
    '-Windowed','-ResX=1920','-ResY=1080','-muteaudio','-unattended','-nosplash','-NoScreenMessages',
    '-noP4','-corelimit=4','-UseFixedTimeStep','-fps=60',('-UserDir="'+$save+'"'))
$proc=Start-Process -FilePath "$stage\Shanghai.exe" -ArgumentList $argsList -PassThru -WorkingDirectory $stage -WindowStyle Hidden
Write-Host "Transient stand $save"
if(!$proc.WaitForExit(240000)){throw "Capture timed out. Inspect $($proc.Id)"}
if($proc.ExitCode){throw "Capture failed $($proc.ExitCode)"}
$folder=Join-Path $save 'Saved\ShanghaiCapture'
$labels='Rest','Load1','Load4','Load12','Load48','Lift1','Lift4','Lift12','Lift48','Speed',
    'Blue','Silver','Red','Gantry','Sun','Cloud','Terrace','Crowd','Grove','Bank','Detail','Grid'
foreach($name in $labels){
    if((Get-Item -LiteralPath "$folder\$name.png").Length -lt 30000){throw "Missing frame $name"}
}
$cols='name','load_N','psi','crush_mm','target_mm','mesh_mm','bulge_mm','gap_mm','vertices','shear_mm','radial_mm','omega'
$data=@(Import-Csv -LiteralPath "$folder\Flex.csv" -Header $cols)
Get-Content "$folder\Flex.csv"
if($data.Count -ne 10){throw 'Incomplete transient sample set'}
foreach($i in 0..9){
    $row=$data[$i]
    foreach($v in $cols[1..11]){
        if($row.$v -eq '' -or ![double]::IsFinite([double]$row.$v)){throw "Invalid $v"}
    }
    if($row.name -ne $labels[$i] -or [int]$row.vertices -lt 4 -or
       [math]::Abs([double]$row.gap_mm) -gt .25 -or
       [math]::Abs([double]$row.crush_mm-[double]$row.radial_mm) -gt .05 -or
       [math]::Abs([double]$row.mesh_mm-[double]$row.target_mm) -gt 16.){
        throw "Rendered contact mismatch $($row.name)"
    }
    if($i -in 1..8){
        $sign=if($i -le 4){1}else{-1}
        foreach($v in 'crush_mm','target_mm','shear_mm'){
            if($sign*([math]::Abs([double]$row.$v)-[math]::Abs([double]$data[$i-1].$v)) -le 0){
                throw "Unexpected $v at $($row.name)"
            }
        }
    }
}
if([math]::Abs([double]$data[8].crush_mm-[double]$data[0].crush_mm) -gt .05 -or
   [double]$data[9].crush_mm -ge [double]$data[4].crush_mm -or
   [double]$data[9].crush_mm -le [double]$data[0].crush_mm -or
   [double]$data[9].omega -ne 240.){throw 'Relaxation or belt tension failed'}
$template=Get-Content -LiteralPath "$PSScriptRoot\TransientGallery.html" -Raw -Encoding utf8
$lines=Get-Content -LiteralPath "$folder\Flex.csv" -Raw -Encoding utf8
if($lines -match '[^a-zA-Z0-9.,\r\n-]'){throw 'Bad numeric capture'}
[IO.File]::WriteAllText("$folder\index.html",$template.Replace('@@DATA@@',$lines),[Text.UTF8Encoding]::new($false))
Write-Host 'PASS transient mesh, rebound, speed response and 12 scene views'

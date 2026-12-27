#requires -Version 7.2
param([string]$Archive)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive=Join-Path $root 'Builds\UE-Shipping\Windows'}
$stage=(Resolve-Path -LiteralPath $Archive).Path
$save=Join-Path $root ('.local\v150\flex-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $save | Out-Null
$argsList=@('-ShanghaiCapture','-ShanghaiGallery','-ShanghaiFlexReview','-RenderOffscreen',
    '-Windowed','-ResX=1920','-ResY=1080','-muteaudio','-unattended','-nosplash','-NoScreenMessages',
    '-noP4','-corelimit=4','-UseFixedTimeStep','-fps=60',('-UserDir="'+$save+'"'))
$proc=Start-Process -FilePath "$stage\Shanghai.exe" -ArgumentList $argsList -PassThru -WorkingDirectory $stage -WindowStyle Hidden
Write-Host "Contact stand $save"
if(!$proc.WaitForExit(180000)){throw "Capture timed out. Inspect $($proc.Id)"}
if($proc.ExitCode){throw "Capture failed $($proc.ExitCode)"}
$folder=Join-Path $save 'Saved\ShanghaiCapture'
$labels='Light','Static','Loaded','Shear','RB20','W15','SF24','Rain','Straight'
foreach($name in $labels){
    if((Get-Item -LiteralPath "$folder\$name.png").Length -lt 30000){throw "Missing frame $name"}
}
Get-Content "$folder\Flex.csv"
$cols='name','load_N','psi','crush_mm','target_mm','mesh_mm','bulge_mm','gap_mm','vertices'
$data=@(Import-Csv -LiteralPath "$folder\Flex.csv" -Header $cols)
if($data.Count -ne 4){throw 'Incomplete load stand'}
foreach($i in 0..3){
    $row=$data[$i]
    foreach($v in $cols[1..8]){
        if(![double]::IsFinite([double]$row.$v)){throw "Non-finite $v"}
    }
    # The belt has one row every 2.5 degrees (15.7 mm on a 360 mm
    # radius). Each end of a continuous patch falls between two rows.
    if($row.name -ne $labels[$i] -or [int]$row.vertices -lt 4 -or
       [math]::Abs([double]$row.gap_mm) -gt .25 -or
       [math]::Abs([double]$row.mesh_mm-[double]$row.target_mm) -gt 32.){
        throw "Rendered contact mismatch $($row.name)"
    }
    if($i -in 1,2){
        foreach($v in 'load_N','crush_mm','mesh_mm','bulge_mm'){
            if([double]$row.$v -le [double]$data[$i-1].$v){throw "Non-increasing $v"}
        }
    }
}
if([double]$data[3].bulge_mm -le [double]$data[2].bulge_mm){throw 'Missing sideways shear'}
$template=Get-Content -LiteralPath "$PSScriptRoot\FlexGallery.html" -Raw -Encoding utf8
$lines=Get-Content -LiteralPath "$folder\Flex.csv" -Raw -Encoding utf8
if($lines -match '[^a-zA-Z0-9.,\r\n-]'){throw 'Bad numeric capture'}
[IO.File]::WriteAllText("$folder\index.html",$template.Replace('@@FLEX@@',$lines),[Text.UTF8Encoding]::new($false))
Write-Host 'PASS: four measured mesh contacts, three body finishes, rain and straight'

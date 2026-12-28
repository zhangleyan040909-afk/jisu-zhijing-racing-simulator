#requires -Version 7.2
param([string]$Archive,[int]$Width=1920,[int]$Height=1080)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive=Join-Path $root 'Builds\UE-Shipping\Windows'}
$stage=(Resolve-Path -LiteralPath $Archive).Path
$save=Join-Path $root ('.local\v200\ground-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $save | Out-Null
$argList=@('-ShanghaiCapture','-ShanghaiGallery','-ShanghaiGroundReview','-RenderOffscreen',
    '-Windowed',"-ResX=$Width","-ResY=$Height",'-muteaudio','-unattended','-nosplash',
    '-NoScreenMessages','-noP4','-corelimit=4',('-UserDir="'+$save+'"'))
$proc=Start-Process -FilePath "$stage\Shanghai.exe" -ArgumentList $argList -PassThru -WorkingDirectory $stage -WindowStyle Hidden
Write-Host "Ground review $save"
if(!$proc.WaitForExit(180000)){throw "Review did not exit, check pid $($proc.Id)"}
if($proc.ExitCode){throw "Game exit $($proc.ExitCode)"}
$folder="$save\Saved\ShanghaiCapture"
$cases=@('01-Roll','02-Lock','03-Runoff','04-Skid','05-Spray','06-Split','07-Stock','08-Flat')
$cols=@('case','frame','s','offset','speed','slip','scrubW','smokeL','smokeR','stonesL','stonesR','spray','skidW')
$table=Import-Csv -LiteralPath "$folder\Ground.csv" -Header $cols
foreach($name in $cases){
    $frame=Get-Item -LiteralPath "$folder\$name.png"
    if($frame.Length -lt 30000){throw "Empty frame $name"}
    $rows=@($table | Where-Object case -eq $name)
    if($rows.Count -ne 36){throw "Expected 36 live samples for $name"}
    $peaks=@{}
    foreach($col in $cols[7..12]){
        $peaks[$col]=[double](($rows | Measure-Object -Property $col -Maximum).Maximum)
    }
    Write-Host "$name peak" ($peaks|ConvertTo-Json -Compress)
    switch($name){
        '01-Roll' {if($peaks.smokeL+$peaks.smokeR+$peaks.skidW -gt 0){throw 'Unexpected dry plume'}}
        '02-Lock' {if($peaks.smokeL+$peaks.smokeR -lt .2){throw 'No locked tyre'}}
        '03-Runoff' {if($peaks.stonesL -le 0 -or $peaks.stonesR -le 0){throw 'No gravel'}}
        '04-Skid' {if($peaks.skidW -le 500){throw 'No loaded slider'}}
        '05-Spray' {if($peaks.spray -le .1 -or $peaks.smokeL -gt 0){throw 'Wrong wet plume'}}
        '06-Split' {if(!($rows | Where-Object {[double]$_.stonesL -gt .2 -and [double]$_.stonesR -eq 0})){throw 'No split grip'}}
        '08-Flat' {if($peaks.smokeL+$peaks.smokeR -lt .2){throw 'No slide'}}
    }
}
$template=Get-Content -LiteralPath "$PSScriptRoot\GroundGallery.html" -Raw -Encoding utf8
$samples=Get-Content -LiteralPath "$folder\Ground.csv" -Raw -Encoding utf8
if($samples -match '[<>]'){throw 'Unexpected capture contents'}
[IO.File]::WriteAllText("$folder\index.html",$template.Replace('@@GROUND@@',$samples),[Text.UTF8Encoding]::new($false))
Write-Host "PASS 8 images and $($table.Count) contact samples at $folder"

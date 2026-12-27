#requires -Version 7.2
param([string]$Archive,[int]$Width=1920,[int]$Height=1080,[switch]$CoreOnly,[switch]$NiagaraOnly)
$ErrorActionPreference='Stop'
if($CoreOnly -and $NiagaraOnly){throw 'Choose only one particle system for isolation.'}
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive=Join-Path $root 'Builds\UE-Shipping\Windows'}
$stage=(Resolve-Path -LiteralPath $Archive).Path
$save=Join-Path $root ('.local\v150\capture-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $save | Out-Null
$argList=@('-ShanghaiCapture','-ShanghaiGallery','-ShanghaiContactReview','-RenderOffscreen',
    '-Windowed',"-ResX=$Width","-ResY=$Height",'-muteaudio','-unattended','-nosplash',
    '-NoScreenMessages','-noP4','-corelimit=4','-UseFixedTimeStep','-fps=60',('-UserDir="'+$save+'"'))
if($CoreOnly){$argList+='-ShanghaiCoreOnly'}
if($NiagaraOnly){$argList+='-ShanghaiNiagaraOnly'}
$proc=Start-Process -FilePath "$stage\Shanghai.exe" -ArgumentList $argList -PassThru -WorkingDirectory $stage -WindowStyle Hidden
Write-Host "Contact review $save"
if(!$proc.WaitForExit(180000)){throw "Review did not exit, check pid $($proc.Id)"}
if($proc.ExitCode){throw "Game exit $($proc.ExitCode)"}
$folder="$save\Saved\ShanghaiCapture"
$cols='name','wear','inner','mid','outer','cycles','smoke','spark','depth','packing','grains','ground','body','loaded','speed','finished','live'
$table=@(Import-Csv -LiteralPath "$folder\Review.csv" -Header $cols)
$decay=@(Import-Csv -LiteralPath "$folder\Decay.csv" -Header $cols)
if($table.Count -ne 8 -or $decay.Count -ne 2){throw 'Incomplete capture'}
$cases='Fresh','Aged','Lock','Skid','Gravel1','Gravel2','Gravel3','Pack'
foreach($i in 0..7){
    $name=$cases[$i]
    $frame=Get-Item -LiteralPath "$folder\$name.png"
    if($frame.Length -lt 30000 -or $table[$i].name -ne $name){throw "Unexpected frame $name"}
}
Get-Content "$folder\Review.csv","$folder\Decay.csv"
if([double]$table[0].wear -gt 0 -or [double]$table[1].wear -lt .1 -or $table[1].cycles -ne '3' -or
    [double]$table[1].inner -eq [double]$table[1].outer){throw 'Tyre conditioning failed'}
if($CoreOnly){
    foreach($row in $table){if([int]$row.smoke+[int]$row.spark -ne 0){throw 'Failed to isolate core FX'}}
}else{
    if([int]$table[2].smoke -le 0 -or [int]$table[3].spark -le 0 -or
       [int]$table[2].live -le 0 -or [int]$table[3].live -le 0){throw 'No live Niagara burst'}
    foreach($row in $decay){
        if([int]$row.live -ne 0 -or [int]$row.finished -ne ([int]$row.smoke+[int]$row.spark) -or
            [int]$row.finished -lt 1){throw "Niagara component lifecycle $($row.name)"}
    }
}
foreach($i in 4..6){
    $row=$table[$i]
    if([double]$row.depth -le [double]$table[$i-1].depth -or [int]$row.grains -lt 1 -or
       [int]$row.ground -lt 1 -or [double]$row.packing -le [double]$table[$i-1].packing){throw 'Missing gravel response'}
}
if([int]$table[7].loaded -ne 20){throw 'Expected 20 loaded opponent wheels'}
if(!$NiagaraOnly -and !$CoreOnly){
    $doc=Get-Content -LiteralPath "$PSScriptRoot\ContactGallery.html" -Raw -Encoding utf8
    $json=ConvertTo-Json -InputObject $table -Compress -EscapeHandling EscapeHtml
    if(!$doc.Contains('__RESULTS__')){throw 'Missing gallery token'}
    [IO.File]::WriteAllText("$folder\index.html",$doc.Replace('__RESULTS__',$json),[Text.UTF8Encoding]::new($false))
}
Write-Host "PASS contact suite at $folder"

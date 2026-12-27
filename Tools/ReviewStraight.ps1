#requires -Version 7.2
# Combine captured evidence only. No external assets or network resources.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Before,
      [Parameter(Mandatory)][string]$After,
      [Parameter(Mandatory)][string]$Film,
      [Parameter(Mandatory)][string]$Timing,
      [Parameter(Mandatory)][string]$Destination,
      [string]$Encoder)
$ErrorActionPreference='Stop'
$null=New-Item -Path $Destination -ItemType Directory -Force
function Test-StraightImage([string]$File){
    $stream=[IO.File]::OpenRead($File)
    try {
        $b=[byte[]]::new(24)
        if($stream.Read($b,0,24) -ne 24 -or [Convert]::ToHexString($b,0,8) -ne '89504E470D0A1A0A' -or
            [Convert]::ToHexString($b,16,8) -ne '0000078000000438'){throw "Expected a 1920 x 1080 PNG in $File"}
    } finally {$stream.Dispose()}
}
$shots='Pair','Garage','Work','Canopy','Bridge','Portrait','Avenue','Bank','Surface','Blue','Sunlight','Mist','Nose','Belt','Roof'
$sets=@{before=$Before;after=$After}
foreach($label in $sets.Keys){
    $target=Join-Path $Destination $label
    $null=New-Item -Path $target -ItemType Directory -Force
    foreach($key in $shots){
        $source=Join-Path $sets[$label] "$key.png"
        Test-StraightImage $source
        Copy-Item -LiteralPath $source -Destination $target
    }
}
$fields='pass','frame','station_m','kmh','lateral_m','film','p50_ms','p95_ms'
$actual=@(Import-Csv -LiteralPath "$Film\Pass.csv" -Header $fields)
$timed=@(Import-Csv -LiteralPath "$Timing\Pass.csv" -Header $fields)
if($actual.Count -ne 27 -or $timed.Count -ne 27){throw 'Expected 9 drives and 3 checkpoints per drive'}
foreach($i in 0..26){
    foreach($column in $fields[0..5]){
        if($actual[$i].$column -cne $timed[$i].$column){throw "Drive mismatch at row $i, field $column"}
    }
}
$timed|Export-Csv -LiteralPath "$Destination\Pass.csv" -NoTypeInformation -UseQuotes AsNeeded
$list=@()
foreach($scene in 'Day','Sun','Wet'){
    foreach($view in 'Cockpit','Chase','Trackside'){
        $name="$scene-$view.mp4"
        $file=Get-Item -LiteralPath (Join-Path $Film $name)
        if($file.Length -lt 100000){throw $name}
        if($Encoder){
            $result=& $Encoder -hide_banner -v error -xerror -threads 3 -i $file.FullName -progress pipe:1 -f null -
            if($LASTEXITCODE -ne 0 -or $result -notcontains 'frame=120' -or $result -notcontains 'progress=end'){throw "Decode $name"}
        }
        Copy-Item -LiteralPath $file.FullName -Destination $Destination
        $list+="file '$name'"
    }
}
if($Encoder){
    [IO.File]::WriteAllLines((Join-Path $Destination 'clips.txt'),[string[]]$list,[Text.UTF8Encoding]::new($false))
    & $Encoder -hide_banner -loglevel error -n -f concat -safe 1 -i "$Destination\clips.txt" -c copy -movflags +faststart "$Destination\Shanghai-200m.mp4"
    if($LASTEXITCODE -ne 0){throw 'Failed to join review clips'}
}
Copy-Item -LiteralPath "$PSScriptRoot\StraightGallery.html" -Destination "$Destination\index.html"
Write-Host "PASS 30 stills, 9 clips, 27 matching control-line checkpoints at $Destination"

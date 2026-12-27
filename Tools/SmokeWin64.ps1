param([string]$Archive,[int]$Width=1920,[int]$Height=1080,[switch]$Launcher,[int]$CoreLimit=4)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if (!$Archive) { $Archive=Join-Path $root 'Builds\UE-Shipping\Windows' }
$binary=Join-Path $Archive 'Shanghai\Binaries\Win64\Shanghai-Win64-Shipping.exe'
if ($Launcher) { $binary=Join-Path $Archive 'Shanghai.exe' }
if (!(Test-Path -LiteralPath $binary)) {throw "Missing $binary"}
foreach ($asset in 'Anting.sic','Attribution.txt'){
    $inGame=Get-FileHash -LiteralPath "$Archive\Shanghai\Content\Survey\$asset"
    $source=Get-FileHash -LiteralPath "$root\Content\Survey\$asset"
    if ($inGame.Hash -ne $source.Hash) {throw "Survey file mismatch $asset"}
}
foreach ($i in 0..8) {
    $cue=Get-Item -LiteralPath "$Archive\Shanghai\Builds\radio\$i.wav"
    if ($cue.Length -lt 1024) {throw "Empty radio cue $i in archive"}
}
foreach ($i in 0..17) {
    $clip=Get-Item -LiteralPath "$Archive\Shanghai\Content\Radio\$i.wav"
    if ($clip.Length -lt 1024 -or $clip.Length -gt 3MB -or
        (Get-FileHash -LiteralPath $clip.FullName).Hash -ne (Get-FileHash -LiteralPath "$root\Content\Radio\$i.wav").Hash) {
        throw "Invalid runtime radio clip $i"
    }
}
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$check=Join-Path $root ".local\ship-checks\$stamp"
New-Item -ItemType Directory -Path $check -Force | Out-Null
$params=@('-ShanghaiCapture','-RenderOffscreen','-Windowed',"-ResX=$Width","-ResY=$Height",
          '-muteaudio','-unattended','-nosplash','-NoScreenMessages',('-UserDir="'+$check+'"'))
if ($CoreLimit -gt 0) { $params+="-corelimit=$CoreLimit" }
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $binary -WorkingDirectory (Split-Path $binary) -ArgumentList $params -PassThru -WindowStyle Hidden
if(!$p.WaitForExit(240000)) {
    $p.Kill()
    throw "The offscreen QA child did not exit. See $check"
}
if($p.ExitCode -ne 0) {throw "Win64 QA exited with $($p.ExitCode)"}
$reports=@("$check\Saved\ShanghaiCapture\Acceptance.txt","$Archive\Shanghai\Saved\ShanghaiCapture\Acceptance.txt",
    "$env:LOCALAPPDATA\Shanghai\Saved\ShanghaiCapture\Acceptance.txt")
$report=$reports | Where-Object { (Test-Path -LiteralPath $_) -and (Get-Item -LiteralPath $_).LastWriteTimeUtc -gt $start } | Select-Object -First 1
if(!$report -or !(Select-String -Quiet -LiteralPath $report -Pattern '^PASS cars=6')) {
    throw "Missing or invalid fresh shipping result. Inspect $check"
}
$csv=Get-ChildItem -LiteralPath (Join-Path (Split-Path (Split-Path $report)) 'Telemetry') -Filter '*.csv' |
    Where-Object LastWriteTimeUtc -gt $start | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
if(!$csv){throw "No telemetry recorded"}
$data=@(Import-Csv -LiteralPath $csv.FullName)
if($data.Count -lt 2 -or $data[0].PSObject.Properties.Name.Count -ne 105){throw "Bad telemetry data"}
$prev=-1.
$loaded=@{}; $working=$false
foreach ($row in $data) {
    foreach($corner in 'fl','fr','rl','rr'){
        foreach($band in 'inner','mid','outer','blister','heat_age','packing','rut_mm'){
            $value=$row.($corner+'_'+$band)
            $high=if($band -eq 'rut_mm'){18.001}else{1.00001}
            if($value -notmatch '^\d+\.\d+$' -or [double]$value -gt $high){throw "Bad $corner $band"}
        }
        if($row.($corner+'_cycles') -notmatch '^\d+$'){throw 'Missing thermal cycles'}
    }
    foreach($key in 'grains','ground_hits','body_hits'){
        if($row.$key -notmatch '^\d+$'){throw 'Invalid fragment counts'}
    }
    if($row.skid_w -notmatch '^\d+\.\d+$'){throw 'Invalid plank power'}
    foreach ($field in 'fl_slip','fr_slip','rl_slip','rr_slip','floor_contact','diff_nm','rear_delta_rad_s') {
        if($row.$field -notmatch '^-?\d+\.\d{4}$'){throw "Missing or non-finite $field in telemetry"}
    }
    foreach($field in 'fl_load_n','fr_load_n','rl_load_n','rr_load_n') {
        if($row.$field -notmatch '^\d+\.\d{2}$' -or [double]$row.$field -gt 50000.) {
            throw "Invalid contact load $field in telemetry"
        }
    }
    foreach($field in 'heave_mm','dive_deg','lean_deg','aero_front_n','aero_rear_n') {
        if($row.$field -notmatch '^-?\d+\.\d{2,5}$'){throw "Invalid platform telemetry $field"}
    }
    if ([math]::Abs([double]$row.heave_mm) -gt 100 -or [double]$row.aero_front_n -lt 0 -or
        [double]$row.aero_rear_n -lt 0) {throw 'Out of bounds platform telemetry'}
    if($row.key_profile -notmatch '^[0-2]$' -or $row.key_hold_ms -notmatch '^\d+\.\d{2}$' -or
        $row.rack_deg -notmatch '^-?\d+\.\d{5}$' -or [math]::Abs([double]$row.rack_deg) -gt 29) {
        throw 'Invalid steering telemetry'
    }
    if ($row.compound -notmatch '^[0-4]$' -or [double]$row.floor_contact -lt 0 -or [double]$row.floor_contact -gt 1 -or
        [double]$row.world_s -le $prev -or [int]$row.position -notin 1..6 -or
        [double]$row.wetness -le 0 -or [double]$row.ers_fraction -lt 0 -or
        [double]$row.ers_fraction -gt 1 -or [double]$row.fl_psi -le 0) {
        throw "Unusable sample in $($csv.FullName)"
    }
    foreach ($tyre in 'fl','fr','rl','rr'){
        foreach ($field in 'road_grip','limit_n','usage','scrub_w'){
            $key=$tyre+'_'+$field
            if($row.$key -notmatch '^\d+\.\d{5}$') {throw "Invalid tyre channel $key"}
        }
        if ([double]$row.($tyre+'_limit_n') -gt 10) { $loaded[$tyre]=$true }
        if ([double]$row.($tyre+'_usage') -gt 0 -and [double]$row.($tyre+'_scrub_w') -gt 0) { $working=$true }
        if ([double]$row.($tyre+'_usage') -gt 1.00001 -or [double]$row.($tyre+'_road_grip') -le 0) {
            throw "Contact outside friction circle $tyre"
        }
    }
    $prev=[double]$row.world_s
}
if ($loaded.Count -ne 4 -or !$working) { throw "Wheel capacity, force and work were never observed" }
Write-Host "Verified all 18 UE radio clips, 105 channels and four loaded contact patches"
Write-Host "$Width x $Height. Win64 Shipping, $([IO.Path]::GetFileName($binary)), exit 0, telemetry rows $($data.Count)"
Write-Host "Report $report"
Get-Content -LiteralPath $report

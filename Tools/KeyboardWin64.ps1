#requires -Version 7.2
param([string]$Archive)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive="$root\Builds\UE-Shipping\Windows"}
$bin=Join-Path $Archive 'Shanghai.exe'
$test="$root\.local\keyboard\$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')"
New-Item -ItemType Directory -Path $test | Out-Null
$report="$test\Saved\Keyboard.txt"
foreach($pass in 1,2) {
    $params=@('-ShanghaiKeyboardCheck','-SkipIntro','-RenderOffscreen','-Windowed','-ResX=1920','-ResY=1080',
              '-muteaudio','-unattended','-nosplash','-NoScreenMessages','-noP4',('-UserDir="'+$test+'"'))
    if($pass -eq 2){$params+='-CheckSavedKeys'}
    $started=[DateTime]::UtcNow
    $proc=Start-Process -FilePath $bin -ArgumentList $params -PassThru -WorkingDirectory $Archive -WindowStyle Hidden
    if(!$proc.WaitForExit(150000)){throw "Check stalled, PID $($proc.Id)"}
    if($proc.ExitCode -or (Get-Item -LiteralPath $report).LastWriteTimeUtc -lt $started){throw 'Stale keyboard test'}
    $result=Get-Content -LiteralPath $report -Raw
    Write-Host $result
    if($result -notmatch '^PASS'){throw "Keyboard check failed in $test"}
    if($pass -eq 1){
        if($result -notmatch 'f7_sites=5 f8_sites=5 f10_sites=13 j_sites=6 k_sites=6 u_sites=13'){throw 'Photo presets not exercised'}
        if((Get-Item -LiteralPath "$test\Saved\Steering.png").Length -lt 15000){throw 'Missing steering frame'}
        if($result -notmatch 'replay=ok reverse=ok' -or (Get-Item -LiteralPath "$test\Saved\Replay.png").Length -lt 15000){throw 'Missing live replay or reverse check'}
        $photos=@(Get-ChildItem -LiteralPath "$test\Saved\Photos" -Filter 'Shanghai-*.png' -File)
        if($photos.Count -ne 1 -or $photos[0].Length -lt 15000){throw 'Photo mode did not produce a single still'}
        Copy-Item -LiteralPath $report -Destination "$test\Saved\Response.txt"
    }elseif($result -notmatch '^PASS saved soft'){throw 'Preference not restored'}
}
Write-Host "Keyboard results in $test"

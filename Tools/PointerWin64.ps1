#requires -Version 7.2
param([string]$Archive, [ValidateRange(800,7680)][int]$Width=1920, [ValidateRange(600,4320)][int]$Height=1080)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive="$root\Builds\UE-Shipping\Windows"}
$bin=Join-Path $Archive 'Shanghai.exe'
$test="$root\.local\pointer\$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')"
New-Item -ItemType Directory -Path $test | Out-Null
$report="$test\Saved\Pointer.txt"
Write-Host "Offscreen pointer review $test"
foreach($pass in 1,2) {
    $params=@('-ShanghaiPointerCheck','-SkipIntro','-RenderOffscreen','-Windowed',"-ResX=$Width","-ResY=$Height",
              '-muteaudio','-unattended','-nosplash','-NoScreenMessages','-noP4',('-UserDir="'+$test+'"'))
    if($pass -eq 2){$params+='-CheckSavedPointer'}
    $started=[DateTime]::UtcNow
    $proc=Start-Process -FilePath $bin -ArgumentList $params -PassThru -WorkingDirectory $Archive -WindowStyle Hidden
    if(!$proc.WaitForExit(150000)){throw "Pointer review stalled, PID $($proc.Id)"}
    if($proc.ExitCode -or (Get-Item -LiteralPath $report).LastWriteTimeUtc -lt $started){throw 'Stale pointer test'}
    $result=Get-Content -LiteralPath $report -Raw
    Write-Host $result
    if($result -notmatch '^PASS'){throw "Pointer check failed in $test"}
    if($pass -eq 1){
        foreach($screen in 'Garage','Options','Handling','Drive','Devices','Pause','Pit','Confirm'){
            if((Get-Item -LiteralPath "$test\Saved\Pointer$screen.png").Length -lt 15000){throw "Missing frame $screen"}
        }
        Copy-Item -LiteralPath $report -Destination "$test\Saved\Actions.txt"
    }elseif($result -notmatch '^PASS saved pointer options'){throw 'Preferences not restored'}
}
Write-Host "Pointer results in $test"

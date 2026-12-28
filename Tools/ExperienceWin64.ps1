#requires -Version 7.2
param([string]$Archive,[switch]$Editor,[string]$EngineRoot='E:\EpicGames\UE_5.9',
      [int]$Width=1920,[int]$Height=1080,[string]$Output)
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
if(!$Archive){$Archive="$root\Builds\UE-Shipping\Windows"}
if(!$Output){$Output="$root\.local\experience\$(Get-Date -Format 'yyyyMMdd-HHmmss-fff')"}
New-Item -ItemType Directory -Path "$Output\Saved" -Force|Out-Null
$dest=Join-Path $Output 'Saved\ShanghaiCapture'
$exe=Join-Path $Archive 'Shanghai.exe'
$argList=@('-ShanghaiCapture','-ShanghaiExperience','-unattended','-RenderOffscreen','-Windowed',
    "-ResX=$Width","-ResY=$Height",'-NoScreenMessages','-nosplash','-muteaudio','-nop4','-corelimit=4',
    ('-UserDir="'+$Output+'"'))
if($Editor){
    $exe="$EngineRoot\Engine\Binaries\Win64\UnrealEditor.exe"
    $argList=@(('"'+$root+'\Shanghai.uproject"'),'-game','-NoLiveCoding',('-abslog="'+$Output+'\Editor.log"'))+$argList
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$root\.local\DDC")
}
Write-Host "Inspect $dest"
$begin=[datetime]::UtcNow
$check=Start-Process -FilePath $exe -ArgumentList $argList -WorkingDirectory $root -WindowStyle Hidden -PassThru
if(!$check.WaitForExit(240000)){throw "Inspection did not exit. PID $($check.Id)"}
if($check.ExitCode -ne 0){throw "Inspection failed $($check.ExitCode)"}
$report=Get-Item -LiteralPath "$dest\Experience.txt"
if($report.LastWriteTimeUtc -lt $begin){throw 'stale report'}
Get-Content $report
if(!(Select-String -LiteralPath $report.FullName -Quiet -Pattern '^PASS')){throw 'Review the experience trace'}
foreach($case in 'TcamRedBull','TcamSilver','TcamFerrari','Cockpit','Helmet','Nose','Chase','Far','Off','Brake','Apex','PitRoute','Worn','Failed','AfterRecovery','NewSet','Minimal','TcamGrid'){
    $file=Get-Item -LiteralPath "$dest\$case.png"
    if($file.LastWriteTimeUtc -lt $begin -or $file.Length -lt 15000){throw $case}
}
if((Get-FileHash "$dest\Off.png").Hash -eq (Get-FileHash "$dest\Brake.png").Hash){throw 'Identical guide passes'}
Write-Host 'Verified eighteen captures.'

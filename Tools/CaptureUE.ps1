param([string]$EngineRoot = 'E:\EpicGames\UE_5.9')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$folder = Join-Path $root 'Saved\ShanghaiCapture'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$start = [datetime]::UtcNow
$log = Join-Path $folder 'Capture.log'
$oldCache = [Environment]::GetEnvironmentVariable('UE-LocalDataCachePath')
try {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath', "$root\.local\DDC")
    $params = @(('"' + $root + '\Shanghai.uproject"'),'-game','-ShanghaiCapture','-unattended',
        '-RenderOffscreen','-Windowed','-ResX=1280','-ResY=720','-nosplash','-nosound','-nop4',
        '-NoLiveCoding','-NoScreenMessages','-corelimit=4',('-abslog="' + $log + '"'))
    $p = Start-Process -FilePath $editor -ArgumentList $params -WorkingDirectory $root -WindowStyle Hidden -PassThru -Wait
    if ($p.ExitCode -ne 0 -or !(Select-String -Quiet -LiteralPath $log -Pattern 'Shanghai capture result PASS')) {
        throw "UE capture failed. See $log"
    }
    foreach ($name in 'Garage','Track','Cockpit','PitEntry','Service') {
        $image = Get-Item -LiteralPath "$folder\$name.png"
        if ($image.Length -lt 10000 -or $image.LastWriteTimeUtc -lt $start) { throw "Bad frame $name" }
    }
    Write-Host "UE capture passed. Inspect the five images in $folder"
} finally {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$oldCache)
}

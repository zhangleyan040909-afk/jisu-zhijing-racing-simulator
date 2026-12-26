param([string]$EngineRoot = 'E:\EpicGames\UE_5.9',[switch]$Editor)
$ErrorActionPreference = 'Stop'
$root = & "$PSScriptRoot\ProjectRoot.ps1"
$engine = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
if (!(Test-Path -LiteralPath $engine)) { throw "Missing Unreal Editor at $engine" }
if (!(Test-Path -LiteralPath "$root\Builds\radio\8.wav")) {
    & "$PSScriptRoot\Radio.ps1"
}
if (!(Test-Path -LiteralPath "$root\Binaries\Win64\UnrealEditor-Shanghai.dll")) {
    & "$PSScriptRoot\VerifyUE.ps1" -EngineRoot $EngineRoot -Jobs 1 -BuildOnly
}
$params = @(('"' + $root + '\Shanghai.uproject"'),'-nosplash','-nop4','-corelimit=4')
if (!$Editor) { $params += @('-game','-windowed','-ResX=1280','-ResY=720') }
$oldCache = [Environment]::GetEnvironmentVariable('UE-LocalDataCachePath')
try {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath', "$root\.local\DDC")
    Start-Process -FilePath $engine -ArgumentList $params -WorkingDirectory $root
} finally {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$oldCache)
}

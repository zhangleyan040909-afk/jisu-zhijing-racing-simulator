#requires -Version 7.2
param([string]$EngineRoot='E:\EpicGames\UE_5.9')
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
$editor="$EngineRoot\Engine\Binaries\Win64\UnrealEditor.exe"
$mutex=[Threading.Mutex]::new($false,'Local\ShanghaiEditorGame-CA6BB082434AF6D2308C2F13D4804BCA')
$owns=$false
try {
    try { $owns=$mutex.WaitOne(0) } catch [Threading.AbandonedMutexException] { $owns=$true }
    if (!$owns) { Write-Host '开发版已在启动、运行或退出中，请稍等。'; return }
    $paths=@("$root\Binaries\Win64\UnrealEditor-Shanghai.dll",
             "$(Split-Path -Parent $PSScriptRoot)\Binaries\Win64\UnrealEditor-Shanghai.dll")
    foreach ($other in Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue) {
        try { $modules=$other.Modules } catch { continue }
        if ($modules | Where-Object { $_.FileName -in $paths }) {
            Write-Host "当前项目已由 UE 打开，进程号 $($other.Id)。请使用已打开的窗口或独立版 StartRace.cmd。"
            return
        }
    }
    if (!(Test-Path -LiteralPath $editor)) { throw "Unreal Engine 5.9 is required at $EngineRoot." }
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$root\.local\DDC")
    if (!(Test-Path -LiteralPath $paths[0])) {
        & "$PSScriptRoot\VerifyUE.ps1" -EngineRoot $EngineRoot -Jobs 1 -BuildOnly
    }
    $proc=Start-Process -FilePath $editor -ArgumentList @(
        ('"'+$root+'\Shanghai.uproject"'),'-game','-windowed','-ResX=1280','-ResY=720','-nosplash','-nop4','-corelimit=4'
    ) -PassThru -WorkingDirectory $root -WindowStyle Normal
    $proc.WaitForExit()
    if ($proc.ExitCode) { throw "UE game exited with code $($proc.ExitCode)." }
} finally {
    if ($owns) { $mutex.ReleaseMutex() }
    $mutex.Dispose()
}

param(
    [string]$EngineRoot = 'E:\EpicGames\UE_5.9',
    [ValidateRange(1,32)][int]$Jobs = 1,
    [switch]$SkipBuild,
    [switch]$BuildOnly
)
$ErrorActionPreference = 'Stop'
if ($SkipBuild -and $BuildOnly) { throw 'Choose one of -SkipBuild and -BuildOnly.' }
$root = & "$PSScriptRoot\ProjectRoot.ps1"
$project = Join-Path $root 'Shanghai.uproject'
$build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$cmd = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
foreach ($file in $project,$build,$cmd) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
}
$expected = 'Shanghai.Simulation.FixedStepAndPit'
$report = Join-Path $root ('.local\ue-checks\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Force -Path $report | Out-Null
$oldCache = [Environment]::GetEnvironmentVariable('UE-LocalDataCachePath')
Push-Location $root
try {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath', "$root\.local\DDC")
    if (!$SkipBuild) {
        & $build ShanghaiEditor Win64 Development "-Project=$project" -WaitMutex -NoUBA -NoHotReloadFromIDE "-MaxParallelActions=$Jobs" 2>&1 | Tee-Object "$report\build.log"
        if ($LASTEXITCODE) { throw "ShanghaiEditor build failed. See $report\build.log" }
    }
    if (!$BuildOnly) {
        $params = @($project,'-unattended','-nosplash','-nosound','-nop4','-nullrhi','-NoEnginePlugins','-EnablePlugins=ProceduralMeshComponent,Niagara,Cascade',
                    "-ExecCmds=Automation SetFilter Product;RunTest $expected;Quit", "-ReportExportPath=$report",
                    "-abslog=$report\editor.log",'-NoLiveCoding','-corelimit=4')
        & $cmd @params *> "$report\console.log"
        if ($LASTEXITCODE) { throw "UnrealEditor-Cmd returned $LASTEXITCODE. See $report" }
        $results = Get-Content -LiteralPath "$report\index.json" -Raw -Encoding UTF8 | ConvertFrom-Json
        $cases = @($results.tests | Where-Object { $_.fullTestPath -eq $expected })
        if ($cases.Count -ne 1 -or $cases[0].state -ne 'Success' -or $results.failed -gt 0) {
            throw "Missing or failed test. Inspect $report\index.json"
        }
        Write-Host "PASS $expected"
    }
    Write-Host "Logs $report"
} finally {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$oldCache)
    Pop-Location
}

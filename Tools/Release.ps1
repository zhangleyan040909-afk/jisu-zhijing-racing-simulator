param(
    [string]$EngineRoot='E:\EpicGames\UE_5.9',
    [ValidateSet('Shipping','Development')][string]$Config='Shipping',
    [switch]$SkipEditor,[switch]$SkipValidation,[switch]$CookOnly,[switch]$SkipCook,
    [switch]$Candidate
)
$env:DOTNET_gcServer='0'
$env:DOTNET_PROCESSOR_COUNT='3'
$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
$project=Join-Path $root 'Shanghai.uproject'
$out=Join-Path $root "Builds\UE-$Config"
if ($Candidate) { $out=Join-Path $root "Builds\UE-$Config-Candidate" }
$oldCache=[Environment]::GetEnvironmentVariable('UE-LocalDataCachePath')
New-Item -ItemType Directory -Force -Path $out | Out-Null
Push-Location $root
try {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$root\.local\DDC")
    $bin="$EngineRoot\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
    $batch="$EngineRoot\Engine\Build\BatchFiles"
    $missing=@(0..8 | Where-Object {
        !(Test-Path -LiteralPath "$root\Builds\radio\$_.wav") -or
            (Get-Item -LiteralPath "$root\Builds\radio\$_.wav").Length -lt 1024
    })
    if ($missing.Count) { & "$PSScriptRoot\Radio.ps1" }
    foreach ($i in 0..8) {
        if ((Get-Item -LiteralPath "$root\Builds\radio\$i.wav").Length -lt 1024) {
            throw "Regenerate the radio pack. Invalid cue $i"
        }
    }
    # UE opens these eighteen non-UFS files, independently of preview radio.
    foreach ($i in 0..17) {
        $clip="$root\Content\Radio\$i.wav"
        if (!(Test-Path -LiteralPath $clip) -or (Get-Item -LiteralPath $clip).Length -lt 1024) {
            throw "Missing Unreal radio cue $i. Restore Content/Radio or run Tools/Radio.ps1 -ReleaseOnly."
        }
    }
    if (!$SkipEditor) { & "$PSScriptRoot\VerifyUE.ps1" -EngineRoot $EngineRoot -Jobs 1 -BuildOnly }
    if (!$SkipValidation) {
        & $bin $project -run=DataValidation -nullrhi -nop4 -unattended -NoLiveCoding -nosound -corelimit=4 "-abslog=$out\validate.log" *> "$out\validation-console.log"
        if ($LASTEXITCODE) { throw "Asset validation failed. Inspect $out\validate.log" }
    }
    if (!$CookOnly) {
        & "$batch\Build.bat" Shanghai Win64 $Config "-Project=$project" -NoDebugInfo -NoPDB -NoLinkerDebugInfo -NoUBA -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=1 *> "$out\game-build.log"
        if ($LASTEXITCODE) { Get-Content "$out\game-build.log" -Tail 12; throw 'Win64 game compilation failed.' }
    }
    $uat=@('BuildCookRun',"-project=$project",'-nop4','-platform=Win64',"-clientconfig=$Config",
           '-nocompileeditor','-skipbuild','-installed','-unattended','-utf8output','-map=/Engine/Maps/Entry')
    if ($SkipCook) { $uat+='-skipcook' }
    else { $uat+=@('-cook','-AdditionalCookerOptions=-corelimit=4 -nosound -unattended -NoLiveCoding') }
    if ($CookOnly) { $uat+=@('-skipstage','-noarchive') }
    else { $uat+=@('-stage','-pak','-iostore','-archive','-nodebuginfo',"-archivedirectory=$out") }
    & "$batch\RunUAT.bat" @uat *> "$out\uat.log"
    if ($LASTEXITCODE) {Get-Content "$out\uat.log" -Tail 15;throw "RunUAT failed. See $out\uat.log"}
    if (!$CookOnly) {
        $archive=Join-Path $out 'Windows'
        foreach ($file in 'Shanghai.exe','Shanghai\Content\Paks\*.pak','Shanghai\Content\Paks\*.utoc','Shanghai\Content\Paks\*.ucas','Shanghai\Builds\radio\8.wav','Shanghai\ThirdParty\f1-circuits\LICENSE.md') {
            if (!(Test-Path "$archive\$file")) { throw "Missing packaged file $file" }
        }
        foreach ($i in 0..8) {
            if ((Get-Item -LiteralPath "$archive\Shanghai\Builds\radio\$i.wav").Length -lt 1024) {
                throw "Incomplete packaged cue $i"
            }
        }
        foreach ($i in 0..17) {
            if ((Get-Item -LiteralPath "$archive\Shanghai\Content\Radio\$i.wav").Length -lt 1024) {
                throw "Incomplete opening cue $i"
            }
        }
        foreach($plate in 'Logo','Wordmark-A','Wordmark-B','Shade','SoftEdge','Chassis','Location','FirstLight') {
            if (!(Test-Path -LiteralPath "$archive\Shanghai\Content\Brand\$plate.png")) {throw "Missing opening texture $plate"}
        }
        # Keep the unpacked desktop build and both portable distributions
        # self-contained, including the current key map and track attribution.
        Copy-Item -LiteralPath "$root\Docs\FirstDrive.md" -Destination "$archive\FirstDrive.md"
        Copy-Item -LiteralPath "$root\ThirdParty\f1-circuits\LICENSE.md" -Destination "$archive\Circuit-LICENSE.md"
        Write-Host "Win64 package ready at $archive"
    }
} finally {
    [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$oldCache)
    Pop-Location
}

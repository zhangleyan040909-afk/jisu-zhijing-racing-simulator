param(
 [string]$UE='E:\EpicGames\UE_5.9',
 [ValidateSet('Shipping','Development')] [string]$Config='Shipping',
 [switch]$EditorOnly, [switch]$NoCook, [switch]$Validate, [switch]$SkipEditor
)
$ErrorActionPreference='Stop'
$env:DOTNET_gcServer='0'
$env:DOTNET_PROCESSOR_COUNT='3'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
Push-Location $root
$old=[Environment]::GetEnvironmentVariable('UE-LocalDataCachePath')
try {
 $project="$root\Shanghai.uproject"
 $dir="$root\Builds\$Config"
 New-Item -ItemType Directory -Force -Path $dir,"$root\.local\DDC" | Out-Null
 [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$root\.local\DDC")
 $build="$UE\Engine\Build\BatchFiles\Build.bat"
 $cmd="$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
 $uat="$UE\Engine\Build\BatchFiles\RunUAT.bat"
 if (!$SkipEditor -and !$NoCook) {
    & $build ShanghaiEditor Win64 Development "-Project=$project" -WaitMutex -NoUBA -NoHotReloadFromIDE -MaxParallelActions=1
    if ($LASTEXITCODE) { throw "Editor build failed $LASTEXITCODE" }
 }
 if ($Validate) {
    & $cmd $project -run=DataValidation -DDC=ReleaseLocal -nullrhi -unattended -nop4 -nosound -nosplash -corelimit=4 "-abslog=$dir\validation.log"
    if ($LASTEXITCODE) { throw "DataValidation failed $LASTEXITCODE" }
 }
 if ($EditorOnly) {return}
 if (!$EditorOnly) {
    & $build Shanghai Win64 $Config "-Project=$project" -NoDebugInfo -NoPDB -NoLinkerDebugInfo -WaitMutex -NoUBA -NoHotReloadFromIDE -MaxParallelActions=1
    if ($LASTEXITCODE) { throw "Game build failed $LASTEXITCODE" }
 }
 $options=@('BuildCookRun',"-project=$project",'-noP4','-platform=Win64',"-clientconfig=$Config",'-nocompileeditor','-skipbuild','-installed','-unattended','-utf8output','-map=/Engine/Maps/Entry')
 if ($NoCook) {$options+='-skipcook'} else {$options+=@('-cook','-AdditionalCookerOptions=-corelimit=4 -nosound -unattended -skipzenstore -DDC=ReleaseLocal')}
 if (!$EditorOnly) {$options+=@('-stage','-pak','-iostore','-compressed','-package','-archive',"-archivedirectory=$dir",'-nodebuginfo')}
 & $uat @options
 if ($LASTEXITCODE) {throw "RunUAT failed $LASTEXITCODE"}
} finally {
 [Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',$old)
 Pop-Location
}

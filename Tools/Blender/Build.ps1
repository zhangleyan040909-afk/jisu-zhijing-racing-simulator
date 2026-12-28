[CmdletBinding()]
param(
    [ValidateSet("Check","Bake","Generate","Render","Quick")]
    [string] $Task = "Check",
    [string] $Blender = "blender",
    [ValidateSet("RB20","W15","SF24")]
    [string[]] $Cars = @("RB20","W15","SF24"),
    [ValidateSet("Studio","Cockpit","Flank","Wing")]
    [string] $Angle = "Studio",
    [switch] $NoWmi
)
$ErrorActionPreference = "Stop"
$oldPath = $env:PYTHONPATH
Push-Location (Join-Path $PSScriptRoot "../..")
try {
    if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        $locator = Join-Path ([Environment]::GetEnvironmentVariable("ProgramFiles(x86)")) "Microsoft Visual Studio/Installer/vswhere.exe"
        $vs = & $locator -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        & "$vs/Common7/Tools/Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
    }
    $work = ".local/v70"
    New-Item -ItemType Directory -Force $work | Out-Null
    $opts = @("--background","--factory-startup","--disable-autoexec","-t","3","--python-exit-code","1")
    # Optional workaround for Python 3.13 blocking during platform detection.
    # This directory is passed only to the local Blender child process.
    if ($NoWmi) {
        $dir = New-Item -ItemType Directory -Force "$work/startup"
        Set-Content -LiteralPath "$dir/sitecustomize.py" -Value "import sys; sys.modules['_wmi'] = None" -Encoding ASCII
        $opts += "--python-use-system-env"
    }
    function Invoke-CarStudioBlender([string[]]$Parameters) {
        try {
            if ($NoWmi) { $env:PYTHONPATH = $dir.FullName }
            & $Blender @opts @Parameters
            if ($LASTEXITCODE) { throw "Blender failed with exit code $LASTEXITCODE" }
        } finally { $env:PYTHONPATH = $oldPath }
    }
    function Invoke-CarStudioBuild([string] $File, [string] $Out) {
        & cl.exe /nologo /utf-8 /std:c++17 /O2 /Zc:lambda /EHsc /ISource/Shanghai /ISource/Shanghai/Private /ISource/Shanghai/Sim "/I$work" "/Fo$work/$Out.obj" "/Fe$work/$Out.exe" $File
        if ($LASTEXITCODE) { throw "Could not compile $File" }
        & "./$work/$Out.exe"
        if ($LASTEXITCODE) { throw "$Out failed" }
    }
    Invoke-CarStudioBuild "Tools/Blender/Cage.cpp" "Cage"
    if ($Task -eq "Generate") {
        Invoke-CarStudioBlender @("--python","Tools/Blender/Coachwork.py")
    } else {
        $bake = @("Art/Cars/Coachwork.blend","--python","Tools/Blender/Coachwork.py","--","--rebake")
        if ($Task -ne "Bake") { $bake += "--check" }
        Invoke-CarStudioBlender $bake
    }
    $front = @("--python","Tools/Blender/FrontWing.py","--")
    if ($Task -ne "Bake") { $front += "--check" }
    Invoke-CarStudioBlender $front
    foreach ($test in "Livery","BodyProfiles","UpperBody","WingSkin") {
        Invoke-CarStudioBuild "Tests/${test}Tests.cpp" $test
    }
    if ($Task -in @("Quick","Render")) {
        & python "Tools/Blender/Sections.py"
        if ($LASTEXITCODE) { throw "Section extraction failed" }
        Invoke-CarStudioBuild "Tools/Blender/Showroom.cpp" "Showroom"
        $studioScript = if ($Task -eq "Render" -and $Angle -eq "Studio") {
            "Tools/Blender/ReviewStudio.py"
        } else { "Tools/Blender/Studio.py" }
        $render = @("--python",$studioScript,"--") + $Cars
        if ($Task -eq "Quick") { $render += "--quick" }
        if ($Angle -ne "Studio") { $render += "--" + $Angle.ToLowerInvariant() }
        Invoke-CarStudioBlender $render
    }
} finally {
    Pop-Location
}

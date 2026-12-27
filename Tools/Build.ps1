# Portable Zig runner for the shared C++ tests. Keep -TestsOnly for existing callers.
# The Windows game is built with Tools/Release.ps1.
param([switch]$TestsOnly,[switch]$Setup)
$ErrorActionPreference="Stop"
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $tools=".local\tools"
    $compiler="$tools\zigpip\ziglang\zig.exe"
    New-Item -ItemType Directory -Force -Path $tools, ".local\checks" | Out-Null
    if ($Setup -and !(Test-Path -LiteralPath $compiler)) {
        python -m pip install --no-deps --target "$tools\zigpip" ziglang==0.14.1
        if ($LASTEXITCODE) {throw "Zig installation failed"}
    }
    if (!(Test-Path -LiteralPath $compiler)){throw "Run Tools/Build.ps1 -Setup first."}
    $env:ZIG_GLOBAL_CACHE_DIR="$PWD\.local\zig-cache"
    $env:ZIG_LOCAL_CACHE_DIR="$PWD\.local\zig-cache-local"
    $opts=@("c++","-target","x86_64-windows-gnu","-std=c++17","-O2","-Wall","-Wextra","-I.","-ISource/Shanghai/Sim")
    foreach ($test in Get-ChildItem -LiteralPath Tests -Filter "*Tests.cpp") {
        $binary=".local\checks\$($test.BaseName).exe"
        & $compiler @opts $test.FullName -o $binary
        if ($LASTEXITCODE){throw "Compilation failed $test"}
        & $binary
        if ($LASTEXITCODE){throw "Failed $test"}
    }
} finally {Pop-Location}

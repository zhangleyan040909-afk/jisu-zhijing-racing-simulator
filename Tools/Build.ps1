param([switch]$TestsOnly,[switch]$PreviewOnly,[switch]$Setup)
$ErrorActionPreference="Stop"
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $tools=".local\tools"
    $compiler="$tools\zigpip\ziglang\zig.exe"
    $rl="$tools\raylib-6.2_win64_mingw-w64"
    New-Item -ItemType Directory -Force -Path $tools, "Builds", ".local\checks" | Out-Null
    if ($Setup -and !(Test-Path -LiteralPath $compiler)) {
        python -m pip install --no-deps --target "$tools\zigpip" ziglang==0.14.1
        if ($LASTEXITCODE) {throw "Zig installation failed"}
    }
    if ($Setup -and !(Test-Path -LiteralPath "$rl\include\raylib.h")) {
        Invoke-WebRequest -Uri "https://github.com/raysan5/raylib/releases/download/6.2/raylib-6.2_win64_mingw-w64.zip" -OutFile "$tools\raylib.zip"
        if ((Get-FileHash "$tools\raylib.zip").Hash -ne "48ba378d100fe7e13fc2c35d708764b855b815596f3b0a31746e37259283961f"){throw "Unexpected raylib package"}
        Expand-Archive -LiteralPath "$tools\raylib.zip" -DestinationPath $tools
    }
    if (!(Test-Path -LiteralPath $compiler)){throw "Run Tools/Build.ps1 -Setup first."}
    $env:ZIG_GLOBAL_CACHE_DIR="$PWD\.local\zig-cache"
    $env:ZIG_LOCAL_CACHE_DIR="$PWD\.local\zig-cache-local"
    $opts=@("c++","-target","x86_64-windows-gnu","-std=c++17","-O2","-Wall","-Wextra","-I.","-ISource/Shanghai/Sim")
    if (!$PreviewOnly){
        foreach ($test in Get-ChildItem -LiteralPath Tests -Filter "*Tests.cpp") {
            $binary=".local\checks\$($test.BaseName).exe"
            & $compiler @opts $test.FullName -o $binary
            if ($LASTEXITCODE){throw "Compilation failed $test"}
            & $binary
            if ($LASTEXITCODE){throw "Failed $test"}
        }
    }
    if (!$TestsOnly) {
        $glyphs=(Get-Content -Raw -Encoding utf8 -LiteralPath Preview/Main.cpp).ToCharArray() | Where-Object { [int]$_ -gt 126 } | Sort-Object -Unique
        [IO.File]::WriteAllText("$PWD\Builds\glyphs.txt",($glyphs -join ''))
        & $compiler @opts "-I$rl/include" Preview/Main.cpp "$rl/lib/libraylibdll.a" -lopengl32 -lwinmm -lgdi32 -lshell32 -luser32 -limm32 "-Wl,--subsystem,windows" -o Builds/Shanghai.exe
        if ($LASTEXITCODE){throw "Preview build failed"}
        Copy-Item "$rl/lib/raylib.dll" Builds/raylib.dll
        Copy-Item "$rl/LICENSE" Builds/raylib-LICENSE.txt
        Copy-Item ThirdParty/f1-circuits/LICENSE.md Builds/circuit-LICENSE.md
        if(Test-Path -LiteralPath Tools/Radio.ps1){& ./Tools/Radio.ps1}
    }
} finally {Pop-Location}

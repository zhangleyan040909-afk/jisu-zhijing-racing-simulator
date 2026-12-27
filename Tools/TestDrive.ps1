#requires -Version 7.2

$ErrorActionPreference='Stop'
$root=& "$PSScriptRoot\ProjectRoot.ps1"
Push-Location $root
try {
    if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        $vs=& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (!$vs) {throw 'Install MSVC C++ x64 and the Windows SDK first.'}
        & "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
    }
    $out=Join-Path $root '.local\drivechecks'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $cases=@(Get-ChildItem -LiteralPath "$root\Tests" -Filter '*Tests.cpp' -File)
    if (!$cases.Count) { throw 'No simulation tests found.' }
    foreach ($test in $cases) {
        $file=Join-Path $out $test.BaseName
        & cl.exe /nologo /utf-8 /std:c++17 /Zc:lambda /O2 /EHsc /I. /ISource/Shanghai/Sim "/Fo$file.obj" "/Fe$file.exe" $test.FullName
        if ($LASTEXITCODE) { throw "Compilation failed for $test" }
        if($test.BaseName -eq 'RaceControlTests'){
            & "$file.exe" | Tee-Object -FilePath "$out\GridReference.txt"
        }else{
            & "$file.exe"
        }
        if ($LASTEXITCODE) { throw "Test failed in $test" }
    }
} finally { Pop-Location }

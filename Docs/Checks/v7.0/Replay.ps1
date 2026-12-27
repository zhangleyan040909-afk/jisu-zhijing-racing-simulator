#requires -Version 7.2
# Compare by default. -Refresh replaces only this release's snapshots and the
# embedded CSV in its three lab pages after every probe exits successfully.
param([switch]$Refresh)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '../../..')).Path
Push-Location $root
try {
    if (!(Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        $vs=& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (!$vs) {throw 'Install MSVC x64 and the Windows SDK first.'}
        & "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
    }
    $out='.local/tyre-replay'
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $sources=[ordered]@{
        Steering='Docs/Checks/v5.0/Steering.cpp'
        DriverChecks='Docs/Checks/v5.0/DriverChecks.cpp'
        Platform='Docs/Checks/v6.0/Platform.cpp'
        TyreContact='Tests/TyreContactTests.cpp'
        TyreReplay='Tests/TyreReplayTests.cpp'
    }
    foreach($key in $sources.Keys) {
        & cl.exe /nologo /utf-8 /std:c++17 /Zc:lambda /O2 /EHsc /ISource/Shanghai/Sim "/Fo$out/$key.obj" "/Fe$out/$key.exe" $sources[$key]
        if ($LASTEXITCODE) {throw "Compilation failed for $key"}
    }
    $cases=@(
        @{Program='Steering';File='Steering.csv';Lines=361;Page='DriveLab.html'}
        @{Program='DriverChecks';File='DriverChecks.txt';Lines=7}
        @{Program='Platform';File='Platform.csv';Lines=787;Page='PlatformLab.html'}
        @{Program='TyreContact';File='TyreContact.txt';Lines=4}
        @{Program='TyreReplay';File='TyreReplay.txt';Lines=1}
        @{Program='TyreReplay';Option='--braking';File='Braking.csv';Lines=25;Page='TyreLab.html';Id='braking'}
        @{Program='TyreReplay';Option='--combined';File='Combined.csv';Lines=469;Page='TyreLab.html';Id='combined'}
    )
    foreach($case in $cases) {
        $options=@(if($case.Option){$case.Option})
        $log=@(& "$out/$($case.Program).exe" @options)
        if ($LASTEXITCODE -or $log.Count -ne $case.Lines) {throw "Probe failed for $($case.File)"}
        Set-Content -LiteralPath "$out/$($case.File)" -Value $log -Encoding ascii
    }
    foreach($case in $cases) {
        $actual=(Get-Content -LiteralPath "$out/$($case.File)" -Raw).Replace("`r",'').Trim()
        $target=Join-Path $PSScriptRoot $case.File
        if($Refresh) {
            [IO.File]::WriteAllText($target,"$actual`n")
        } elseif((Get-Content -LiteralPath $target -Raw).Replace("`r",'').Trim() -cne $actual) {
            throw "Snapshot differs for $($case.File)"
        }
        if($case.Page) {
            $page=Join-Path $root "Docs/$($case.Page)"
            $html=(Get-Content -LiteralPath $page -Raw -Encoding utf8).Replace("`r",'')
            $id=if($case.Id){$case.Id}else{'samples'}
            $sample=[regex]::Match($html,'(?s)<script[^>]*id="'+$id+'"[^>]*>\n(.*?)\n</script>')
            if(!$sample.Success) {throw "Missing CSV in $page"}
            $data=$sample.Groups[1]
            if($Refresh) {
                $updated=$html.Remove($data.Index,$data.Length).Insert($data.Index,$actual)
                [IO.File]::WriteAllText($page,$updated)
            } elseif($data.Value -cne $actual) {
                throw "Embedded measurements differ for $page"
            }
        }
        Write-Output "Verified $($case.File)"
    }
} finally {Pop-Location}

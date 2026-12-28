#requires -Version 7.2
# Link the tested development build without duplicating or moving the UE archive.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Launcher)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dir=Join-Path $root 'Builds\UE-Shipping'
$exe=Join-Path $dir '极速之境.exe'
$source=Get-Item -LiteralPath $Launcher
if($source.VersionInfo.ProductName -ne '极速之境' -or !(Test-Path -LiteralPath "$dir\Windows\Shanghai.exe")) {throw 'Missing launcher or local Windows game.'}
$desk=[Environment]::GetFolderPath('DesktopDirectory')
if(!$desk -or !(Test-Path -LiteralPath $desk -PathType Container)){throw 'Windows desktop not found'}
$path=Join-Path $desk '极速之境.lnk'
$ws=New-Object -ComObject WScript.Shell
$link=$ws.CreateShortcut($path)
if((Test-Path -LiteralPath $path) -and $link.TargetPath -ne $exe){throw "An unrelated desktop link exists: $path"}
if(Test-Path -LiteralPath $exe){
    $before=Get-Item -LiteralPath $exe -Force
    if($before.LinkType -or $before.VersionInfo.ProductName -ne '极速之境' -or
        [version]$before.VersionInfo.FileVersion -gt [version]$source.VersionInfo.FileVersion){throw "Unexpected local file: $exe"}
}
if($source.FullName -ne $exe){Copy-Item -LiteralPath $source.FullName -Destination $exe -Force}
if((Get-FileHash -LiteralPath $source.FullName).Hash -ne (Get-FileHash -LiteralPath $exe).Hash){throw 'Copy failed'}
$link.TargetPath=$exe
$link.WorkingDirectory=$dir
$link.IconLocation="$exe,0"
$link.Arguments=''
$link.WindowStyle=1
$link.Description='极速之境 · 上海国际赛车场 · 启动时自动检查更新'
$link.Save()
$check=$ws.CreateShortcut($path)
if($check.TargetPath -ne $exe -or $check.Arguments -or $check.WorkingDirectory -ne $dir -or
   ($check.IconLocation -split ',')[0].Trim('"') -ne $exe) {throw 'Shortcut verification failed'}
[PSCustomObject]@{Desktop=$path;Launcher=$exe;Icon=$check.IconLocation;Version=$source.VersionInfo.ProductVersion}

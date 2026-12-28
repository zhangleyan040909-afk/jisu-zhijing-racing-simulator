#requires -Version 7.2
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Zip,
    [Parameter(Mandatory)][version]$Version,
    [version]$FromVersion
)
$ErrorActionPreference='Stop'
$project=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$cache=Join-Path $project '.local\launch25'
$null=New-Item -ItemType Directory -Force -Path $cache
$spec=Get-Item -LiteralPath $Zip
if($spec.Length -le 0 -or $spec.Length -gt 2000000000){throw 'ZIP size out of range'}
$work=Join-Path $cache ('verify-'+[guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Path $work
$oldTmp=$env:TMP
$oldTemp=$env:TEMP
try{
    $env:TMP=$env:TEMP=$work
    $compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
    $argsCsc=@('/nologo','/warnaserror+','/codepage:65001','/r:System.Web.Extensions.dll',
        '/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll',
        "$PSScriptRoot\PackageStore.cs","$PSScriptRoot\ReleaseFeed.cs")
    & $compiler "/out:$work\StoreTests.exe" @argsCsc "$project\Tests\Launcher\StoreTests.cs"
    if($LASTEXITCODE){throw 'Cannot build update store tests'}
    & "$work\StoreTests.exe"
    if($LASTEXITCODE){throw 'Update store tests failed'}
    $key=[IO.File]::ReadAllText("$PSScriptRoot\Publisher.xml").Trim()
    if($key -cnotmatch '^<RSAKeyValue><Modulus>[A-Za-z0-9+/=]+</Modulus><Exponent>[A-Za-z0-9+/=]+</Exponent></RSAKeyValue>$'){throw 'Bad publisher key'}
    $seed=[version]::new([Math]::Max(0,$Version.Major-1),0,0)
    if($FromVersion){if($FromVersion -ge $Version){throw "Upgrade must advance the version"};$seed=$FromVersion}
    $config='internal static class BuildInfo {internal const string Seed="'+$seed+'"; internal const string PublicKey="'+$key+'";}'
    [IO.File]::WriteAllText("$work\Identity.cs",$config)
    & $compiler "/out:$work\InstallTest.exe" @argsCsc "$work\Identity.cs" "$project\Tests\Launcher\InstallTest.cs"
    if($LASTEXITCODE){throw 'Cannot build package test'}
    & "$work\InstallTest.exe" "$work\test" "$Version" $spec.FullName
    if($LASTEXITCODE){throw 'Signed ZIP update failed'}
}finally{
    $env:TEMP=$oldTemp;$env:TMP=$oldTmp
    $item=Get-Item -LiteralPath $work -Force
    if($item.FullName -ne $work -or $item.Parent.FullName -ne $cache -or $item.Name -notmatch '^verify-[0-9a-f]{32}$' -or $item.LinkType){throw $work}
    foreach($file in Get-ChildItem -LiteralPath $work -Force -Recurse){
        if(!$file.FullName.StartsWith("$work\") -or $file.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)){throw 'Unexpected item in test folder'}
    }
    Remove-Item -LiteralPath $work -Recurse -Force
}

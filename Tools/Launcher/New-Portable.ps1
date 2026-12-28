#requires -Version 7.2
# Run on the Windows release computer. Never send the encrypted publisher key to players.
[CmdletBinding()]
param(
    [string]$StageDir,
    [string]$Version,
    [string]$OutputDir,
    [switch]$InitializeSigningKey,
    [switch]$LauncherOnly
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
if(!$IsWindows){throw 'Windows is required'}
$root=Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if(!$StageDir){$StageDir=Join-Path $root 'Builds\UE-Shipping\Windows'}
if(!$Version){
    $line=Select-String -LiteralPath "$root\Config\DefaultGame.ini" -Pattern '^ProjectVersion=(\d+\.\d+\.\d+)$'
    $Version=$line.Matches[0].Groups[1].Value
}
if($Version -notmatch '^[0-9]+\.[0-9]+\.[0-9]+$' -or ([version]$Version).ToString() -cne $Version -or
  ($Version.Split('.')|Where-Object {[int]$_ -gt 65534})){throw 'Version must be X.Y.Z with each number in 0..65534'}
if(!$OutputDir){$OutputDir=Join-Path $root "Builds\转发包\$Version"}
$private=Join-Path $root '.local\发行签名'
$sealed=Join-Path $private 'publisher.dpapi'
$publicFile=Join-Path $PSScriptRoot 'Publisher.xml'
$work=Join-Path $root ".local\launch25\bin\$Version"
$null=New-Item -ItemType Directory -Force -Path $work
$compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if(!(Test-Path -LiteralPath $compiler)){throw 'The built-in Windows .NET Framework compiler was not found.'}
$utf8=[Text.UTF8Encoding]::new($false)
$entropy=$utf8.GetBytes('JisuZhijing/Release/v1')
$scope=[Security.Cryptography.DataProtectionScope]::CurrentUser
if($InitializeSigningKey){
    if((Test-Path -LiteralPath $sealed) -or (Test-Path -LiteralPath $publicFile)){
        throw 'A signing identity already exists. Do not replace it.'
    }
    $null=New-Item -ItemType Directory -Force -Path $private
    $rsa=[Security.Cryptography.RSA]::Create(3072)
    try{
        $clear=$rsa.ExportPkcs8PrivateKey()
        try{$cipher=[Security.Cryptography.ProtectedData]::Protect($clear,$entropy,$scope)}
        finally{[array]::Clear($clear,0,$clear.Length)}
        $handle=[IO.File]::Open($sealed,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
        try{$handle.Write($cipher,0,$cipher.Length)}finally{$handle.Dispose()}
        [IO.File]::WriteAllText($publicFile,$rsa.ToXmlString($false),$utf8)
    }finally{$rsa.Dispose()}
    Write-Host "Created local publisher identity. Keep the original Windows user profile and $sealed."
    return
}
$public=[IO.File]::ReadAllText($publicFile).Trim()
if($public -cnotmatch '^<RSAKeyValue><Modulus>[A-Za-z0-9+/=]+</Modulus><Exponent>[A-Za-z0-9+/=]+</Exponent></RSAKeyValue>$'){throw 'Bad publisher key'}
$info=@"
using System.Reflection;
[assembly:AssemblyTitle("极速之境")]
[assembly:AssemblyProduct("极速之境")]
[assembly:AssemblyDescription("极速之境 · 游戏启动与更新")]
[assembly:AssemblyCompany("极速之境")]
[assembly:AssemblyVersion("$Version.0")]
[assembly:AssemblyFileVersion("$Version.0")]
internal static class BuildInfo {
    internal const string PublicKey="$public";
    internal const string Seed="$Version";
}
"@
[IO.File]::WriteAllText("$work\BuildInfo.cs",$info,$utf8)
$exe=Join-Path $work '极速之境.exe'
$files=@("$work\BuildInfo.cs","$PSScriptRoot\Launcher.cs","$PSScriptRoot\PackageStore.cs","$PSScriptRoot\ReleaseFeed.cs")
$oldTmp=$env:TMP
$oldTemp=$env:TEMP
try{
    $env:TMP=$env:TEMP=$work
    $compilerOutput=& $compiler /nologo /codepage:65001 /target:winexe /platform:x64 /optimize+ /warn:4 /warnaserror+ "/out:$exe" `
        "/win32icon:$PSScriptRoot\Art\Racing.ico" "/resource:$PSScriptRoot\Art\Racing.png,Mark" "/win32manifest:$PSScriptRoot\App.manifest" `
        /r:System.Core.dll /r:System.Drawing.dll /r:System.Windows.Forms.dll /r:System.Web.Extensions.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll @files
    if($LASTEXITCODE){throw ($compilerOutput -join [Environment]::NewLine)}
}finally{$env:TEMP=$oldTemp;$env:TMP=$oldTmp}
if($LauncherOnly){return $exe}
if(!(Test-Path -LiteralPath $sealed)){throw 'Publisher identity is absent. Use the original release machine/account.'}
$rsa=[Security.Cryptography.RSA]::Create()
try{
    $clear=[Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes($sealed),$entropy,$scope)
    try{
        $count=0
        $rsa.ImportPkcs8PrivateKey($clear,[ref]$count)
        if($count -ne $clear.Length -or $rsa.ToXmlString($false) -cne $public){throw 'Signing identity mismatch'}
    }finally{[array]::Clear($clear,0,$clear.Length)}
    $signer={
        param([byte[]]$Bytes)
        [Convert]::ToBase64String($rsa.SignData($Bytes,[Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1))
    }.GetNewClosure()
    & "$PSScriptRoot\Package.ps1" -StageDir $StageDir -OutputDir $OutputDir -Version $Version -Launcher $exe -PublicKey $public -Sign $signer
}finally{$rsa.Dispose()}

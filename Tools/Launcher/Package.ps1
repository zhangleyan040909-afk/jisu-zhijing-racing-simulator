#requires -Version 7.2
<#
.SYNOPSIS
    Build one signed portable release without changing the staged game.
.DESCRIPTION
    Sign receives -Bytes (the exact manifest). It must return a single base64
    RSA/SHA-256 PKCS#1 signature. Only the public key belongs in this tool.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$StageDir,
    [Parameter(Mandatory)][string]$OutputDir,
    [Parameter(Mandatory)][ValidatePattern('\A[0-9]+\.[0-9]+\.[0-9]+\z')][string]$Version,
    [Parameter(Mandatory)][string]$Launcher,
    [Parameter(Mandatory)][string]$PublicKey,
    [Parameter(Mandatory)][scriptblock]$Sign,
    [string]$RedistPath='E:\EpicGames\UE_5.9\Engine\Extras\Redist\en-us\vc_redist.x64.exe'
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
if (!$IsWindows) { throw 'Run on Windows with the local UE redistributable.' }
if ([version]::Parse($Version).ToString() -cne $Version) { throw 'Use canonical x.y.z without leading zeros.' }
$stage=Get-Item -LiteralPath $StageDir -Force
$destination=[IO.Path]::GetFullPath($OutputDir,(Get-Location).ProviderPath)
$cache=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\.local\launch25'))
$target=Join-Path $destination "Shanghai-$Version-Win64.zip"
if (!$stage.PSIsContainer) { throw 'StageDir must point to the Windows Shipping directory.' }
foreach ($path in $destination,$cache) {
    if ($path -eq $stage.FullName -or $path.StartsWith($stage.FullName+'\',[StringComparison]::OrdinalIgnoreCase)) {
        throw 'Keep the output and temporary directory outside the game.'
    }
}
if (Test-Path -LiteralPath $target) { throw "Refusing to replace an existing release: $target" }

$entryFiles=[Collections.Generic.Dictionary[string,string]]::new([StringComparer]::OrdinalIgnoreCase)
function Add-PayloadFile([string]$Name,[string]$Path) {
    $f=Get-Item -LiteralPath $Path -Force
    if ($f.PSIsContainer -or $f.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint) -or
        $Name -match '[\x00-\x1f\\:"<>|?*]|(^|/)(\.{1,2}|[^/]*[ .])(/|$)') {
        throw "Invalid release path: $Name"
    }
    if ($Name.EndsWith('.exe',[StringComparison]::OrdinalIgnoreCase)) {
        $stream=$f.OpenRead()
        try {
            if ($stream.ReadByte() -ne 77 -or $stream.ReadByte() -ne 90) { throw "Not a Windows executable: $Name" }
        } finally { $stream.Dispose() }
    }
    $entryFiles.Add($Name,$f.FullName)
}

Add-PayloadFile '极速之境.exe' $Launcher
foreach ($f in Get-ChildItem -LiteralPath $stage.FullName -Force -Recurse -File) {
    $rel=[IO.Path]::GetRelativePath($stage.FullName,$f.FullName).Replace('\','/')
    if ($rel -match '(^|/)(Saved|SaveGames|Telemetry|Photos|Intermediate|DerivedDataCache|\.git|\.local)(/|$)' -or
        $rel -match '^(Manifest.*\.txt|UECommandLine\.txt|Prerequisites/.*|Engine/Extras/Redist/.*)$' -or
        $rel -match '\.(pdb|obj|ilk|log|dmp|suo|tmp|bak|env|sav|csv)$') { continue }
    if ($rel -notmatch '^(Shanghai\.exe|FirstDrive\.md|Circuit-LICENSE\.md|NOTICES\.txt|Engine/.+|Shanghai/.+)$' -or
        $rel -match '(^|/)Source/|\.(h|cpp|uproject|cs|ps1|py|pem|pfx|p12|key)$') {
        throw "Unexpected file in Shipping output: $rel"
    }
    Add-PayloadFile "Windows/$rel" $f.FullName
}
$required=@('Shanghai.exe','FirstDrive.md','Circuit-LICENSE.md','NOTICES.txt',
    'Shanghai/Binaries/Win64/Shanghai-Win64-Shipping.exe','Shanghai/Content/Survey/Anting.sic',
    'Shanghai/Content/Survey/Attribution.txt','Shanghai/ThirdParty/f1-circuits/LICENSE.md',
    'Shanghai/Content/Paks/global.utoc','Shanghai/Content/Paks/global.ucas',
    'Shanghai/Content/Paks/Shanghai-Windows.pak','Shanghai/Content/Paks/Shanghai-Windows.utoc',
    'Shanghai/Content/Paks/Shanghai-Windows.ucas')
foreach ($plate in 'Logo','Wordmark-A','Wordmark-B','Shade','SoftEdge','Chassis','Location','FirstLight') {
    $required+="Shanghai/Content/Brand/$plate.png"
}
foreach ($i in 0..17) { $required+="Shanghai/Content/Radio/$i.wav" }
foreach ($item in $required) {
    $name="Windows/$item"
    if (!$entryFiles.ContainsKey($name) -or !(Get-Item -LiteralPath $entryFiles[$name]).Length) {
        throw "Missing or empty Shipping file: $item"
    }
}
if (!($entryFiles.Keys -like 'Windows/Engine/Binaries/*')) { throw 'Missing UE runtime.' }
$auth=Get-AuthenticodeSignature -LiteralPath $RedistPath
if ($auth.Status -ne 'Valid' -or $auth.SignerCertificate.Subject -notmatch '(^|, )CN=Microsoft Corporation(,|$)') {
    throw 'The local VC++ x64 runtime must have a valid Microsoft signature.'
}
Add-PayloadFile 'Windows/Prerequisites/vc_redist.x64.exe' $RedistPath

$utf8=[Text.UTF8Encoding]::new($false,$true)
$folder='极速之境/'
$session=Join-Path $cache ('pkg-'+[guid]::NewGuid().ToString('N'))
$bundle=Join-Path $session 'bundle.zip'
$instructions=Join-Path $session '使用说明.txt'
$guide=Join-Path $session 'FirstDrive.md'
[void][IO.Directory]::CreateDirectory($session)
try {
    $intro=@"
极速之境  $Version
上海国际赛车场  ·  Windows 64 位

第一次出发

1. 将整个 ZIP 解压到可写的本地文件夹，例如 D:\Games。不要在压缩包里直接运行游戏。
2. 打开「极速之境」文件夹，双击「极速之境.exe」。请保留 Windows 文件夹和更新清单。
3. 要创建快捷方式，右键点击「极速之境.exe」，选择「发送到」→「桌面快捷方式」。
   Windows 11 可能需要先选「显示更多选项」。移动整个游戏目录后，请重新创建快捷方式。

启动与更新

每次打开启动器时，它都会检查 GitHub 上的正式发行版。有新版时自动下载，
核对发布签名和文件完整性后再启用。可点「直接启动」跳过本次更新。
新版保存在启动器旁边的 .jisu 文件夹。断网时仍可玩本地版本，原始 Windows 文件夹留作备用。
从 Windows 子目录直接运行 Shanghai.exe 会绕过自动更新。
项目发行页 https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases

驾驶提示

左键选车和驾驶模式。W 加速，S 制动，A / D 转向，C 换机位，右键暂停，F2 打开设置。
详细操作见 Windows\FirstDrive.md。

运行环境

请使用支持 DirectX 12 和 Shader Model 6 的显卡。玩家无需安装 Unreal Engine。
若系统提示缺少 Microsoft Visual C++ x64 运行库，可自行运行
Windows\Prerequisites\vc_redist.x64.exe，并确认发布者为 Microsoft Corporation。
"@
    [IO.File]::WriteAllText($instructions,$intro.Replace("`r`n","`n").Replace("`n","`r`n")+"`r`n",[Text.UTF8Encoding]::new($true))
    Add-PayloadFile '使用说明.txt' $instructions
    $handbook=[IO.File]::ReadAllText($entryFiles['Windows/FirstDrive.md'],$utf8)
    $handbook=$handbook.Replace('本机双击 `E:\游戏\Builds\UE-Shipping\Windows\Shanghai.exe`，压缩包用户请完整解压后打开 Shanghai.exe。',
        '完整解压后，双击上级目录的 `极速之境.exe`，通过启动器检查更新并进入游戏。')
    [IO.File]::WriteAllText($guide,$handbook,$utf8)
    $entryFiles['Windows/FirstDrive.md']=$guide

    # Lock each source for both hashing and packing. The signing key never enters the tree.
    $manifest=[Text.StringBuilder]::new("JISU/1 $Version`n")
    $names=[string[]]$entryFiles.Keys
    [Array]::Sort($names,[StringComparer]::Ordinal)
    $zip=[IO.Compression.ZipFile]::Open($bundle,[IO.Compression.ZipArchiveMode]::Create,$utf8)
    try {
        foreach ($name in $names) {
            $source=[IO.File]::OpenRead($entryFiles[$name])
            try {
                $digest=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($source)).ToLowerInvariant()
                [void]$manifest.Append("$digest`t$($source.Length)`t$name`n")
                $source.Position=0
                $sink=$zip.CreateEntry($folder+$name,[IO.Compression.CompressionLevel]::Fastest).Open()
                try { $source.CopyTo($sink) } finally { $sink.Dispose() }
            } finally { $source.Dispose() }
        }
        $bytes=$utf8.GetBytes($manifest.ToString())
        $signedText=& $Sign -Bytes $bytes
        if ($signedText -isnot [string] -or $signedText -match '\s') { throw 'Expected one base64 signature.' }
        $packageVerifier=[Security.Cryptography.RSA]::Create()
        try {
            $packageVerifier.FromXmlString($PublicKey)
            if (!$packageVerifier.VerifyData($bytes,[Convert]::FromBase64String($signedText),
                    [Security.Cryptography.HashAlgorithmName]::SHA256,[Security.Cryptography.RSASignaturePadding]::Pkcs1)) {
                throw 'The manifest signature does not match the launcher public key.'
            }
        } finally { $packageVerifier.Dispose() }
        foreach ($metadata in 'update.manifest','update.sig') {
            $sink=$zip.CreateEntry($folder+$metadata,[IO.Compression.CompressionLevel]::Fastest).Open()
            try {
                if ($metadata -eq 'update.manifest') { $sink.Write($bytes,0,$bytes.Length) }
                else { $sink.Write([Text.Encoding]::ASCII.GetBytes($signedText),0,$signedText.Length) }
            } finally { $sink.Dispose() }
        }
    } finally { $zip.Dispose() }

    # Never replace a previous release, even if a concurrent publisher finished first.
    [void][IO.Directory]::CreateDirectory($destination)
    [IO.File]::Move($bundle,$target,$false)
    $target
} finally {
    # Only files created by this invocation. Do not recursively remove any caller directory.
    foreach ($file in $instructions,$guide,$bundle) { [IO.File]::Delete($file) }
    [IO.Directory]::Delete($session,$false)
}

# Build a static, release-only tree. Do not initialise Git in the game directory.
param([Parameter(Mandatory)][string]$ReleaseDir,[Parameter(Mandatory)][string]$SiteDir,
      [string]$Repository='zhangleyan040909-afk/shanghai-first-drive',
      [string]$ReleaseTag='v1.0.0-rc1')
$ErrorActionPreference='Stop'
if (!(Test-Path -LiteralPath $SiteDir)){New-Item -ItemType Directory -Path $SiteDir | Out-Null}
$root=(Resolve-Path -LiteralPath $SiteDir).Path
if ((Test-Path -LiteralPath "$root\Source") -or (Test-Path -LiteralPath "$root\Shanghai.uproject")) {throw 'Choose a separate public directory'}
$base="https://github.com/$Repository/releases/download/$ReleaseTag/"
$html=Get-Content -LiteralPath "$ReleaseDir\index.html" -Raw -Encoding UTF8
$assets=@('SHA256SUMS.txt')
foreach ($line in Get-Content -LiteralPath "$ReleaseDir\SHA256SUMS.txt") {
    if ($line -notmatch '^([A-Za-z0-9]{64})  (Shanghai-[A-Za-z0-9.\-]+\.(?:zip|exe))$'){throw 'Unexpected asset'}
    $n=$Matches[2]
    if ((Get-FileHash -LiteralPath "$ReleaseDir\$n" -Algorithm SHA256).Hash -ine $Matches[1]){ throw 'Package mismatch' }
    $assets+=$n
}
foreach ($n in $assets) {$html=$html.Replace('href="'+$n+'"','href="'+$base+$n+'"')}
if ([regex]::Matches($html,[regex]::Escape($base)).Count -ne 5){throw 'Expected five download links.'}
[IO.File]::WriteAllText("$root\index.html",$html,[Text.UTF8Encoding]::new($false))
[IO.File]::WriteAllText("$root\.nojekyll",'')
New-Item -ItemType Directory -Path "$root\media" -Force | Out-Null
foreach ($n in 'Logo.png','Icon.png','Concept.png','Select.png','Track.png','Cockpit.png','Service.png','Trailer.mp4') {
    Copy-Item -LiteralPath "$ReleaseDir\media\$n" -Destination "$root\media\$n" -Force
}
$exe=$assets | Where-Object {$_ -like '*.exe'}
$zip=$assets | Where-Object {$_ -like '*.zip'}
@"
# 上海 · 极速之境

[游戏下载页](https://zhangleyan040909-afk.github.io/shanghai-first-drive/)　·　[安装版]($base$exe)　·　[免安装版]($base$zip)　·　[SHA-256 校验清单]($($base)SHA256SUMS.txt)

![游戏内的车库选车画面](media/Select.png)

**Windows x64　/　1.0.0 RC1　/　单人离线试驾**

清晨从维修区出发，选择三台原创方程式赛车之一。回答无线电、暖胎、跑出计时圈，再自己进站更换中性胎。也可以直接进行单圈计时、自由练习、后直道和进站演练。

## 第一次上车

- 下载 Windows 安装程序，或完整解压 ZIP 后打开 Shanghai.exe。两种版本任选其一。无需安装 Unreal 编辑器。
- 空格跳过镜头，左右键选车，Enter 确认。听到工程师的声音后按 T 回答，W 加速，S 制动，A / D 转向。
- 驶出维修区后按 L 解除限速。暖胎后再次通过计时线，开始记录三个计时段。
- 按 M 选择轮胎，P 请求进站。提前减速，L 打开限速器，停稳后等待放行。
- C 切换视角，R 回正，Esc 暂停，G 返回车库，F11 切换全屏，V 静音。

本版采用估算赛道数据、原创车身及合成语音，包含程序化维修人员动画。方向盘与手柄支持仍需更多实体设备测试。Windows 安装程序和游戏暂未签名。发行附件中的 ZIP 为完整游戏，GitHub 自动生成的 Source code 仅包含下载页素材。

![游戏内的驾驶舱画面](media/Cockpit.png)
"@ | Set-Content "$root\README.md" -Encoding utf8
Get-ChildItem -LiteralPath $root -File -Recurse | Where-Object FullName -NotMatch '[\\/]\.git[\\/]' | Select-Object Name,Length

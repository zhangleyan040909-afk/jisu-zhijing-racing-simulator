# 《极速之境》Windows 启动器与转发包

当前转发包版本为 45.1.0，启动入口是解压目录中的「极速之境.exe」。玩家只需要整份 ZIP。Windows 快捷方式本身依赖本机路径，不能单独分享。

启动器整包版 v25.0.0 或更新版本可直接升级。早期无启动器的 ZIP 或安装包用户需要手动迁移一次。`Tools/Distribution.ps1` 是历史未签名流程，其 ZIP 不能用于这个更新通道。发行回归可向 `Test-Portable.ps1` 传入 `-FromVersion 45.0.0`。

## 以后如何发布新版

1. 在项目中更新版本号并完成 Windows Shipping 构建、实机验收。例如要发布 45.2.0，确保已把 45.2.0 的新游戏放入下方指定的 Windows 目录。打包脚本不会替你编译 UE 游戏。
2. 使用原来签名的 Windows 账户，在 E 盘项目根目录运行 PowerShell 7。将示例版本和路径换成要发行的实际版本和目录。

```powershell
$v = '45.2.0'
$zip = & .\Tools\Launcher\New-Portable.ps1 -StageDir '.\Builds\UE-Shipping\Windows' -Version $v
& .\Tools\Launcher\Test-Portable.ps1 -Zip $zip -Version $v -FromVersion 45.1.0
$zip
```

3. 将新版本的代码和标签推送到主仓库，进入[新建正式发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/new)。标签必须是更大的三段数值版本，例如 `v45.2.0`。在 Release 的附件区上传上一步输出的 **Shanghai-45.2.0-Win64.zip**。发布为 Latest 正式版。普通源码推送、草稿、预发布和同版本替换不会让玩家更新。
4. 在旧副本上打开「极速之境.exe」，检查新版本号与游戏行为。旧入口仍从固定位置启动，已验证的新版存放在同目录的 .jisu 中。新版游戏会和原版沿用同一项目存档位置。自动更新为完整 ZIP，建议解压目录所在盘预留 1.5 GB 额外空间。

同一附件可直接发给新玩家。通过聊天转发时可以换成中文文件名。作为 GitHub Release 的附件必须保留脚本给出的英文文件名。在本机单独重建桌面入口可运行下列命令，版本号须和实际部署的 Windows 子目录一致。

```powershell
$exe = & .\Tools\Launcher\New-Portable.ps1 -Version '45.1.0' -LauncherOnly
& .\Tools\Launcher\Install-Desktop.ps1 -Launcher $exe
```

## 签名与更新边界

- 发行公钥在 `Tools/Launcher/Publisher.xml`，私钥在 `E:\游戏\.local\发行签名\publisher.dpapi`，由 Windows 当前用户保护。请保留原 Windows 用户配置及此文件，切勿将私钥放进压缩包或仓库。重装系统、删掉用户配置或丢失密钥可能导致后续版本无法通过现有启动器的校验。复制这份加密文件到新电脑本身不足以恢复签名能力。新建密钥不会让旧启动器信任新版本。
- 固定检查本项目的 GitHub 正式发行版。无账号、无常驻服务、无计划任务。更新请求只在打开启动器时发生。支持「直接启动」取消当次检查或下载。
- 新版须通过内置公钥的 RSA-SHA256 发布清单验证，文件路径、长度和 SHA-256 也需一致。包大小限制 2,000,000,000 字节。新内容先验证后启用。传输失败、取消或校验失败均可启动现有游戏。原始 Windows 子目录保留，只有可验证的旧更新文件会在后续成功启动时清理。
- 这是项目内部的发行签名，EXE 没有 Windows Authenticode 代码签名证书。首次接收仍要通过可信途径获取 ZIP。对新收到的 ZIP 可以使用本机提供的 SHA-256 比对。运行库缺失时，手动查看使用说明，启动器不会主动安装系统组件。
- 启动器更新游戏文件，不替换自身。若将来更换启动器协议、签名公钥或仓库地址，需要重新分发新入口。以前用旧包直接启动 Shanghai.exe 的玩家需先领取一次带启动器的完整 ZIP。

## 验证

`Test-Portable.ps1` 编译临时测试驱动，先使用独立临时密钥测试错误签名、异常路径、取消和回退，再使用内置公钥把实际 ZIP 安装到全新的测试目录，验证激活版本和文件哈希。测试完成后只清理本次创建的临时目录。

启动器支持三种诊断参数。用 `--verify` 在完整解压目录下核验原始 ZIP 的全部签名文件。用 `--check-only` 仅读取公开元数据，退出码 0 表示没有新版本，2 表示存在新版本，1 表示失败。用 `--verify-game` 启动离屏测试，结果在入口旁的 QA 目录。

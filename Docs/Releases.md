# 开发与版本管理

[项目看板](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/issues/1) · [分支审查](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pulls) · [共享模拟测试](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/actions/workflows/simulation.yml) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases)

## 从哪里恢复

| 目标 | 源码 | 安装与运行 |
|---|---|---|
| 当前开发 | 公开仓库 `main`，含[开场原稿](Opening/README.md) | 本机双击根目录 `StartRace.cmd`。新环境先按 [UE 说明](Unreal.md) 构建 |
| 45.1.0 RB20 双进气口与底板翼 | [45.1 源码](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/v45.1.0) · [实机与复验](v45.1.md) | [签名 ZIP 与校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v45.1.0) |
| 45.0.0 四片前翼与场馆光照 | [45.0 源码](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/v45.0.0) · [实测与限制](v45.0.md) · [启动器](../Tools/Launcher/README.md) | [带更新启动器的签名 ZIP 与校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v45.0.0) |
| 35.0.0 十四号弯与即时回看 | [35.0 源码](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/v35.0.0) · [实测与限制](v35.0.md) · [启动器](../Tools/Launcher/README.md) | [带更新启动器的签名 ZIP 与校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v35.0.0) |
| 25.0.0 驾驶与交互 | [25.0 源码](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/v25.0.0) · [实测与限制](v25.0.md) · [驾驶手册](FirstDrive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v25.0.0) |
| 20.0.0 场馆、草地和自然光 | [构建提交 b7c1c87](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/b7c1c87a163aea5e3b149d24d37225bfbafeadab) · [实测与限制](v20.0.md) · [驾驶手册](FirstDrive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v20.0.0) |
| 16.0.0 一号弯至三号弯与赛道环境 | [构建提交 d576345](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/d5763456ed89e40885094da79fa648f717d597cb) · [草地、光照和帧时间](v16.0.md) · [驾驶手册](FirstDrive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v16.0.0) |
| 15.0.0 主直道 200 米与三车座舱 | [构建提交 d89f892](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/d89f892dab3ae7f26a4862769ad15d819857f580) · [实机与台架记录](v15.0.md) · [驾驶手册](FirstDrive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v15.0.0) |
| 14.0.0 上赛主直道与轮胎动态形变 | [构建提交 727d511](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/727d511d5d8ea1059fc442208a5dfa08e00edea0) · [实机与台架记录](v14.0.md) · [驾驶手册](FirstDrive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v14.0.0) |
| 13.0.0 胎肩受力与车身表面 | [构建提交 c3643cf](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/c3643cf7835e2ecc7631ace2d90666a003f91a9d) · [接地网格与帧时间](v13.0.md) · [驾驶手册](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/blob/v13.0.0/Docs/FirstDrive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v13.0.0)。解压后打开 `Shanghai/Shanghai.exe` |
| 12.0.0 胎面、砂石与六车竞逐 | [构建提交 599c2ab](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/599c2aba7a66e133ea22bfd90b258d2a1effaba3) · [接地实测](v12.0.md) · [驾驶手册](FirstDrive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v12.0.0)。解压后打开 `Shanghai/Shanghai.exe` |
| 10.0.0 上赛起伏 | [构建提交 096762e](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/096762ea397e09b38dec6b155ba9e0f6ceb00c6e) · [实机画面与验收](v10.0.md) · [高程与四轮接地](Profile100.html) · [同机位对照](Compare100.html) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v10.0.0)。解压后打开 `Shanghai/Shanghai.exe` |
| 9.0.0 安亭赛场 | [构建提交 ee25418](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/ee25418bde5737a95091235640f55366b3888a4c) · [实机画面与验收](v9.0.md) · [卫星叠图](Site90.html) · [同机位对照](Compare90.html) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v9.0.0)。解压后打开 `Shanghai/Shanghai.exe` |
| 8.0.0 赛道内外 | [构建提交 ed36cf0](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/ed36cf0785800759880e17cfeeb394e3dc9788e4) · [实机画面与验收](v8.0.md) · [同机位对照](Compare80.html) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v8.0.0)。解压后打开 `Shanghai/Shanghai.exe` |
| 7.0.1 沉浸视野 | [构建提交 d44ce64](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/d44ce642cf0ff91c9547aad8a327851732baa6c1) · [实机画面](Immersive.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v7.0.1)。解压后打开 `Shanghai/Shanghai.exe` |
| 7.0.0 轮胎、车身与主直道 | [构建提交 0dc4049](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/0dc40496e4f1b6d39140ef0272e7412935265b99) · [实机画面与验收](v7.0.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v7.0.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 6.0.0 车身与上赛 | [构建提交 1d09ba0](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/1d09ba09d060ffe492848d63345bda0c33d69751) · [实机画面与验收](v6.0.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v6.0.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 5.0.0 三车与上赛精修 | [构建提交 93aeebd](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/93aeebd964cfb0d52effef32455a7bb45398e2a2) · [实机画面与验收](v5.0.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v5.0.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 4.1.0 晨印与切线 | [构建提交 d5206a9](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/d5206a9145daa6e62310c2b183c382dcc0edfd54) · [实机截图与验收记录](v4.1.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v4.1.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 4.0.0 上赛与四轮动力学 | [构建提交 d9256b4](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/d9256b44b959015b94201a5e07b384dfc40ef4a3) · [验收记录](v4.0.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v4.0.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 3.0.0 驾驶与光影 | [交付提交 8c278a1](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/8c278a19d25974d0d7a81a7f5ed8492fa3d99f31) · [验收记录](v3.0.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v3.0.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 2.0.0 上海比赛周末 | [构建提交 38722a5](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/38722a570b69a99403b208398c99bb728a9f0c6e) · [验收记录](v2.0.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v2.0.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 1.1.0 三车与上赛道 | [构建提交 008dc3d](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/008dc3d77b955c8823765050ebf9ecfa1128ad3c) · [验收记录](v1.1.md) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v1.1.0)。解压入口为 `Shanghai/Shanghai.exe` |
| 1.0.1 第一圈 | [构建提交 b73393c](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/b73393cda4cc57b86f23072375fc54deb6297caa) | [安装程序、ZIP 和校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v1.0.1)。解压入口为 `Shanghai/Shanghai.exe` |
| 1.0.0 比赛周末 | [v1.0.0](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/v1.0.0) | [ZIP 和校验文件](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v1.0.0)。解压入口为 `Windows/Shanghai.exe` |
| 开场独立试驾版 RC1 | [开场源码归档分支](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/archive/first-drive-rc1) | [独立开场仓库与 RC1 附件（需访问权限）](https://github.com/zhangleyan040909-afk/jisu-zhijing-opening/releases/tag/v1.0.0-rc1) |

只需玩游戏时，任选安装版或完整解压 ZIP。主仓库的源代码 ZIP 不含打包后的游戏。在干净目录下载并核对 16.0.0 时，可用已登录的 GitHub CLI 和 PowerShell 7。

```powershell
gh release download v16.0.0 -R zhangleyan040909-afk/jisu-zhijing-racing-simulator -p "Shanghai-16.0.0-Win64.zip" -p "SHA256SUMS.txt"
$zip = "Shanghai-16.0.0-Win64.zip"
$expected = (Get-Content SHA256SUMS.txt | Where-Object { $_.EndsWith("  $zip") }) -split "\s+"
if (!$expected -or (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $expected[0]) { throw "Checksum mismatch" }
Expand-Archive -LiteralPath $zip -DestinationPath .\FirstDrive
```

## 目录与保留范围

- `Source`、`Content`、`Config`、`Build`、`ThirdParty`、`Tools`、`Tests`、`Docs` 和工程入口由 Git 管理。UE 的材质、品牌图和声音资产仍放在 `Content`，维持游戏内引用。
- `Builds/UE-Shipping/Windows` 是本机可玩版。发行压缩包和安装程序在 `Builds/上海 · 极速之境 - Windows 发行版/16.0.0`。保留最新稳定版本，旧版从 Releases 取回。注意 `Build` 和 `Builds` 用途不同。
- 编辑器、编译工具、NSIS、共享测试用的 Zig 留在本机。保留项目的 `.git`、`.local/tools`、`.local/distribution`、`Saved/Config`、遥测、存档、测试证据及原始创作文件。
- 停止游戏、编辑器和构建后，可按实际需要清理 `Intermediate`、`DerivedDataCache`、`.local/DDC`、`Saved/Cooked`、`Saved/StagedBuilds` 和着色器缓存。下次编译和烘焙会重建。不要整目录删除 `.local`、`Saved` 或 `Builds`。

## 每次出版本

1. 在看板登记目标，从 `main` 建立功能分支。通过 PR 审查差异、来源、截图和测试结果。
2. 按 [构建与检查流程](Unreal.md) 完成共享测试、UE 验证和独立运行。GitHub Actions 负责共享 C++ 测试。
3. 将版本标签指向相应的构建提交，用 GitHub Releases 保存成品和 SHA256。核对远端附件的文件名、大小和摘要，确认可以从干净目录恢复。
4. 复测本地启动入口，确认上一版已备份，再清理对应的生成物。游戏仓库公开，独立开场仓库私有。游戏的历史分支和集成版本包含开场代码与原稿。

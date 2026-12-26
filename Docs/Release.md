# 上海 · 极速之境　1.0.0 RC1

## 本地构建与回归

此分支使用 UE 5.9、MSVC x64、Windows SDK 和 PowerShell 7.2 以上。使用项目根目录作为工作目录。路径中包含中文时，可将 SHANGHAI_PROJECT_LINK 指向本项目已有的纯英文目录联接。另一份相同引擎版本的项目打包时，需要等它退出 AutomationTool 再开始本次打包。

```powershell
$env:SHANGHAI_PROJECT_LINK='D:\ShanghaiShip'
.\Tools\TestDrive.ps1 -WithTrailerSound
.\Tools\Ship.ps1
.\Tools\ReviewRelease.ps1 -Tag review
.\Tools\ReviewRelease.ps1 -Mode Bench -Width 1920 -Height 1080 -Tag bench
.\Tools\ReviewRelease.ps1 -Mode Film -Tag film
```

- TestDrive 用 MSVC 重编全部十组测试。LapTests 在 240 Hz 物理步进下执行暖胎、计时、进站、一次中性胎服务和重新并线。WithTrailerSound 还会用游戏的混音器和随包语音生成 50 秒的 Builds/Trailer.wav。
- Ship 默认执行完整编译、资源烘焙和归档。若仅变更游戏 C++ 且有可重用的资源烘焙结果，可用 -NoCook。本地缓存使用 ReleaseLocal。引擎位置可用 -UE 指定。
- Review 与 Bench 用单独用户目录运行 Shipping 程序。结果在 .local/review 下。Bench 使用模拟按键并离屏渲染，数值仅用于同机回归。Film 采集 1200 帧，依赖 Python 的 imageio_ffmpeg，成片位于 Builds/Trailer.mp4。
- 实时镜头与菜单使用 C++ 相机调度和 Canvas，序章的 38 秒动画在选车处等待玩家。短片中选车停留两秒，并演示无线电和起步。游戏中的抱死及烟雾取决于真实输入和模拟状态。

## 打包、安装与页面

```powershell
$out="$PWD\Builds\Release"
$shots="$PWD\.local\review\review\Saved\FirstDriveReview"
.\Tools\Distribution.ps1 -StageDir "$PWD\Builds\Shipping\Windows" -OutputDir $out
.\Tools\Distribution\TestPackage.ps1 -ReleaseDir $out -Launch
Copy-Item .\Builds\Trailer.mp4 $shots -Force
.\Tools\Distribution\Site.ps1 -ReleaseDir $out -Gallery $shots
.\Tools\Distribution\Pages.ps1 -ReleaseDir $out -SiteDir "$PWD\Builds\PublicPage"
```

打包器使用 NSIS 和已验证签名的 VC++ x64 运行库。支持 -MakeNSIS、-RedistPath 和缓存就绪后的 -Offline。Site 的 -Concept 可指定片头概念图。TestPackage 需要当前账户未安装本作且没有同名快捷方式。它会检查文件与快捷方式，从安装目录运行游戏，再卸载并验证存档与额外文件保留。

## 分发边界

- 保留此工程和本地测试数据。发布时单独使用只含 .nojekyll、README.md、index.html 和 media 下八个文件的公开仓库。
- v1.0.0-rc1 的三个附件为安装程序、免安装 ZIP 和 SHA256SUMS.txt。发布前核对远端摘要与文件大小。更换版本时一并更新标签、版本文案、站点链接与校验文件。
- 本版按原创车身、程序化人物、估算赛道和英文合成语音交付。未做 Authenticode 签名，仍需其他机型和实体外设复测。

# 上海 · 极速之境

**1.0.0 RC1 · Windows x64 · 单人离线**　[下载页](https://zhangleyan040909-afk.github.io/shanghai-first-drive/)　·　[本地复现及验收](Docs/Release.md)　·　[驾驶指南](Tools/Distribution/DriverGuide.txt)

本工作副本基于 Project Shanghai 的 `58566c3`，当前分支为 `release/first-drive`。成品在 `Builds/Shipping/Windows/Shanghai.exe`。第一次进入时，空格可跳过镜头，方向键选车，Enter 上车。收到电台询问后按 T 确认，再用 W 起步。离开维修区限速段后按 L 解除限速。

此工作副本包含游戏源码。公开发行仓库只存放经核对的网页文件与宣传媒体，游戏成品作为 Release 附件单独发布。

## 原型开发记录

以下记录对应较早版本。RC1 的操作与打包步骤见上方链接。

上海国际赛车场单人计时原型，开发平台为 Windows x64 和 Unreal Engine 5。

**UE v0.3** 本机双击 [PlayUE.cmd](PlayUE.cmd) 打开游戏窗口，编辑器工程入口为 [Shanghai.uproject](Shanghai.uproject)。[UE 专用操作和验收说明](Docs/Unreal.md) 包含编译、启动、键位和离屏检查步骤。

在车库用 A / D 换车，B 查看白模，Q / E 环绕，上下方向键升降。按 1、2 或 3 分别选择完整圈、后直道或进站练习，再按 Enter 发车。W 加速，S 制动，A / D 转向，C 切换座舱，G 返回车库。

![UE 上赛道 T2 驾驶舱](Docs/Images/UE-T2.png)

[进度与验收](PROGRESS.md) · [项目看板](../../issues/1) · [赛道数据与局限](Docs/Circuit.md) · [核心测试](../../actions/workflows/simulation.yml)

## 独立 Windows 预览版 v0.1

下方图片和试车说明适用于原有预览版。UE 的新车身、仪表和高程场景请从顶部的 PlayUE.cmd 进入。

![Windows 试车版车库](Docs/Images/Garage.png)

双击 `Builds/Shanghai.exe`。如果使用压缩包，请先完整解压，保留程序旁的 DLL、字形文件和 radio 目录。此版本使用 raylib 快速验证共享 C++ 驾驶模型，画面、声音和操作入口独立于 UE 编辑器。

| 场景 | 操作 |
|---|---|
| 车库 | A / D 切换赛车，鼠标拖动旋转，滚轮缩放 |
| 开始 | 1 整圈计时，2 后直道练习，3 换胎练习。按 Enter 或点击开始驾驶 |
| 行驶 | W 油门，S 刹车，A / D 转向。C 切换跟车、座舱、车载俯视。R 回正会使行驶中的圈无效 |
| 维修区 | M 选软胎、中性胎或硬胎，P 请求或取消，L 开关限速器 |
| 其他 | T 无线电测试，V 静音，F11 切换无边框全屏，Esc 暂停。暂停后 Enter 继续，G 回车库，R 重开 |

第一次建议选 **3 换胎练习**。车在停车位前约 110 米，已请求更换软胎并开启 80 km/h 限速。按 M 可以改胎。直行到离车位约 16 米时松 W 并按住 S。纵向误差不超过 4 米、横向误差不超过 1.75 米且速度低于 0.2 m/s 时开始 2.5 秒换胎。放行后沿通道行驶，通过限速终点后轻按 A 向左并线，按 L 解除限速。

![Windows 试车版赛道](Docs/Images/Track.png)

## 从源码构建

在 Windows PowerShell 7 中进入仓库根目录。首次构建需要 Python 和 pip。脚本在本仓库的 .local 目录安装固定版本 Zig 和校验过的 raylib，使用系统字体。安装英语桌面语音后可本地生成九条工程师通话。

```powershell
.\Tools\Build.ps1 -Setup
.\Tools\Build.ps1 -TestsOnly
.\Tools\PackagePreview.ps1
```

关闭试车程序后可以用 `-PreviewOnly` 更新程序。切换到其他电脑时，最佳圈速可从程序旁的 best.txt 单独迁移。分发时保留赛道数据和 raylib 许可文件。

## 协作约定
核心模块使用标准 C++17，单位为米、秒、弧度。UE 渲染边界换算为厘米。平面坐标 X 向前、Y 向右，正转角表示右转。
每个开发分支带独立验证，集成前检查差异并重跑测试。只跟踪代码、来源明确的必要数据和文档。安装器、引擎、构建产物、缓存和登录凭据留在本机。

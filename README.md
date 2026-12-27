# 急速之境-赛车模拟器

《上海 · 极速之境》是一款以上海国际赛车场为背景的单人方程式赛车模拟器，使用 Unreal Engine 5.9 开发，支持 Windows x64。

**UE v12.0.0 · 本地构建**　双击 [StartRace.cmd](StartRace.cmd)。[12.0 胎面、砂石与对手实测](Docs/v12.0.md) · [11.0 接地实测](Docs/v11.0.md) · [驾驶手册](Docs/FirstDrive.md) · [此前的 10.0.0 公开发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v10.0.0)。开发版用 [PlayUE.cmd](PlayUE.cmd) 或 [Shanghai.uproject](Shanghai.uproject)。克隆源码后按 [UE 构建说明](Docs/Unreal.md) 生成程序。

驾驶时按 **F3** 暂停，连续按 **J** 查看左前胎面、刹车区、底板拖尾和后轮飞石，再按一次回到整车。按 **H** 打开遥测。摄影模式下的机位只改变观察角度，烟雾、火星和飞石都取自暂停那一刻的接地状态。

**[10.0 上赛起伏 · 实机与验收](Docs/v10.0.md)**　[全圈高程与四轮接地](Docs/Profile100.html) · [9.0 与 10.0 滑动对照](Docs/Compare100.html) · [卫星叠图](Docs/Site90.html) · [集成审查 #20](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/20)

![主直道与维修楼](Docs/Images/V100-PitRooftop.png)

车库或驾驶中按 **F3 → F10**。第 1 至 8 次依次为安亭全景、入口广场、水岸、训练场、连廊、看台外侧、前排观众和沥青。第 9 至 12 次近看主看台天窗、维修楼露台、二号弯坡顶和一至三号弯。第 13 次回到赛车。F9 保存，F3 或 Esc 退出。HTML 对照页可在项目本地打开。

场区平面参考 [Planet Labs 2018 年 4 月 7 日的 SkySat 影像](https://commons.wikimedia.org/wiki/File:Shanghai_International_Circuit,_April_7,_2018_SkySat.jpg)。标注、配准和重建数据按 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) 分享，详见 [来源与变更](Content/Survey/Attribution.txt)。外围地形采用经过滤波的 [Copernicus GLO-30](https://registry.opendata.aws/copernicus-dem/)。纵坡用公开高差、坡度与比赛位置趋势拟合，建筑断面、绿化和抓地参数仍有估计。

**[9.0 安亭赛场实机与验收](Docs/v9.0.md)**　[卫星图与赛道叠图](Docs/Site90.html) · [8.0 与 9.0 滑动对照](Docs/Compare90.html) · [集成审查 #19](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/19)

**[8.0 赛场实机与验收](Docs/v8.0.md)**　[7.0.1 与 8.0 滑动对照](Docs/Compare80.html) · [集成审查 #18](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/18)

进入车库后按 F3，再按 F8 查看赛道救援点。继续按 F8，依次切换保障车与遮棚、赛道全景和看台防护网。F7 可以近看重新布置的维修间。按 F3 或 Esc 返回。

**[沉浸视野 · 7.0.1 实机截图](Docs/Immersive.md)**　[离线图集](Docs/Immersive.html) · [驾驶手册](Docs/FirstDrive.md) · [集成审查 #17](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/17)

车库按 Tab 选择模式。正赛默认显示名次、圈数和过线圈速差，H 展开四轮遥测与三个计时段。按 Esc 暂停后可用方向键选择继续、设置、重开或回车库。进站按 M 选胎、P 确认或取消、L 切换限速器。驾驶中按 R 回正，暂停时按 R 重开，在设置页按 R 恢复默认值。

**键盘试驾**　进车库按 F2，第一行左右切换柔和、渐进或快速，第二行选择赛道光照。Enter 保存，按 2 再按 Enter 进入后直道。轻点 A / D 修线，持续按住逐渐增加转角，松开回正。按 H 查看按键时间和前轮中心角。S 制动会随轴荷和抓地逐步调压。F3 进入摄影模式，F4 切换围场、水上会所、主直道和本车，F5 查看左前制动、左后制动和整车，F6 轮换侧箱、主看台外墙、顶棚与前排，F7 近看接地、座舱与维修楼，F8 切换赛道周边，F9 保存，F3 或 Esc 返回。

**[7.0 实机图与验收](Docs/v7.0.md)** · [6.0 与 7.0 滑动对照](Docs/Compare70.html) · [轮胎试验台](Docs/TyreLab.html) · [车身与 Blender 影棚](Docs/CarStudio.md) · [场馆构造](Docs/Venue70.md)

在后直道试驾中，以相同的初速分别沿中线和纵向补缝刹车，再到湿地压右侧边线制动。按 H 开启遥测，比较四轮抓地、合力上限与耗散功率。[轮胎实验说明](Docs/TyreLab.md) 提供固定条件下的停车距离和联合滑移数据。HTML 对照页可在本地浏览器打开。

[6.0 实机图与验收](Docs/v6.0.md) · [5.0 与 6.0 滑动对照](Docs/Compare60.html) · [底盘遥测](Docs/PlatformLab.html) · [看台复核](Docs/Tribune.md) · [5.0 记录](Docs/v5.0.md) · [三车分屏对照](Docs/Scale.html) · [车库今昔对照](Docs/FirstLight.html) · [转向和反打数据](Docs/DriveLab.html) · [4.0 赛道和驾驶验收](Docs/v4.0.md) · [3.0 三车实机画面和短按前后对比](Docs/v3.0.md) · [2.0 验收](Docs/v2.0.md) · [开场与发行提案](Docs/Opening/README.md) · [版本、空间管理与恢复](Docs/Releases.md) · [驾驶手册](Docs/FirstDrive.md)

[4.1 晨印片头与切线赛事界面](Docs/v4.1.md)　首次完整观看后，下次改为短版。车库按 **Tab** 或手柄 **Y** 展开驾驶模式。片头播放至车库后，默认选择 **6 序章 · 第一圈**。按 Enter 上车，等工程师呼叫后按 **T** 回答，W 起步。空格跳过当前片段，G 回车库，车库按 0 重播片头。也可以直接选 1 到 5 进入原有驾驶模式。

在车库用 A / D 在红牛 RB20、梅赛德斯 W15 和法拉利 SF-24 之间切换，B 查看白模，Q / E 环绕。外形参考 2024 年发布车，调校为游戏模拟值。按 **4** 参加排位和三圈正赛，按 **5** 直接从末位发车，Enter 确认。1、2、3 分别为计时圈、后直道和换胎练习。W 加速，S 制动，A / D 转向，C 切换座舱，F 开关镜头惯性，H 开关遥测，G 返回车库。F2 打开设置。按 M 在软、中、硬、半雨和全雨胎间选择，P 请求或取消进站，L 开关限速。更多操作见 [中文驾驶手册](Docs/FirstDrive.md)。

![红牛 RB20 主直道实机画面](Docs/Images/V70-RB20Shoulder.png)
![上海站主看台与维修区](Docs/Images/V70-Vault.png)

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

# 急速之境-赛车模拟器

**上海国际赛车场 · 5.451 公里 · 六车三圈 · Windows x64 单人离线**

从维修区驶出，跑一圈排位，再决定什么时候换胎。你可以在一号弯试探前轮的抓地极限，在后直道打开 DRS，也可以只用左轮压过十四号弯外的砂石，看看下一趟经过同一条车辙时，车身会怎样反应。

[**下载 v14.0.0 安装包**](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/download/v14.0.0/Shanghai-14.0.0-Win64-Setup.exe)　·　[**下载免安装 ZIP**](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/download/v14.0.0/Shanghai-14.0.0-Win64.zip)　·　[版本说明](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v14.0.0)　·　[驾驶手册](Docs/FirstDrive.md)　·　[实机测试](Docs/v14.0.md)

![v14.0 游戏实机画面，六台方程式赛车在上海国际赛车场主直道发车](Docs/Images/V140-Pack.png)

## 第一次上赛道

1. **启动游戏**　安装版运行 `Shanghai-14.0.0-Win64-Setup.exe`。免安装版请完整解压，打开 `Shanghai/Shanghai.exe`，保留旁边的 `Engine` 和 `Shanghai` 子目录。GitHub 自动生成的 Source code 压缩包只用于开发。
2. **在车库选车**　用 **A / D** 切换红牛 RB20、梅赛德斯 W15 和法拉利 SF-24，**Q / E** 环绕观察，**B** 查看白模。按 **Tab** 展开模式列表，也可按下表的数字键选择，再按 **Enter** 出发。
3. **先试后直道**　选 **2**，按 **W** 加速。轻点 **A / D** 修线，持续按住逐渐增加转角，松开后回正。按 **H** 查看按键时长和实际前轮角。觉得方向太灵敏时，到 **F2** 把「渐进」调成「柔和」。
4. **试一次进站**　选 **3** 练习停车。把换胎流程跑通后，再选 **4** 跑排位，或者选 **5** 从末排直接发车。

游戏面向支持 **DirectX 12 和 Shader Model 6** 的 Windows x64 电脑。玩家无需安装 Unreal Engine 或 Blender。系统提示缺少 VC++ 运行库时，可使用发行包中的 `Prerequisites/vc_redist.x64.exe`。下载后可对照 [SHA-256 校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/download/v14.0.0/SHA256SUMS.txt) 核验文件。

## 六种驾驶模式

| 按键 | 模式 | 这一节可以做什么 |
| --- | --- | --- |
| **1** | 整圈计时 | 记录有效圈，比较三个计时段，找到丢时间的弯道。 |
| **2** | 后直道练习 | 在相同制动标记处刹车，比较三辆车的转向、制动和载荷变化。 |
| **3** | 停车换胎 | 练习进站限速、对准车位、停稳和放行后的并线。 |
| **4** | 排位与正赛 | 跑一个计时圈，与五个预设排位基准比较，决定三圈正赛的发车顺序。无效圈从末位发车。 |
| **5** | 直接正赛 | 从 P6 出发，与五台对手同场比赛。正赛会经历降雨和回干，进站时机由你决定。 |
| **6** | 车库序章 | 跟随车手进入座舱，完成电台确认、出站、暖胎、计时和回站换胎。按 **T** 回应工程师。 |

首次完整看完片头后，下次启动会播放短版。在车库按 **0** 可重看完整版。启动时传入 `-SkipIntro` 可直接进入车库。

## v14.0 先看这三处

### 从制动到松刹，轮胎怎样回弹

在后直道低速和高速各按一次 **F3** 定格，每次连续按五次 **J**。第五个机位贴近左前轮地面，试着比较轮心高度、胎肩外鼓和接地段。**Q / E** 环绕，滚轮缩放，**F9** 保存照片。第六次 **J** 返回整车，**F3** 或 **Esc** 继续驾驶。

| 前轮载荷 1,700 N | 前轮载荷 8,500 N |
| --- | --- |
| ![22 psi 轻载前胎](Docs/Images/V140-Light.png) | ![22 psi 重载前胎](Docs/Images/V140-Loaded.png) |

打包版台架固定在 22 psi。突然加载后，约 4 毫秒时轮心下沉 **12.40 毫米**，200 毫秒时达到 **15.33 毫米**。卸载 4 毫秒后还保留 7.33 毫米压缩，约 200 毫秒后回到静载的 4.97 毫米。轮速提高时胎冠会变硬。接地长度参与轮胎力的建立、路面跨材质取样和回正响应。查看[网格实测、载荷步骤与模型限制](Docs/v14.0.md)。

### 比较三辆车的进气口和车漆

| 红牛 RB20 | 梅赛德斯 W15 | 法拉利 SF-24 |
| --- | --- | --- |
| ![红牛实机画面](Docs/Images/V140-RB20.png) | ![梅赛德斯实机画面](Docs/Images/V140-W15.png) | ![法拉利实机画面](Docs/Images/V140-SF24.png) |

**F3 → F6** 查看侧箱。RB20 参考车采用上悬入口，W15 和 SF-24 参考车各自调整唇口下探和冷却通道。沿着车身往前看，可见镜架支脚、悬挂接头和四片弯曲的底板导流片。三车分别调整了干漆清漆层，碳纤维、金属和水膜按屏幕像素覆盖范围过滤细纹。[进气口近景](Docs/Images/V140-Detail.png) · [雨膜近景](Docs/Images/V140-Rain.png)

[打开三份 Blender 工程与影棚图](Docs/CarStudio.md)　·　[座舱和侧箱实机近景](Docs/Images/V140-Blue.png)

### 同一条主直道，不同的日光和湿度

| 日间 | 低角度日光 | 潮湿 |
| --- | --- | --- |
| ![日间](Docs/Images/V140-Gantry.png) | ![斜阳](Docs/Images/V140-Sun.png) | ![雨后](Docs/Images/V140-Cloud.png) |

**F3 → F10** 巡看场地。主直道重新布置发车灯架及检修结构，增加维修楼领奖台、指挥台雨棚和 8 处转播机位模型。全赛道使用分层雾、随天气变化的直射光和天空补光。树冠沿风向分片摆动，前排观众的拍摄和挥手动作按座位错开。

键盘出弯时，后轮有明显驱动滑移会放慢新增油门，湿滑路面更明显。持续按住 **W** 仍可达到全油门，松油和模拟踏板保留原有响应。

九段制动区的旧胶和红白路肩磨损直接沿路面着色。沿同一条线反复驶过砂石缓冲区，车辙会逐渐加深。试试一侧轮胎压过湿滑标线或砂床时的制动，留意左右抓地变化。键盘带刹入弯会按实际建立的制动压力调整转向余量。

前四个 **J** 机位依次查看左前胎、刹车区、底板拖尾和后轮飞石。烟雾与火星由滑移、轮载、路面与护块接触触发。[轮胎磨耗、车辙与五辆对手](Docs/v12.0.md) · [上赛主直道实机](Docs/Images/V140-Straight.png)

## 驾驶与比赛策略

| 动作 | 键盘 | Xbox 布局手柄 |
| --- | --- | --- |
| 加速、刹车、转向 | W、S、A / D | RT、LT、左摇杆 |
| 切换座舱与跟车视角、回正 | C、R | Y、B |
| 请求 ERS 辅助、打开 DRS | 左 Shift、空格 | RB、LB |
| 请求或取消进站、选胎、开关限速器 | P、M、L | X、十字键右、十字键左 |
| 详细遥测、无线电回应 | H、T | 十字键上、十字键下 |
| 设置、暂停、回车库 | F2、Esc、G | 按下右摇杆、Start、Back |

**进站换胎**　用 **M** 在软胎、中性胎、硬胎、半雨胎和全雨胎之间选择，按 **P** 预约。靠右进入维修区，按 **L** 启用 80 km/h 限速器。对准青色车位停稳约 2.5 秒，放行后再起步。通过限速终点后解除限速并向左并线。维修开始时锁定选胎。

**天气与能量**　按 **N** 切换手动天气，雨势和水膜逐渐变化。制动时可以回收能量。干地顺向行驶且车速达到 72 km/h 后，可在指定区间请求 DRS。当前采用练习规则，未实现前车时间差判定。正赛按 **K** 可演练 18 秒虚拟安全车控速。

**数据与外设**　按 **H** 展开三个计时段、小地图和四轮状态，并记录 105 列 CSV。独立版记录通常位于 `%LOCALAPPDATA%\Shanghai\Saved\Telemetry`，摄影截图位于同级的 `Photos`。DirectInput 方向盘与力反馈仍处于试验阶段，默认关闭。配置方式见[驾驶手册](Docs/FirstDrive.md)。

## 上海国际赛车场如何重建

![上海国际赛车场主直道与维修楼，v10.0 实机存档](Docs/Images/V100-PitRooftop.png)

- **中心线**　路面、车辆投影和小地图共用一条 5,451 米的赛道曲线，基础数据来自 [Tomislav Bacinger 的 f1-circuits](https://github.com/bacinger/f1-circuits)。保留[原始许可](ThirdParty/f1-circuits/LICENSE.md)与[坐标说明](Docs/Circuit.md)。
- **平面与高程**　使用 [Planet Labs 的 SkySat 影像](https://commons.wikimedia.org/wiki/File:Shanghai_International_Circuit,_April_7,_2018_SkySat.jpg)配准场区，外围地形参考 [Copernicus GLO-30](https://registry.opendata.aws/copernicus-dem/)。影像衍生的平面数据按 CC BY-SA 4.0 分享，详见[来源与变更](Content/Survey/Attribution.txt)。
- **赛车与场馆**　车辆参考 2024 年公开发布车独立建模。主看台、维修楼和场地结合 Blender 与 UE 程序化几何生成。赛道纵坡、建筑尺寸和轮胎参数包含估计，尚无赛道激光扫描或车队实测遥测。项目为个人模拟作品，未获赛事或车队官方授权。

## 实测结果与限制

64 个独立 C++ 测试程序全部通过。UE 固定步长与进站测试通过。打包版另行验证了键盘、静态与动态轮胎、8 种路况的 288 个采样、片头、电台、排位和正式发车。六车三圈重复三次，SF-24 均从 P6 到 P4，用时 517.775 秒，车辆接触次数为零。每场的五辆对手都与独立 C++ 回放吻合。

本机 1080p 跟车视角离屏测试，每个版本各跑三次，每次 7,782 帧。三次的 P50 中值从 v13.0 的 11.05 变为 v14.0 的 11.21 毫秒，P95 从 15.79 变为 13.88 毫秒，P99 从 16.63 变为 14.48 毫秒。新版的 23,346 个样本均未超过 33.33 毫秒。测试采用加速控制输入，实际驾驶表现取决于设备和画质选项。

轮胎、底盘和漆面还有拟合参数。玩家四轮具备动态变形，对手使用简化轮胎外形。当前支持单机比赛，尚未实现联网、完整车损或所有碎石之间的碰撞。

[本版实测记录](Docs/v14.0.md) · [对手和轮胎磨损](Docs/v12.0.md) · [地形与主直道](Docs/v10.0.md) · [历史版本](Docs/Releases.md)

## 从源码构建

开发环境为 Windows x64、Unreal Engine 5.9、MSVC C++、Windows SDK 和 PowerShell 7.2 或更高版本。仓库已包含运行所需的材质、赛道数据和语音资产。使用下列命令构建独立候选版，按本机安装位置调整 `$engine`。

```powershell
$engine = 'E:\EpicGames\UE_5.9'
.\Tools\TestDrive.ps1
.\Tools\VerifyUE.ps1 -EngineRoot $engine -Jobs 2
.\Tools\Release.ps1 -EngineRoot $engine -Candidate -SkipEditor
$stage = Join-Path $PWD 'Builds\UE-Shipping-Candidate\Windows'
.\Tools\SmokeWin64.ps1 -Archive $stage -Launcher
.\Tools\FlexWin64.ps1 -Archive $stage
.\Tools\TransientWin64.ps1 -Archive $stage
.\Tools\GroundWin64.ps1 -Archive $stage
.\Tools\ContactWin64.ps1 -Archive $stage
.\Tools\EnduranceWin64.ps1 -Archive $stage
```

候选版可从 `$stage\Shanghai.exe` 启动。根目录 [StartRace.cmd](StartRace.cmd) 使用 `Builds/UE-Shipping/Windows`，仅适用于已有正式构建的工作区。编辑器打开 [Shanghai.uproject](Shanghai.uproject) 后，进入播放模式才会生成赛道与车辆。

| 目录 | 内容 |
| --- | --- |
| [Source/Shanghai/Sim](Source/Shanghai/Sim) | C++17 驾驶物理、轮胎、赛道与比赛规则 |
| [Source/Shanghai/Private](Source/Shanghai/Private) | UE 场景、动态网格、镜头、音频与界面 |
| [Content](Content) · [Art](Art) | 材质、Niagara 特效、无线电、场地数据与建模工程 |
| [Tests](Tests) · [Tools](Tools) | 共享物理测试、资产制作、打包与离屏验收 |

[UE 构建与验证](Docs/Unreal.md) · [车辆建模](Docs/CarStudio.md) · [开发进度](PROGRESS.md) · [持续集成](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/actions/workflows/simulation.yml) · [反馈问题](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/issues)

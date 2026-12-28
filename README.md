# 极速之境

**上海国际赛车场 · 5.451 公里 · 六车正赛 · 3 至 56 圈 · Windows x64 单人离线**

从维修区驶出，跑一圈排位，再决定什么时候换胎。你可以在一号弯试探前轮的抓地极限，在后直道打开 DRS，也可以只用左轮压过十四号弯外的砂石，看看下一趟经过同一条车辙时，车身会怎样反应。

[**下载 v45.1.0 · Windows 整包**](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/download/v45.1.0/Shanghai-45.1.0-Win64.zip)　·　[正式发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v45.1.0)　·　[驾驶手册](Docs/FirstDrive.md)　·　[本版实测](Docs/v45.1.md)

本轮精修了 RB20 侧箱的双进气口和底板外缘翼。查看[两组实机对照](Docs/v45.1.md)或在本地打开[可拖动的对照页](Docs/Compare451.html)。

![上海国际赛车场 · 游戏实机](Docs/Images/V450-Brake.png)

## 第一次上赛道

1. **启动游戏**　完整解压 ZIP 到可写目录，打开顶层的 `极速之境.exe`。保留 Windows 文件夹和更新清单。启动器检查 GitHub 正式版，验证签名和文件后切换版本。点「直接启动」可跳过本次更新。旧版直接运行 `Shanghai.exe` 的用户需手动迁移一次。GitHub 自动生成的 Source code 仅用于开发。
2. **用鼠标选车**　左键跳过片头，点选 RB20、W15 或 SF-24，拖动车辆展示区观察外形，滚轮缩放。点「驾驶模式」选练习或比赛，右下角发车。右键暂停后可直接进入设置或策略。
3. **先试后直道**　选「十四号弯训练」，按 **W** 加速，**S** 制动。轻点 **A / D** 修线，按住逐步增加转角。默认从 T-Cam 出发，按 **C** 切换视角。在「驾驶设置 → 比赛」选赛车线，跟着红色标记减速，观察路边距离牌。
4. **试一次进站**　选 **3** 练习停车。把换胎流程跑通后，再选 **4** 跑排位，或者选 **5** 从末排直接发车。

游戏面向支持 **DirectX 12 和 Shader Model 6** 的 Windows x64 电脑。玩家无需安装 Unreal Engine 或 Blender。系统提示缺少 VC++ 运行库时，可使用发行包中的 `Windows/Prerequisites/vc_redist.x64.exe`。下载后可对照 [SHA-256 校验清单](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/download/v45.1.0/SHA256SUMS.txt) 核验文件。

## 六种驾驶模式

| 按键 | 模式 | 这一节可以做什么 |
| --- | --- | --- |
| **1** | 整圈计时 | 记录有效圈，比较三个计时段，找到丢时间的弯道。 |
| **2** | 十四号弯训练 | 在相同制动标记处刹车，比较三辆车的转向、制动和载荷变化。 |
| **3** | 停车换胎 | 练习进站限速、对准车位、停稳和放行后的并线。 |
| **4** | 排位与正赛 | 跑一个计时圈，与五个预设排位基准比较，决定正赛的发车顺序。无效圈从末位发车。 |
| **5** | 直接正赛 | 从 P6 出发，与五台对手同场比赛。默认 3 圈，最长 56 圈。动态气象下正赛会经历降雨和回干，进站时机由你决定。 |
| **6** | 车库序章 | 跟随车手进入座舱，完成电台确认、出站、暖胎、计时和回站换胎。按 **T** 回应工程师。 |

首次完整看完片头后，下次启动会播放短版。在车库按 **0** 可重看完整版。运行底层 Shanghai.exe 时传入 `-SkipIntro` 可直接进入车库。

## 45.0 · 四片前翼、维修楼与上海的天光

![车库内的 RB20，Windows 正式版](Docs/Images/V450-Garage.png)

| 体验 | 可以观察的细节 |
|---|---|
| 旋转展车，按 B 对照白模 | 三台车使用独立的翼片与端板网格，车身有检修件、传感器和分区涂装。 |
| 十四号弯，先干地再湿地 | 石料、沥青和磨光的车辙有不同的反射宽度。F2 → 驾驶可切换键盘抓地辅助。 |
| 主看台及维修区，F3 后按 I | 观察雨棚折边、通风盒、三眼灯组、技师服饰及近排观众。 |
| 从车库阴影驶到主直道 | 低处环境光结合场馆和树木的天空遮挡。动态直射光与预计算环境遮蔽分开处理。 |

![连续维修工位，Windows 正式版](Docs/Images/V450-ServiceRow.png)

[实机对照和测试方法](Docs/v45.0.md) · [赛车 Blender 工程](Docs/CarStudio.md) · [更新说明](Tools/Launcher/README.md)

## 从后直道到发卡弯

在车库选 RB20，按 **2** 进入十四号弯训练。找准左侧距离牌，用相近的速度进弯。第二次提前几米起刹，比较前轮抱死时间、弯心速度和 415 米区间成绩。按 **F6** 看回放，**C** 切换头顶、追车与路边机位，Tab 切半速，Esc 回到当前驾驶。回看记录会在发车、换胎、回正时重置。

| 观察对象 | 试法 |
| --- | --- |
| 三辆赛车 | 车库按 B 打开白模，旋转到前轮内侧。看悬挂连杆、后视镜、进气箱和侧箱分面。三辆玩家车每台有 26 根随轮毂姿态运动的连杆。 |
| 操控与轮胎 | F2 → 驾驶切到手动，E 升挡、Q 降挡。试试同一车速用不同挡位收油，按 H 看输入与四轮状态。 |
| 十四号弯 | 对比干湿地制动距离，观察单侧压路肩后的离地与恢复。路肩外形和轮胎接触共用估算高度。 |
| 主直道与维修区 | F3 摄影模式内按 I 浏览 21 个观察点。第 15–17 处是连续维修工位，之后是制动区和发卡弯。 |
| 天气与对手 | 可选动态、干地、小雨或大雨。雨停后仍有水膜。对手按胎况、天气和剩余距离安排换胎，直道会使用 DRS 和 ERS。 |

[五页设置与按键](Docs/FirstDrive.md) · [物理与帧时间](Docs/v45.0.md) · [启动器与发行流程](Tools/Launcher/README.md)

## 25.0 · 从车库到赛道（历史画面）

| 选车与驾驶设置 | 主直道发车 |
| --- | --- |
| ![可用鼠标选择的车库](Docs/Images/V250-PointerGarage.png) | ![六车发车与 T-Cam](Docs/Images/V250-TcamGrid.png) |

- **车手视角**　T-Cam 能看到前轮、车鼻和 Halo。可调高度、俯仰和视野。三台车的方向盘按键、握把、手套与拨片增加细节。标准 HUD 分开显示四轮磨损与 ERS 电量，沉浸模式保留关键安全提示。
- **学刹车**　赛车线默认只在弯道显示，也可以选全程、仅制动、仅弯心或关闭。提示随车速、轮胎和湿度变化。进入单圈计时，跑出有效圈后，可以跟同一台车的最佳圈轨迹比较。
- **救车与回站**　单轮磨损达到 100% 就会失压。故障轮的支撑、制动和抓地力下降，车辆有惯性，仍可低速回站。回正不会修胎，必须完成换胎。用右键暂停再点「进站策略」，或按 **M** 打开行驶中的轮胎选择。
- **比赛与辅助**　支持 3、5、10、14、28 和 56 圈。键盘踏板响应、防抱死与牵引力辅助可分开调整。对手也会损耗轮胎和进站。

| 高磨损预警 | 左前轮失压 |
| --- | --- |
| ![受控模拟，磨损接近上限](Docs/Images/V250-Worn.png) | ![同一场景，爆胎后进入应急模式](Docs/Images/V250-Failed.png) |

[最新版设置与键鼠操作](Docs/FirstDrive.md) · [制动点、轮胎和性能实测](Docs/v25.0.md)

## v20.0 在内场、看台与维修区之间

**进入驾驶后按 F3，再按字母 I**，可以轮换 14 个新机位。从林下和土坡望向赛道，再到主看台前排、维修区楼上的包厢和车库。第十五次按 I 回到赛车旁。按 U 切换原有的 12 个草地与弯道机位，按 F3 继续驾驶。

| 16.0 同机位 | 20.0 发行版 |
| --- | --- |
| ![维修楼阳台旧版](Docs/Images/V200-OldSuite.png) | ![内退包厢与耳机工作人员](Docs/Images/V200-Suite.png) |
| ![维修楼立面旧版](Docs/Images/V200-OldBoxes.png) | ![计时窗洞与檐口](Docs/Images/V200-Boxes.png) |
| ![看台前排旧版](Docs/Images/V200-OldFriends.png) | ![看台前排与服装细节](Docs/Images/V200-Friends.png) |
| ![外场旧版](Docs/Images/V200-OldMarsh.png) | ![外场近景草簇](Docs/Images/V200-Marsh.png) |

- **草地与轮胎**　低、中、高画质都有近处草簇。六辆车的轮胎会压倒草叶，湿地打滑更容易露土。顺着同一条痕迹再次经过，模型会按地表状态调整该轮的摩擦与滚阻。
- **太阳与建筑**　日间、清晨、黄昏三种预设按赛道在上海的实际方位推算。维修楼 31 跨配有内退窗洞、遮阳、包厢内景和栏杆。看台与阳台的近中景人物会转头、挥手或举起手机。
- **复核**　新增场内外摄影、湿草压痕和低机位离地检查。可在[20.0 实测](Docs/v20.0.md)查看实机图、帧时间、建模依据与局限。

| 湿草压痕测试 | 四轮通过同一地带后 |
| --- | --- |
| ![施加载荷之前](Docs/Images/V200-Uncut.png) | ![模拟轮迹通过](Docs/Images/V200-WheelPaths.png) |

## v16.0 从一号弯看到三号弯

**进入赛道后按 F3，再按 U。** 从贴近地面的草尖开始，沿路肩看向一号弯，再切到弯内的修剪带、外侧护网、土坡和林带。十二个机位中还包括十一号弯和螺旋弯俯瞰。第十三次按 U 回到赛车。

| 15.0 同一处草带 | 16.0 草叶、枯梢和阴影 |
| --- | --- |
| ![旧版草带](Docs/Images/V160-OldBlade.png) | ![新版近景草叶](Docs/Images/V160-Blade.png) |
| ![旧版坡上树冠](Docs/Images/V160-OldCanopy.png) | ![新版枝梢与坡面灌木](Docs/Images/V160-Canopy.png) |

在 16.0 中，中、高画质会绘制立体草叶。树梢和草尖随同一阵风摇动，轮胎经过草带时会压弯草叶，驶离后草叶逐渐立起。低画质保留草地基底。压草效果作用于玩家赛车，原有的轮胎和路面物理单独计算。

| 弯道与云层 | 湿地与护网 |
| --- | --- |
| ![弯道外侧起伏和树冠](Docs/Images/V160-Reeds.png) | ![湿路反射和空气透视](Docs/Images/V160-Damp.png) |

[查看地面、植被、天气及帧时间实测](Docs/v16.0.md)

## v15.0 主直道与车库

**选蓝车进入练习，按 F3，再按 K。** 依次查看 29 和 30 号车库、两间工作区、主看台与计时线。第六次按 K 回到赛车，按 F3 恢复驾驶。摄影模式外，正赛 K 键仍用于演练虚拟安全车。

| 沿发车格看向计时线 | 29 和 30 号车库 |
| --- | --- |
| ![主看台、维修楼和发车灯](Docs/Images/V150-Bridge.png) | ![带工作灯的两个车库](Docs/Images/V150-Pair.png) |

从计时线前 100 米到后 100 米，近看顶棚悬挂钢架、护栏、灯组和车库内部。29 号车库放备胎和轮架，30 号车库放气源与推车。前排观众有不同的头部姿态、发型和衣服。主看台外侧及其他看台采用更轻的结构。建筑依据画面参考重建，只有两间车库具备这一层次的内部细节。

### 车身与光线

![RB20 车身细节](Docs/Images/V150-Blue.png)

RB20 的座舱边沿从车鼻延伸到两侧肩线，Halo 底座嵌入车身。W15 和 SF-24 沿用这套曲面生成方式，分别调整扶边、开口和色带。新面板坐标沿曲面铺设，车漆和碳纤维会随视角及环境光发生变化。

### 从制动到松刹，轮胎怎样回弹

在后直道低速和高速各按一次 **F3** 定格，每次连续按五次 **J**。第五个机位贴近左前轮地面，试着比较轮心高度、胎肩外鼓和接地段。**Q / E** 环绕，滚轮缩放，**F9** 保存照片。第六次 **J** 返回整车，**F3** 或 **Esc** 继续驾驶。

| 重刹刚开始，约 4 毫秒 | 相同载荷持续 200 毫秒 |
| --- | --- |
| ![前胎刚加载](Docs/Images/V150-Load1.png) | ![前胎持续加载](Docs/Images/V150-Load48.png) |

打包版台架固定在 22 psi。突然加载后，约 4 毫秒时轮心下沉 **12.40 毫米**，200 毫秒时达到 **15.33 毫米**。卸载 4 毫秒后还保留 7.33 毫米压缩，约 200 毫秒后回到静载的 4.97 毫米。轮速提高时胎冠会变硬。接地长度参与轮胎力的建立、路面跨材质取样和回正响应。查看[网格实测、载荷步骤与模型限制](Docs/v15.0.md)。在相同的十组工况下，渲染网格接地长度和物理目标的最大偏差由 22.75 降至 11.29 毫米。

### 三车实机对比

| 红牛 RB20 | 梅赛德斯 W15 | 法拉利 SF-24 |
| --- | --- | --- |
| ![红牛实机画面](Docs/Images/V150-RB20.png) | ![梅赛德斯实机画面](Docs/Images/V150-W15.png) | ![法拉利实机画面](Docs/Images/V150-SF24.png) |

**F3 → F6** 近看侧箱、进气口、镜架和底板导流片。检查正侧面的字标时用 Q / E 环绕，滚轮变焦。

[查看三份 Blender 工程与影棚图](Docs/CarStudio.md) · [打开实机数据和同机位对照](Docs/v15.0.md)

### 同一条主直道，不同的日光和湿度

| 日间 | 低角度日光 | 潮湿 |
| --- | --- | --- |
| ![日间车道](Docs/Images/V150-Surface.png) | ![低阳](Docs/Images/V150-Sunlight.png) | ![湿地](Docs/Images/V150-Mist.png) |

**F3 → F10** 巡看上海国际赛车场。路面的骨料与积水分布同时影响颜色、微小凹凸和反光。天空散射随湿度改变，朝向低角度太阳时收敛高光。二号弯、场外步道和沿线选定林带增加分叉树干、弯曲枝叶和低灌木。

键盘出弯时，后轮有明显驱动滑移会放慢新增油门，湿滑路面更明显。持续按住 **W** 仍可达到全油门，松油和模拟踏板保留原有响应。

九段制动区的旧胶和红白路肩磨损直接沿路面着色。沿同一条线反复驶过砂石缓冲区，车辙会逐渐加深。试试一侧轮胎压过湿滑标线或砂床时的制动，留意左右抓地变化。键盘带刹入弯会按实际建立的制动压力调整转向余量。

前四个 **J** 机位依次查看左前胎、刹车区、底板拖尾和后轮飞石。烟雾与火星由滑移、轮载、路面与护块接触触发。[轮胎磨耗、车辙与五辆对手](Docs/v12.0.md) · [上赛主直道实机](Docs/Images/V150-Bridge.png)

## 驾驶与比赛策略

| 动作 | 键盘 | Xbox 布局手柄 |
| --- | --- | --- |
| 加速、刹车、转向 | W、S、A / D | RT、LT、左摇杆 |
| 手动升挡、降挡 | E、Q | A、十字键下 |
| 停稳后切换前进或倒挡 | X | 按下左摇杆 |
| 即时回看 | F6 | 暂停页进入 |
| 切换六种机位、回正 | C、R | Y、B |
| 请求 ERS 辅助、打开 DRS | 左 Shift、空格 | RB、LB |
| 请求或取消进站、选胎、开关限速器 | P、M、L | X、十字键右、十字键左 |
| 详细遥测、无线电回应 | H、T | 十字键上、十字键下（手动驾驶时改为降挡） |
| 设置、暂停、回车库 | F2、Esc、G | 按下右摇杆、Start、Back |

**进站换胎**　按 **M** 打开轮胎面板，可用鼠标选择软胎、中性胎、硬胎、半雨胎和全雨胎，按 **P** 预约。靠右进入维修区，按 **L** 启用 80 km/h 限速器。对准青色车位停稳约 2.5 秒，放行后再起步。通过限速终点后解除限速并向左并线。维修开始时锁定选胎。

**天气与能量**　按 **N** 切换手动天气，雨势和水膜逐渐变化。制动时可以回收能量。干地顺向行驶且车速达到 72 km/h 后，可在指定区间请求 DRS。当前采用练习规则，未实现前车时间差判定。正赛按 **K** 可演练 18 秒虚拟安全车控速。

**数据与外设**　按 **H** 展开三个计时段、小地图和四轮状态，并记录 105 列 CSV。独立版记录通常位于 `%LOCALAPPDATA%\Shanghai\Saved\Telemetry`，摄影截图位于同级的 `Photos`。DirectInput 方向盘与力反馈仍处于试验阶段，默认关闭。配置方式见[驾驶手册](Docs/FirstDrive.md)。

## 上海国际赛车场如何重建

![上海国际赛车场主直道与维修楼，v10.0 实机存档](Docs/Images/V100-PitRooftop.png)

- **中心线**　路面、车辆投影和小地图共用一条 5,451 米的赛道曲线，基础数据来自 [Tomislav Bacinger 的 f1-circuits](https://github.com/bacinger/f1-circuits)。保留[原始许可](ThirdParty/f1-circuits/LICENSE.md)与[坐标说明](Docs/Circuit.md)。
- **平面与高程**　使用 [Planet Labs 的 SkySat 影像](https://commons.wikimedia.org/wiki/File:Shanghai_International_Circuit,_April_7,_2018_SkySat.jpg)配准场区，外围地形参考 [Copernicus GLO-30](https://registry.opendata.aws/copernicus-dem/)。影像衍生的平面数据按 CC BY-SA 4.0 分享，详见[来源与变更](Content/Survey/Attribution.txt)。
- **赛车与场馆**　车辆参考 2024 年公开发布车独立建模。主看台、维修楼和场地结合 Blender 与 UE 程序化几何生成。赛道纵坡、建筑尺寸和轮胎参数包含估计，尚无赛道激光扫描或车队实测遥测。项目为个人模拟作品，未获赛事或车队官方授权。

## 实测结果与限制

[查看 45.0 的实测与测试方法](Docs/v45.0.md)。涵盖输入、车辆和轮胎、引导线、赛程、六种机位、开场与赛道。旧版本的性能基线见 [20.0 测试记录](Docs/v20.0.md)。

轮胎、底盘和漆面还有拟合参数。近看草簇和人脸仍有简化，部分窗后空间使用视差贴图。玩家四轮具备动态变形，对手使用简化轮胎外形。当前支持单机比赛，尚未实现联网、完整车损或所有碎石之间的碰撞。

[本版实测记录](Docs/v45.1.md) · [45.0 基线](Docs/v45.0.md) · [35.0 基线](Docs/v35.0.md) · [25.0 基线](Docs/v25.0.md) · [对手和轮胎磨损](Docs/v12.0.md) · [地形与主直道](Docs/v10.0.md) · [历史版本](Docs/Releases.md)

## 从源码构建

开发环境为 Windows x64、Unreal Engine 5.9、MSVC C++、Windows SDK 和 PowerShell 7.2 或更高版本。仓库已包含运行所需的材质、赛道数据和语音资产。使用下列命令构建独立候选版，按本机安装位置调整 `$engine`。

```powershell
$engine = 'E:\EpicGames\UE_5.9'
.\Tools\TestDrive.ps1
.\Tools\VerifyUE.ps1 -EngineRoot $engine -Jobs 2
.\Tools\Release.ps1 -EngineRoot $engine -Candidate -SkipEditor
$stage = Join-Path $PWD 'Builds\UE-Shipping-Candidate\Windows'
.\Tools\SmokeWin64.ps1 -Archive $stage -Launcher
.\Tools\PointerWin64.ps1 -Archive $stage
.\Tools\KeyboardWin64.ps1 -Archive $stage
.\Tools\ExperienceWin64.ps1 -Archive $stage
.\Tools\ReviewOpening.ps1 -StageDir $stage
.\Tools\FlexWin64.ps1 -Archive $stage
.\Tools\TransientWin64.ps1 -Archive $stage
.\Tools\GroundWin64.ps1 -Archive $stage
.\Tools\ContactWin64.ps1 -Archive $stage
.\Tools\GardenWin64.ps1 -Archive $stage -Mode Study
.\Tools\GardenWin64.ps1 -Archive $stage -Mode Timing
.\Tools\GardenWin64.ps1 -Archive $stage -Mode Probe
.\Tools\GardenWin64.ps1 -Archive $stage -Mode Boundary
.\Tools\EnduranceWin64.ps1 -Archive $stage
```

候选版可从 `$stage\Shanghai.exe` 启动。根目录 [StartRace.cmd](StartRace.cmd) 优先使用 `Builds/UE-Shipping/极速之境.exe`，仅适用于已有正式构建的工作区。编辑器打开 [Shanghai.uproject](Shanghai.uproject) 后，进入播放模式才会生成赛道与车辆。

| 目录 | 内容 |
| --- | --- |
| [Source/Shanghai/Sim](Source/Shanghai/Sim) | C++17 驾驶物理、轮胎、赛道与比赛规则 |
| [Source/Shanghai/Private](Source/Shanghai/Private) | UE 场景、动态网格、镜头、音频与界面 |
| [Content](Content) · [Art](Art) | 材质、Niagara 特效、无线电、场地数据与建模工程 |
| [Tests](Tests) · [Tools](Tools) | 共享物理测试、资产制作、打包与离屏验收 |

[UE 构建与验证](Docs/Unreal.md) · [车辆建模](Docs/CarStudio.md) · [开发进度](PROGRESS.md) · [持续集成](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/actions/workflows/simulation.yml) · [反馈问题](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/issues)

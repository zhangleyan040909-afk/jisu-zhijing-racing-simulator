# UE 5.9 本地运行与验证

## 20.0.0 上海场馆、草地与轮迹复核

在项目根目录执行下列命令。默认使用 `Builds/UE-Shipping/Windows`。如需验证候选包，各命令都可加 `-Archive` 指向另一套完整的 Windows 目录。

```powershell
.\Tools\GardenWin64.ps1 -Mode Study
.\Tools\GardenWin64.ps1 -Mode Atlas
.\Tools\GardenWin64.ps1 -Mode Probe
.\Tools\GardenWin64.ps1 -Mode Sward
.\Tools\GardenWin64.ps1 -Mode Boundary
.\Tools\GardenWin64.ps1 -Mode Timing
```

- Study 启动独立用户目录，输出 17 张 1920 × 1080 的 UE 游戏画面。前十二处对应 F3 后的 U 键。后五处增加湿度、低角度日光和有车画面。对照旧版时把同一套摄影与巡航测试移植到旧环境，保持机位不变。
- Atlas 验证 F3 后 I 键的 14 处取景，包括主看台、包厢、车库、草坡及黄昏直道。Runoff、Park 两个新版镜头已抬高，只展示新版。VenueTests 会检查镜头与坡顶的高度差。
- Sward 在同一湿草面上用四个采样点沿两条轮迹压过，记录施力前、施力后和会话重置三帧。这里直接喂入规定载荷，适合检查材质是否与接地缓存连通。SwardTests 独立核对磨损、恢复、再入摩擦和内存上限。
- Boundary 拍摄坡脚与护墙两处接缝。
- Probe 的轮迹验证隐藏了车身以便看清草叶。作用点以 9 米/秒通过镜头前方，五帧覆盖风、轮压、离开和恢复。此项没有求解底盘或轮胎力。
- Timing 切换干地跟车、干地座舱、湿地跟车。每段预热后采 1,200 帧。读取 `.local/v200/*-Timing-*/Saved/ShanghaiCapture/Garden.csv`，列依次是机位序号、采样数、终点里程、帧时间 P50、P95、P99、最大值和进程驻留内存。前三项单位分别为序号、帧和米，随后为毫秒和 MiB。
- 本地离线对照页使用 `Tools/GardenGallery.html`。把旧版 Study 与 Atlas 画面放在页面同目录的 `before`，新版放在 `after`。新版 Probe 和 Sward 放在 `probe`。旧版无需 Runoff 和 Park。
- 工程已提交生成好的材质。重建时用 UE 的 PythonScript 命令运行 `Tools/MakeGarden.py`。它在现有 M_Spray 和 M_GrassBlade 上连接顶点偏移，并调用 MakeRoad15 更新 M_Surface。单独重建观众请运行 Tools/MakeSupporters.py。若先重建 MakeLiving，最后再运行 MakeGarden。

### 离线遮挡与日照

在工程根目录用 Blender 5.2 后台执行 `blender -b -t 2 --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/Blender/AntingSky.py -- --check`。去掉末尾的 `-- --check` 可重建 `Source/Shanghai/Sim/AntingSkyData.inl`。输入是仓库内的 Anting.blend、StraightArchitecture.blend 和补全跨距的简化体块。静态数据编码天空遮挡率和反射强度。直接光由 AntingSun.h 按模型方位计算。重新配准赛道时需同步更新原点经纬度和旋转角。

## 片头和比赛回归

片头以车辆状态和场景时间驱动。默认首次完整播放，完整看完后写入当前用户的 FirstLightSeen 标记。再次启动播放约 10 秒，按 0 随时重播完整片头。命令行参数 `-FullIntro` 强制完整版，`-ShortIntro` 强制短版，`-SkipIntro` 直接进入车库。

在 Shipping 版上运行 ReviewOpening 会导出 32 个状态的截图，检查跨入座舱至安装方向盘的六帧互不重复，再调用 TestOpeningArt。后者以居中安全区坐标检查题字和三种车型铭牌。可另用 `.\Tools\TestOpeningArt.ps1 -Gallery $folder` 重检已有目录。构建时必须保留 Content/Brand 内的透明 PNG。两枚中文 SVG 母版保存在 Build/Opening。

### 计时线前后 100 米的取景与验证

`Tools/StraightWin64.ps1` 在独立的用户目录里运行打包版。Study 固定 15 个机位，Timing 重跑 9 次并记录帧时间，Film 每次保存 120 帧 PNG。Film 只在指定本地 FFmpeg 路径时编码无声 MP4。三个模式分别运行，读回屏幕和写图耗时不计入 Timing。请为完整的帧序列预留至少 9 GB。

```powershell
$arc = "$PWD\Builds\UE-Shipping\Windows"
.\Tools\StraightWin64.ps1 -Archive $arc -Mode Study -Prefix after
.\Tools\StraightWin64.ps1 -Archive $arc -Mode Timing -Prefix after
.\Tools\StraightWin64.ps1 -Archive $arc -Mode Film -Prefix after -Encoder (Get-Command ffmpeg.exe).Source
```

对照图请从带有同一批取景机位的基线构建采集。将两个 Study、一个 Film 和一个 Timing 的输出目录（均到 `Saved/ShanghaiCapture` 这一级）分别传给 `Tools/ReviewStraight.ps1` 的 `-Before`、`-After`、`-Film` 和 `-Timing`，另设 `-Destination` 指向新的输出目录。`-Encoder` 可解码核对每段 120 帧并合成 36 秒串联版。游戏运行无需 FFmpeg。

仓库自带已保存的 `M_Surface`。需更改路面时，可用 UE Python 命令脚本运行 `Tools/MakeRoad15.py`，在已有纹理的工程中重建这份材质。完整材质脚本会覆盖其他手工调好的节点，重建后应复核所有专项脚本。

### 安亭场地导出与复核

通常直接使用仓库内的场地数据。Content/Survey 通过 NonUFS 进入 Windows 包。Anting.sic 缺失会丢失场区、水体和植被避让信息。CaptureUE 检查加载日志，SmokeWin64 逐一核对模型和来源声明的哈希。场地、地面材质与 C++ 的设置须一起更新。

[卫星配准与实机图](v9.0.md) 介绍两个 Blender 模型。复现时从根目录运行以下命令。开发环境用 Blender 5.2，常规游戏启动不需要 Python、Blender 或卫星图文件。

```powershell
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/Blender/Galleries.py -- --check
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/Blender/Anting.py
```

第一条校验连廊截面表。去掉末尾的 `-- --check` 会更新截面表和 `.local/v90/SkyGalleries.blend`。第二条更新 `Content/Survey/Anting.sic` 和 `.local/world90/Anting.blend`。复核后将两份 Blender 场景复制到 Art/World90 目录。几何生成脚本是可复现的编辑入口，工程不会自动读取对 .blend 的手动改动。

重算配准需 C++17 和 NumPy。73 个控制点使用 3454 × 2591 原始像素坐标。

```powershell
New-Item -ItemType Directory -Force .local/world90 | Out-Null
g++ -std=c++17 -O2 -ISource/Shanghai/Sim Tools/Blender/Centreline.cpp -o .local/world90/axis.exe
.\.local\world90\axis.exe | Set-Content -Encoding Ascii .local/world90/axes.dat
python Tools/Blender/Locate.py .local/world90/axes.dat
```

### 10.0 地形和主直道

场地平面继续使用 9.0 的测绘参照。更新地形时在项目根目录运行以下命令，需要 C++17、Python 与 NumPy。首次读取会从 Copernicus 公开库请求覆盖场地的压缩块，脚本检查响应和散列。

```powershell
New-Item -ItemType Directory -Path .local/world100 -Force | Out-Null
g++ -std=c++17 -O2 -ISource/Shanghai/Sim Tools/Blender/Centreline.cpp -o .local/world100/axis.exe
.\.local\world100\axis.exe --bed | Set-Content -Encoding Ascii .local/world100/axes.dat
python Tools/Blender/GroundSurvey.py .local/world100/axes.dat
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/Blender/Relief.py
blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P Tools/Blender/StraightArchitecture.py -- --check
```

最后一行去掉 `-- --check` 可重新导出建筑。复核 `AntingGround.inl` 和 `ShanghaiStraightBake.inl` 后，将 .local/world100 中生成的两个 .blend 复制到 Art/World100。建筑底稿与地形的坐标和参考资料见 [10.0 验收](v10.0.md)。

### 车辆和赛道检查

10.0 版测试覆盖 49 组独立程序、UE 进站自动化与 91 张实时截图。三辆车的侧面机位距离车身中线 11.9 米，视场角 31°。脚本比较每一对车型的画面差异，避免镜头被同一面带纹理的护墙挡住仍然通过检查。

已提交 Content/Finishes 下的材质与贴图，通常直接构建。8.0 增加 M_SafetyNet，并在 M_Surface 内用单独的坐标范围标记防撞墙。旧材质与新几何混用时，请先同步两个资源。首次从零生成树叶和草丛图集时，先执行 `node Tools/Foliage.cjs` 和 `node Tools/Aggregate.cjs`，再用 UE 的 PythonScript 命令行工具执行 `Tools/MakeFinishes.py`。脚本会复用已有的 T_Bough 贴图和 M_Spray 材质。刷新树冠时可在运行脚本的进程中设定 `SHANGHAI_REFRESH_BOUGH=1`。更新 T_Aggregate 仍需重新导入。10.0 的 M_Surface 与几何代码必须一起更新，UV3 传递纵向相位与周期编号，顶点色传递滞水趋势、横坡和路宽。T_Aggregate 使用线性 BC7，红、绿两通道编码坡度，蓝色编码石料明暗，透明通道编码粗糙度。叶冠、草叶和近景人物各用独立材质。车辆曲面和九组车漆参数的重新导出步骤见 [Blender 影棚](CarStudio.md)。

片头及车库是游戏内的实时场景。默认播放片头，车库按 0 重播，按 6 选序章，1 至 5 仍是原来的周末比赛及练习模式。`-SkipIntro` 能直接进入车库。

在项目根目录用 PowerShell 7.2 或更高版本执行以下命令。发行目录只放成品。下面用 `-Candidate` 做独立构建，旧的 `UE-Shipping/Windows` 可继续启动。复核通过后再切换本机目录。

```powershell
.\Tools\TestDrive.ps1
.\Tools\VerifyUE.ps1 -Jobs 1
# 可选的编辑器混音器与截图检查，需要较大可提交内存
# .\Tools\CaptureUE.ps1 -TestMixer
.\Tools\Release.ps1 -SkipEditor -Candidate
$arc = "$PWD\Builds\UE-Shipping-Candidate\Windows"
.\Tools\CaptureUE.ps1 -Archive $arc
.\Tools\ReviewOpening.ps1 -StageDir $arc
.\Tools\SmokeWin64.ps1 -Archive $arc -Launcher -CoreLimit 0
.\Tools\KeyboardWin64.ps1 -Archive $arc
.\Tools\FlexWin64.ps1 -Archive $arc
.\Tools\TransientWin64.ps1 -Archive $arc
.\Tools\ContactWin64.ps1 -Archive $arc
.\Tools\GroundWin64.ps1 -Archive $arc
.\Tools\EnduranceWin64.ps1 -Archive $arc
$out = "$PWD\Builds\上海 · 极速之境 - Windows 发行版\20.0.0"
.\Tools\Distribution.ps1 -StageDir $arc -OutputDir $out
.\Tools\Distribution\TestPackage.ps1 -ReleaseDir $out -Launch
```

TransientWin64 以同一玩家车和固定镜位重算 10 组受力历程，记录轮心高度、胎面顶点、横向剪切及模型径向压缩。第 10 到 12 列为侧向剪切毫米、模型压缩毫米、轮速弧度每秒。其余列与 FlexWin64 相同。脚本还输出 12 张摄影画面，结果与无需联网的 index.html 都在 `.local/v200/dynamics-时间/Saved/ShanghaiCapture/` 下。它采用人为设定的轮载和侧向力，不能用于反推真实抓地系数。

FlexWin64 生成 9 张实机截图和一份 Flex.csv，再生成可拖动对照的 index.html。CSV 依次是工况、左前轮载荷（牛）、胎压（psi）、轮心压缩量、理论接地长度、网格接地长度、轮胎单侧最大外扩、最低点与支撑面间隙（以上长度均为毫米）、落在中央接地带内的顶点数。中央带宽 120 毫米，接地阈值 0.25 毫米。台架工况只用于验收。

CaptureUE 的 -Archive 模式在独立用户目录中运行已打包的游戏，记录场地加载、路肩反馈和比赛结果并验图，输出到 .local/gallery-checks。检查音频混音器初始化日志仍需编辑器模式。TestDrive 以 MSVC 编译运行独立模拟测试。ReviewOpening 运行实际的 Shipping 程序，检查片名、三车切换、进车库、座舱通电、电台确认、起步、回到车库和六车发车位，证据在 `.local/opening-checks`。SmokeWin64 另测正赛、雨天和 105 列遥测。KeyboardWin64 在独立用户目录中回放短按、长按、回正、F2、F3、F4、F5、F6、F7、F8、F9、F10、J、K、U 和 I，第二次启动检查转向设置保留。EnduranceWin64 用加速的控制输入连续跑完三圈，记录 1080p 离屏帧时间和进程物理内存，详见 [20.0 验收](v20.0.md)。TestPackage 仅在当前账户没有本作安装记录和同名快捷方式时执行试装，检查文件一致性、启动和卸载。离线打包需缓存 NSIS 或提供 -MakeNSIS 参数。

## 运行

独立版使用根目录的 `StartRace.cmd`。打包后也可将 `Builds/UE-Shipping/Windows` 整个目录复制到符合规格的电脑，直接启动其中的 `Shanghai.exe`。操作和外设信息见 [驾驶手册](FirstDrive.md)。

本机从仓库根目录双击 `PlayUE.cmd` 会在独立窗口运行 UE 项目。脚本默认使用 E 盘的 UE 5.9。首次启动缺少游戏模块时会先调用引擎编译。源码有变更时先执行下方构建命令，避免使用旧模块。

在编辑器里打开 `Shanghai.uproject` 后开始 Play。初始地图是引擎内置 Entry，赛道和车辆由 C++ 在运行时生成。编辑状态下地图是空的。车库使用英文操作提示。

![UE 5.9 车库与方程式原型车](Images/V11-RB20.png)

| 状态 | 按键 |
|---|---|
| 车库 | A / D 或左右键换车。1 整圈、2 后直道、3 换胎练习、4 排位和正赛、5 快速正赛。Enter 开始 |
| 检查车身 | B 切换白模和涂装，按住 Q / E 环绕，↑ / ↓ 升降。白模隐藏驾驶员及胎标，发车自动恢复 |
| 驾驶 | W / S 加速和制动，A / D 转向，C 切换跟车和座舱，R 回正 |
| 进站 | M 选下一套轮胎，P 请求或取消换胎，L 开关限速 |
| 通话 | T 请求电台检查，V 静音 |
| 重开 | 1–5 直接重开对应模式，G 回车库。Esc 在独立版暂停或继续，车库 Esc 退出 |
| 比赛 | 左 Shift 部署能量，空格请求 DRS，H 记录遥测，N 雨晴，K 虚拟安全车 |

## 三款车与座舱

| 车库名称 | 调校 | 车身特征 |
|---|---|---|
| 红牛 RB20 | 均衡，转向响应快 | 黄鼻尖、双高肩、侧箱竖向开口，前拉杆与后推杆 |
| 梅赛德斯 W15 | 低阻，中心平稳 | 银黑分色、窄鼻、分隔式风道、单支柱尾翼 |
| 法拉利 SF-24 | 高下压力 | 宽鼻、前伸下唇、长缓坡侧箱、双支柱尾翼 |

参考[三车造型研究](CarStudy.md)与[驾驶调校](Handling.md)。三套车身共用 3.40 米轴距和 1.61 米轮距，外形不直接计算空气动力。使用对应的阻力及下压力参数。车手视角隐藏头盔、面罩和座舱保护架。键盘与手柄的方向盘动画约为前轮转角的 5.2 倍，左右各限 145°。外设方向盘跟随 `-WheelLock` 设置。按 F 切换动态镜头，或用 `-FixedCamera` 从固定镜头开始。实际车速、挡位、转速、进站请求与限速状态驱动显示屏和灯组。旋钮、按键及拨片目前仅供观察。

![UE 车身白模](Images/V11-Clay.png)

![UE 驾驶舱及方向盘](Images/V11-MainStraight.png)

![UE 5.9 发车直道](Images/V11-Galleries.png)

![T14 低速大转角](Images/V11-Uprights.png)

以下为早期版本的操作示例，当前版截图见[验收记录](v1.1.md)。

![UE 5.9 停车换胎](Images/UE-Service.png)

## 三圈正赛

在车库按 5 直接从 P6 起步，按 4 先跑一圈排位。发车后可以用 H 观察四轮数据与制动温度。下图分别是发车后加速，以及小雨中触发虚拟安全车的画面。

![发车后六车加速](Images/UE-Field.png)

![虚拟安全车和雨天遥测](Images/UE-Rain.png)

## 上赛道 v0.3

弯道内外高低差会改变车身姿态和重力分量。观察 T2 上坡的方向盘与地平线，再从后直道练习模式开始，驶过 T13 内侧路肩，最后沿后直道接近 T14 的重刹区。各段地表单独计算每个轮胎的抓地和阻力。工程中使用的是[基于公开资料建立的估算路面](Circuit.md)。

![T2 转向与挡位](Images/UE-T2.png)

![T11 刹车区](Images/UE-T11.png)

声音跟随四轮接触变化。路肩低频震动随车速变化，砂石和草地带来不同强度的颗粒噪声。用 C++17 编译 [SurfaceAudio.cpp](../Tools/SurfaceAudio.cpp) 并在项目根目录运行，会在 Builds 生成 Shanghai-Surfaces.wav。样例固定 36 m/s 和 7,800 rpm，每 3 秒依次切换沥青、单侧压路肩、砂石。样例取自程序合成器，未使用实车录音。

## 验证

本机工具链为 Visual Studio Build Tools 2022、MSVC 14.44、Windows SDK 10.0.26100 和 .NET Framework 4.8 SDK 及其目标包。UE 自带的 .NET 10 用于运行 UnrealBuildTool，编辑器的 SwarmInterface 还需单独的 .NET Framework SDK。在 Visual Studio Installer 中勾选 `Microsoft.Net.Component.4.8.SDK` 和 `Microsoft.Net.Component.4.8.TargetingPack`。

使用 PowerShell 7 在仓库根目录执行。引擎安装在其他位置时，使用 `-EngineRoot` 指向包含 Engine 子目录的文件夹。

项目位于 `E:\游戏`。本机 MSVC 创建预编译头时无法解析该中文路径，因此建立了目录联接 `E:\DevTools\Shanghai` 指向同一目录。`Tools/ProjectRoot.ps1` 只在联接目标与当前仓库完全匹配时才使用它。其他机器可使用纯英文路径，或通过环境变量 `SHANGHAI_PROJECT_LINK` 指向等效的目录联接。切换编译路径时先关闭编辑器，重新生成项目 Intermediate，防止复用旧的绝对路径。

为控制编译时的内存峰值，项目模块关闭共享预编译头，脚本指定单路编译并加上 `-NoUBA`。开发机的系统虚拟内存未作修改。

```powershell
.\Tools\Radio.ps1
.\Tools\VerifyUE.ps1 -Jobs 1
.\Tools\CaptureUE.ps1
.\Tools\PlayUE.ps1 -Editor
```

1. Radio 在 Builds/radio 中生成临时英语语音。缺少兼容语音时保留无线电提示音。
2. VerifyUE 构建 ShanghaiEditor，随后使用 NullRHI 运行 Shanghai.Simulation.FixedStepAndPit，检查报告里指定测试的结果。输出在 .local/ue-checks。可指定 -BuildOnly 或 -SkipBuild 分开执行。
3. CaptureUE 以独立游戏模式离屏渲染，使用同一套相机、HUD 和车辆控制。依次检查三车、白模、计时起步、驾驶舱、进站和停车服务，校验更换硬胎与限速状态。换胎通过后再定点检查 T1、T2、T6、T11、T13 和 T14。T13 还会核验右倾与路肩接触。新增莲叶顶、跨线廊桥、主直道座舱和前轮大转角四个视点，参见[场地研究](VenueStudy.md)。截图与日志在 Saved/ShanghaiCapture。默认关闭声音，加 -TestMixer 会要求引擎以静音输出启动混音器。两者都不能代替人耳试听。
4. PlayUE 可启动编辑器或省略 -Editor 启动游戏。默认给引擎进程指定四核限制，为渲染和系统保留余量。构建时并发上限由 -Jobs 设置，均不更改 Windows 全局设置。

## 技术边界

三维车身包含金属度、车漆和清漆材质，路面使用程序化粗糙度与湿度。两侧后视镜共用 640 × 192 的后方画面，最高每秒更新 30 次。每队两辆车，五名对手按车队复用对应的车身网格与涂装，每辆对手车独立计算四轮受力、轮温、磨损和车身运动，使用路径预瞄、跟车与变线控制。手指贴合轮圈，前臂朝向由固定肩位和手腕目标解算。方向盘转角超过半圈时没有重新抓握动作。

- 模拟层和渲染层共用一份以米为单位的中心线、护墙和车辆状态。UE 侧将坐标换算为厘米。驾驶模型自己逐步求解四轮受力和护墙碰撞，未启用额外的 Chaos 车辆刚体求解。
- 赛道为估算曲面，植被和建筑仍是程序化原型。UE 端最佳成绩仅保留在本次游戏会话中。
- 当前验收范围为 Win64 单机。实车数据、方向盘与力反馈的实体校验、车队授权资产、联网和开放世界仍需独立开发。

## Win64 构建和验证

先在 PowerShell 7 中运行 `Tools/Radio.ps1` 和 `Tools/VerifyUE.ps1 -Jobs 1`，随后执行 `Tools/CaptureUE.ps1 -TestMixer`。验收脚本检查 17 个机位，包括 5 盏发车灯、六车同场和雨天遥测。目录已包含 UE 材质源资产，常规构建无须执行 MakeFinishes.py。

运行 `Tools/Release.ps1` 依次进行编辑器构建、资产验证、Shipping 目标编译、Cook、Stage 和 Archive。运行 `Tools/SmokeWin64.ps1` 在独立输出目录启动打包程序并检查当次生成的报告和 CSV。默认请求 1920 × 1080 离屏渲染，统计一段短赛过程的帧间隔，包含引擎和脚本开销，不能等同于长期实玩性能。

4.0.0 使用本文开头的 `Tools/Distribution.ps1`，发行目录中有安装程序、免安装 ZIP 和校验清单。保留 `Content/Radio` 的 18 条语音。构建和验证还会检查 `Builds/radio` 下的 9 条语音。若本地缺失，构建脚本会尝试用 Windows 英语桌面语音生成。详见[恢复与版本管理](Releases.md)。

历史版本 1.0.0 使用 `Tools/ArchiveWin64.ps1` 打包，解压后入口是 `Windows/Shanghai.exe`。该脚本默认文件名固定为 1.0.0，仅用于复现旧版。

参考 Epic 的 [UE 安装说明](https://dev.epicgames.com/documentation/unreal-engine/install-unreal-engine) 和 [自动化测试命令](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine)。

# Project Shanghai 开发看板

[GitHub 任务 #1](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/issues/1) · [变更审查](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pulls) · [共享核心持续集成](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/actions/workflows/simulation.yml)

## 16.0 · 一至三号弯与赛道自然环境

- [同机位实机画面与帧时间](Docs/v16.0.md) · [Windows 发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v16.0.0) · [本版驾驶手册](Docs/FirstDrive.md)
- 15.1 至 15.4 先固定巡航输入和 17 个取景条件，分支制作修剪带、土坡、树冠和林下植被。保留 15.0 地表的对照图。
- 15.5 至 15.8 接入天气响应、风场和轮迹，测试 3 个时段与 101 个湿度值，增加 F3 后的 U 键和 12 个取景点。
- 15.9 至 16.0 扩展到适合的路段。按 144 米分区显示草地，保留近景细分与弯道几何预算。复核护墙、5 帧草叶响应以及 0.30 米/秒的低速轮迹。
- 分支已在本机审查。草地 `a3142ce`、树木 `8675d0d`、地形 `5613ba9`。构建版本 `d576345`。草叶响应只作用于玩家赛车，外场景观仍有程序化生成的部分。

## 15.0 · 上海主直道 200 米和三款赛车

[Windows 发行](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v15.0.0) · [实机与性能记录](Docs/v15.0.md) · [三车 Blender 影棚](Docs/CarStudio.md)

- [x] 14.1　建立计时线前后各 100 米的驾驶输入回放、15 个对照机位和独立计时。摄影模式增加 K 键。
- [x] 14.2　接入湿度、太阳方向与大气散射变化，独立处理驾驶视角的高光和暗部。
- [x] 14.3 至 14.4　先完成 RB20 连续单体壳、Halo 底座、曲面展开及实心侧箱字标。
- [x] 14.5　路面微法线、颜色、反光和雨滴共用局部水膜。胎面保持原顶点数，收紧接地长度测试门槛。
- [x] 14.6 至 14.8　29 和 30 号车库、中央 15 跨、近排人物和二号弯树冠在 Windows 样板中审查。
- [x] 14.9　把座舱曲面和涂装方法推广至 W15 和 SF-24。其他 16 跨和外围 38 处观众席增加轻量构件，树冠按区域分级。复查并修复袖口穿出、备胎轮盖缺失和部分人物超出几何预算。
- [x] 15.0　从磁盘重新核验三份影棚，执行 68 个 C++ 测试、UE 自动化检查、Windows 打包、九次直道和三场六车三圈回放。

**尚存差距**　机械尺寸以拟合为主。两间车库和主看台中央区域细节最高，外围建筑、对手车辆、远处观众和林带采用简化表示。下一轮应优先核对真实地点的匹配照片，改善人物皮肤、树冠边缘和车载视角帧时间。

## 14.0 · 主直道、车身与轮胎动态形变

[Windows 发行](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v14.0.0) · [实机测量](Docs/v14.0.md) · [三车 Blender 影棚](Docs/CarStudio.md)

- [x] 13.1 至 13.3　重做三车入口、导流片、镜架和悬挂接头，区分清漆、斜纹碳布及合金高光。
- [x] 13.4 至 13.5　四轮在静载、制动、回弹和高速下改变接地长度及剪切，三车统一使用 240 Hz 轮胎求解。
- [x] 13.6 至 13.8　发车灯架净空、维修墙雨棚、弧形领奖台、三档日光与近地雾、看台人物和树冠风场。
- [x] 13.9 至 14.0　键盘起油、踏板合并、后视镜分时和路面复用。完成静载与混输交叉审查。

64 个独立 C++ 测试程序全部通过。UE 固定步长与进站测试通过。打包版另行验证了键盘、静态与动态轮胎、8 种路况的 288 个采样、片头、电台、排位和正式发车。六车三圈重复三次，SF-24 均从 P6 到 P4，用时 517.775 秒，车辆接触次数为零。每场的五辆对手都与独立 C++ 回放吻合。

本机 1080p 跟车视角离屏测试，每个版本各跑三次，每次 7,782 帧。三次的 P50 中值从 v13.0 的 11.05 变为 v14.0 的 11.21 毫秒，P95 从 15.79 变为 13.88 毫秒，P99 从 16.63 变为 14.48 毫秒。新版的 23,346 个样本均未超过 33.33 毫秒。

## 13.0 · 胎肩受力与车身表面

[Windows 发行](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v13.0.0) · [实机网格与三轮计时](Docs/v13.0.md) · [驾驶手册](Docs/FirstDrive.md)

- 将接地长度、胎肩挠曲、气压和轮载接入同一套计算。键盘带刹转向随制动压力变化。F3 后第五次 J 是贴地机位。
- 修复清漆接线，分离碳纤维、金属与贴花的水膜响应。更新翼面、排气口、路肩磨损和高窗视差。
- 60 个 C++ 测试、UE 自动化、四组轮胎实机测量、八种路况、键盘与设置、三次六车三圈回放通过。
- 待改进项包括对手轮胎变形、非簧载质量、实测轮胎标定、实车几何来源和实体方向盘验证。

## 12.0 · 胎面、砂石与六车竞逐

[Windows 发行](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v12.0.0) · [驾驶手册](Docs/FirstDrive.md) · [逐车数据与实测](Docs/v12.0.md) · [11.0 接地系统](Docs/v11.0.md)

- 轮胎分区磨耗、砂床压实、飞石碰撞、Niagara 烟雾和护块火星已接入 Windows 版。五辆对手各自运行四轮模型。
- 55 个共享模拟测试程序通过。六车三圈打包回放与独立 C++ 仿真的五车里程和冲线记录一致。按 F3 再按 J 可复查接地细节。
- 待改进项包括长帧、方向盘硬件验证、烟雾尾流和砂石间的碰撞。1080p 离屏复测中有 16 帧超过 33.33 毫秒。

## 10.0 · 上赛起伏

[实机与验收](Docs/v10.0.md) · [高程和四轮接地](Docs/Profile100.html) · [同机位对照](Docs/Compare100.html) · [集成审查 #20](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/20) · [Windows 发行](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v10.0.0)

- 9.1 至 9.3 用公开位置趋势校核纵坡，基于 Copernicus 数字表面模型重建外场地形。[两份 Blender 工程](Art/World100) 保留地形、路面和主直道六组构件。
- 9.4 至 9.7 并行审查人物、植被和建筑。端墙与卷帘覆盖分别验收。9.8 至 9.9 改进干湿路面、四轮接地、键盘输入和环境光照。
- 10.0 通过 49 组共享验证、UE 自动化、91 张独立版截帧、32 个开场状态、键盘重启、六车三圈和 68 文件试装。1080p 耐久 P95 为 14.88 ms，峰值进程内存 2,645 MiB。编辑器全场截图受可提交内存限制。
- 仍需测绘点云及实测纵横断面、可标定的轮胎数据、近景人物与远景植被细化。保留硬件方向盘和车手实测待办。

## 9.0 · 安亭赛场

[实机与验收](Docs/v9.0.md) · [卫星对照](Docs/Site90.html) · [九组同机位对照](Docs/Compare90.html) · [集成审查 #19](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/19) · [Windows 发行](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v9.0.0)

| 阶段 | 实现 | 审查要点 |
|---|---|---|
| 8.1 | 卫星图和赛道平面配准 | 73 个控制点、许可和来源 |
| 8.2–8.3 | 近景观众、维修组 | 面部和手势、袖口闭合、关节及换胎动作 |
| 8.4 | 分层植被和树根贴地 | 28,800 个高度探针及 9,385 簇路侧草 |
| 8.5 | Blender 双塔和连廊 | 椭圆截面、64 个分段与梁底净空 |
| 8.6 | 安亭场区模型 | 19 组水岸、20 个停车区、入口和训练场 |
| 8.7 | 地形和绿化避让 | 2,107 条场地记录，实机保留 1,218 株行道树 |
| 8.8 | 路面、铺装和光照 | 干湿骨料、封层接缝、云影和黄昏 |
| 8.9 | F10 八个机位 | 九次循环回到赛车，实机复拍 |
| 9.0 | 修复岸线和树冠，发行验收 | 46 组独立测试，87 张截帧，Win64 试装和三圈耐久 |

下一轮优先校准高程与看台尺寸，补入口人流、不同树种和近景衣料，压低新树冠造成的透明材质开销。沿用原赛道与驾驶参数，外围暂作景观。

## 8.0 · 赛道内外

[实机画面与验收](Docs/v8.0.md) · [九组同机位对照](Docs/Compare80.html) · [集成审查 #18](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/18) · [发行包](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v8.0.0) · [驾驶手册](Docs/FirstDrive.md)

| 阶段 | 已集成工作 | 复核依据 |
|---|---|---|
| 7.1–7.2 | 沥青、混凝土、玻璃和连续防护网 | 6,842 块网片、干湿机位 |
| 7.3 | 草坡、路肩与树冠 | 17,650 簇草，低机位复拍后修正草片形状 |
| 7.4 | 换胎组与前排观众 | 76 帧姿态、进站实机画面 |
| 7.5 | 看台、连廊与维修楼 | 18 处顶棚开孔、14 间开放维修间、42 樘卷帘 |
| 7.6 | 嘉定外围建筑 | 208 块地块，预留树带和街巷 |
| 7.7–7.8 | 救援平台、监控杆与日照 | 逐顶点检查对全赛道的净空，复查日照与阴影 |
| 7.9–8.0 | F8 摄影、地形接缝与实机复核 | 检查轮胎整圆和地面接触、坡地距赛道中心线的最小距离 |

仍需现场测绘和有权使用的照片或扫描件来校准建筑尺寸、救援点位置、人物服装和树种。下一轮以同机位实景照片为参照，优先处理赛道内部的水系、服务路和建筑群间的空地。

## 7.0.1 · 沉浸视野

[实机画面与验收](Docs/Immersive.md) · [集成审查 #17](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/17) · [发行包](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v7.0.1) · [驾驶手册](Docs/FirstDrive.md)

选定的 B 版界面通过车库、驾驶、暂停设置三个工作分支接入 UE。集成分支负责圈速差、停车策略、换胎和操作。复核后修正自动驻车期间的制动显示、实时超速告警及放行后误弹的选胎菜单。

## 7.0.0 · 轮胎接地、Blender 车身与主直道

[验收记录](Docs/v7.0.md) · [集成审查 #16](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/16) · [发行包](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v7.0.0) · [新旧实机](Docs/Compare70.html) · [轮胎试验台](Docs/TyreLab.html) · [三车影棚](Docs/CarStudio.md) · [场馆结构](Docs/Venue70.md)

车辆、物理、建筑三个工作分支逐次并入集成分支。操作界面在单独的设计评审中比较两套交互稿，游戏继续使用既有菜单。

## 6.0.0 · 车身、看台与底盘

[实机图与验收](Docs/v6.0.md) · [集成审查 #15](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/15) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v6.0.0) · [实机对照](Docs/Compare60.html) · [车型对照](Docs/Scale.html) · [底盘回放](Docs/PlatformLab.html)

| 分支 | 审查范围 | 复核 |
|---|---|---|
| `feature/v60-cars` | RB20 侧箱和图案，推广到 W15 和 SF-24 | 翼尖包络、贴花投影、百叶定位及三车近景 |
| `feature/v60-grandstand` | 主看台、后场幕墙、楼梯和荷叶顶棚 | 64 处门厅、24 对顶棚连接和关键净空 |
| `feature/v60-physics` | 三车车身动态和气动，湿地制动，回放 | 零侧倾力矩、镜像、跨帧率、全圈和换胎 |
| `feature/v60-integration` | 路面、光照材质、人物与植物，整合和发行 | 路面三角采样、39 组测试、68 个 UE 镜头，独立包回归 |

[车辆尺寸与参考](Docs/CarStudy.md) · [建筑资料与偏差](Docs/Tribune.md) · [底盘假设](Docs/Platform.md)

## 5.0.0 · 三车与上赛精修

[车辆、场景和驾驶验收](Docs/v5.0.md) · [集成审查 #14](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/14) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v5.0.0) · [三车同机位](Docs/Scale.html) · [转向数据](Docs/DriveLab.html) · [车库对照](Docs/FirstLight.html)

| 阶段 | 并行分支 | 审查内容 |
|---|---|---|
| 4.1 | opening/integration | 从已发行的 4.1 和主分支 7ccadce 继续，保留原片头及驾驶入口 |
| 4.2 | feature/v50-physics、v5/crew | 快速反打、胎体响应、四名技师与保温毯 |
| 4.3 | feature/v50-wheel、v5/cars | RB20 进气、前翼、轮端、轮胎和卡钳样板 |
| 4.4 | feature/v50-road、v5/venue | 主看台与维修楼、发车框、胎印和障碍物净空 |
| 4.5 | feature/v50-delivery | 干湿涂层、材质切线、胎面、日光、阴影和草地 |
| 4.6 | feature/v50-wheel、v5/cars | 复核 RB20 后推广至 W15 与 SF-24，各自调整翼片、风道和轮盖 |
| 4.7 | feature/v50-road、v5/venue | 全圈排水、路肩接缝、护栏零件、开翼标牌和分层树冠 |
| 4.8 | v5/driver、v5/sound、feature/v50-delivery | 分步入舱、车轮接触与引擎回声、F5 轮端观察、遥测扩展 |
| 4.9 | feature/v50-physics、v5/integration | 后轴限滑、360 组转向、54 组设备交接、三车与五个开场分支联调 |
| 5.0 | feature/v50-delivery | 集成所有分支，复核 Windows 和 Linux 测试、UE、安装程序、三圈及两档分辨率 |

构建源为 `93aeebd`。从该版本到合并提交仅有说明、图片及验收记录变化。项目仍需真实高程、三车独立尺寸、轮胎及悬架实测、更多现场材质和实车对比。

## 4.1.0 · 晨印与切线

[开发分支与实机检查](Docs/v4.1.md) · [集成审查 #13](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/13) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v4.1.0)

| 并行分支 | 工作范围 |
|---|---|
| opening/film | A、B 字标、镜头、车库和电台交互 |
| opening/crew | 四名技师、双手抓取、保温毯变形 |
| opening/stage | 座舱开口、约束带、车手支撑、工位灯和清晨 |
| opening/sound | 立体声、机械声、环境与电台衔接 |
| opening/integration | 分支复核、编译、实机反馈、Windows 构建 |

## 4.0.0 · 上赛与四轮动力学

[集成审查 #12](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/12) · [实机与性能验收](Docs/v4.0.md) · [三车对照页](Docs/Scale.html) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v4.0.0)

以 3.0.0 的 `8e394e2` 为基线。v3.1 至 v3.9 为开发里程碑，由 4.0.0 统一交付。构建提交 `d9256b4`。

| 版本 | 分支 | 完成与复核 |
|---|---|---|
| 3.1、3.9 | feature/v40-handling | 键盘制动按抓地调压，四轮接地、纵坡与防倾杆，干湿刹停和单侧驶离路面回放 |
| 3.2、3.3 | feature/v40-cars | 三款机罩、头盔和轮组曲面，前后翼与轮组净空采样 |
| 3.4、3.7 | feature/v40-shanghai | 水上会所、廊桥、维修墙与看台，整合后 120,500 处净空采样 |
| 3.5、3.6、3.8 | feature/v40-integration | 叶片与草丛、日照和材质、头盔及近墙反射声 |
| 4.0 | feature/v40-integration | 后轮模型与接地对齐，仪表和湖岸修正，F4 建筑摄影，三车同机位对照，24 组本地测试、44 张 UE 画面、独立版试装和六车三圈 |

后续需验证实测车身与路床数据、方向盘力感、并排行驶时车距和近景角色表现。1080p 离屏三圈 P95 从 8.95 ms 变为 9.92 ms，进程峰值物理内存增加 112 MiB。

## 3.0.0 · 驾驶与光影

[集成审查 #11](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/11) · [实机图与操控实测](Docs/v3.0.md) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v3.0.0)

v2.1 至 v2.9 为开发里程碑，由 v3.0.0 统一交付。三条分支以 v2.0.0 的 `de5afd3` 为基线。

| 阶段 | 分支和内容 | 复核 |
|---|---|---|
| 2.1–2.2 | `feature/v30-handling`，按键时长、反打卸角、胎面跨路肩 | [键盘与外设](Docs/Handling.md)，三车共 81 组前后对照 |
| 2.3–2.4 | `feature/v30-cars`，鼻锥、侧箱、翼面、Halo、轮圈和手套 | [断面和部件检查](Docs/CarStudy.md)，白模与三辆车同机位 |
| 2.5–2.6 | `feature/v30-shanghai`，看台、车库、排水、防护、树群 | [场景参考](Docs/VenueStudy.md)，41,320 个净空采样点 |
| 2.7–2.8 | `feature/v30-integration`，材质、三时段、双镜、三档响应和遥测 | 35 张 UE 画面及 42 列 CSV |
| 2.9–3.0 | 摄影、复审修改、打包与验收 | 复核发车格白线、手部姿态、维修开间和树梢，测试独立版按键与保存 |

后续需要实车多角度标定资料、场地高程与路面扫描、车队遥测、实体方向盘和真人驾驶反馈。近景植被、观众与驾驶员动画继续细化。

## 2.0.0 · 上海比赛周末

[集成审查 #10](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/10) · [实机画面、分段时间与长测](Docs/v2.0.md) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v2.0.0)

1.2 至 1.5 为开发里程碑，由 2.0.0 统一交付。分支从 1.1.0 主线并行开发。

| 节点 | 分支或提交 | 交付内容及验收重点 |
|---|---|---|
| 1.2 | feature/v20-cars · bdd6512 | 三车侧箱、进气道、制动盘和卡钳，白模恢复，活动尾翼开闭 |
| 1.3 | feature/v20-shanghai · 2896285 | 上海站桁架、裁判站、护网、看台与植被，净空、连续地形和实机画面复核 |
| 1.4 | feature/v20-handling · 2a5e3dc | 四轮独立轮速、带刹转向、底板接触、五胎种、湿地制动和换胎 |
| 1.5 | feature/v20-integration · ca85757 | 三套声线、对手方位、墙面反射、湿地与电台混音检查 |
| 2.0 | feature/v20-integration · 38722a5 | 中文比赛界面、驾驶设置、39 列遥测。交叉审查修复路面黑块、后视镜遮挡、围墙字向、发车提示与设置保留问题 |

## 1.1.0 · 三车与上赛道

[集成审查 #9](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/pull/9) · [实机画面、三段圈速与验收范围](Docs/v1.1.md) · [发行版](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/releases/tag/v1.1.0)

| 分支 | 实际交付 | 验收 |
|---|---|---|
| feature/v11-cars | RB20、W15、SF-24 参考车型，独立的车鼻、翼型、风道、侧箱和轮组 | 前翼与侧箱几何检查、三车同机位、白模、两车一队 |
| feature/v11-shanghai | 双廊桥、悬挑主棚、维修楼、控制塔和后直道 26 个莲叶顶 | 主直道座舱与远景、T14 来车方向、建筑基座和地面衔接 |
| feature/v11-handling | 分设备输入、转向和回正、渐进滑移、三套调校 | 高低速反打与刹停、三车有效圈、排位和三圈比赛 |
| feature/v11-integration | 新路面和光照、手臂和前轮随动、六车同场、动态视角、可选力反馈 | 修正踏板接管、暂停残余力矩、分帧雨量、起步白框及极限转角手臂。16 组核心测试、21 个 UE 画面检查 |

## 第一阶段 · 可驾驶原型

| 工作 | 代码分支 | 验收依据 |
|---|---|---|
| 赛道与分段 | feature/circuit · feature/session | 5,451 米闭环，16 个弯位，1,430 和 2,999 米分段线。16,353 次投影往返验证 |
| 动力学 | feature/vehicle · feature/integration | 固定 240 Hz，四轮纵横向受力，载荷变化和空气动力。30 / 60 / 120 Hz 输入重放结果一致 |
| 试车与场景 | feature/showcar · feature/scenery · feature/preview | 三套调校共用一个原创车身。键盘、鼠标、中文界面、驾驶舱和跟车实机观察 |
| 音效 | feature/sound | 引擎随转速和负荷合成，滑移、风噪、换挡和无线电。英语语音由本地 SAPI 生成 |
| 护墙与回正 | feature/containment · feature/recovery · feature/walls | 擦碰、撞墙、出站口、维修中回正及车位前重置。画面和碰撞共用墙段坐标 |
| 完整驾驶验证 | feature/lap-qa | 三套调校用油门、方向和刹车控制完成有效圈，不直接写入位置 |
| UE 接入 | feature/unreal | ShanghaiEditor 已编译，UE 内部测试及五个机位的离屏实跑通过。详细步骤见 [UE 运行说明](Docs/Unreal.md) |
| UE 车辆和场景 | feature/ue-car · feature/ue-scenery · feature/visual-pass | 曲面车身、尾翼、悬架、驾驶舱、主看台、跨赛道桥和维修楼。已复核发车、座舱、进站及服务画面 |

### Windows 原生验证记录

- 八组独立测试通过，涵盖赛道、车辆、会话、驾驶整合、完整圈、护墙、回正和声音。试车程序的车库、发车、座舱、停车位、后直道、暂停和出口可从解压目录离屏出图。
- 恒定输入测试中，64 m/s 起步制动，干地停车距离 78.71 米，低抓地 157.85 米。维修练习停在 5,349.88 米，横向偏移 14.00 米，完成一次换胎。
- 保守的测试驾驶器跑出 153.973、154.017、153.975 秒。这个指标用来发现动力学和计时回归，不能用作实车单圈预测。
- 人工输入检查包含选车、点击开始、按 Enter 发车和 W 加速。离屏截图中的帧率含逐帧写 PNG 的时间。正式性能评估需单独采集实际驾驶时的帧时间。

### UE 5.9.0 验证记录

- Visual Studio 2022 工具链 14.44.35230、Windows SDK 10.0.26100.0 和 .NET Framework SDK 4.8。ShanghaiEditor Win64 Development 完成编译链接。
- 引擎自动化测试 Shanghai.Simulation.FixedStepAndPit 成功，0 个错误、0 个警告。测试覆盖帧率独立性、软胎更换和限速。
- 独立游戏进程使用 UE 渲染器输出 1280 × 720 画面。测试从车库切换到红车起步，再切换银车练习，选硬胎，在 5,350.48 米处完成一次换胎且未超速。使用 1/30 秒的固定输入帧，停车位置与逐物理步制动测试略有不同。
- 离屏验证关闭了实际音频输出。声音合成和本地语音数据通过独立测试。引擎首次启动会产生第三方插件和 Windows 性能计数告警，未影响本轮测试结果。

## v0.2 · 车身及仪表

| 分支 | 审查与验证 |
|---|---|
| feature/v02-car | 三款原创建模，校验进气、轮胎包络、翼面与 1,212 个前翼截面。共用动力学轴距与轮距 |
| feature/v02-cockpit | 旋转方向盘、车速、挡位、15 级换挡灯、进站和限速指示。在车手视角检查读数与遮挡 |
| feature/v02-integration | 白模和涂装查看，环绕与升降。九组 C++ 测试、UE 编译与自动化、八张独立游戏模式截图和硬胎服务 |

车库和仪表见 [UE 运行说明](Docs/Unreal.md)。白模按三套自拟的设计参数生成。尚未完成指定年份的车队车型校准，旋钮和拨片暂时只有外观。

## v0.3 · 估算路面、四轮反馈及环境

| 分支 | 审查与验证 |
|---|---|
| feature/v03-surface | 赛道断面、路肩、轮迹、护栏、外侧看台和距离牌。弯道最小采样间隔 1 米 |
| feature/v03-landscape | 程序化树群和灌木。单独几何检查生成 564 棵树和 282 丛灌木，T11 重新取景检查 |
| feature/v03-integration | 4 个轮胎单独取样。统一路宽、铺装边界、姿态与摩擦，混合车速相关的路肩和松散地表声音 |

- 十组共享测试通过。中心线 54,510 个采样点验证 7.40 米起伏和 −8% 至 +3% 的坡度范围。来源和估算项详见 [赛道说明](Docs/Circuit.md)。
- 同一辆车以 40 m/s 起步，在恒定 +3% 坡面、水平面、−8% 坡面依次制动 38.87、39.44、41.15 米。三台车在新路面分别完成 153.855、153.892、153.857 秒的自动驾驶测试圈，仅作回归参考。
- UE 5.9.0 编辑器目标构建、Shanghai.Simulation.FixedStepAndPit 和 14 个 1280 × 720 画面检查通过。维修演练停在 5,350.48 米，更换一次硬胎，未超速。T13 定点检查右倾 3.15°，检测到右轮压路肩。
- 静音混音器验证使用 48 kHz 双声道输出设备。另用同一合成器导出 9 秒地表声音对比。尚未完成人耳监听及实车录音校准。

## v0.4 至 v1.0 · 上海站比赛周末

| 阶段 | 可检查的交付物 | 限制 |
|---|---|---|
| v0.4 | M_Surface、M_Coachwork、M_RearView 和材质生成脚本，左右后视镜实时显示同一后置相机的不同区域 | 镜面视差为近似，雨水和车漆使用程序化材质 |
| v0.5 | 悬挂弹簧与阻尼、四轮台账、刹车盘温度、胎压、湿度与底板高度 | 无整车腾空模型，未标定实车 |
| v0.6 | 莲叶看台、伸臂、车库门牌、观众、旗帜与五组起跑灯 | 观众为程序化远景，建筑未测绘 |
| v0.7 | 手套、手柄轴曲线与震动、可选 DirectInput 方向盘和踏板输入、试验性低增益回正 | 手套固定在握把，手柄和方向盘未连接实测 |
| v0.8 | 4 MJ 电池、120 kW ERS、DRS 估算开放区、10 名技师及换胎动画，H 导出 33 列 CSV | 未加入车队真实策略数据和自适应工程师对话 |
| v0.9 | 单圈排位、五名对手、灯灭发车、三圈正赛、干湿变化、虚拟安全车与完赛冻结 | 无实体安全车，非完整赛事规则 |
| v1.0 | Win64 Shipping 构建与独立运行脚本，离屏比赛验收，中文驾驶手册 | 限 Windows、DirectX 12、SM6 |

集成版本有 14 组 C++17 测试。开启雨天后，30 和 120 Hz 重放比对玩家进度、湿度、排名及五辆车的进度。模拟驾驶排位 172.980 秒，P4 发车，三圈用时 515.979 秒，P4 完赛。干地计时圈为 153.731、153.756 和 153.741 秒。以 64 m/s 制动，干地、潮湿及全湿分别为 80.6、95.0 和 121.4 米。以上数据仅用于回归。

### 2026-12-26 · Win64 独立版验收

1. UE 5.9.0 的 ShanghaiEditor 编译通过，Shanghai.Simulation.FixedStepAndPit 成功。17 个 1280 × 720 画面已生成，包含白模、座舱、进站、正赛和雨天。48 kHz 双声道以静音输出运行。银色赛车在 5,350.41 米完成一次硬胎服务，全程未触发维修区超速。T13 定点检查的路肩接触反馈为 0.398，车身右倾 3.68°。
2. 资产验证和 Cook 均为 0 错误、0 警告，Win64 Shipping 编译与 UAT 打包成功。九条无线电录音、三套材质、赛道许可已纳入发行流程。启动 QA 会先检查进站，再进入六车发车，打开降雨、虚拟安全车和遥测。三次均正常退出，每次通过 33 列 CSV 的结构与采样值检查。

| 本机运行方式 | 分辨率 | 帧间隔中位数 | 95 分位 | CSV 样本 |
|---|---|---|---|---|
| Shipping 内层程序，限制 4 核 | 1920 × 1080 | 6.71 ms | 7.87 ms | 9 |
| ZIP 解压后运行 Shanghai.exe，限制 4 核 | 1280 × 720 | 4.55 ms | 8.81 ms | 7 |
| E 盘中文路径运行 Shanghai.exe，不限制核心数 | 1920 × 1080 | 5.93 ms | 10.76 ms | 9 |

每次记录起步阶段 241 个离屏帧间隔。测试在比赛模拟时间 10.07 秒结束，路面湿度 12%，虚拟安全车还剩 12.40 秒。上文的排位和三圈完赛由共享模拟层测试覆盖。打包程序没有进行人工驾驶三圈的全程测试，短采样不用于推算持续帧率或其他硬件表现。

本机存档包 `Builds/Shanghai-1.0.0-Win64.zip` 共 366,775,282 字节，SHA256 为 `08D0F111D8920D1928A206DA9055EE336E97D1286989DF0A2D520ACF08D0E0BB`。校验值只适用于本次打包文件。独立程序和压缩包保留在本机。

## v1.0.1 · 序章与比赛整合

已将 [《第一圈》开场提案](Docs/Opening/README.md) 和概念图纳入仓库。整合版增加中文车库、车手入场、座舱通电、工程师应答、出站和计时任务，保留 1 至 5 号模式。开场自动验收覆盖从片头、无线电到起步、回车库和六车发车位的转换。14 组共享核心测试通过。

[版本索引与恢复](Docs/Releases.md) 收录游戏源码、历史 RC1、发行包和本地保留范围。独立开场试驾版仓库已转为私有，游戏主仓库公开。

## 后续验收

1. 用 UE 手动试驾验证转向、重置和无线电试听。真实手柄与方向盘分别测试死区、转向曲线及力反馈。
2. 使用有来源的测量数据校正上赛的高程、路宽、横坡和维修区。对比车载参考，优先完成发车直道、T1 至 T3 及 T14 重刹区。
3. 按 2024 年上海站实车参考继续校准三套车身及驾驶眼点。为品牌、涂装、扫描数据和音频建立来源及授权记录。
4. 用实车参考标定胎温、胎压、磨损和空气动力。补齐底板触地、悬挂运动学、轮速和雨胎。
5. 继续细化材质、光照、声场和场景。进行长时间 1080p 帧时间及显存采集，检查多车雨战与换胎负载。

## 审查约定

每个模块使用独立分支，提交时附验证。集成前检查差异、复现缺陷、重跑回归、核对画面与资产来源。由负责人合并，未验证项保留在看板中。GitHub Actions 仅对共享 C++ 代码负责，不能替代本机 UE 编译和实机验收。

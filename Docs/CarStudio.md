# 车身曲面与离线影棚

当前三份整车文件各有 75 个车模网格、36 个车模材质、4 盏灯和 6 个检查机位。打开后用左右方向键切到第 1 至 6 帧，依次看整车、侧面、侧箱入口、右前轮接地、座舱和尾部。按小键盘 0 离开相机视图。本文图片保留 v15 的 Blender Cycles 离线渲染作为历史对照，旧版游戏画面见 [Win64 实测](v15.0.md)。

[三车前翼模具](../Art/Cars/FrontWing.blend)包含各自的四片半翼和圆肩端板。Blender 的局部坐标使用米，画面中的镜像和三车分隔只用于展示。允许调整网格点及面材质槽，保留拓扑与顶点顺序。运行下文的 Bake 导出，再运行 Check 校对。UE 载入已烘焙的游戏坐标、翼面法线与分色。翼面按实际弦长和展向距离生成 UV，对手沿用简化几何。三个前翼右半侧共 13,440 个翼面四边形和 2,304 个端板四边形，按站位采样的最小垂直槽隙为 3.47 mm。此处只验证几何。

在仓库根目录执行 `./Tools/Blender/Build.ps1 -Task Quick -Cars RB20 -Angle Wing -Blender 'D:\Blender\blender.exe'` 可近看前翼。由实际游戏装配导出的 静载审模工程三角形计数为 [RB20](../Art/Cars/RB20.blend) 331,804、[W15](../Art/Cars/W15.blend) 316,705 和 [SF24](../Art/Cars/SF24.blend) 317,384。

## 45.1 的 RB20 侧箱与底板

[模型对应代码](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/commit/4a71e61db532bcf5b7a7db5ef965e0a3a6ee2d15)将 RB20 的上檐并入横口回折面。左右竖口、散热片和两档细节共用 [ShanghaiPodEdges.inl](../Source/Shanghai/Private/ShanghaiPodEdges.inl) 的生成函数。底板翼由 [BlueFloorEdge](../Source/Shanghai/Private/ShanghaiCoachTrim.inl) 沿外侧导流墙和底板安装，红线与碳纤维共用网格。W15、SF-24 仍采用各自的下唇。检查时使用整车第 3 帧和 [Win64 机位对照](v45.1.md)。下方 v15 整车图仅供历史对照。

## v15 历史测量

主驾驶车从鼻锥到座舱肩线用连续横截面连接。RB20、W15 和 SF-24 各用一套开口宽度、扶边和分色。部分漆面和碳纤维按实际面板弦长展开，导出的 `Panel metres` 是以米为单位的局部 UV 图层。原侧投影层仍在。对手使用简化车体。

| 车身 | 含展开坐标的分件 | 曲面四边形 | 写入的三角面角 |
| --- | ---: | ---: | ---: |
| RB20 | 5 | 24,736 | 148,416 |
| W15 | 4 | 20,896 | 125,376 |
| SF-24 | 5 | 20,896 | 125,376 |

生成时 `Showroom.cpp` 在每份 `.mesh` 旁写出同名 `.paneluv`。两者必须来自同一次记录。静态工程保存后已包含 UV，无需另附这些文件。上述计数用于确认数据传递完整，实车尺寸仍待标定。

三辆车都使用 22 psi 的静载轮胎。记录器把每个车轮的原点放到车轴，并检查十二个轮位的接地高度。Blender 文件便于检查几何，动态胎体、雨膜和后视镜视频由 UE 程序驱动。

![RB20 的 Cycles 实渲](../Art/Cars/RB20.png)

| 车身 | 当前 Blender 分件现场 | v15 Cycles 输出 | 静态影棚三角形 | 侧箱相对原控制面的最大位移，近景 / 远景 |
| --- | --- | --- | ---: | ---: |
| RB20 | [打开现场](../Art/Cars/RB20.blend) | [1920 × 1080](../Art/Cars/RB20.png) | 301,164 | 31.71 / 31.41 mm |
| W15 | [打开现场](../Art/Cars/W15.blend) | [1920 × 1080](../Art/Cars/W15.png) | 296,557 | 20.40 / 20.13 mm |
| SF-24 | [打开现场](../Art/Cars/SF24.blend) | [1920 × 1080](../Art/Cars/SF24.png) | 289,928 | 27.42 / 27.42 mm |

三车延续项目现有比例与原创形体。表格中的位移用于核对曲面修改是否进入游戏，不能用来推断实车测量精度。尚未依据车队 CAD、扫描数据或漆面测量做校准。

## 美术编辑

打开 [Coachwork.blend](../Art/Cars/Coachwork.blend)。三套模具沿 Y 轴分开展示。每套包含单侧网格和一条贝塞尔曲线。单位为米，X 向前，Blender 的 Y 与游戏坐标反向。

- 选择 `mould`，在形态键中分别修改肩线、上表面凹槽和底部收腰。外侧共 49 个纵向站位，每圈 80 点。连续 UV 沿侧箱内侧开缝。平滑修改器只作用于可编辑环的 Y 和 Z。保留末级镜像、环序、固定 X 位置、前 11 圈和进气口末圈。
- 选择 `transfer`，从侧面调整 7 个控制点及其手柄。X、Z 决定条纹底边，控制点半径数值以毫米指定宽度。曲线求值后产生 37 个采样点。实际饰带和字标由游戏贴合各自细分等级的三角形。
- 三个材质槽按主漆、主饰条、辅色排列。可调整 Principled BSDF 的线性底色、粗糙度和金属度常量。导出同步这九组参数，游戏继续使用自己的涂层着色器。Blender 中的节点连线、微表面纹理和灯位只用于影棚检查。
- 退出 Blender 前保存模具。完整车身现场用于检查拼装效果，修改分件现场不会逆向覆盖游戏结构。

## 在仓库根目录复核

工具使用 Windows、Visual Studio C++17、Python 3 和 Blender 5.2。若 Blender 已在 PATH 中，可省略程序路径。Windows 的 Python 3.13 在平台查询时可能等待 WMI 服务，遇到这种情况给命令加上 `-NoWmi`，仅让这次 Blender 子进程使用 Python 平台检测的备用路径。

```powershell
# 读取已保存的模具，逐字节核对生成头文件，并编译运行四项几何测试
./Tools/Blender/Build.ps1 -Task Check -Blender 'D:\Blender\blender.exe'

# 编辑模具后更新游戏数据，并重新运行测试
./Tools/Blender/Build.ps1 -Task Bake -Blender 'D:\Blender\blender.exe'

# 快速检查单车座舱或侧箱。结果在 .local/v70 下
./Tools/Blender/Build.ps1 -Task Quick -Cars RB20 -Angle Cockpit -Blender 'D:\Blender\blender.exe'
./Tools/Blender/Build.ps1 -Task Quick -Cars W15 -Angle Flank -Blender 'D:\Blender\blender.exe'

# 重新录制实际游戏几何，覆盖三辆车的分件现场和正式 PNG
./Tools/Blender/Build.ps1 -Task Render -Blender 'D:\Blender\blender.exe'
```

`Generate` 会从初始造型参数重建并覆盖 `Coachwork.blend`，同时覆盖手工修改。通常编辑后使用 `Bake` 即可。更新 [StudioSurface.h](../Source/Shanghai/Sim/StudioSurface.h) 后需要重新编译游戏。

## 数据如何进入游戏

1. `Cage.cpp` 从 `PodLoft::cageVertex` 导出未校形的基面，防止多次烘焙叠加偏移。`Coachwork.py` 读取 Blender 依赖图的实际顶点，将可变环的两个坐标偏移量化为 0.01 mm 单位的有符号短整数。三个车型合计 35,520 字节的偏移表。
2. `PodLoft::vertex` 叠加偏移，近景使用所有站位，远景每隔一个站位与一个环点采样。游戏重算两侧法线，并用相同的顶点确定百叶、胸线和字标位置。玩家车的回折入口在细分轮廓上生成多环曲面，对手车使用简化唇口。
3. `ShanghaiCar.inl` 将模具色样传给车壳、辅色、活动尾翼和头盔装饰。外部视角的头枕、肩带和护具跟随车手显示规则，胎侧字样沿用可随胶料改变颜色的轮胎材质。
4. `Sections.py` 只在本地临时目录摘录游戏建模函数和网格方法。`Showroom.cpp` 提供独立记录器，运行同一套高精度车身生成代码，记录原始三角形、法线、材质参数及静态部件变换。`Studio.py` 读回分件。完整影棚由 `ReviewStudio.py` 设置机位、局部轮轴、棚灯、材质和中文分组，并用 Cycles 16 次采样和降噪渲染。影棚含轮胎、制动器、尾翼液压杆、后视镜和分色头盔，省略单独驱动的方向盘、动态手臂以及赛道环境。影棚三角形数量不代表 UE 帧开销。

验证覆盖三个车型、两侧与两档细分。最终记录包含 67,389 个贴花三角形、11,760 个侧箱采样点、35,520 次轮胎间隙采样。已有抽样下后侧箱和前翼最小间隙分别为 14.57 mm 和 20.72 mm。实车匹配仍需要独立的标定数据。

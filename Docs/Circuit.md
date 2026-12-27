# 上海国际赛车场 · 中心线及路面

`shsim::Circuit` 供路面网格、驾驶投影和小地图共用。构造时预计算曲线，运行时复用实例。坐标以米为单位，计时控制线中央为 (0, 0)，+X 沿发车直道前行，+Y 向右，航向角单位为弧度，右转为正。这里的计时控制线与发车格起点是不同概念。

## 来源与限制

- [Tomislav Bacinger 的 cn-2004.geojson](https://github.com/bacinger/f1-circuits/blob/master/circuits/cn-2004.geojson)，Git blob `3fc93a4816096df2641db168783128b588b13f1c`。原始经纬度按行车顺序保存至 [ShanghaiCoordinates.inl](../Source/Shanghai/Sim/ShanghaiCoordinates.inl)，去掉重复的闭合点，保留 140 个点。分发涉及此数据的程序时应附带 [MIT 许可声明](../ThirdParty/f1-circuits/LICENSE.md)。
- [FIA 2026 中国站赛道图第 2 页](https://www.fia.com/system/files/decision-document/2026_chinese_grand_prix_-_competition_notes_-_circuit_map_pit_lane_drawing_emergency_exits_map_battery_containment_area_and_red_zone.pdf#page=2) 给出中心线总长 5,451 米，首段终点在 T6 前 150 米，第二段终点在 T11 前 145 米。对应从计时线起算的里程 1,430 和 2,999 米。
- 经纬度源是公开的简化轮廓。按两处计时点与相应弯位相对关系，将数据首点约定在计时线下游 385 米。起点、弯心和路线形状均为估计。5,451 米是计时采用的平面里程，垂直位移不重新分配分段线。

## 路面如何建立

- [F1 公布的赛道高低差](https://www.formula1.com/en/latest/article/highs-and-lows-which-f1-track-has-the-most-elevation-changes-.7I9JEcBw3R2AqXbnJ6hyvc) 给出 7.4 米，最高处在 T2，最低处在后直道。10.0 按 [OpenF1 位置趋势](https://openf1.org/docs/#location) 重新拟合。计时线高程为零，750 米处取 +7.05 米，4,280 米处取 −0.35 米。T2 弯位提示仍在 790 米。具体控制点均为估算，详见 [全圈断面](Profile100.html) 和 [来源及误差](v10.0.md)。
- [FIA 2026 中国站资料，第 12 页](https://www.fia.com/sites/default/files/media_kit-formula_1_heineken_chinese_grand_prix_2026.pdf#page=12) 列出最大上坡 3%、最大下坡 8%。让平滑三次曲线的中心线斜率达到这两个极值，具体坡段位置仍需实测。坡度百分比表示高度变化量除以水平距离。
- [Surface.h](../Source/Shanghai/Sim/Surface.h) 还包括估算的路宽、横坡、路肩区段和缓冲区。路宽在 14–16.4 米变化，T13 右低左高。白线外 1.10 米为铺装边带，红白路肩最高 4 厘米。发车及维修段保持平整。均未采用激光扫描，不应视为实测断面。
- [Contact.h](../Source/Shanghai/Sim/Contact.h) 对四个轮胎接地点分别投影。车身高度、俯仰、侧倾与轮胎行程来自四点拟合，重力采用扣除凸起路肩后的路面坡度。铺装边带、路肩、彩色缓冲区、草地和砂石使用不同的抓地或滚阻系数，数值均待实车校准。10.0 在各接地点按横坡、纵坡、局部起伏、铺装和胎迹分别估计水膜，并对弯外橡胶颗粒单独降抓地。轮胎的速度修正、表面热状态和键盘制动参考同一组局部值。
- [ShanghaiSurface.inl](../Source/Shanghai/Private/ShanghaiSurface.inl) 以 3 米为基本间距，紧弯改为 1 米，路肩横断面最多分成四段。护墙、进站铺装边界和缓冲区尽量与模拟共用定义。车辆中心越过当地路宽的一半会判无效圈，这一简化规则与真实比赛的四轮判罚有差异。

## 使用与算法

- `at(s)` 可输入负数或多圈累计距离，输出 x、y、yaw 和归一化里程 station。右偏 d 米的坐标为 `x - d*sin(yaw), y + d*cos(yaw)`，高度由 `surfaceAt(station,d).z` 给出。航向过 ±π 时应用角度差归一化。
- `project(x,y)` 返回最近的中心线里程 s（0 含，5451 不含）和有符号横向偏移 offset。离开赛道较远后可能靠近非连续赛段，计时系统应另查赛段顺序、跳跃距离及过线方向。只对车辆查询投影，路面顶点直接使用 `at`。
- 局部等距圆柱投影参考纬度 31.34°。闭环向心 Catmull–Rom 样条加密，经等距重采样和两次循环 13 点均值消除尖峰，再归一化长度与方向。每隔 3 米烘焙一个节点，节点间采用连续切线三次曲线。投影先找最近节点，再在相邻两段上迭代求最近点。

## 弯位参考

`Circuit::TurnS` 按弯号列出以下近似值供标牌定位。计时应使用独立的分段里程。

| 弯号 | 里程（米） | 方向 | 弯号 | 里程（米） | 方向 |
|---|---:|---|---|---:|---|
| T1 | 550 | 右 | T9 | 2547 | 左 |
| T2 | 790 | 右 | T10 | 2655 | 左 |
| T3 | 902 | 左 | T11 | 3141 | 左 |
| T4 | 1010 | 左 | T12 | 3216 | 右 |
| T5 | 1346 | 右 | T13 | 3438 | 右 |
| T6 | 1580 | 右 | T14 | 4796 | 右 |
| T7 | 2023 | 左 | T15 | 4874 | 右 |
| T8 | 2354 | 右 | T16 | 5163 | 左 |

## 回归验证

[Tests/SurfaceTests.cpp](../Tests/SurfaceTests.cpp) 每 0.1 米检查中心线高程及斜率，覆盖起终点连续性、弯道横坡、倒车朝向、单侧路肩、砂石和草地、窄段判罚、出站铺装边界及恒定坡度制动。整圈回归使用 [Tests/LapTests.cpp](../Tests/LapTests.cpp)，三套调校均只使用模拟油门、制动和方向输入。

用 C++17 单独编译并运行 [Tests/CircuitTests.cpp](../Tests/CircuitTests.cpp)。逐 0.25 米检查全圈弧长和转向连续性，覆盖首尾闭合、顺时针方向、前后多圈、左右 7 米内的投影往返以及 T6、T11、T14 的转向方向和后直道长度。测试精度仅表示内部几何自洽程度。

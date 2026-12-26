# 上海国际赛车场 · 平面中心线

`shsim::Circuit` 供路面网格、驾驶投影和小地图共用。构造时预计算曲线，运行时复用实例。坐标以米为单位，计时控制线中央为 (0, 0)，+X 沿发车直道前行，+Y 向右，航向角单位为弧度，右转为正。这里的计时控制线与发车格起点是不同概念。

## 来源与限制

- [Tomislav Bacinger 的 cn-2004.geojson](https://github.com/bacinger/f1-circuits/blob/master/circuits/cn-2004.geojson)，Git blob `3fc93a4816096df2641db168783128b588b13f1c`。原始经纬度按行车顺序保存至 [ShanghaiCoordinates.inl](../Source/Shanghai/Sim/ShanghaiCoordinates.inl)，去掉重复的闭合点，保留 140 个点。分发涉及此数据的程序时应附带 [MIT 许可声明](../ThirdParty/f1-circuits/LICENSE.md)。
- [FIA 2026 中国站赛道图第 2 页](https://www.fia.com/system/files/decision-document/2026_chinese_grand_prix_-_competition_notes_-_circuit_map_pit_lane_drawing_emergency_exits_map_battery_containment_area_and_red_zone.pdf#page=2) 给出中心线总长 5,451 米，首段终点在 T6 前 150 米，第二段终点在 T11 前 145 米。对应从计时线起算的里程 1,430 和 2,999 米。
- 经纬度源是公开的简化轮廓。按两处计时点与相应弯位相对关系，将数据首点约定在计时线下游 385 米。起点、弯心和路线形状均为估计，暂未纳入海拔、横坡、真实路宽、维修通道和路肩测量。比赛版本仍需实测校准。

## 使用与算法

- `at(s)` 可输入负数或多圈累计距离，输出 x、y 和 yaw。右偏 d 米的坐标为 `x - d*sin(yaw), y + d*cos(yaw)`。航向过 ±π 时应用角度差归一化。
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

用 C++17 单独编译并运行 [Tests/CircuitTests.cpp](../Tests/CircuitTests.cpp)。逐 0.25 米检查全圈弧长和转向连续性，覆盖首尾闭合、顺时针方向、前后多圈、左右 7 米内的投影往返以及 T6、T11、T14 的转向方向和后直道长度。测试精度仅表示内部几何自洽程度。

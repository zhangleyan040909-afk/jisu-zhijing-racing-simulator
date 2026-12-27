# 主直道底盘遥测 · v6.0

[打开交互回放](PlatformLab.html)　[下载 786 行样本](Checks/v6.0/Platform.csv)　[查看采样代码](Checks/v6.0/Platform.cpp)　[对照渐进转向](DriveLab.html)

先选 **RB20、干地**。拖动图中的竖线可对准任意一帧。用阶段按钮定位，再用左右小箭头每次前进或后退 25 毫秒。切换车型或路面时会保留时间点。图表直接读取页面内嵌数据，离线可用。

| 时间 | 选择曲线 | 可观察到的现象 |
|---|---|---|
| 1.025 至 1.075 秒 | 路面起伏 | 计时线后约 72 米有一处缓坡状凹陷。左前轮先到谷底，约 50 毫秒后左后轮接近同一深度。 |
| 1.825 秒 | 俯仰与侧倾 | 从 D 切到 A 已过 75 毫秒，前轮中心角已向左 0.018°，车身仍向左倾 0.029°。轮胎和车身的响应有先后。 |
| 2.200 至 2.400 秒 | 前后轴载荷 | 制动前车速 235.06 km/h，前轴占四轮总载荷的 44.4%。按住 S 200 毫秒后车速降至 215.04 km/h，前轴占比升至 56.9%。 |

## 试车方法

在赛道里程 5390 米处以 198 km/h 开始全油门加速，经过约 61 米进入主直道计时线。过线后的第一个物理步记为 0 秒。三车使用中性干胎、渐进转向，分别在水膜参数 0 和 0.7 下重放同一组键盘指令。水膜参数没有长度单位。每次从相同初始速度起跑，计时线处的速度会因车型和抓地力而变化。

| 过线时间，秒 | 保持的按键 |
|---|---|
| 0 至 1.000 | W |
| 1.000 至 1.500 | 全松 |
| 1.500 至 1.750 | D |
| 1.750 至 2.000 | A |
| 2.000 至 2.200 | 全松 |
| 2.200 至 2.850 | S |
| 2.850 至 3.250 | 全松 |

每秒计算 240 步，每 6 步保存一帧，含起点共 131 帧。阶段切换帧先记录上一步的结果，再施加新按键。油门和制动列是调节后的 0 到 1 指令。里程和车速取步末，轮下起伏、下压力和轮荷取该步实际用于求解的值。轮位缩写 FL、FR、RL、RR 依次指左前、右前、左后、右后。转向向右为正，车身下沉、车头下倾、右侧下沉为正，路面高于平滑路基为正。

## 三辆车的区别

[车型设定](../Source/Shanghai/Sim/Drive.h) 中，RB20 的转向机响应较快，W15 的俯仰和侧倾惯量较大，SF-24 的弹簧较硬、下压力系数较高。两项气动数据来自[固定车身台架](../Tests/FloorResponseTests.cpp)，保持 60 m/s、离地 30 毫米、车身水平、尾翼关闭。末两列来自[独立刹停试验](../Tests/BrakeInputTests.cpp)，在后直道 3840 米处以 64 m/s 开始按住 S 至停稳。

| 车型 | 总下压力 N | 前部气动占比 | 干地停车距离 m | 水膜 0.7 停车距离 m |
|---|---:|---:|---:|---:|
| RB20 | 9187.50 | 43.2% | 83.47 | 118.52 |
| W15 | 8526.00 | 41.0% | 85.43 | 123.77 |
| SF-24 | 9996.00 | 42.5% | 81.71 | 114.65 |

按住 S 时，程序根据上一物理步的轮荷、胎况、水膜和每轴较低一侧的路面摩擦系数估算制动压力，保留 1.5% 余量，低速时逐渐解除上限。上述 6 次直线停车在车速高于 5 m/s 时，任一车轮严重锁死指标超过 0.8 的累计时间均为 0 秒。弯中卸载的内轮仍有可能锁死。手柄扳机和实体踏板保留全行程，深踩可锁死前轮。

[转向数据](Checks/v6.0/Steering.csv) 另有 360 组输入。RB20 干地 75 m/s 时，按 D 100 毫秒的前轮中心角峰值为 0.049676°，按 300 毫秒的峰值为 0.642821°。独立反打试验在按 D 300 毫秒后立即换 A，转向机在 70.833 毫秒时过零，偏航角速度在 150 毫秒时过零。[输入交接记录](Checks/v6.0/DriverChecks.txt) 覆盖 30 次换胎和 54 组混合输入。以上两项均用 [v5.0 转向采样器](Checks/v5.0/Steering.cpp) 和 [v5.0 交接采样器](Checks/v5.0/DriverChecks.cpp) 对本版物理核心重新编译测得。

## 模型与验证范围

- [车身解算](../Source/Shanghai/Sim/Vehicle.h) 使用统一的沉降、俯仰、侧倾和三项速度。重心前方为 x 正方向，右方为 y 正方向。小角度下，轮位悬架压缩量为 `heave + x × dive + y × lean + bump`。弹簧、缓冲块、压缩与回弹阻尼、防倾杆共同产生支承力和力矩。半隐式欧拉法推进车身姿态。四轮按非负支承反力分配法向重力、路面曲率引起的法向力和下压力之和。
- 地板在重心前 1.26 米、后 1.07 米各取左右两个压力样点，横向力臂 0.49 米。间隙低于 15 毫米时流动受限。左右差值产生侧倾力矩，前后差值改变气动平衡。打开 DRS 仅从后部扣除下压力。遥测中 `frontDownforce` 表示前部等效下压力，单位为牛顿，后部取 `downforce - frontDownforce`。
- [轮地接触](../Source/Shanghai/Sim/Contact.h) 分别计算四轮高度，并让座舱跟随平滑路基与车身姿态。[RB20 对照](../Tests/PlatformTests.cpp) 从主直道 20 米处以 55 m/s 滑行至 195 米。对照车只去除轮下短波起伏，保留坡度、横坡和摩擦输入。两车沉降、俯仰、侧倾、单轮载荷的最大绝对差依次为 2.113 毫米、0.0131°、0.0043°、11.024 牛顿。独立左前轮 8 毫米台阶试验中，车身侧倾峰值 0.1512°，480 步均通过前后车身共面检查。
- [整圈测试](../Tests/LapTests.cpp) 的自动驾驶员分别驾驶三车经过 38 处路面起伏并完成有效圈。相同输入以 30、60、120、240 Hz 分组提交时，固定输入回放的车身姿态、姿态速度和下压力一致。这些检查不涵盖实体设备延迟或玩家主观试驾。

车型参数和路面起伏均为游戏预设，未经车队遥测、风洞数据或赛道激光扫描标定。车身有效质量包含车轮，模型省略独立簧下垂向惯性与整车腾空运动。以上数值仅描述本版游戏的可重复结果。

## 复测

在仓库根目录的 x64 Visual Studio 开发者 PowerShell 中运行。采样结果写入 `.local`，逐项比对存档及页面内嵌数据。完整核心回归见 [TestDrive.ps1](../Tools/TestDrive.ps1)。

```powershell
New-Item -ItemType Directory -Force .local | Out-Null
$cases = @(
    'v6.0/Platform.cpp'
    'v5.0/Steering.cpp'
    'v5.0/DriverChecks.cpp'
)
foreach ($case in $cases) {
    $name = [IO.Path]::GetFileNameWithoutExtension($case)
    $file = if ($name -eq 'DriverChecks') { "$name.txt" } else { "$name.csv" }
    cl.exe /nologo /utf-8 /std:c++17 /Zc:lambda /O2 /EHsc /ISource/Shanghai/Sim "/Fo.local/$name.obj" "/Fe.local/$name.exe" "Docs/Checks/$case"
    if ($LASTEXITCODE) { throw $case }
    & ".local/$name.exe" | Set-Content ".local/$file" -Encoding ascii
    if ($LASTEXITCODE) { throw $case }
    $saved = Get-Content "Docs/Checks/v6.0/$file" -Raw
    $actual = Get-Content ".local/$file" -Raw
    if (($actual -replace '\r','').Trim() -cne ($saved -replace '\r','').Trim()) { throw $file }
    if ($name -eq 'Platform') {
        $page = Get-Content Docs/PlatformLab.html -Raw -Encoding utf8
        if (!($page -replace '\r','').Contains(($saved -replace '\r','').Trim())) { throw 'PlatformLab.html' }
    }
    Write-Output "Verified $file"
}
```

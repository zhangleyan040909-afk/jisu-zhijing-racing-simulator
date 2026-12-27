# 三车转向与驾驶交接

[Steering.csv](Steering.csv) 记录 360 组固定输入。用 [Steering.cpp](Steering.cpp) 在物理分支 `f8a52e7` 的共享核心采样。三种车型、干地与 0.7 积水量、6 档初速、10 种按住时长。均为渐进档、中性胎、初始胎温 72 °C、胎压 22 psi，从 3,840 米处直线滑行，油门与刹车为零。物理步频 240 Hz。

| 字段 | 含义 |
|---|---|
| setup / car | 0 对应 RB20，1 对应 W15，2 对应 SF-24 |
| wetness / speed_ms | 无量纲积水量和初速（米/秒），后者乘以 3.6 得到公里/小时 |
| press_ms | 持续按 D 的毫秒数，精确时长为 1/30 秒的整数倍 |
| end_deg / peak_deg | 松手前的前轮中心角，及按下起 900 ms 内的峰值，单位为度 |
| heading_deg / metres_right | 按下起 500 ms 时车头相对初始方向的角度变化与车辆中心相对赛道中心线的偏移，向右为正 |
| rack_zero_ms / yaw_zero_ms | 第二段独立回放在按住 D 同样时长后立即反打 A。从切换键位开始，到前轮中心角与偏航角速度各自首次回到零或变号的毫秒数 |

每组输入分别以 30、60、120 Hz 提交，比较按键结束、500 ms 观测点及反打后 500 ms 的车身位置、转角、力矩、轮速和胎体记忆。各组在上述时点相同。三种提交频率下都能精确对齐按键边界，帧间真实设备采集的延迟仍需另外测量。转角峰值与反打过零时刻均由 240 Hz 的物理步记录。

[DriverChecks.cpp](DriverChecks.cpp) 额外验证三车干湿各五次短距离起步、刹停和连续换胎。30 次换胎后四轮滑移、胎体记忆、轮速和后轴传递力矩均清零。另在 0 至 75 m/s 初速下，进行 54 组键盘、摇杆、方向盘及中立输入交接。每组按 30、60、120、240 Hz 重放，结果一致。

后轴限滑作用于通过 `Drive::tick` 和 `Vehicle::step` 推进的玩家车，也适用于使用相同输入路径的测试驾驶员。对手由 `RaceControl::moveRival` 依照目标速度和横向走线推进，不独立求解四轮、差速器和轮胎形变。

## 复测

在已加载 MSVC 的 PowerShell 7.4 或以上版本中进入项目根目录。以下命令输出到本地忽略目录。可将新生成的 CSV 与同版存档逐行比较，换编译器后末位小数可能不同。

```powershell
New-Item -ItemType Directory -Force .local | Out-Null
foreach ($name in 'Steering','DriverChecks') {
    cl.exe /nologo /utf-8 /std:c++17 /Zc:lambda /O2 /EHsc /ISource/Shanghai/Sim "/Fo.local/$name.obj" "/Fe.local/$name.exe" "Docs/Checks/v5.0/$name.cpp"
    if ($LASTEXITCODE) { throw "Build failed $name" }
}
& .\.local\DriverChecks.exe
if ($LASTEXITCODE) { throw 'Driver checks failed' }
& .\.local\Steering.exe > .local/Steering.csv
if ($LASTEXITCODE) { throw 'Steering checks failed' }
Compare-Object (Get-Content Docs/Checks/v5.0/Steering.csv) (Get-Content .local/Steering.csv) -SyncWindow 0
```

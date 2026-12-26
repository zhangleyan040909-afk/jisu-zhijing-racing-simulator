# 2024 赛季三车造型研究

采用 2024 年初发布车的公开照片和技术解读作为外形依据。工程使用自建曲面、导流件和分色，未使用第三方游戏的网格或贴图。三个车号为样车识别用途。没有复刻赞助商标志。

| 车型参考 | 远处识别特征 | 近处检查特征 |
|---|---|---|
| [Red Bull RB20](https://www.formula1.com/en/latest/article/tech-analysis-why-red-bulls-aggressive-rb20-is-likely-to-have-alarmed-their.1xvmM3cRvmDr0IW1JkheZS) | 深蓝车体、黄色鼻尖、双高肩和红色侧带 | 外侧薄进气口与内侧竖向开口，深下切、前拉杆与后推杆，1 号 |
| [Mercedes W15](https://www.mercedesamgf1.com/news/mercedes-amg-f1-w15-e-performance-launch) | 银色前半部过渡至黑色发动机罩，青绿色腰线 | [新侧箱和后部推杆](https://www.formula1.com/en/latest/article/tech-analysis-the-major-changes-mercedes-have-made-with-their-w15-in-a-bid.1t0phywYt5RAh63aPZs7V9)，细高车鼻、分隔风道，44 号 |
| [Ferrari SF-24](https://www.formula1.com/en/latest/article/tech-analysis-whats-new-on-ferraris-sf-24-with-the-2024-challenger-a-big.5xRmOCcG6nZT70IxSXpPPR) | 红色车身、黄白侧线、宽鼻与长缓坡侧箱 | 外伸下唇、三角进气道、前推杆与后拉杆，16 号 |

## 转向细节

玩家车的左右前轮导流罩分别跟随轮心高度和实际内外轮转角，不随胎面自转。静态对手保留车身上的导流罩。座舱内固定手指与轮圈的相对位置，用当前手腕位置和肩位求解肘部，前臂长度 29 厘米、上臂长度 31 厘米。没有制作手指松握和交叉换手动作。

## 1.2 车身与制动器更新

每侧侧箱由 9 个控制断面插值成 25 个网格断面，沿每个断面取 40 个点。通过保形插值避免进气口附近宽度过冲，肩部沟槽直接改变顶面高度。三车分别调整内收、腰线和风道。在同一组采样上贴合手绘的车队文字、分色带和立体散热百叶。前后翼按展向和弦向切线求法线，保留前后缘硬边。新增检修盖接缝、端板安装件、翼片调节器和多齿轮毂螺母。

制动盘直径取前 328 毫米、后 280 毫米，厚度 32 毫米，参考 [Brembo 2024 赛季技术资料](https://www.brembo.com/en/ComunicatiStampa/2024/20230226%20PR-Brembo_World_Championship_Formula_1_2024-ENG.pdf)。盘面及盘帽独立于轮胎，随轮速转动，盘面颜色由每轮刹车温度驱动。卡钳和通风口只跟随转向与悬挂。进站拆轮时保留盘和卡钳。通风孔使用简化环状图案，卡钳外壳与热色曲线由项目设计。

DRS 上翼、背面字样和连杆绕真实网格上的横向轴运动。运动目标读取车辆模型的 `drsOpen`，因此刹车、限速器及雨量限制均来自驾驶模块。画面使用会话时钟，开启行程取 180 毫秒，关闭取 70 毫秒，回到车库后复位。该行程仅影响显示，气动力切换仍由物理模型控制。三套上翼最大旋转角依次取 21°、23°、20°。参考 [2024 年 DRS 开口限制说明](https://www.formula1.com/en/latest/article/haas-drivers-magnussen-and-hulkenberg-disqualified-from-monaco.2CkXFmcYpX6SOqZmkWeUCR.2CkXFmcYpX6SOqZmkWeUCR)，采用固定主翼后缘与活动翼下表面的垂直间距作为网格检查量，未按 FIA 实体量规认证。对手车沿用闭合尾翼和简化轮罩。

## 交付与验证

- [断面参数](../Source/Shanghai/Sim/BodyProfiles.h) 使用模拟世界的米制坐标。四片前翼、后翼、侧箱外包络及悬挂安装点按现有物理轴距和轮距拟合。真实比例仍需正交图、标定照片或扫描数据确认。未按上海站单场升级件逐一复现。
- [车身生成](../Source/Shanghai/Private/ShanghaiCar.inl) 的车号单列在车体第 10 号截面，便于隐藏对手车号。轮胎第 3 号截面继续受轮胎配方控制，车体第 8 号截面继续显示后视镜。
- [几何规则测试](../Tests/BodyProfilesTests.cpp) 比对 1,212 个前翼采样、1,080 个控制断面采样、3,000 个侧箱网格采样及刹车组件包络。三个尾翼各取 41 个展向位置与 21 个开度，共 2,583 个采样点，垂直间距在 10.33 至 81.76 毫米之间。白模检查时关注鼻翼衔接、侧箱开口和尾翼支柱。外形件不修改驾驶模型，气动数值需要单独标定。

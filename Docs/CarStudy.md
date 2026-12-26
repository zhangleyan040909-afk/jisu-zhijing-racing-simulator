# 2024 赛季三车造型研究

采用 2024 年初发布车的公开照片和技术解读作为外形依据。工程使用自建曲面、导流件和分色，未使用第三方游戏的网格或贴图。三个车号为样车识别用途。没有复刻赞助商标志。

| 车型参考 | 远处识别特征 | 近处检查特征 |
|---|---|---|
| [Red Bull RB20](https://www.formula1.com/en/latest/article/tech-analysis-why-red-bulls-aggressive-rb20-is-likely-to-have-alarmed-their.1xvmM3cRvmDr0IW1JkheZS) | 深蓝车体、黄色鼻尖、双高肩和红色侧带 | 外侧薄进气口与内侧竖向开口，深下切、前拉杆与后推杆，1 号 |
| [Mercedes W15](https://www.mercedesamgf1.com/news/mercedes-amg-f1-w15-e-performance-launch) | 银色前半部过渡至黑色发动机罩，青绿色腰线 | [新侧箱和后部推杆](https://www.formula1.com/en/latest/article/tech-analysis-the-major-changes-mercedes-have-made-with-their-w15-in-a-bid.1t0phywYt5RAh63aPZs7V9)，细高车鼻、分隔风道，44 号 |
| [Ferrari SF-24](https://www.formula1.com/en/latest/article/tech-analysis-whats-new-on-ferraris-sf-24-with-the-2024-challenger-a-big.5xRmOCcG6nZT70IxSXpPPR) | 红色车身、黄白侧线、宽鼻与长缓坡侧箱 | 外伸下唇、三角进气道、前推杆与后拉杆，16 号 |

## 转向细节

玩家车的左右前轮导流罩分别跟随轮心高度和实际内外轮转角，不随胎面自转。静态对手保留车身上的导流罩。座舱内固定手指与轮圈的相对位置，用当前手腕位置和肩位求解肘部，前臂长度 29 厘米、上臂长度 31 厘米。没有制作手指松握和交叉换手动作。

## 交付与验证

- [断面参数](../Source/Shanghai/Sim/BodyProfiles.h) 使用模拟世界的米制坐标。四片前翼、后翼、侧箱外包络及悬挂安装点按现有物理轴距和轮距拟合。真实比例仍需正交图、标定照片或扫描数据确认。未按上海站单场升级件逐一复现。
- [车身生成](../Source/Shanghai/Private/ShanghaiCar.inl) 的车号单列在车体第 10 号截面，便于隐藏对手车号。轮胎第 3 号截面继续受轮胎配方控制，车体第 8 号截面继续显示后视镜。
- [几何规则测试](../Tests/BodyProfilesTests.cpp) 比对 1,212 个前翼采样和 1,080 个侧箱采样，以及进气口、轮胎间隙和推拉杆方向。白模检查时关注鼻翼衔接、侧箱开口和尾翼支柱。外形件不修改驾驶模型，气动数值需要单独标定。

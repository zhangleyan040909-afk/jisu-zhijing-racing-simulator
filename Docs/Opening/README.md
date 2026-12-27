# 上海 · 极速之境　开场与发行提案

[下载完整提案 HTML](FirstDrive.html) · [查看片头概念稿](Concept.png) · [驾驶手册](../FirstDrive.md) · [版本索引](../Releases.md)

在 GitHub 上打开 HTML 后选择下载原文件，双击即可离线浏览。图片已内嵌。提案保留了制作时的构想，当前游戏操作以驾驶手册为准。

![片头概念稿](Concept.png)

## 从车库到第一圈

1. 片头结束后，用 A / D 看车。车库默认选中 6 号序章。按 Enter 走进车库，空格可跳过片段。
2. 等仪表通电，按 T 回答工程师。W 起步，驶过维修区限速终点后按 L 解限。
3. 完成暖胎和计时任务，按 M 选胎、P 请求进站。需要直接比赛时，按 G 回车库，选 5 号快速正赛。

| 车库选车 | 走向赛车 |
|---|---|
| ![车库](Select.png) | ![入场](Walk.png) |
| **座舱通电与无线电** | **切回六车发车位** |
| ![无线电](Radio.png) | ![六车正赛](Grid.png) |

以上四幅是整合版 UE 运行截图。片头由引擎实时渲染。镜头和流程见 [ShanghaiOpening.inl](../../Source/Shanghai/Private/ShanghaiOpening.inl)，舞台见 [ShanghaiStage.inl](../../Source/Shanghai/Private/ShanghaiStage.inl)，任务状态见 [Prologue.h](../../Source/Shanghai/Sim/Prologue.h)。

## 原件与旧站

| 文件 | 原名 | SHA256 |
|---|---|---|
| [离线提案](FirstDrive.html) | 上海 · 极速之境 - 开场与发行提案.html | `2CF376D3E802931D89162D420098CCBFD7E1AC12CD196E114151FFA8F7A06A08` |
| [概念稿](Concept.png) | 片头概念稿.png | `5D4A70278707B60DA4B328021CF935AD96A5FD34251523B6E111502F68646126` |

[原版开场独立源码](https://github.com/zhangleyan040909-afk/jisu-zhijing-racing-simulator/tree/d1a776946159f65e5d2b9101f6110052146d6e34) 以 RC1 为基线。原始[离线下载页](RC1-Offline-Index.html)是另一份文件。复原该页时将它改名为 `index.html`，与[私有开场仓库的 media 目录](https://github.com/zhangleyan040909-afk/jisu-zhijing-opening/tree/2828bae594fa584c2f59b3dfaee9be267e5f95a6/media)及 [RC1 发行附件（需访问权限）](https://github.com/zhangleyan040909-afk/jisu-zhijing-opening/releases/tag/v1.0.0-rc1) 放在一起。

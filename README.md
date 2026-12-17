# Claim Denied 2027 · Rooftop

两位选手，两辆购物车，六十箱明天要发货的货。节目组说都买了保险，仓库说没收到合同。

![三回合对决](Duel.jpg)

[单人跟拍](Preview.png)

## 在 Mac 上试玩

在项目目录双击 **Claim Denied 2027 - Rooftop.app**。从源码构建需要 Apple Command Line Tools，当前在 M4 Pro、macOS 27.3 上构建。本地签名，未公证。

```sh
./test.sh
./build.sh
open "Claim Denied 2027 - Rooftop.app"
```

### 玩法

- 默认单人练习。按 **2** 进入三回合电脑对决，按 **1** 切回单人。切换会重置比赛。
- **空格** 起跑，A / D 横向转向，S 刹车。到最后两道橙线之间，按空格弃车。新手建议保持直线，在最后一个箭头附近跳。
- 主动弃车并撞中至少五个不同纸箱才算达标。对决中未达标记零，达标后比较金额，金额相同双方都不加胜场。三回合后比胜场。
- **P** 从另一侧半速回放，再按退出。结算后空格准备下一回合，第三回合后空格准备新比赛，再按空格起跑。
- **R** 在进行中重试当前回合，结算后重新开始整场。两条赛道独立模拟，电脑使用三套预设起跑和弃车时机。每条赛道独立计算碰撞。

### 复现演示

以下命令从原生渲染器导出第一回合的确定性画面，需先构建。导出的 30 fps 无声片段用于核对动作，不能用来测量实时帧率。

```sh
mkdir -p .build/take
"Claim Denied 2027 - Rooftop.app/Contents/MacOS/Claims" --take duel
ffmpeg -framerate 30 -i .build/take/%04d.jpg -frames:v 300 -an -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart Rooftop-Duel.mp4
```

[查看跳车和碰撞画面](Contact.jpg) · [分阶段计划](PLAN.md) · [场景改前与改后](Comparison.jpg) · [人物和场景来源](Assets/NOTICE.md)

Mac 试玩版由 Objective-C++、SceneKit 和 C++17 组成。共享模拟代码在 Unreal/Source/Claims/Stunt.h。Unreal/Claims.uproject 是尚未编译的 UE5 接入工程，包含可供蓝图调用的组件，尚无游戏地图。legacy 保存早期 2D 实验。参考视频仅在本地使用。

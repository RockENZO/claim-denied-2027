# Claim Denied 2027 · Rooftop

一个人，一辆购物车，三十箱本来明天要发货的货。节目组只给一次起跑机会。

![侧面跟拍](Preview.png)

## 在 Mac 上试玩

在项目目录双击 **Claim Denied 2027 - Rooftop.app**。从源码构建需要 Apple Command Line Tools，当前在 M4 Pro、macOS 27.3 上构建。本地签名，未公证。

```sh
./test.sh
./build.sh
open "Claim Denied 2027 - Rooftop.app"
```

空格起跑，A / D 控制横向位置，S 刹车。进入箭头区后再按空格主动弃车。人体撞中至少五个不同纸箱即通关。错过起跳会被挡杆甩出，节目组把功劳算给购物车。R 重来，结算后 P 从另一侧半速回放，再按 P 退出。最高金额记录所有尝试，包括失败的尝试。

[查看跳车和碰撞画面](Contact.jpg) · [分阶段计划](PLAN.md) · [场景改前与改后](Comparison.jpg) · [人物和场景来源](Assets/NOTICE.md)

Mac 试玩版由 Objective-C++、SceneKit 和 C++17 组成。共享模拟代码在 Unreal/Source/Claims/Stunt.h。Unreal/Claims.uproject 是尚未编译的 UE5 接入工程，包含可供蓝图调用的组件，尚无游戏地图。legacy 保存早期 2D 实验。参考视频仅在本地使用。

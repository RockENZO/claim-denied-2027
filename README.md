# Claim Denied 2027 · Stunt Show

![选集](Events.jpg)

[界面改版对照，左旧右新](Broadcast.jpg) · [下山撞击反馈](Downhill.jpg) · [赛后账单](Settlement.jpg)

选关支持方向键和手柄。比赛左上角显示时间，下山为倒计时，其余项目为计时。滑板赛右侧红点表示已完成的路程。[下山和弹弓的模拟 X 光片](Films.jpg)按实际得分部位切换，前片显示本次撞击，后片保留本次连击的上一击。结算展示冲击速度最高的计分部位。底片是预制的游戏插画，不模拟骨折形态。角色反应窗使用游戏内模型的静态特写，随转向、失衡或蓄力调整角度。

## 四个项目，五种玩法

| 项目 | 玩法 | 键盘直达 |
| --- | --- | --- |
| Rooftop checkout | 推购物车，主动弃车撞箱。单人或三回合电脑对决 | 1 或 2 |
| Downhill deductible | 左右倾斜，30 秒内滚过 124 米终点旗。路线决定撞击和连击 | 3 |
| Air mail | 上下调角度，按住蓄力再松手，空中左右修正，穿过至少两个环 | 4 |
| Rush hour | 汽车牵引滑板。避开车流，在黄色标线处跳过路障，滑完 180 米 | 5 |

[五种玩法实机对照，左为改动前，右为改动后](Realism.jpg)。上下依次为单人推车、电脑对决、下山、弹弓和滑板。各行使用相同的模拟步数，接触与蓄力变化会改变人物落点。

![牵引滑板](RushHour.jpg)

滑板赛每米 10 分，每次越障加 600 分，擦身而过加 400 分，完赛再加 2,000 分。绳索松弛时不提供牵引力。主动松绳可提前结束，保留已得积分。

![下山连击](Downhill.jpg)

## Xbox 手柄

使用 macOS Game Controller 框架读取系统识别的扩展手柄。先在 macOS 连接手柄，进入游戏后用方向键或左摇杆选项目，A 确认，选单内 X 直接开购物车对决。选单默认指向下山。B 或 Menu 返回选单，重新选择会放弃当前进度。

| 操作 | Xbox | 键盘 |
| --- | --- | --- |
| 切换项目、确认 | 左右、A | 左右、空格 |
| 起跑、弃车、跳下山 | A | 空格 |
| 横向移动、倾斜 | 左摇杆或方向键左右 | A / D 或左右键 |
| 滑板出发、跳跃、松绳 | A / A / RB | 空格 / 空格 / E |
| 购物车刹车 | LT | S |
| 弹弓仰角 | 左摇杆或方向键上下 | W / S 或上下键 |
| 蓄力发射 | 按住 A 再松手 | 按住空格再松手 |
| 重试、赛后回放、选单 | X / Y / B | R / P / Esc |

下山和弹弓的碰撞会点亮骨架示意图。1.7 秒内的有效撞击可延续连击，单个部位有 0.51 秒冷却。结算金额由碰撞、滑行擦伤、连击和目标奖励组成。弹弓可以从默认 38°、约七成蓄力开始尝试。最高金额分项目保存在本机。

## 在 Mac 上试玩

在项目目录双击 **Claim Denied 2027 - Rooftop.app**。从源码构建需要 Apple Command Line Tools，当前在 M4 Pro、macOS 27.3 上构建。本地签名，未公证。

```sh
./test.sh
./build.sh
open "Claim Denied 2027 - Rooftop.app"
```

### 购物车

- 默认单人练习。按 **2** 进入三回合电脑对决，按 **1** 切回单人。切换会重置比赛。
- **空格** 起跑，A / D 横向转向，S 刹车。到最后两道橙线之间，按空格弃车。新手建议保持直线，在最后一个箭头附近跳。
- 主动弃车并撞中至少五个不同纸箱才算达标。对决中未达标记零，达标后比较金额，金额相同双方都不加胜场。三回合后比胜场。
- **P** 从另一侧半速回放，再按退出。结算后空格准备下一回合，第三回合后空格准备新比赛，再按空格起跑。
- **R** 在进行中重试当前回合，结算后重新开始整场。两条赛道独立模拟，电脑使用三套预设起跑和弃车时机。每条赛道独立计算碰撞。

### 手柄和新项目验证

```sh
app="Claim Denied 2027 - Rooftop.app/Contents/MacOS/Claims"
"$app" --pad-test
"$app" --covers
"$app" --portrait
"$app" --events
"$app" --street
mkdir -p .build/descent
"$app" --hill-take
```

手柄测试使用 Apple 可写快照，覆盖按键、摇杆、扳机、项目切换和断连。场景测试输出 JPEG，下山演示在 .build/descent 逐帧输出，可用 ffmpeg 以 30 fps 编码。

### 复现购物车演示

以下命令从原生渲染器导出第一回合的确定性画面，需先构建。导出的 30 fps 无声片段用于核对动作，不能用来测量实时帧率。

```sh
mkdir -p .build/take
"Claim Denied 2027 - Rooftop.app/Contents/MacOS/Claims" --take duel
ffmpeg -framerate 30 -i .build/take/%04d.jpg -frames:v 300 -an -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart Rooftop-Duel.mp4
```

[查看跳车和碰撞画面](Contact.jpg) · [分阶段计划](PLAN.md) · [场景改前与改后](Comparison.jpg) · [人物和场景来源](Assets/NOTICE.md)

Mac 试玩版由 Objective-C++、SceneKit 和 C++17 组成。共享模拟代码在 Unreal/Source/Claims/Stunt.h。Unreal/Claims.uproject 是尚未编译的 UE5 接入工程，包含可供蓝图调用的组件，尚无游戏地图。legacy 保存早期 2D 实验。参考视频仅在本地使用。

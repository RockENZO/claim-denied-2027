# Claim Denied 2027 · Stunt Show

**复刻基准**　第一段 Game Base《Jackass: The Game》（2007）决定小游戏、关卡路线、操作、镜头、界面、计分反馈和喜剧节奏。第二段 AI Will 只用于观察受力、惯性、材质和光照。两者有冲突时以第一段为准。

[人物动作更新前后对照](Motion.jpg)左四格为上一版，右四格为当前版，从上到下依次为室外跑步、跑步停下、别墅走路、推车、街区撞车、行人起身。

[摔倒翻滚的前后对照](Momentum.jpg)每两行一组，上行旧版、下行新版，同机位，相邻两格隔两拍。从上到下依次为高尔夫弃车翻滚的手臂、行人被撞倒的手臂、推车跃出后的腿。旧版手脚会在一两拍内换到别处，新版连续转过去。

[碰碰车坠楼边缘与背包手臂的前后对照](Parapet.jpg)左旧右新，同机位、同一拍。上两行是碰碰车弃车后挂在女儿墙上的人：旧版身体会钻进楼里，再被弹到半空，新版搭在墙沿上。第三行是下山翻滚：旧版手臂压进背包，新版从身侧绕过去。

[摔倒时四肢连贯的前后对照](FollowSwing.jpg)每两行一组，上行旧版、下行新版，同机位，相邻两格隔 1/60 秒。上组是高尔夫弃车翻滚：旧版手臂沉进胸口，下一格从脑后冒出来，新版从身前挥过去，中间约 0.1 秒小臂仍贴着胸口、只露出手。下组是推车跃出后落地：旧版右小腿一格之内换到地上，新版逐格放下。

[摔倒时背包与倒地路人的前后对照](Slump.jpg)左旧右新，同机位、同一拍。从上到下依次为下山和高尔夫的背包角色、街区两名行人、园子里倒地的人。手搭在背包外侧，不再插进去；鞋和手贴着地面，不再陷进去。

[弃车、蹬地与脱手的前后对照](Handover.jpg)左四格为上一版，右四格为当前版，同机位、同一拍。从上到下依次为碰碰车弃车、高尔夫弃车、推车蹬地的脚踝、滑板脱手。碰碰车弃车先撑起身体、收腿，约 0.3 秒后才越过车头。

[五种玩法更新前后对照](CastAndSets.jpg)从上到下依次为单人推车、双车对决、下山、弹弓和牵引滑板。左边为上一版，右边为本版。弹弓从住宅草坪发射，越过邻居的泳池、维修店和车流。滑板沿街经过住宅与商铺。角色采用双四元数蒙皮，推车时根据手腕位置计算肘部弯曲。

### [评论席、收据与换角](Booth.jpg)

- Ryan 负责弹射开拍、双车胜利、牵引滑板撞车和屋顶结算。Aiden 负责医院、别墅、暂停和换角。高尔夫车主动跳车和翻车由 Ryan 点评，时间耗尽由 Aiden 宣布会员到期。67 条离线配音随应用打包，音量设为零时保留字幕。27 种结局各有台词，同一结局有多句时轮换，同一句 90 秒内只念一次。结局台词都有配音，见 [前后对照](Lines.jpg)。详见 [音轨说明](Assets/Booth/README.md)。
- 比赛中按 **Return / Xbox Menu** 暂停和继续。暂停时用 **M / Xbox X** 切换评论员音量，依次为关闭、低、全音量。键盘 M 也可在比赛中使用。心电仪独立播放。
- 结算时按 **I / Xbox RT** 展开或合上收据。Esc / B 优先合上收据。**Tab / LB** 仍进入街区。减少动态效果开启时直接切换。展开时左侧标题和台词淡出，换成模拟 X 光片。下山和弹射直接将原来的小片移到左侧放大。身体有撞击记录时展示本局最强撞击的部位与速度，仅有车身碰撞或没有可定位冲击时用例行胸片，不推断伤处。
- 弹射和下山开场显示 3、2、1 和 action!，数字碎开后换下一个，提前操作可跳过。下山不用按键起跳：演员背对陡坡蹲在岩台边，喊完 action! 由身后的场务一脚踹下去，见 [开场对照](Kickoff.jpg)，左旧右新。每个数字和 action! 落下时有一声低响，踹中有闷响，人飞出去时大叫，落地后叫声断掉，场务接着喊 “Next!”，见 [场务对照](Stagehand.jpg)，每两列左旧右新。推车起跑时显示 action!。街区里的人、狗、向日葵、秋千和篮筐都能撞到，撞倒一个人从片酬扣 $120，见 [对比图](Block.jpg)。被撞倒的人歇几秒会自己爬起来，抱怨两句再走回原处，后院的灌木能缓冲落地，见 [对比图](Recovery.jpg)。抢救时当前画面压暗，心电与心音同时变化。抢救失败或欠费时显示下一位演员和资产后果，抢救成功时显示治疗后余额。空格 / A 确认，坠楼强制换角超时后自动继续。


![选集](Events.jpg)

[界面改版对照，左旧右新](Broadcast.jpg) · [下山撞击反馈](Downhill.jpg) · [赛后账单](Settlement.jpg)

[菜单、通告单、HUD 与街区](Menus.jpg)，前六行左旧右新，末行为新的设置与暂停页。

- [计分、赞助与抢救界面对照](Scorecards.jpg)前四行左旧右新，末行是五连击和急诊明细。下山顶部依次显示终点进度、金门、最高连击、基础伤费和触地滑行码数。连续命中每满五次加 $80，和收据使用同一条规则。
- 七项纪录按单局基础片酬分别保存。双车对决记录本人单轮得分，与单人推车分开。旧版混在单人纪录里的历史成绩继续保留。赞助板列出可领取总额和领取后余额。
- [小窗口与极值对照](Extremes.jpg)，800 × 450 窗口，左旧右新。七个项目的结算页都显示最佳纪录，刷新时改为绿色的 new best。换角页只列出确实被收走的资产。窗口最小为 800 × 450，此时最小的字仍有 10.6 点。
- 抢救结果出现后按 **I / Xbox RT** 查治疗费、变卖金额和余额，换角时可查下一位演员资料。**Esc / Xbox B** 合上明细。阅读时自动换角倒计时暂停，**空格 / Xbox A** 可以直接继续。
- 选关时按 **I / Xbox RT** 打开当前项目的通告单，列出三步玩法、按键、最佳成绩和赞助条件。翻选其他项目时通告单同步换页。比赛暂停时右侧显示同一张通告单。
- 选关时按 **O / Xbox Menu** 打开设置。**M / Xbox X** 切换评论音量，**N / Xbox Y** 切换完整或减少动态效果，两项都会保存。系统已打开“减少动态效果”时以系统为准。暂停页可用同样的按键。
- 街区按 **I / Xbox RT** 查看演员档案。付款前显示付款后的余额，钱不够时显示差额和为医疗费保留的金额。单人推车结算后可用空格 / A 重试，R / X 仍有效。

选关支持方向键和手柄。切换时卡片抬起，封面叠化，标题条上下换位。按空格或 Xbox A 进场，Esc 或 B 返回。启动时若 macOS 已打开“减少动态效果”，选关和进出场会直接切换。

[牵引滑板同机位对照，上图为改动前，下图为改动后](CornerComparison.jpg)

[拄杖路人近景](Elder.jpg) 每两列左旧右新，同机位同一拍。街边和球场共用 Grab3D 老年女性头模，针织衫按她的躯干截面调整，保留原手杖。[脸、发型和裙摆更新](Granny.jpg) 每组左旧右新：街口那位和球场那位按原片换成白短发，其余一位盘髻、一位烫卷、一位偏蓝的短发、两位戴波点头巾。被车逼近会吃惊，摔倒会龇牙闭眼，爬起来后会生气。[握杖和裙摆更新](CaneGrip.jpg) 每组左旧右新：手腕跟着手杖转，握把不再斜穿手掌；短裙里加了衬裙；长裙盖住膝盖。[六位街坊](Neighbours.jpg) 按街道顺序排列。复测用 `--street lady shots` 后接 2、4、16、18、21、25，夜景在命令前加 `CLAIMS_HOUR=1`。早期版本见 [Lady.jpg](Lady.jpg)。

比赛左上角显示时间，下山为倒计时，其余项目为计时。滑板赛右侧红点表示已完成的路程。[下山和弹弓的模拟 X 光片](Films.jpg)按实际得分部位切换，前片显示本次撞击，后片保留本次连击的上一击。结算展示冲击速度最高的计分部位。底片是预制的游戏插画，不模拟骨折形态。场内模型的眉、眼睑、嘴角和下颌随受力或蓄力变化。反应窗按强度切换三张从三维模型生成的特写。

## 屋顶碰碰车 · Roof Riot

![四车对抗](RoofRiot.jpg)

车身有敞开的座舱、包边和高尾罩，尾罩上写着各自的车名，冲刺时尾杆冒电弧。座椅会按演员的腿长、衣服和背包调整。[座舱、滑板与推车的接触对照](Seats.jpg)，每两列左旧右新。双手会握住方向盘、推车横杆和牵引杆，摔倒的身体和背包躺在地面上，见[握把与翻滚对照](Grips.jpg)，每两列左旧右新。

按 **6** 或选中第五张卡片进入。空格或 Xbox A 发车。键盘用 W 加速、S 倒车、A / D 转向、F 冲刺、E 弃车。Xbox 用 A 加速、LT 倒车、左摇杆转向、X 冲刺、RB 弃车。冲刺冷却 2.8 秒。结算后按 P / Y 回放，空格 / A 重试。弃车会结束这一局，医药费按人落在哪里计算。

新参考 Memory Card 片段展示四车混战、俯拍坠落、倒计时和最后幸存提示。试玩版自行设定每辆出局的对手 $350，玩家撞坏每台通风机 $70，获胜另加 $1,800。其他车辆被淘汰也会计入出局数。时间耗尽而对手尚在即未获胜。

**坠楼规则**。以下为试玩版参数。先结算本局收入，人气 +150，再掷两次随机数。85% 昏迷，伤势升至 100，只有一次抢救机会：抢救费为 $15,000 与净资产 12% 中的较高者，同一演员每多抢救一次乘 1.5，最多 3 倍。现金不够时按 70% 变卖轿车、再变卖别墅。抢救成功率 85%，失败或卖完资产仍付不起，就自动换人。15% 保持清醒，增加 80 点伤势，最高 100，必须进医院治疗，现金不够同样换人。换人清空现金、资产和未领奖励，保留历史纪录和 15% 人气。两次随机数都在坠楼时掷出并存档，读档和回放不会改变结果。楼顶正常弃车且人留在屋顶时，沿用普通撞击结算。

[四位演员的反应对照](Expressions.jpg) 每行左起为旧版峰值、新版蓄力、撞击、张嘴与回落。视线先于头部转动。眼球、口腔和牙齿用贴合面部的着色器绘制，随眼睑和下颌联动。

[四位演员侧面实机对比](FaceProfiles.jpg)依次为旧侧脸、新侧脸、撞击闭眼和新版反应窗。瞳孔、角膜高光和牙弓按镜头方向计算偏移与遮挡。当前采用表面着色，特写以外的全身模型沿用原方案。性能探针要求窗口在前台并取得全部 121 个 Metal 呈现时间戳，面部探针返回 2 表示无法确认呈现帧率。

反应窗改为[实时三维特写](FaceCam.jpg)：按模拟时间连续更新表情，平静时可复用不足 1/30 秒的画面，快速反应时恢复逐帧渲染，包含眨眼、撞击闭眼、惊吓扬眉张嘴、疼痛皱眉、呼吸与头部反冲，减少动态效果时关闭头部晃动。眼球、眼皮、口腔和牙齿是真实几何，场上的全身角色与反应窗共用同一张脸，伤势按原版的顺序加重：先是一只眼周发黑红，再是另一侧脸颊泛红，最后鼻血流到嘴唇。重击后的回放在能拍清脸时切到[脸部特写](CloseUps.jpg)，前两行每人左旧右新，后两行为同一帧回放，左旧右新。原[三档静态表情](Reactions.jpg)保留为渲染失败时的回退。Kit Fox（徒步者）、Sam Vale（拳击手）、Vic Reed（老渔夫）已换成[独立的 CC0 扫描演员](Cast.jpg)，各有自己的网格、拓扑、贴图和面部标定，加载时重定向到共享骨架。Max Bell 保留原扫描。每名演员有单独生成的头部、鼻梁、下巴、肩腰与腿部形状，部分角色另有三维眼镜和帽子。 回放里脸朝地时，镜头会[趴到地上从侧面拍](LowAngle.jpg)；流到下巴的鼻血会聚成血滴落下。人倒着或侧躺时，[鼻血顺着脸往低处流](Nosebleed.jpg)，绕开眼睛，血滴落在场地上会留下血点；镜头切近前先确认脸没有被推车挡住。左下角的反应窗始终是正的，血仍按原版流到嘴唇。

## 新增路线与赞助

[五种玩法和任务板实机图](Stunts.jpg) · [滑板贴身视角](RideCam.jpg) · [赞助任务板](Sponsors.jpg)

滑板赛按 **C / Xbox LT** 切换镜头。第一处右转结束后向右偏约半个车道，沿黄色箭头从坡底驶入 77 至 82.5 米的跳台。保持速度即可飞越第二道栏杆。平路仍可手动起跳。从侧面撞上高坡会摔倒。回放和摔倒切回外部机位。

[下山计时对照，左旧右新](FlagClock.jpg)。伤情在画面中下方逐条堆叠，新的在上。镜头会转到滚动方向的后面。下山全程 90 秒，旗标下另有 30 秒倒计时，按时到底加 $200 起的完赛奖励，每提前一秒加 $20，超时仍按撞击计酬。被岩石卡住时按住左或右即可滑开。22、60、101 米处有地形分流，金门依次在左、右、左，每过一门加 $300。弹弓穿环后继续左右控制，每穿一环 $600，三排包裹每件首次被撞飞加 $300。

在街区按 **P / Xbox Y** 查看任务板，空格 / A 领取已完成的全部赞助，每个演员每项限领一次。未领取的奖金无法抵扣治疗费，换人后任务进度重置。

| 任务 | 条件 | 赞助 |
|---|---|---:|
| 单人购物车 | 主动跳车并撞中至少五箱 | $2,500 |
| 购物车对决 | 赢下一回合 | $4,500 |
| 下山 | 穿过至少一扇金门并在 30 秒内完赛 | $3,500 |
| 弹弓 | 穿过至少两环并撞飞至少两件包裹 | $5,000 |
| 滑板 | 完赛且跳过全部三道障碍 | $6,500 |

## 生涯与街区

从选关或结算按 **Tab / Xbox LB** 进入街区。WASD、方向键或左摇杆移动。沿街向前依次是医院、车行、公寓和别墅。到达后按空格 / A 查看报价，再按一次付款。Esc / B 取消交易或退出街区。买车后 R / X 叫车或下车。对决回合之间可以就医后返回对决。在比赛进行中进入街区会放弃当前未结算的尝试。

- 新人从零开始，每场结算一次，对决按每回合的合格得分支付。失败也能拿到已赚取的单人特技费用。回放不重复发钱。
- 伤势 = 峰值冲击 × 1.4 + 3 × √接触次数，每局 1 到 75 点。牵引滑板完赛也算约 10 点擦伤。治疗费 = 20 × 伤势 + 0.3 × 伤势²（20 点 $520，60 点 $2,280，100 点 $5,000），80 点起须就医才能继续。购物时会为已有伤势预留医疗费。结算后现金不足以治疗时画面转黑，空格 / A 唤醒下一位演员。现金、伤势、车和住所重置，各项历史纪录保留。
- **人气**：每局获得 伤害^1.5 ÷ 3.5，赞助任务达成 +10，坠楼 +150，每局衰减 10%，每持有 $25 万净资产每局另加 1（最多 4）。片酬乘以 1 + 0.8 × log₂(1 + 人气 / 150)，另按伤势付受伤片酬，每点 $30 再乘同一倍率。伤势低于 15 点算“干净镜头”，片酬减半，人气按 30% 衰减。结算页上方显示实际到账和明细。人气 150 / 350 / 700 / 1,400 起每局另发长期赞助 $300 / $1,000 / $2,500 / $6,000，伤势达 80 时停发。
- 轿车 $18,000。公寓 $2,800 租六次结算，每次恢复 6 点。别墅 $220,000，每次恢复 12 点并替代原租约。结算后先计算住房恢复，再检查医疗费。
- [回家休息](Homes.jpg) 和 [两处住宅的新布局与灯光](Interiors.jpg)。空格 / A 进门，WASD、方向键或左摇杆行走。公寓床在左，别墅床在右，靠近床按空格 / A 躺下，约 3 秒后躺平，入睡时才恢复伤势并存档，再按一次起身。没睡着就起来不恢复，也不消耗机会。在公寓灶台旁按 R / X 开火煮饭，约 7 秒烧开，再按一次关火盛出，烧开后再放约 16 秒会糊锅冒黑烟。煮饭不影响伤势和金钱，也不写入存档。[躺床与灶台对照](Rest.jpg)前四行左旧右新，其余为新版。走到公寓厨房或别墅阅读灯旁按空格 / A 开关灯。在阅读灯旁按 R / X 坐下，再按一次起身。开灯和坐下不消耗休息机会，灯和坐姿不会写入存档。Esc / B 出门。每次结算后可休息一次，公寓额外恢复 3 点、别墅 6 点，按演员体质调整。不会扣租期，换房也不会刷新次数。80 点起仍须就医。读档回到同一住所入口。别墅玻璃门开着一扇，可以走上露台，走到栏杆前停下会扶着栏杆看风景，出不了栏杆。窗玻璃会实时映出屋内的灯和演员。灶火和开水有声音。[露台与织物对照](Terrace.jpg)前三行左旧右新，后两行为新增露台。
- **坐姿与握扶手**，[同机位对照](Railing.jpg)，每两列左旧右新。落座时双脚踩实，手指握住露台的圆扶手，矮个子会坐到坐墩前沿。原版没有住房，这是追加内容。
- **昼夜与通告**，[对比图](NightCall.jpg)，前三行左旧右新，末行为夜间街道和露台。时间只在四种情况下前进：每次结算 3 小时，睡一觉到下次换班（07:00 或 19:00），治疗 2 至 6 小时，昏迷抢救 48 小时。通告单上始终有一个预约项目，显示在选关、街区、住宅和该项目的通告单上。预约时段内拍完该项目，不论输赢，都另付通告费，白天 $600，夜班 $900，乘以预约时的人气倍率。错过会改期，通告费依次降到 75% 和 50%，第三次错过就换人并另排新项目。不影响其他项目，随时都能玩。
- 每局结算之间只有第一觉能恢复伤势，之后睡觉只推进时间。租约按结算次数计算，睡多久都不扣。床边会先提示会不会睡过通告。换角后从次日 09:00 开工，并有新通告。旧存档按已结算次数推算天数。
- **夜间拍摄**，[昼夜同机位对照](NightSets.jpg)，每两列左昼右夜，依次为推车、双车、下山、弹弓、滑板、碰碰车、高尔夫（两格）。19:00 至次日 07:00 开拍的项目用场灯、车灯和窗光照明，障碍与目标另有灯标，场务戴头灯。时刻在开拍时确定，回放和反应窗沿用，选关封面同步换成夜景。原版没有夜景，这是追加内容，玩法和数值不变。
- **脚踏实地**，[同机位对照](Soles.jpg)，每两列左旧右新。住所里的鞋底贴着真实的地毯、木地板和露台，裤脚在地上堆出褶子，手掌贴住扶手。坐墩前的地毯铺到了脚下，每只鞋有自己的接触影。原版没有住房，这是追加内容。
- **夜班**，[对比图](NightShift.jpg)，前四行左旧右新，后两行为新增内容。街区白天和夜里各有四名行人，会让路，被冲撞时会躲开，撞不倒。有新通告、改期或被换掉时，进街区或睡醒会听到一句配音，同一条只响一次。原版没有这些内容，全部是追加。
- **下山场务**，[对比图](Collar.jpg)，每两列左旧右新。白领和袖口的边缘不再破碎，人滚远后他仍坐在岩台上；演员的手折到背后会马上抽出来。
- **跳车动作**，[对比图](BailOut.jpg)，左旧右新。弃高尔夫球车时先收腿、绕过前翼子板再跳出去，不再绷直身体压过车头；手臂在空中保持弯曲。
- **泳池边不再把人弹飞**，[对比图](PoolEdge.jpg)，每两格左旧右新。弹弓落到泳池边沿时，以前大约每九次就有一次被池边猛地顶上天，贴着池壁时衣服和头发还会被拉成长条伸到池沿。现在碰到圆角池沿会滑进水里或滚上岸。泳池是原版就有的落点。
- **回放特写不再被推车挡脸**，[对比图](ClearView.jpg)，左旧右新。摔下推车后，推车常常从镜头和脸之间滚过去。现在选机位时会先算好推车接下来滚到哪里，避开它；挡住了就换一边，实在不行就切回全景。身体下方的血滴也会留在地上，以前会被人影接住，跟着人滑走或消失。特写镜头和地面血点是自创内容，原片没有。
- **第一局不再卡顿**，[对比图](FirstRun.jpg)，左旧右新。更新后第一次玩时，车开进画面、身上第一次受伤、落地扬尘都不再让画面停顿；下坡第一次骨折那一下的停顿也没有了。代价是每个项目第一次打开时多等一小会儿。
- **第二座金字塔和围栏小路**，[对比图](GreyPath.jpg)，左旧右新。高尔夫球场按原片补上火山旁的小金字塔（撞碎 $600）、围栏里的灰色小路和围栏外的圆灌木；球车过木桥有木板声，人撞到圆石和船身有各自的闷响。跳车后落在车头、印章底座或茅草亭顶上，不会再被横着弹飞。
- **岩台远景和尘土**，[对比图](WideSlab.jpg)，每两列左旧右新。下山开场能看到整块岩台、两侧的枯枝和草丛，落地会扬起一团尘土。最后一行是场务袖子上去掉的亮点，以及背包客连续三格的手臂动作。夜间部分是追加内容。
- **收腿和水花**，[对比图](TuckedLegs.jpg)，每两列左旧右新。弃车时鞋和小腿从车门口收出来，不再穿过前翼子板，背包也不再压进椅背。落水时溅起的是细小水滴和水雾，水面荡开柔和的圆圈。
- **被车灯照到**，[对比图](Beams.jpg)，每两列左旧右新。街区和弹弓马路上，迎面开来的车会照亮演员、停着的车、垃圾桶、路障和靠近车道的人，以前灯光只落在地面。平板卡车的灯装进车头圆灯里，车头被撞会凹陷，灯被撞坏就熄灭。夜间部分和卡车凹痕是追加内容。
- **车灯归位**，[对比图](Lamps.jpg)，左旧右新。街区和弹弓马路上的车灯装在车身上，不再浮在车外；灯光始终铺在路面、人行道和跳台上；灯被撞进去就熄灭，那一侧的光也没了。巨型高尔夫球有了 300 个真正的球坑。夜间部分是追加内容，原版只有白天。
- **车灯落地**，[对比图](Headlights.jpg)，左旧右新。高尔夫球车和碰碰车的灯光只照在地面上，车腾空或冲出楼沿时不再有悬空的光斑。球车顶棚有了折面和明暗，远处的场务和红车夜里更容易看清。夜间部分是追加内容，原版只有白天。
- 别墅布局参考 [SAOTA Hillside](https://www.saota.com/project/hillside/) 的开放客厅与露台。木纹、石材、织物和灰泥由 Mac/Interior.h 生成，未引入建筑摄影素材。[演员反应](Acting.jpg) 从左到右为上一版张嘴、本版闭眼、吸气、抿嘴和恢复。
- 生涯在本机自动保存。首版街区约 150 米，支持街面活动和交易，尚无室内生活或完整城市。四名演员共享基础网格，有独立姓名、配色和造型。

[查看实机测试截图](District.jpg) · 图片由独立测试场景生成，余额和资产来自不同测试样例。

## 六个项目，七种玩法

| 项目 | 玩法 | 键盘直达 |
| --- | --- | --- |
| Rooftop checkout | 推购物车，主动弃车撞箱，或跳上车滑行后停在挡杆前。单人或三回合电脑对决 | 1 或 2 |
| Downhill deductible | 左右倾斜，90 秒内滚过 124 米终点旗，30 秒内到达另有完赛奖励。路线决定撞击和连击 | 3 |
| Air mail | 上下调角度，按住蓄力再松手，空中左右修正，穿过至少两个环 | 4 |
| Rush hour | 汽车牵引滑行。穿过九段街道、八个路口，在黄线处起跳，约 82 秒滑完 940 米。沿人行道可撞 30 个邮箱 | 5 |
| Roof riot | 楼顶碰碰车，90 秒内将三辆对手车撞出场地并留在楼顶 | 6 |
| Parole in One | 高尔夫车自由驾驶，撞安全牌、收旗、飞跃和涉水，主动跳车结束 | 7 |

### [Parole in One 实机图](Golf.jpg) · [球车改前与改后](GolfCart.jpg) · [侧翻对照](GolfImpact.jpg) · [九号旗](GolfPins.jpg) · [开场与新布景，左旧右新](Tee.jpg) · [花坛、围栏和茅草亭，左旧右新](Fence.jpg) · [密林、城堡、灯塔和长草带，左旧右新](Woods.jpg) · [海盗船、木桥和圆石，左旧右新](ShipAndBridge.jpg) · [第二座金字塔、灰色小路和圆灌木，左旧右新](GreyPath.jpg)

第六张卡或键盘 **7** 进入。空格 / Xbox A 开拍，倒数结束后有 90 秒。W / A 加速，S / LT 制动和倒车，A、D / 左摇杆转向。E / RB 从驾驶侧跳车，镜头跟随演员，空车继续滑行。等落地镜头播完后按 I / RT 看收据、P / Y 看半速回放。倒计时结束也会结算。

直走撞第一块安全牌，保持车速可以借坡冲过小溪。向右偏到红旗附近可以绕开坡道涉水，也可以走小溪上的木桥。桥没有栏杆，轮子出了桥边车会歪，再偏就掉进水里。全场九块牌、九面旗。每块牌 $350，每面旗 $550，腾空超过 0.24 秒加 $750，一次滞空满 1.5 秒再加 $750（图标上的时钟会倒数，落地重置），累计涉水超过 0.12 秒加 $450，两个特技各算一次。跳车时锁定基础片酬，受伤和治疗仍按生涯规则结算。

[五种玩法实机对照，左为改动前，右为改动后](Realism.jpg)。上下依次为单人推车、电脑对决、下山、弹弓和滑板。各行使用相同的模拟步数，接触与蓄力变化会改变人物落点。

![牵引滑板](RushHour.jpg)

[街区加长对照](LongHaul.jpg)。前两行左为改动前、右为改动后，各自同一模拟步，后两行为新街道和终点。

### Rush hour · 街口选线

第一处右弯从 43 米开始，第二处左弯从约 110 米开始。拖车会先入弯。用 A / D 或左摇杆相对道路方向压弯，出弯后回正。绳子有松紧，跟车过晚会被甩向外侧车流。也可以提前走内线，从人行道和草地切回街面。草地阻力更大，直道两侧的树池会绊倒滑手。

[查看路口与两种选线](Turns.jpg)。进度按滑板在赛道中心线上的投影累计，三个路障位于 29、87 和 151 米。牵引基础片酬每米 $5，每次越障加 $320，擦身而过加 $200，完赛再加 $1,100。绳索松弛时不提供牵引力。主动松绳可提前结束，保留已得积分。

[路边碰撞对照](MailRun.jpg) 左列为原先的瞬间倒杆，右列为改动后。三行依次为撞上铁皮邮箱后 0.10、0.50、0.80 秒。立柱按撞击方向弯折，箱体脱落后独立翻滚。草坪上的落地摩擦比路面大。

[四位演员的伤势反馈](Bruises.jpg) 从左到右是 0、40、80 点伤势。反应窗的淤青随脸部网格变形，仅表示累计伤势。滑板回放沿用本次开拍前的伤势，再叠加当时的撞击。治疗后恢复。

![下山连击](Downhill.jpg)

## Xbox 手柄

使用 macOS Game Controller 框架读取系统识别的扩展手柄。先在 macOS 连接手柄，进入游戏后用方向键或左摇杆选项目，A 确认，选单内 X 直接开购物车对决。选单默认指向下山。B 或 Menu 返回选单，重新选择会放弃当前进度。

| 操作 | Xbox | 键盘 |
| --- | --- | --- |
| 切换项目、确认 | 左右、A | 左右、空格 |
| 起跑、弃车、下山跳过倒数 | A | 空格 |
| 横向移动、倾斜 | 左摇杆或方向键左右 | A / D 或左右键 |
| 滑板出发、跳跃、松绳 | A / A / RB | 空格 / 空格 / E |
| 购物车刹车，滑行时为拖脚刹车 | LT | S |
| 跳上购物车滑行 | Y | W / ↑ |
| 弹弓仰角 | 左摇杆或方向键上下 | W / S 或上下键 |
| 蓄力发射 | 按住 A 再松手 | 按住空格再松手 |
| 重试、赛后回放、选单（碰碰车见上） | X / Y / B | R / P / Esc |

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
- **空格** 起跑，左脚踩在车底架上，右脚蹬地推车。A / D 横向转向，S 刹车。按住 S 直到停稳约 0.7 秒即结算，提前松开会继续推。停在挡杆前 4 米内最多 $500，不上车就没有滑行片酬。按住刹车会突出停车提示。刹车时镜头退到楼沿外，成功停车的半速回放也保留这个远景。[场务让路、停车与回放对照](BrakeReplay.jpg)。急刹时人坐低到车后，上身挺直，双臂平伸，左脚蹬住车架后立柱，右腿伸直，脚跟在两个后轮之间拖地，[拖地腿与路人侧步对照](Heel.jpg)，每两列左旧右新，[更早的对照](Hang.jpg)。挡杆边的场务会侧步躲开朝他拐过来的车，车经过时抬手喊一声，音量跟随评论音量，[同机位对照](Marshal.jpg)，每两列左旧右新。[对比图](PushOff.jpg)，前三行左旧右新。到最后两道橙线之间，按空格弃车。新手建议保持直线，在最后一个箭头附近跳。
- **W / Y** 助跑到每秒 3 米以上后可跳上车尾滑行，A / D 靠重心转向，S 放下一只脚刹车，姿势与急刹相同，车停稳即结算。滑行每米 $15，停在挡杆前 4 米内另加最多 $500，越近越多。滑行中仍可按空格弃车。滑行停车没有伤势，按“干净镜头”片酬减半，也不算赞助任务达标。数值为试玩版选择。[滑行对照图](Ride.jpg)，每组上排为改动前。
- 主动弃车并撞中至少五个不同纸箱才算达标。对决中未达标且没有停稳记零。双方都停稳时，离挡杆近的一方赢。其他情况比较金额，金额相同双方都不加胜场。三回合后比胜场。
- **P** 从另一侧半速回放，再按退出。结算后空格准备下一回合，第三回合后空格准备新比赛，再按空格起跑。
- **R** 在进行中重试当前回合，结算后重新开始整场。两条赛道独立模拟，电脑 Ed 起跑时机固定：第一回合跳上车滑行，拖脚停在挡杆前约 1.55 米；第二回合弃车撞箱；第三回合若领先就保守停在约 2.4 米，否则弃车撞箱。[对比图](ParkingDuel.jpg)，左旧右新。每条赛道独立计算碰撞。

### 手柄和新项目验证

`--economy` 用固定测试数据生成结算、收据与抢救界面，测试不写玩家存档。`--economy video` 额外在 .build 中导出 24 fps 的 commentary 和 final-take 原生画面序列。前者 5 秒，后者 9.875 秒。`--district video` 额外导出 4 秒的 scan 序列，可检查下山结算时底片放大、收据展开及收回。可用 parking.wav、heart-lost.wav、recast.wav 分别在合并时间线的 0、5、11.29 秒混音。

```sh
app="Claim Denied 2027 - Rooftop.app/Contents/MacOS/Claims"
"$app" --pad-test
"$app" --golf          # Simulated pad, bail, receipt, replay, retry
"$app" --golf pins     # Last flag, .build/golf40000.jpg and ticks +12, +30, +50 after contact
"$app" --golf long     # 90 s offline tracking check, 12 snapshots
"$app" --golf stress   # Fast route ending in a rollover, check lens travel; add dense for small frames throughout
"$app" --golf video    # 24 Hz offline frames starting at .build/golf0010.jpg
ffmpeg -framerate 24 -start_number 10 -i .build/golf%04d.jpg -frames:v 226 -vf scale=1280:-2 -c:v libx264 -pix_fmt yuv420p -crf 17 .build/Golf.mp4
"$app" --golf keeper   # fixed lens: groundskeeper braces and is carried on the bonnet, .build/golf-keeper-000.jpg on
"$app" --golf roll     # side impact into a tree tips the cart and throws the driver
"$app" --golf statue   # the giant ball bursts, shell pieces land on the fairway
"$app" --golf fort     # the toy fort bursts into blocks in a cloud of dust
"$app" --golf lady close   # stays with her from the knock until she is up again
"$app" --golf lady     # past the notice and into the woman with the cane by the bench; also pyramid, volcano, elephant
"$app" --golf look 4.6 1.4 41.4 5.3 1 39.3   # still from a lens at x y z aimed at x y z, heights above the turf; repeat the six numbers for more
"$app" --golf keep     # the second stone castle by the creek; cousin is the second pink elephant, annex the second pyramid
"$app" --golf wood Assets/Scenery   # bake woods_diff.jpg and woods_mask.jpg again from the bundled tree
"$app" --golf planter  # over the stone planter by the first tee, flowers go down; also fence (into the chain link) and hut
"$app" --golf bridge   # over the plank bridge from a fixed lens, .build/golf-bridge-000.jpg on; brink goes off the side of it into the creek
"$app" --golf shark    # the fibreglass shark in the creek bursts, blocks float
"$app" --saves         # seven records across 10 real launches and older saves, in a scratch preferences domain
"$app" --layout        # 94 pages with the longest name and largest amounts at 800 x 450, exit 1 if text collides, leaves its sheet or drops under 10 pt; add a width such as 1152
"$app" --district
"$app" --homes
"$app" --homes bodies   # seven bodies on both beds and the pouf, contact depths printed
"$app" --homes clip     # every tick of bed, pouf and railing for seven bodies, exit 1 past the limits; "clip 0 14" runs one body in one home, so fourteen can run in parallel
"$app" --homes soles    # shoes and trouser legs from floor level: pouf, edge of the bed, bare boards, edge of a rug, .build/soles-*.jpg; add a performer number
"$app" --homes terrace  # walk out, lean and come back with real input, .build/deck-*.jpg
"$app" --homes grip     # hands on the round terrace rail and the seat from close up, .build/{grip,reach,perch}-*.jpg; add a performer number
"$app" --homes sound    # burner and boiling loops: level, clipping, seam
"$app" --homes video    # 24 fps frames, .build/home-*.jpg
"$app" --homes walk     # walk, turn, stop and stand in the villa from a following lens, .build/walk-*.jpg, 24 fps; add a performer number
"$app" --district hours 9 19 1   # street, homes and terrace from fixed lenses at these hours, .build/hour-*.jpg
"$app" --district crowd 12 1   # the people on the street by day and by night, and when the phone rings, .build/crowd-*.jpg
"$app" --district run   # the same between the lots, .build/run-*.jpg
"$app" --nights 12 1    # all seven events, three moments each, at these hours, .build/nights/*.jpg; also checks replay light and exact return to day
"$app" --nights lamps   # headlamps lie on the road and sit in the bodywork, a dented one goes out; street run and a throw into traffic
"$app" --nights seen    # how far performers, obstacles and targets stand out, day against night
"$app" --nights gpu airmail   # off-screen encode and GPU time, day against night; run it alone
"$app" --nights cost 3  # snapshot cost, day and night alternating; run it alone
CLAIMS_HOUR=1 "$app" --street kerb   # any capture at a chosen hour
"$app" --economy
"$app" --arena
mkdir -p .build/derby
"$app" --arena video
ffmpeg -framerate 20 -i .build/derby/%04d.jpg -frames:v 194 -an -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart Roof-Riot.mp4
"$app" --covers
# Seats.jpg: how deep ten bodies sink into the cart, bumper car and lid, frame by frame. Exit 1 past the limits.
"$app" --contact               # about 2 min; add cart, car, lid or golf for one of them, then 0/3, 1/3, 2/3 to split it over processes
# Motion.jpg: how suddenly the drawn skin changes speed from tick to tick, so a snapped joint stands out. About 30 s.
"$app" --contact jumps         # or one of bail ride hill sling spill golf dodgem street walk chair
# Momentum.jpg: 54 falls, every tick, joint by joint: jumps in the drawn body that the physical blow does not explain. Exit 1 from 30 cm.
"$app" --contact leave         # jumping out of the golf cart: legs against the drawn bodywork, elbow bend; add builds, frames, trace or 0/6
"$app" --contact tumble 0/10    # then 1/10 to 9/10, together about a minute; or one of golf bail sling spill dodgem hill street
"$app" --contact tumble frames 0/10   # the same falls as a 60 Hz screen draws them, every second tick
"$app" --contact tumble 0/10 kit       # the same for Kit and the rucksack
# Release.jpg — baseline left, current right. Cart ticks 11/13/15 and golf ticks 13/19.
"$app" --contact tumble shots bail 4 13
"$app" --contact tumble shots golf 6 13
"$app" --contact tumble bail frames
"$app" --contact tumble golf frames   # includes later impacts, 30 cm gate
"$app" --contact tumble golf 7 frames # detailed trace uses actual physics ticks
# FollowThrough.jpg, old left and new right. Use even ticks with frames.
"$app" --contact tumble shots golf 6 14 frames
"$app" --contact tumble shots golf 7 144 frames
"$app" --contact tumble shots golf 7 222   # event, variant, tick; stills in .build/tumble/
# Parapet.jpg, old left and new right. kit draws the performer with the rucksack; it may be combined with frames.
"$app" --contact tumble shots dodgem 0 330 kit
"$app" --contact tumble shots dodgem 0 354 kit
"$app" --contact tumble shots hill 3 253 kit
# FollowSwing.jpg, old above new. The TOTAL line also counts drawings with a forearm inside the chest.
"$app" --contact tumble shots golf 6 356 frames kit
"$app" --contact tumble shots bail 1 182 frames kit
# Handover.jpg: fixed-lens stills of the moment a body lets go, .build/handover/. A performer number may follow.
"$app" --contact handover dodgem   # or golf, kick, lid
# Grips.jpg: tumbling bodies against the ground, and hands on the four handles. Exit 1 past the limits.
"$app" --contact fall 0/4       # then 1/4, 2/4, 3/4, about a minute each; or one of roof hill sling spill golf dodgem; raw leaves out the final flattening, frames draws every other tick as a 60 Hz screen does
"$app" --contact fall hikers    # only the three who wear a rucksack: arms inside it, bone lengths; add trace to list the ticks
"$app" --contact fall shots hill 1   # stills for performer 1, .build/fall/; @804 for one tick from three sides
# Slump.jpg: people in the crowd who have been knocked over, against the ground they lie on. Exit 1 from 5 cm.
"$app" --contact folk           # or one of street yard golf, then 0/3, 1/3, 2/3
"$app" --contact grip           # or one of cart dodgem golf tow
"$app" --contact grip shots cart 1   # .build/grip/
# Marshal.jpg: how close late swings bring the carts to the marshal, and how suddenly he moves. Exit 1 past the limits.
"$app" --contact crew bar       # or bail, brake, ride, feint, about 10 s each; no name runs all five
"$app" --contact crew shots     # fixed-lens stills, .build/crew/
mkdir -p .build/contact
"$app" --contact shots car     # fixed-lens stills, .build/contact/
"$app" --portrait
"$app" --events
# Settlement, pad/keyboard replay switches, impact film and reduced motion. No career writes.
"$app" --cuts
ffmpeg -framerate 24 -i .build/screen-timeline-%03d.jpg -frames:v 36 -an -c:v libx264 -pix_fmt yuv420p -crf 16 .build/Take.mp4
"$app" --street
"$app" --street cut
"$app" --bruises
"$app" --reaction profile  # Four actors from the side, .build/f02/side-*.png
"$app" --reaction macro 80 # CloseUps.jpg: eyes, lips, teeth and tongue from close up, with 80 points of injury
"$app" --acting            # full figures through one knock, four performers from three sides, .build/acting/
"$app" --acting blood      # Nosebleed.jpg, last row: four heads held six ways, where the blood runs and lands, .build/blood/; exits 1 if it runs uphill or into an eye
"$app" --cutaway           # one take and replay per event, what the replay cuts to, .build/cutaway/; add roof, canyon, yard, street, arena or golf for one, and for roof, arena and golf the second at which the performer lets go, e.g. golf 7
# LowAngle.jpg: roof 2.9, arena 2 and golf 9, the same replay frame before (left) and after (right). Shots "from the ground" lie beside a
# face that is pressed into it. CLAIMS_PLAIN=1 leaves out the reactions to small knocks, for comparison.
"$app" --cutaway roof 2.9
CLAIMS_HURT=78 "$app" --cutaway roof 2.2   # Nosebleed.jpg: with a bleeding nose (45 points by default), plus the blood on the ground as roof-floor.jpg
CLAIMS_HURT=78 CLAIMS_VEIL=1 "$app" --cutaway roof 2.4   # ClearView.jpg: also prints, frame by frame, how much of the face is behind the cart or the set
"$app" --contact tumble rim      # eight slingshot throws onto the edge of the pool; add kit, or frames for 60 Hz
"$app" --contact tumble shots rim 1 325   # PoolEdge.jpg, top row: seven stills round that tick, .build/tumble/
"$app" --reaction video  # 145 frames per actor, 60 Hz simulation, .build/f02/
"$app" --lighting face   # tow HUD off/on for live portraits, reports window visibility
# Reproduce Dodge.jpg (right column). The approach is scripted and off camera.
"$app" --street dodge
"$app" --street dodge 2   # the old lady with the cane, or any other passer-by by number
# Drape.jpg pairs the old and current meshes at the same simulation ticks.
# CaneRecovery.jpg compares the wrist, planted shoes and skirt at 0.5, 5.5, 7 and 8 seconds (before left, after right).
"$app" --street rise video
# Lady.jpg: the woman with the cane, old above, new below. Prints how much leg shows through the skirt and how the hand sits on the stick.
# Hem.jpg compares frames 400, 520, 912 and 1120 before (left) and after (right).
# Actor 2 checks average and worst-frame skirt coverage in four movement phases.
"$app" --street lady            # add "- 4" for another passer-by by number
"$app" --street lady shots 2    # stills in .build/lady/; CLAIMS_TICK=432 adds one that many ticks after the knock
ffmpeg -framerate 24 -pattern_type glob -i '.build/rise????.jpg' -frames:v 289 -vf scale=1280:-2 -an -c:v libx264 -pix_fmt yuv420p -crf 16 .build/Rise.mp4
ffmpeg -framerate 24 -i .build/dodge-%03d.jpg -frames:v 48 -an -c:v libx264 -pix_fmt yuv420p -crf 16 .build/Sidestep.mp4
# Windowed, 30 warm-up updates and 121 sampled updates per mode.
# SceneKit didRenderScene intervals include scheduling, not GPU duration or display refresh.
"$app" --lighting
# Real presentation times for one event: checkout, duel, downhill, airmail (default), rushhour, riot, parole or district.
# Uses a dedicated SCNRenderer + Metal layer and does physics, posing, graphics and drawing on one thread, one after the
# other. The game draws on SceneKit's own thread, so it has more room than this. Keep the window visible and in front.
# Exit 2 means Metal could not provide enough presentation timestamps.
"$app" --present
"$app" --present parole
"$app" --present face full  # Tow with a live portrait every frame
"$app" --present face       # Tow with adaptive portrait reuse, as in the game
# Where a frame goes, off screen, so it also works behind the lock screen: physics, posing, graphics, encoding, GPU.
"$app" --pace                # every event, or add one name and a number of frames
"$app" --pace beat parole   # a new frame every 60th of a second without waiting for the chip: refreshes missed, worst frame; PACE_TRACE=1 says where a slow one went
scripts/first-run.sh --pace beat rushhour 330   # the same with no shaders kept from earlier runs, as after an update; writes only to a temporary folder
"$app" --pace portrait       # the reaction window drawn without waiting against snapshotAtTime, exit 1 unless identical
"$app" --pace draws rushhour # how many pieces the set hands SceneKit, and which branches they come from
"$app" --pace stills parole  # five fixed frames in .build/pace/, for comparing two builds pixel by pixel
"$app" --pace ink            # kept lettering against freshly drawn lettering
# The whole 940 m tow in real time, one line per street.
"$app" --lighting street
# Air Mail's block from fixed cameras: yards, the five passers-by, one of them getting up (0-4).
"$app" --block yards
"$app" --block people
"$app" --block rise 1
"$app" --block rise 1 video   # .build/block-v*.jpg, 24 fps
# 260 launches: counts frames where the lens is inside a building or looks through one.
"$app" --block lens
"$app" --street cargo    # Cargo.jpg, fixed camera, falling mailbox versus a parked sedan
"$app" --street mail
"$app" --street mail video
ffmpeg -framerate 24 -i .build/mail-frame-%03d.jpg -frames:v 48 -an -c:v libx264 -pix_fmt yuv420p -crf 15 -movflags +faststart .build/MailRun.mp4
mkdir -p .build/ride-reel
"$app" --street ramp video
ffmpeg -framerate 24 -i .build/ride-reel/%04d.jpg -vf scale=1152:648 -frames:v 385 -an -c:v libx264 -crf 18 -pix_fmt yuv420p -movflags +faststart Ride-Cam.mp4
mkdir -p .build/tow-reel
"$app" --street cut video
ffmpeg -framerate 24 -i .build/tow-reel/%04d.jpg -frames:v 385 -an -c:v libx264 -crf 18 -pix_fmt yuv420p -movflags +faststart RushHour-Turns.mp4
mkdir -p .build/descent
"$app" --hill-take
"$app" --hill-take opening        # Kickoff.jpg: countdown, boot and landing; add side, front or rear for a camera nailed to the slab
"$app" --hill-take portrait       # Stagehand.jpg: the kicker from four sides, waiting, kicking and cheering
"$app" --hill-take portrait near  # Collar.jpg: collar and cuffs from close by
"$app" --hill-take portrait far   # is he still there, looking back from 25, 40, 70 and 110 m down
"$app" --hill-take hold 0.5   # keeps to one line and into the boulders, one still a second, prints time and pay
```

手柄测试使用 Apple 可写快照，覆盖按键、摇杆、扳机、项目切换和断连。场景测试输出 JPEG，下山演示在 .build/descent 逐帧输出，可用 ffmpeg 以 30 fps 编码。

### 复现选关演示

构建后运行以下命令，导出包含连续切换、反向选择、进场和返回的五秒无声演示。导出时强制启用动效。离线截图不反映首次加载耗时或实时帧率。

```sh
"Claim Denied 2027 - Rooftop.app/Contents/MacOS/Claims" --motion
ffmpeg -framerate 30 -i .build/motion%03d.jpg -frames:v 150 -an -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart MenuMotion.mp4
```

## 复现购物车演示

以下命令从原生渲染器导出第一回合的确定性画面，需先构建。导出的 30 fps 无声片段用于核对动作，不能用来测量实时帧率。

```sh
mkdir -p .build/take
"Claim Denied 2027 - Rooftop.app/Contents/MacOS/Claims" --preview duel stop  # .build/c06, live and replay
"Claim Denied 2027 - Rooftop.app/Contents/MacOS/Claims" --take duel
ffmpeg -framerate 30 -i .build/take/%04d.jpg -frames:v 300 -an -c:v libx264 -crf 17 -pix_fmt yuv420p -movflags +faststart Rooftop-Duel.mp4
```

[查看跳车和碰撞画面](Contact.jpg) · [分阶段计划](PLAN.md) · [场景改前与改后](Comparison.jpg) · [人物和场景来源](Assets/NOTICE.md)

Mac 试玩版由 Objective-C++、SceneKit 和 C++17 组成。共享模拟代码在 Unreal/Source/Claims/Stunt.h。Unreal/Claims.uproject 是尚未编译的 UE5 接入工程，包含可供蓝图调用的组件，尚无游戏地图。legacy 保存早期 2D 实验。参考视频仅在本地使用。

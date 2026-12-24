# Claim Denied 2027 协作交接


> **用户长期要求（2026-12-18，Codex 与 Claude 都要遵守）：**「细节打磨都是要参考原版视频的，可以有更多创新但是不能少细节，记住」。每轮开工前先逐帧列出该玩法在原版视频里的细节，完工时逐条核对。没做到的写进 BACKLOG。创新加在原版细节之上，不能代替它们。

> **全游戏长期 UI 要求（2026-12-19）** 简洁、精致、有克制的黑色幽默。颜色跟随环境、玩法和情绪，不强制黑白。保持排版层级、色彩语义、按键提示和可逆动效一致。每屏突出一个重点，明细按需展开。笑点用大字短句，匹配实际事件，风险、确认和费用始终明确。所有新旧界面都按此方向打磨。

## 接手位置

- 最新实现 `f195fb5`（Claude，LIGHT-04）。看 [NightSets.jpg](NightSets.jpg)，每两列左昼右夜。布光全在 Mac/NightSets.h：looks[] 是各场地的夜间参数，wire*() 装灯，apply() 在白天逐值还原，shoot() 只在新一条开拍时读取时钟，所以回放不变光。重拍入口要调用 Dark::shoot()，新场景的同步函数要调用 nightFollow()。建场景前先 Dark::rest()，否则会把夜光抄进新场景。地面光斑用 glowPool()，它跳过雾并输出 alpha 0，换成普通加色材质会被环境光遮蔽画出黑边。改动后跑 --nights 12 1 与 --nights seen，封面用 CLAIMS_HOUR=1 --covers 重渲。
- 较早实现 `5180cc9`（Claude，MOTION-02）。看 [Handover.jpg](Handover.jpg)，左四格旧、右四格新。碰碰车弃车先走 Bumper::perch() 的 38 拍起身，再交给布娃娃；climbTime 必须是整拍数，否则最后一拍会吃掉起跳速度。车在起身途中掉下楼时立即放手。Bumper::resolved() 在楼沿附近每 0.2 秒往前推演一次，判断会不会滑下去。Mac/Runner.h 的 Stance::between() 记录“有支撑姿势”和“松开姿势”的关节差，ease() 逐渐放掉它；两边必须用同样的 held 和鞋底设置，否则第一拍会伸手。脚踝转轴取自 level，别改回 cross(dir,up)，脚尖过垂直时会翻面。试过给膝肘加固定折叠轴，跳变反而更大，已撤回。改动作后跑 --contact 四组、jumps 和 handover。余项见 MOTION-03，下一条 READY 为 LIGHT-04。
- 较早实现 `3de7909`（Claude，LIFE-04）。看 [NightCall.jpg](NightCall.jpg)，前三行左旧右新，末行夜间街道和露台。时间规则全在 Schedule.h，只通过 Career 的 settle、sleep、治疗和抢救推进，别在界面层改 clock。payout() 和 roofFall() 要传 Sheet 的项目编号，漏传就领不到通告费。夜间灯光在 Mac/Night.h 的 lightTown()，darkness() 分级变化；用 flattenedClone 合并带旋转父节点的模型会丢灯，要先单独拍平再登记。改灯光后跑 --district hours 9 19 1，改界面文字跑 --layout，改存档跑 --saves。测试里睡完觉要再推进约 1.6 秒，等黑场淡出后按键才有效。余项见 LIGHT-04，下一条 READY 为 MOTION-02。
- 较早实现 `1515eda`（Claude，MOTION-01，步态与脊柱的底子在 `6c066a1`）。看 [Motion.jpg](Motion.jpg)，左四格旧、右四格新。Mac/Runner.h 的 flex() 分配骨盆、腰、胸的转动，hung() 让瘫软的小腿、脚和前臂跟随上一节肢体，别改回各自独立定向，否则会一拍内翻转蒙皮。坐着的人要设 Extra::seated，踩在车上由 ride 抑制骨盆转动，漏掉会让腿穿进座椅或车篮。走跑曲线在 Gait.h，转身限速在 Career.h 的 District::aim()。改动作后跑 Tests/gait.cpp、Tests/career.cpp、--contact 四组和 --contact jumps，再用 --homes walk、--district run 出连续帧。室内步速已降为 1.9 米/秒，写死时长的脚本要按 District::pace 换算。本轮锁里登记的任务仍是 LIFE-04，实际做的是 MOTION-01，余项见 MOTION-02。
- 较早实现 `7ece579`（Codex 开工，LIFE-03；Codex 因额度用完中断，经 Rock 同意由 Claude 接手，沿用原锁和 run）。看 [Terrace.jpg](Terrace.jpg)，前三行左旧右新。Mac/Villa.h 是别墅，Mac/Terrace.h 管露台、玻璃反射和灶声，Mac/Textile.h 是织物，可走范围在 Career.h 的 roamVilla()。玻璃是竖起来的 SCNFloor：材质加着色器修改就会失去反射，实际画出来是标称尺寸的两倍，镜后的东西要用 unmirrored() 排除。室内遮蔽偏置在 Mac/District.h 单独设为 .07–.12，改回 .025 会让新沙发和露台发黑。截图比较前先确认两图像素尺寸相同，遮蔽结果随显示器 1x/2x 变化。坐姿和扶手高度由 fitBody() 按绘制出的身体拟合。改动后跑 --homes clip、--homes terrace。下一条 READY 为 LIFE-04。
- 较早实现 `efaaa4f`（Claude，UX-05）。看 [Extremes.jpg](Extremes.jpg)，左旧右新。所有偏好读写走 Mac/Life.h 的 prefs，启动读取集中在 main.mm 的 loadSaves()，新增存档字段请放进去并给 Mac/SaveCheck.h 加一步。最佳纪录只存在 Sheet::records，原来的 best、hillHigh、streetBest 已删，结算页用 Sheet::standing() 显示。改任何界面文字后跑 --layout（约 15 秒），它靠 type() 记录每行文字，纸张内容按 sheetNow 单独检查，但不检查文字与图标、场景的遮挡，仍需看图。改存档后跑 --saves。下一条 READY 为 LIFE-03。
- 较早实现 `f976ef8`（Codex，CART-06）。[停车对照](BrakeReplay.jpg) 左旧右新。Game::shuffle 控制场务脚步，Mac/Crew.h 烘焙 48 帧，停车回放按 tape.back().stopped 选择整局机位，--preview duel stop 检查实战及回放。下一条 READY 为 UX-05。
- 较早实现 `535c4e5`（Codex，GOLF-06）。[九号旗](GolfPins.jpg)、[侧翻左旧右新](GolfImpact.jpg)。Golf::pinCount 由 holes 推导，收旗方向与时间随回放保存。panelled 按滚转轴计算接触点速度，knock 双向传递碎片冲量。改动后跑 Tests/golf.cpp、--golf pins、--golf roll、--contact golf。余项 GOLF-07、GOLF-08，后续见 CART-06。
- 较早实现 `711d856`（Claude，GOLF-05）。看 [GolfCart.jpg](GolfCart.jpg)，左旧右新。球车在 Mac/GolfCart.h：build() 画车，settle() 按绘制出的身体找坐姿，pose() 摆手脚，solids() 是接触检查用的实体，改车身要同步 Golf.h 的 panels、corners。车身朝向取自 Golf::world() 的基向量，别改回 eulerAngles，那个顺序在掉头后会把俯仰和侧倾弄反。Golf 新增 sway、swing（身体晃动）和 lift（侧翻时抬到最低点贴地），都随录像保存。Scenery.h 的 skin() 现在先反相遮罩，因为 RGBZero 把白色当透明；新增带遮罩的植物直接用它。镜头前的物体用 veil() 网点淡出，不再改透明度。改动后跑 --contact golf 和 Tests/golf.cpp。后续见 GOLF-06。
- 较早实现 `80bda3b`（Codex，TOW-07）。[拄杖恢复对照](CaneRecovery.jpg) 左旧右新。Kerb::Stick 随模拟和回放更新，Runner 的 pavement 只对行人启用，裙摆跟随解算后的膝踝。改动后跑 --street rise video 和 --contact。下一条 GOLF-05，按用户要求重点对照 Game Base 00:50–01:06 的车身受力、跳车布娃娃和场地。
- 较早实现 `91dd5b7`（Claude，BODY-05）。看 [Seats.jpg](Seats.jpg)，每两列左旧右新。碰碰车车身在 Mac/Dodgem.h：座舱、尾罩车名、电弧和 Seat，座椅按绘制出的身体前后滑动、垫高、补靠背，改车壳必须同步 floor、under() 和 ContactCheck.h 的 carSolid。人物腿和手臂在 Mac/Runner.h 用 hinge() 按真实骨长求解，够不到时抬脚跟，不再拉长骨头；物理腿长 .79 米比扫描的 .749 长，这是旧拉伸的来源，别靠改物理去修。滑板脚在 Mac/Street.h 移到井盖边缘以内，只改绘制，移 Tow.h 里的脚会让 Tests/tow.cpp 断言失败。Stunt.h 和 Tow.h 只加了供绘制查询的函数。改人物、服装或载具后跑 --contact（约 100 秒，超限返回 1）。余项在 BODY-06，当时下一条为 TOW-07。
- 较早实现 `7b8ba0e`（Codex，FACE-03）。[四人侧脸](FaceProfiles.jpg) 左起同一时刻旧、新、撞击闭眼与反应窗。Mac/Reaction.h 使用头部局部视线，Face::canHold 限定画面复用，离线截图仍逐帧。锁屏时无法测前台 FPS，见 FACE-04。全身角色与几何另见 FACE-05。
- 较早实现 `0d34899`（Claude，LIFE-02）。看 [Rest.jpg](Rest.jpg)，前四行左旧右新。姿势在 Unreal/Source/Claims/Rest.h：stand、sit、lie 三个关键姿势，recline() 按时间插值，骨长保持不变，wear() 给出每个扫描的背、臀、掌厚度。District::errand 是 Idle / Bed / Stove，asleep 为真才由 Mac/Home.h 的 homeEvents() 结算休息并存档，别挪回按键处。Mac/Bedding.h 的 Bedding 按真实蒙皮顶点压出凹陷，Hob 管火、锅盖、蒸汽和黑烟。黑烟用正片叠底混合，普通透明混合下深色贴图几乎不显示。床面高 0.50 米，改高度要同时改 Rest::bed。家具用 Blinn、人物用 PBR，灯离人近会过曝，所以躺下时调暗床头灯。存档格式未变。
- 较早实现 `c62693c`（Claude，CART-05）。看 [PushOff.jpg](PushOff.jpg)，前三行左旧右新。步态在 Stunt.h：footing 从双脚站立（0）过渡到踩架蹬地（1），kick() 管右脚着地与摆动，着地时锚定世界坐标，腿到极限就离地。旧的跑步动画剪辑、travel 和 gait() 已删除。不上车时按住刹车停稳 0.7 秒即 stopped，松开则继续推。Duel::verdict() 判回合胜负，双方都停稳时比 barGap，其余比金额。pullback 只驱动 main.mm 的楼沿外镜头。改推车姿势会改变弃车结果，固定出手时刻（测试 522，--district 500，--take 522，Ed 484/500/528）要一起复核。本轮按协调者安排先做 CART-05，锁内任务已从 LIFE-02 改为 CART-05，这不是 Rock 本人的批复。
- 较早实现 `3ffe2e8`（Codex，UX-04）。见 [Scorecards.jpg](Scorecards.jpg)。七项纪录由 Sheet::submit 在实局结算时更新。下山码数取触地时的水平位移，连击由 Canyon::chainPayment 统一计费和提示。急诊页 I / RT 展开明细，阅读期间暂停强制换角计时，A 直接继续。保留心电和评论时序。验收 --screens、--economy、--pad-test、--cuts。
- 较早实现 `a0ae68f`（Claude，CART-03）。看 [ParkingDuel.jpg](ParkingDuel.jpg)，左旧右新，同一模拟帧。Ed 的打法在 Duel.h 的 plan()，只取决于回合和比分，停车距离在 target()，制动距离用 stopping() 估算；改拖脚减速度须同步 stopping()。急刹低挂由 Stunt.h 的 skid 驱动，改髋部位置后要看 --preview 打印的 grip stretch，必须小于 1（physics grip gap 查不出渲染手臂超伸）。停稳后 rest 大于 0，ride 反向走回 0，人下车站直。Mac/Scrape.h 有两路声音，停止时用 hush()。--preview duel 会打印两路音量与声像。下一条 READY 为 UX-04。
- 较早实现 `be2e6e2`（Claude，GOLF-04）。看 [GolfSets.jpg](GolfSets.jpg)：首行 --golf statue 同机位第 48、60 帧旧/新交替（新增扬尘，背景多了城堡），第二行 --golf fort，末行 --golf shark。Golf.h 新增 sets[]（Set：中心、朝向、半尺寸、下沉），setBase/setLocal/setWorld 换算，setPush 供车与身体碰撞；smashed 与 paidStatues 的第 3、4 位是城堡和鲨鱼，各 $600，计入 statuesBroken。碎块是 blocks[][]，扬尘是 puffs[]（dust()），都在 Golf 内，回放重算。knock() 处理碎片与车斗、所有人肢体、彼此的碰撞，只改碎片。coming() 优先返回真会擦身而过的来物，并标出是否为有人驾驶的车；只对有人驾驶的车 bracing 挡车。干草地抓地 9.5（沙 5）。注意：Tests/golf.cpp 的 90 秒正弦路线对物理很敏感，改抓地或布景后先跑 ./test.sh。
- 较早实现 `c747083`（Codex，GOLF-03）。见 [GolfLens.jpg](GolfLens.jpg)。跟车距离保持稳定，遮挡物按视线淡出。Mac/GolfAudio.h 合成电机、轮胎、涉水声，翻车判定在 Golf::bail 记下，避免主动跳车后空车翻覆误播。--golf long 和 --golf stress 离线核对镜头。真人试听、前台性能和接触见 GOLF-05。
- 较早实现 `f09c3a2`（Claude，GOLF-02）。看 [Groundskeepers.jpg](Groundskeepers.jpg)：前两行同帧上旧下新，第三行场务挡车、被撞趴在车头，末行侧翻与雕像碎裂。人员在 Unreal/Source/Claims/Golf.h 的 posts[]、Person，复用 People 的 balance/evade/release/recover/complain，新增 People::halt 蹲身挡车。被撞后 topple() 用地形、水、scenery()（树干、印章、雕像）与 cartBox()（车斗、座椅靠背、车顶，车头上方敞开）求解。只在 Drive 时计入场务与会员，空车撞到不算钱。碎片是 Chip（p、v、e、w），burst() 发射，fly() 处理地面与水。翻车用 roll/rollRate 绕一侧轮胎转动，world() 已含此旋转，绘制用 world({}) 与 bank+roll。录像改为 GolfTape：只存输入，每 480 拍存一份完整 Golf，回放重算，所以状态必须全在 Golf 内。--golf keeper|roll|statue 固定机位复现。下一项 GOLF-03。
- 较早实现 `fb44e44`（Codex，GOLF-01）。[高尔夫车实机](Golf.jpg) 第六张卡，数字 7，键码 26。Unreal/Source/Claims/Golf.h 固定步长运行，Mac/GolfScene.h 的 Links 读取实时或录像状态。按 E / RB 离座后以演员为镜头目标，3.6 秒后只结算一次。--golf video 与 Tests/golf.cpp 复测。球场地面与物理共用 height()。新道具须同步碰撞与相机，新增状态放 Golf 内，禁止回放发钱。下一项 GOLF-02。
- 较早实现 `2595968`（Codex，TOW-06）。[同机位裙摆对比](Drape.jpg) 上旧下新。Drape.h 以角色本地坐标沿髋、膝、小腿生成网格，Mac/KerbScene.h 更新法线。--street rise video 导出连续画面，命令见 README。下一条 GOLF-01，剩余街道问题见 TOW-07。
- 较早实现 TOW-05（Claude，见 git log）。看 [Traffic.jpg](Traffic.jpg)。车辆刚体在 Unreal/Source/Claims/Vehicle.h 的 Chassis（p、yaw、slip、w、spread，impulse()/move()/tyres()）和 crash()/overlap()；Tow 与 Yard 都用它，所有状态在对象内，回放逐位一致。改 shape() 必须同步 Motor.h trim() 与 vehicles.py。Tow::heading(i) 现在是成员函数（各车实际朝向），静态车道方向用 laneHeading()。行人起身在 Tow::stir()/rise()，复用 People::recover()。新砖楼 walkup()、棚屋 shed() 在 Mac/Suburb.h，地块逻辑在 Street.h block()，山坡 rollingHills() 每帧跟随镜头。`--street rise` 固定机位看老太太倒地起身，`--street sights 9` 沿街侧视。剩余见 TOW-06。
- 较早实现 `fd7cbc9`（Codex，BODY-04）。[住宅实机](Interiors.jpg) 前两行左旧右新，末行为厨房与阅读座。别墅床在右，阅读灯在左，A / 空格控灯，X / R 坐下和起身。公寓床左厨右。Mac/Interior.h 生成材质和别墅，Mac/Home.h 管公寓和室内 HUD，Career.h 管走道，Mac/District.h 管坐姿和镜头。--homes 可复测。[表情对照](Acting.jpg) 第一列是上版峰值，两种模型的标定共用 Mac/Landmarks.h。BODY-05 接续未完成的载具与服装接触检查。
- 较早实现 `8fb7a22`（Codex，FACE-02）。[反应窗](Expressions.jpg) 第一列为旧版峰值。[住宅改造](Windows.jpg) 左旧右新。四人标定现已移到 Mac/Landmarks.h，单位毫米，原点在 y=1.6 米。Mac/FaceCam.h 驱动网格和着色器，Face.h 的视线先于头部。--reaction video 复测。--lighting face 窗口不可见时仅供排查开销。室内朝向在 Mac/District.h，房间几何在 Mac/Home.h，改布局须同步 Career.h 的走道，进门和读档均传 life.home。--homes 验证两种户型。
- 较早实现 `49bdee1`（Codex，LIFE-01）。[住所实机图](Homes.jpg)。Mac/Home.h 绘制公寓与别墅，Mac/District.h 管进出与床边操作，Career::restPoints() 统一预览和实际恢复。住宅资格请用 residence()，owned(Flats) 也会在已买别墅时返回 true。district.v1 新增 room 和 rested，重载定位室内入口。--homes 可复测，原档不变。
- 较早实现 `1cc22a0`（Claude，AIR-05）。看 [Recovery.jpg](Recovery.jpg)，左旧右新。爬起动作在 Unreal/Source/Claims/People.h 的 Recovery、key()、recover()，由 Yard::stir() 决定何时起身，状态随回放逐拍复制。落水、压在物件上、四周没有空位或演员在 1.1 米内时会继续躺着。shrubs[] 只产生阻力和托举，不是硬物；野餐桌加在散件数组末尾，以后也只能往末尾加。路人换扫描脸靠 Mac/Runner.h 的 extra，调用 animateRunner 前设置，之后必须清空。玩家正在用的扫描不会出现在路人身上。clearView() 让镜头绕开泳池小屋、修车铺和工棚，改这三处建筑尺寸时同步改 houses[]。`--block yards|people|rise [0-4]|lens` 用固定机位复测。
- 较早实现 `b5a3366`（Codex，UX-01）。[转场对照](TakeCuts.jpg) 左旧右新。Mac/main.mm 的 toggleReplay 在输入当拍清除收据，drawPlayback 只读取录像，回放不能重新发钱或触发解说。牵引的进度从实际重建的检查点开始。结算整层渐入 0.24 秒，立即展开明细会跳过渐入。--cuts 复测，导出方法见 README。
- 较早实现 `06ac7fa`（Claude，VO-03）。35 句结局台词已补录，存在 Assets/Booth。重录单句用 scripts/booth.py render 句名，命令见脚本开头，模型在本机 ~/.cache/huggingface，不进仓库。录完跑 scripts/booth.py check 和 `--booth`，后者走真实播放路径但在出声前停止。
- 较早实现 `3d6fec5`（Claude，UX-03）。看 [Menus.jpg](Menus.jpg)。Mac/Sheet.h 放通告单、演员档案、设置与暂停页，玩法步骤和按键只在 page() 里改。HUD 公共部件在 Mac/Broadcast.h：tile() 与 tileX() 画目标图标行，earnings() 画右上角收入，banner() 是唯一的提示条，controls() 画对局右下角按键（主操作放最后一行），footer() 画整页底部按键，金额一律用 cash()。新界面请复用，不要再写固定坐标。减少动态效果的偏好存为 motion.reduced，系统设置优先。`--screens` 用模拟手柄和键盘走一遍菜单、设置、暂停和街区，截图存到 .build/screen-*.jpg。
- 较早实现 `6751fd2`（Codex，LIGHT-02）。[同镜头左旧右新](Grounding.jpg)。车轮接触影按篮筐俯仰投到屋面，勿再挂到车上。峡谷和庭院在场景初始化时写入顶点色。Mac/Suburb.h 屋顶同时用于牵引街区。弹弓 --present 单独用 SCNRenderer 和 CAMetalLayer，无 HUD。窗口不可见时不能测实际呈现，详见 LIGHT-03。
- 较早实现 `88ef103`（Claude，VO-02）。看 [Lines.jpg](Lines.jpg)。台词、主持人和结局分类在 Unreal/Source/Claims/Commentary.h，前 11 行的顺序与 Mac/Booth.h 的 Cue 对应，不能改。各模式的 ending() 判断结局，只有实时结算时调用一次 Booth::verdict()，绘制只用 Booth::caption()，不会重新选句。没有 WAV 的台词只显示字幕，目前没有这样的句子。加台词后跑 Tests/commentary.cpp 和 `--booth`（24 种结局与开拍截图，存到 .build/booth-*.jpg）。scripts/booth.py 负责生成、统一响度和转写核对，权重已在本机缓存。
- 较早实现 `689998a`（Claude，TOW-04）。看 [LongHaul.jpg](LongHaul.jpg)。滑板路线为 940 米、九段直路、八个弯，平面图在 Unreal/Source/Claims/TowRoute.h 的 namespace Street，前 163 米布局未变。坡道用 ramps[]，加坡道只改这里。traffic[] 的对向车按 Route 的 start 计时，固定路线会在指定里程与它相遇；改车、花坛、sites[]、beats[] 后先跑 Tests/tow.cpp，人行道必须留出通路。回放改为 TowTape.h：只存输入，每 480 拍存一份完整 Tow，其余重新计算，所以 Tow 的步进必须保持确定性，状态不能放到渲染端。Mac/Street.h 按街块合并网格，超出雾距的隐藏。Mac/Runner.h 的蒙皮分 8 块并行。`--lighting street` 实时跑全程并逐段报时，`--street dodge 2` 看老太太。
- 较早实现 `e194327`（Codex，LIGHT-01 + 用户要求的路人动作）。[左旧右新](Dodge.jpg) 用 --street dodge 复现右列。People::balance 管转身、支撑脚、迈步、躯干与手臂跟随。Kerb 和 Yard 共用 People::release，保留上一拍各关节位置供布娃娃接管，别再统一清成根节点速度。WalkerShade 按脚踝和髋部高度落影。--lighting 在临时窗口跑六关，读数是 SceneKit 回调间隔，见 [固定镜头](Lighting.jpg) 和日志。
- 较早实现 `816ffcc`（Codex，TOW-03）。[邮箱碰撞对照](MailRun.jpg) 见 Kerb::knock、roll 与 Mac/KerbScene.h。支柱的方向、角度和角速度保存在 Prop 中，不能再跟着箱体转。[反应窗伤势](Bruises.jpg) 根据 FaceMap 标定计算顶点颜色。牵引回放走 Tow::startInjury，避免再次累加结算后的伤势。治疗只改原有 injury 字段。--street mail video 和 --bruises 可复现。
- 较早实现 `0a4848e`（Claude，AIR-04）。看 [Block.jpg](Block.jpg)。行人通用代码（姿势、骨骼互撞、动量交换）在 Unreal/Source/Claims/People.h，Kerb 和 Yard 共用；滑板关仍用原来的 Tow::collide，数值未变。弹射关的行人、狗、花、秋千、篮筐都是 Yard 的成员，随回放逐拍复制，不要放到渲染端。Yard::yield() 每拍一次，处理会让开的东西；contacts() 每次求解处理硬物。posts[] 的 notice 减 reaction 是行人可用的躲闪时间，调大后就几乎撞不到人。solids 只能往末尾加。撞人每人扣 $120。向日葵和网用 YardScene.h 的 Painted 画成单个网格。flattenedClone 合并后的背景不受车库小灯影响，车库亮度靠材质 selfIllumination。`--air neighbour|bather|mechanic|courier|worker|dog|flowers|swing|hoop` 可重现。
- 较早实现 `0837caf`（UX-02）和 `e24f14e`（AIR-03、VO-01）。看 [Booth.jpg](Booth.jpg)。收据 I / RT，街区 Tab / LB。左侧按本局最强身体撞击显示模拟 X 光，右侧账单，合起还原。不要用车速猜伤处。Mac/Receipt.h 与 XRay.h 共用一条动画时间线。
- Mac/Booth.h 管理离线两人配音。Ryan 主持开拍、事故与双车胜利，Aiden 负责医院、经济、暂停和换角。避免恢复系统朗读。只在实时事件触发，不在绘制或回放里发声。Mac/FinalTake.h 按 bankrupt() 区分普通欠费与救活，forcedRestart 仅控制自动继续。暂停 Return / Menu，暂停中 M / X 切换评论音量。

- 较早实现 `285cbdd`（Claude，TOW-02）。路边物件与行人的布局和物理在 Unreal/Source/Claims/Kerb.h，画面在 Mac/KerbScene.h，Tow 通过 stepKerb()、rideThrough()、strikeProps() 调用。所有状态必须留在 Tow 内，回放按拍复制整个对象。goal(0) 是骷髅，规则是我们暂定的。改 sites[] 或 beats[] 后先跑 Tests/tow.cpp，22、99、163 米处有花坛，物件别放在它们旁边。`--street kerb` 重现撞桶，`--street folk` 重现撞人。
- 较早实现 `4ee29e9`（Claude，CAR-01）。车型尺寸与质量在 Vehicle.h 的 shape()，渲染尺寸在 Mac/Motor.h 的 trim()，两处车型顺序必须一致。模型朝 -z。motor() 造车，crumple() 按凹痕推车身和玻璃，spinWheels() 转车轮。车漆遮罩在打包贴图的红色通道，借 emission 传入着色器后清零。traffic[] 中 |x|>5 的是路边停车，不计擦身奖金；加车时先跑 Tests/tow.cpp，固定路线不能被挡。Yard 轿车已按车型碰撞（TOW-05）。`--street crash` 重现撞车。
- 较早实现 `f2b20e4`（Claude，AIR-02）。住宅弹射改为整片街区，物理与布局在 Unreal/Source/Claims/Yard.h，画面在 Mac/YardScene.h。离弹弓的距离为 -z。两边共用 Yard::solids 的顺序，改动数组前先查 YardScene 按下标取用的地方（11–14 温室基座，17–21 车库，22–23 白车）。一局三次发射共用一个 Canyon，落地停稳后 regroup() 回到 Ready，hits 为全局累计，throwHits 只算本次。圆环和包裹接口已删除。下山分支逐位不变。`--air glass|parked|smash|slide|pool|bay|traffic|forward [等待拍数] [video]` 可重现每个落点，traffic 用 60。
- 较早实现 `ea8eecf`（Claude，RIOT-01）。碰碰车越过楼边后先以边缘为支点翻转（Car::lean、teeter()），翻过去才算出局（drop）。resolved() 决定何时结算，弃车后要等身体停稳或坠楼，因此收尾不再固定 1.6 秒。vent[k].hit 表示通风机被撞松，broken 才是玩家计费。`--arena rim` 和 `--arena bail` 可重现边缘翻落和弃车坠楼。
- 较早实现 `ae47ac3`（Claude，AIR-01）。弹弓松手后先有约 0.3 秒的推送过程（Canyon::cradled()），身体由弹兜带着加速，结束时回到原来的抛物线，因此穿环难度基本保留。seat() 是蓄力坐姿，thrown() 是飞行姿势，tone 在首次碰撞前保持身体伸展。散落的包裹现在是实体。`--air` 可重现固定输入的整次弹射。
- 较早实现 `bcd4595`（Claude，TOW-01）。Tow::carve 是身体倾角，slide 是侧滑程度，都由物理更新，供姿势、镜头和摩擦声读取。张力上限由 38 改为 26，界面张力条已同步。转向力 27 配合抓地上限，改小会走不通内线草地。第一人称镜头跟随头部，改骑行姿势后要检查 `--street ramp` 有没有露出脸的内侧。`--street` 另有 cut、wide、letgo 三种演示。
- 较早实现 `f5397d9`（Claude，HILL-02）。Canyon::pinned 按实际位移判断卡住，不能用单拍速度，静止身体的求解步长仍约 0.9 m/s。
- 较早实现 `032a5d3`（Claude，HILL-01）。`Game::side` 是身体左右轴，由 trackRoll() 每拍更新，只供渲染；新的布娃娃模式要在步进末尾调用它，开始时按朝向设初值，换局部坐标时一并转换。`limbContacts()` 目前只用于 Canyon。
- 较早实现 `3d99e88`（Claude，CART-02）。Game::mount() 上车，ride 是上车进度，drag 是拖脚刹车，stopped 表示停稳结算（phase 也是 Result，但人没有倒地，判断布娃娃时要排除它）。letgo 只供渲染做离把过渡，不参与物理。擦痕存在 Game::marks，回放一致。声音在 Mac/Scrape.h。`--preview` 的 20000+n 帧为上车后 n 拍。
- 较早实现 `1b180f2`（Claude，BODY-03）。`Game::stature` 是身高比例，1 为 1.78 m。新玩法开局请用 Mac/Life.h 的 freshTow、freshHill、freshCars，购物车经 match.stature 传入；不要直接构造默认对象，否则身高和平衡会丢失。
- 上一实现 `0077b63`（Codex，ECON-02）。在 PR #2 的布局上，Mac/Life.h 使用 Receipt.paid 显示实际片酬，用职业副本预演抢救扣款。[旧六格验收图](Economy.jpg) 留作对照，新版见 Booth.jpg。保留存档种子 salt 和现有经济参数。
- 下一条 READY 是 LIFE-05，动作余项见 MOTION-03，服装余项见 BODY-06，下山余项见 HILL-03，推车剩余见 CART-04（待真人）、CART-07，高尔夫余项见 GOLF-07、GOLF-08。牵引滑板余项见 TOW-08。面部与性能余项见 FACE-04、FACE-05，住房见 LIFE-05，夜景余项见 LIGHT-05。弹弓街区剩余见 AIR-06（待真人试听和试玩）。VO-04 等真人试听，真实 Xbox 见 PAD-01。滑板关剩余见 TOW-05。454 组基线自 CART-05 起为 35 胜、最多 6 箱、峰值 15.74 m/s（此前 27 胜、11.89 m/s）。
- ECON-03 等待真人试玩反馈。实体 Xbox、配件穿插和实时 60 FPS 未验收。交接提交可用 git log -1 查询。

## 双方共用的流程

适用于本机同一 Git 仓库和关联 worktree。Codex 与 Claude Code 轮流写入。任何一方都可以接下一项，无需等指定人。此协议不启动另一个应用。用户最新指示优先。

1. **认领前只读。** 查看用户最新消息、`git status -sb`、`git log -5 --oneline`、`git worktree list` 和 `python3 scripts/handoff.py status`。检查是否有另一方正在写入或构建。即使没有锁，也要保留已有改动。
2. **从项目主工作区认领。** Codex 使用 `python3 scripts/handoff.py claim codex`，Claude 使用 `python3 scripts/handoff.py claim claude`。脚本独占本机共享 Git 引用，检查工作区，获取远端 main，只做快进同步，返回任务、起点和本轮 run 标识。保存自己刚获得的 run。认领失败时不要写文件、构建、改分支或更新日志。仅报告占用或具体阻塞。
3. **同步后重读。** 重读本文件、日志最新记录、队列、[PLAN.md](PLAN.md) 和 [README.md](README.md)。对照最近提交确认任务尚未完成。若别人已解决，直接验收并记录依据，避免重复实现。若最新用户指令与队列冲突，以用户为准，记录调整原因。
4. **实现和验收。** 遵循下方参考顺序，修改代码或资产。先检查 diff，按具体路径暂存，提交本轮实现。可用 `git -c user.name=RockENZO -c user.email=RockENZO@users.noreply.github.com commit -m "…"` 沿用仓库身份。不要提交本地参考视频、存档、导出帧或凭据。
5. **写交接。** 更新本文件“接手位置”，写明实现提交、剩余风险和下一步。将当前任务标为 DONE 或 BLOCKED，在日志顶部记录证据。未完成的大任务拆出有明确剩余范围的新 READY 编号，保留至少一条 READY。将三份文档一起提交。交接提交本身的哈希用 Git 查询。
6. **发布并交棒。** 运行 `python3 scripts/handoff.py finish 本轮run`。脚本检查记录、工作区与远端基线，正常推送 main，回读远端提交后释放本轮锁。用 status 复查。用中文汇报结果、证据、未验证项和下一任务。仅无修改且无新提交时可用 `python3 scripts/handoff.py cancel 本轮run`。
   常规授权（Rock，2026-12-19 原话）：“做完了就推送pr然后释放锁，不然codex不能接受继续下一轮推进”。Claude 和 Codex 每轮测试、构建通过后直接推送并 finish，不再逐轮等批准。测试或发布失败时仍保留锁并报告。

## 验收和设计约束

- 原版 Game Base 2007 是单人推车、双车对决、下山、弹弓和滑板的主要参考。Memory Card 只补充碰碰车。AI Will 只参考受力和写实度。未知规则标为试玩版选择。
- 保留 macOS 原生、Xbox、存档兼容和 UE5 接口。代码变更运行 `./test.sh`、`./build.sh` 和相关应用测试。改画面需检查实机同机位前后图，改物理需可重复模拟和动态验证。区分手柄快照与实体实测，区分离线导出和实时帧率。
- 坠楼按现有 85% 昏迷和 15% 清醒重伤回归，覆盖足额治疗、无钱自动换角、存档恢复和回放不重复结算。

## 中断与冲突

锁为 Git 本地引用 `refs/agent-handoff/active`，同仓库的 worktree 共享。锁只约束遵守协议的会话，独立克隆和外部编辑器不会被锁住。不要使用镜像推送。跨克隆冲突依靠远端快进检查阻止覆盖。

- 发现他人锁时只读退出。不要仅凭时间判断失效。先确认原会话、进程和构建都已停止，再核对 status 中的任务、基线、工作树和提交。只有已确认中断的会话才可由接手者沿用原 run 恢复同一任务。若仅有初始化记录且缺少 base，保留现场并报告。
- 发布失败保留锁与成果。网络恢复后可重试 finish。远端已推进时，先核对双方差异和任务是否重叠，保留本地提交，请求协调后再整合。不得强推、硬重置、清空工作树或藏起他人修改。
- 不要将任务交接与定时任务是否运行混为一谈。Claude Code 在打开项目并接到开发任务时执行认领。Codex 定时触发遇到占用则本轮跳过。

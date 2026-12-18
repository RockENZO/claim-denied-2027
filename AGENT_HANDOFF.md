# Claim Denied 2027 协作交接

## 接手位置

- 最新实现提交 `ab07e1d`（Claude，BODY-02）：Kit（Hiker）、Sam（Boxer）、Vic（Fisherman）都是独立的 Grab3D CC0 扫描，Max 保留原 Runner 扫描。眼线标定是用撞击闭眼帧扫描确定的。交接提交本身的哈希用 `git log -1` 查询。
- 经济重平衡 ECON-01 已实现（`1ba6e4e`，PR 分支 claude/project-thread-0p0vtb），Mac 端构建和应用测试未跑，记为 ECON-02，合并后优先验收。
- 下轮先做 [BACKLOG.md](BACKLOG.md) 第一条 READY（ECON-02 合并后可先做，否则 CART-01）。BODY-03 记录了配件穿插和体型物理差异。
- 风险：背包、雨衣下摆、拳击短裤与推车、座椅、滑板的穿插没有逐帧检查。三套扫描的物理参数（质量、身高）仍然相同。实机 60 FPS 和实体 Xbox 手柄仍未验收。

## 双方共用的流程

适用于本机同一 Git 仓库和关联 worktree。Codex 与 Claude Code 轮流写入。任何一方都可以接下一项，无需等指定人。此协议不启动另一个应用。用户最新指示优先。

1. **认领前只读。** 查看用户最新消息、`git status -sb`、`git log -5 --oneline`、`git worktree list` 和 `python3 scripts/handoff.py status`。检查是否有另一方正在写入或构建。即使没有锁，也要保留已有改动。
2. **从项目主工作区认领。** Codex 使用 `python3 scripts/handoff.py claim codex`，Claude 使用 `python3 scripts/handoff.py claim claude`。脚本独占本机共享 Git 引用，检查工作区，获取远端 main，只做快进同步，返回任务、起点和本轮 run 标识。保存自己刚获得的 run。认领失败时不要写文件、构建、改分支或更新日志。仅报告占用或具体阻塞。
3. **同步后重读。** 重读本文件、日志最新记录、队列、[PLAN.md](PLAN.md) 和 [README.md](README.md)。对照最近提交确认任务尚未完成。若别人已解决，直接验收并记录依据，避免重复实现。若最新用户指令与队列冲突，以用户为准，记录调整原因。
4. **实现和验收。** 遵循下方参考顺序，修改代码或资产。先检查 diff，按具体路径暂存，提交本轮实现。可用 `git -c user.name=RockENZO -c user.email=RockENZO@users.noreply.github.com commit -m "…"` 沿用仓库身份。不要提交本地参考视频、存档、导出帧或凭据。
5. **写交接。** 更新本文件“接手位置”，写明实现提交、剩余风险和下一步。将当前任务标为 DONE 或 BLOCKED，在日志顶部记录证据。未完成的大任务拆出有明确剩余范围的新 READY 编号，保留至少一条 READY。将三份文档一起提交。交接提交本身的哈希用 Git 查询。
6. **发布并交棒。** 运行 `python3 scripts/handoff.py finish 本轮run`。脚本检查记录、工作区与远端基线，正常推送 main，回读远端提交后释放本轮锁。用 status 复查。用中文汇报结果、证据、未验证项和下一任务。仅无修改且无新提交时可用 `python3 scripts/handoff.py cancel 本轮run`。

## 验收和设计约束

- 原版 Game Base 2007 是单人推车、双车对决、下山、弹弓和滑板的主要参考。Memory Card 只补充碰碰车。AI Will 只参考受力和写实度。未知规则标为试玩版选择。
- 保留 macOS 原生、Xbox、存档兼容和 UE5 接口。代码变更运行 `./test.sh`、`./build.sh` 和相关应用测试。改画面需检查实机同机位前后图，改物理需可重复模拟和动态验证。区分手柄快照与实体实测，区分离线导出和实时帧率。
- 坠楼按现有 85% 昏迷和 15% 清醒重伤回归，覆盖足额治疗、无钱自动换角、存档恢复和回放不重复结算。

## 中断与冲突

锁为 Git 本地引用 `refs/agent-handoff/active`，同仓库的 worktree 共享。锁只约束遵守协议的会话，独立克隆和外部编辑器不会被锁住。不要使用镜像推送。跨克隆冲突依靠远端快进检查阻止覆盖。

- 发现他人锁时只读退出。不要仅凭时间判断失效。先确认原会话、进程和构建都已停止，再核对 status 中的任务、基线、工作树和提交。只有已确认中断的会话才可由接手者沿用原 run 恢复同一任务。若仅有初始化记录且缺少 base，保留现场并报告。
- 发布失败保留锁与成果。网络恢复后可重试 finish。远端已推进时，先核对双方差异和任务是否重叠，保留本地提交，请求协调后再整合。不得强推、硬重置、清空工作树或藏起他人修改。
- 不要将任务交接与定时任务是否运行混为一谈。Claude Code 在打开项目并接到开发任务时执行认领。Codex 定时触发遇到占用则本轮跳过。

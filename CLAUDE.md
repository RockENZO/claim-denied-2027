# Claude Code 项目入口

接到本项目开发任务时，先读 @AGENT_HANDOFF.md、@DEVELOPMENT_LOG.md 和 @BACKLOG.md。尊重用户最新指令。只读咨询不认领。

动手前执行 `python3 scripts/handoff.py status`，空闲且无其他写入者再执行 `python3 scripts/handoff.py claim claude`。认领失败保持只读。成功后按交接文档完成任务，记录验收结果，提交并用本轮 run 执行 finish。不要改动 Codex 定时任务。

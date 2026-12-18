# Codex 项目入口

开发前阅读 AGENT_HANDOFF.md、DEVELOPMENT_LOG.md 和 BACKLOG.md。保留用户的全局指引和最新要求。只读咨询不认领。

先执行 `python3 scripts/handoff.py status`，空闲且无其他写入者再执行 `python3 scripts/handoff.py claim codex`。认领失败保持只读。认领成功后遵循交接流程，验证、记录并用本轮 run 执行 finish。禁止同时占用 Claude 的构建目录或覆盖其改动。

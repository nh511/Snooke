# INT-010 局部母球打点交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `2577b70fd1d7229fa8845ecfffb02c88d0ac657d`。复核 INT-009 和实时 Git 后，用户确认实施 INT-010。

**INT-010 已验收（DONE）。** 在 SpinSelect 或 PracticeStroke 左键点击母球投影，草稿打点和杆头偏移同步更新，球杆网格正 Z 端点落在近侧球面。调整瞄准后保留局部选点。见[接入与坐标约定](../DECISIONS.md#cue-ball-strike-point-int-010-2026-12-16)。未接入地图或正式击球。边缘预览点可能超出球杆限制，可达性和风险提示留给 INT-011。

- [验收记录与命令](../evidence/int010-20261216.md)覆盖 UE 5.8.4 Development、DebugGame 各 9/9，独立 Debug、Release 各 96/96。使用 NullRHI、PIE 和 Slate 虚拟窗口路由点击，未手测实体鼠标或画面。
- 首次 Development 路由因测试路径缺少虚拟指针条目而越界，改用 FWidgetAndPointer 数组后通过。修复重试 1/3，剩余验收 0。主表 DONE 95/121、REVIEW 1、TODO 25、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。验收副本使用提交版网格。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-010-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-010 验收记录与实时 Git。先确认下一项和验收范围，确认前不实施。若选择 INT-011，仅基于 INT-010、DAT-006 实现打点可达性和风险提示，验收非法打点不能提交正式击球，训练模式可显示原因。
```

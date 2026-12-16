# INT-006 入位候选点交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `98757bd71d2f7d0f22c9128ca04f53bbe04953b3`。核对 INT-005 和实时 Git 后，用户确认仅实施 INT-006。已核对 PHY-021 物理服务接口。

**INT-006 已验收（DONE）。** [入位计算器](../../UnrealProject/Source/SnookerGame/Public/SnookerStanceCalculator.h)根据实时母球和世界击球方向返回至多三个脚底位置与朝向。站立胶囊和球的投影范围用于筛选落点和整条通路。只搜索直达或经桌角绕行的路线，复杂障碍可能使结果保守。见[设计决策](../DECISIONS.md#stance-candidates-int-006-2026-12-16)和[验收记录及复验命令](../evidence/int006-20261216.md)。

- UE 5.8.4 CL 58902052 Development、DebugGame 各 10/10，独立 Debug、Release 各 96/96，最终退出码均为 0。真实 Editor 使用 NullRHI，未手测画面和实体输入。
- 首轮 Development 因测试类与 INT-004 重名而链接失败（LNK2005、LNK1169）。仅重命名新测试类，修复重试 1/3 通过，剩余验收 0。
- 主表 DONE 91/121、REVIEW 1、TODO 29、IN_PROGRESS 0、BLOCKED 0。未接管角色移动，未实施 INT-007。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`，UE 验收使用提交版网格。未修改独立核心、地图或输入资产。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 `$project-harness` Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-006-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-006 验收记录与实时 Git。先与用户确认下一项及验收范围，确认前不实施。若选择 INT-007，仅基于 INT-006 检查角色、球杆、手臂和桥手的姿态约束，返回可达性和失败原因，验收无法入位时角色不会被强行穿过桌面。
```

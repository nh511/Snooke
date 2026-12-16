# INT-007 入位可达性交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `e33a83e284aa67d59b9274dbaa8e6681a63e3c86`。核对 INT-006 和实时 Git 后，用户确认实施 INT-007。

**INT-007 已验收（DONE）。** [CheckReachability](../../UnrealProject/Source/SnookerGame/Public/SnookerStanceCalculator.h) 按距离检查 INT-006 候选点的角色、球杆、手臂和桥手约束。成功时给出站位和朝向，失败时只给出原因。查询保持角色变换和物理快照不变。标准杆、右手持杆及固定人体尺寸的限制见[设计决策](../DECISIONS.md#stance-reachability-int-007-2026-12-16)。未接管移动，未实施骨骼姿态驱动或 INT-008。

- [验收记录及复验命令](../evidence/int007-20261216.md)覆盖 UE 5.8.4 CL 58902052 Development 和 DebugGame 各 12/12，独立 Debug 和 Release 各 96/96，退出码均为 0。真实 Editor 使用 NullRHI，未手测渲染画面或实体输入。
- 沙箱内 LFS 管道限制已通过获准的沙箱外导出解决。首轮代码验收通过，修复重试 0/3，剩余验收 0。主表 DONE 92/121、REVIEW 1、TODO 28、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。UE 验收使用提交版网格。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-007-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-007 验收记录与实时 Git。先确认下一项和验收范围，确认前不实施。若选择 INT-008，仅基于 INT-001 和 DAT-006 实现 3D 球杆瞄准，验收鼠标和手柄调整的球杆方向与 ShotInput 使用相同坐标和方向数据。
```

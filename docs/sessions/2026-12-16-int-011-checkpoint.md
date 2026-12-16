# INT-011 打点可达性与风险提示交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `e9eb7ddc1e72d7e4a02761996ee55de6e5737142`。复核 INT-010 的本机报告与实时 Git 后，用户确认实施 INT-011。

**INT-011 已验收（DONE）。** 基于 INT-010 打点控件和 DAT-006 球杆参数，`TryReleaseShot` 在进入 CommitShot 前校验打点。非法点保留预览，不能放行。训练模式可区分偏移超限和杆头越界。可达半径最外侧 10% 显示滑杆风险，合法边界仍可放行。见[接入约定](../DECISIONS.md#strike-validation-int-011-2026-12-16)。未接入地图或 INT-015 物理提交。

- [验收记录与命令](../evidence/int011-20261216.md)覆盖 UE 5.8.4 Development、DebugGame 各 11/11，独立 Debug、Release 各 96/96，退出码均为 0。NullRHI、PIE 与 Slate 虚拟窗口验证输入和提示文本，未手测像素或实体鼠标。
- 沙箱内 Git 凭据和管道访问失败，原生环境复核通过。无代码或测试失败，修复重试 0/3，剩余验收 0。主表 DONE 96/121、REVIEW 1、TODO 24、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。验收副本使用提交版网格。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-011-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-011 验收记录与实时 Git。先确认下一项和验收范围，确认前不实施。若选择 INT-012，仅基于 INT-008、INT-010 实现球杆沿杆轴往返试杆，验收不产生物理击球，球位置、速度和规则状态不变。
```

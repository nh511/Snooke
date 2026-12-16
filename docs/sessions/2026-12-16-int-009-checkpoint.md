# INT-009 粗调和精调交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `526092406e02b4b85b9aa0f6f1350c9df36b08c7`。复核 INT-008 和实时 Git 后，用户确认实施 INT-009。

**INT-009 已验收（DONE）。** 鼠标右键拖动或右摇杆粗调，按住左 Shift 或手柄左肩键精调。精调只修改相对偏移，松键保留方向，下一次粗调从该方向继续。通过 `SetInputConfig` 调整设备速率和精调倍率。详见[设计决策](../DECISIONS.md#aim-sensitivity-int-009-2026-12-16)。未接入地图、打点或击球。

- [验收记录与复验命令](../evidence/int009-20261216.md)覆盖中心稳定、灵敏度和球杆与草稿方向一致性。UE 5.8.4 Development、DebugGame 各 8/8，独立 Debug、Release 各 96/96。使用 NullRHI 和 PIE 模拟事件，未手测实体外设或渲染。
- 首次通过，修复重试 0/3，剩余验收 0。主表 DONE 94/121、REVIEW 1、TODO 26、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。验收副本使用提交版网格。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-009-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-009 验收记录与实时 Git。先确认下一项和验收范围，确认前不实施。若选择 INT-010，仅基于 INT-008、PHY-009 实现局部母球打点控件与 ShotInput 绑定，验收点击球面位置能同步更新真实球杆杆头位置。
```

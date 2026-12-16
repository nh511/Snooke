# INT-008 3D 球杆瞄准交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `f570c786b1eed3780e1795245fc6406e3256d91d`。核实 INT-007 后用户确认 INT-008 范围。

**INT-008 已验收（DONE）。** [瞄准组件](../../UnrealProject/Source/SnookerGame/Public/SnookerCueAimComponent.h)使用 INT-001 权限和 DAT-006 配置。右键拖动与右摇杆调整同一份 `ShotInput.CueDirection`，读回方向摆放球杆。调用方负责启动、逐帧更新和结束预览，详见[设计决策](../DECISIONS.md#cue-aiming-int-008-2026-12-16)。未接入实验地图或执行击球，未实施粗调、精调和打点。

- [验收证据与复验命令](../evidence/int008-20261216.md)记录 UE 5.8.4 CL 58902052 Development、DebugGame 各 6/6，独立 Debug、Release 各 96/96。PIE 使用模拟键轴事件和 NullRHI，未手测外设和渲染。
- 修复重试 3/3，依次解决核心链接缺失、鼠标平滑影响反向位移、UE 首页网络探测警告。最终全部通过，剩余验收 0。主表 DONE 93/121、REVIEW 1、TODO 27、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。UE 验收使用提交版网格。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-008-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-008 验收记录与实时 Git。先确认下一项和验收范围，确认前不实施。若选择 INT-009，仅基于 INT-008 实现粗调、精调和输入灵敏度配置，验收精调不改变粗调中心方向且操作可用性可调。
```

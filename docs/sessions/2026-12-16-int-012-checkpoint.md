# INT-012 沿杆轴往返试杆交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `9c934883987577686b5836119b8495b81dd12c03`。开工时本地 HEAD 与 GitHub main 一致。复核 INT-011 主表和本机记录，UE 两配置各 11/11，独立两配置各 96/96。

**INT-012 已验收（DONE）。** 基于 INT-008 和 INT-010，在 `PracticeStroke` 中按当前杆轴往返，默认周期 1 秒，距打点 0.5 至 10.5 厘米。调用方在输入处理后逐帧调用 `UpdatePracticeStroke`，退出当帧也调用以复位。见[接入约定](../DECISIONS.md#practice-stroke-int-012-2026-12-16)和[验收记录与命令](../evidence/int012-20261216.md)。

- UE 5.8.4 Development、DebugGame 各 13/13，无警告或跳过。120 次试杆采样没有新增物理事件，球位置、线速度、角速度及规则状态保持不变。独立 Debug、Release 各 96/96。修复重试 0/3，剩余验收 0。主表 DONE 97/121、REVIEW 1、TODO 23、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。隔离验收副本使用提交版网格。
- 仅实现预览组件和测试。PhysicsLab 无比赛管理器，规则检查针对调用方的 RulesCore 状态。未接入地图控制、正式击球或角色动画。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-012-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-012 验收记录与实时 Git。先确认下一项和验收范围。若选择 INT-013，仅基于 INT-008、DAT-006 实现鼠标拖动和手柄输入到后拉距离的映射，验收后拉距离有上限、输入释放前不提交击球。
```

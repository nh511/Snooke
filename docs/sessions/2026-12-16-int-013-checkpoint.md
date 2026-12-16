# INT-013 后拉距离输入交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `d6fb9fe07a29cd52806c1d3c1ae3b8e591cd322e`。开工时已核对 HEAD 与 GitHub main 一致。INT-012 主表和本机报告相符，UE 两配置各 13/13，独立两配置各 96/96。

**INT-013 已验收（DONE）。** 使用 INT-008 的瞄准组件和 DAT-006 的球杆上限。左键拖动每单位负 Y 后拉 1 毫米，右扳机按行程映射，死区为 0.05。见[输入约定](../DECISIONS.md#pullback-input-int-013-2026-12-16)和[验收记录与命令](../evidence/int013-20261216.md)。

- 每帧处理输入后调用 `UpdateFromPlayer`，取消当帧也要调用。两种输入都松开后保留最后一次按住的距离。仅在 `Released` 时允许 `TryReleaseShot` 校验并返回草稿。未实现出杆速度采样、正式服务提交或地图操作绑定。
- UE 5.8.4 Development 和 DebugGame 各 15/15，零警告、零跳过，使用 PIE 模拟输入，未手测实体外设。独立 Debug 和 Release 各 96/96。退出码均为 0，修复重试 0/3，剩余验收 0。主表 DONE 98/121、REVIEW 1、TODO 22、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。独立副本使用提交版网格。验收后已获取上游，提交前与基线无分歧，LFS 对象检查通过。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-013-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-013 验收记录与实时 Git。先确认下一项和验收范围。若选择 INT-014，仅基于 INT-013 采样前送速度、释放时机和平顺度，生成 ShotInput 出杆字段，验证相同后拉距离下不同出杆速度产生可观察的冲量差异，不实现 INT-015 正式提交。
```

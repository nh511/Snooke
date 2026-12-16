# INT-014 出杆速度采样交接

2026-12-16，`$project-harness` Standard，分支 `main`，起始基线 `0bd4bcb9da566393b4cafa33570f06de85bbd95e`。
开工时 HEAD 与 GitHub main 一致。INT-013 主表和本机验收记录相符，两种 Editor 配置各 15/15，独立两配置各 96/96。

**INT-014 已验收（DONE）。** [采样约定](../DECISIONS.md#forward-stroke-sampling-int-014-2026-12-16)和[验收数据与命令](../evidence/int014-20261216.md)已记录。

- 每帧在处理输入后调用 `UpdateFromPlayer` 或带时间间隔的 `UpdatePullback`，取消当帧也要采样。释放时保留最后按住的后拉距离，写入有效前送速度和从首次按住起算的释放时间。平顺度由 `GetStrokeSmoothness()` 读取。未采到前送时速度为零。
- 两种设备均从 0.12 米前送到 0.04 米，1 和 2 米/秒分别产生 0.165887850 和 0.331775701 N·s。Editor 测试只对母球副本调用原核心冲量求解器。未实现 INT-015 正式服务提交或地图绑定。
- UE 5.8.4 Development、DebugGame 各 17/17，零警告、零跳过，PIE 模拟输入，未手测实体外设。独立 Debug、Release 各 96/96。退出码均为 0，修复重试 0/3，剩余验收 0。主表 DONE 99/121、REVIEW 1、TODO 21、IN_PROGRESS 0、BLOCKED 0。
- 用户未提交网格 SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。隔离副本使用提交版。沙箱内 Git 凭据和管道访问受限，已在本机复核。验收后获取上游和 LFS，提交前与基线无分歧，LFS 对象检查通过。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-014-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-014 验收记录与实时 Git。先确认下一项及验收范围。若选择 INT-015，仅在 CommitShot 中生成快照并通过 ISnookerPhysicsService 正式提交，验证一次输入只提交一次且提交后锁定相关控件，不实现 INT-016。
```

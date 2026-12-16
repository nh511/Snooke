# INT-015 击球提交交接

2026-12-16 开始，`$project-harness` Standard，`main` 起始基线 `3ed1ae3da54aaf25889f278342b74b2a3bc50ae4`。
开工时 GitHub main 与本地 HEAD 一致。INT-014 主表、两份 Editor 报告各 17/17 和独立两配置各 96/96 一致。

**2026-12-17，INT-015 已验收（DONE）。** 主表 DONE 100/121、REVIEW 1、TODO 20、IN_PROGRESS 0、BLOCKED 0。无剩余验收。

- [提交约定](../DECISIONS.md#shot-submission-int-015-2026-12-16)和[测试方法与命令](../evidence/int015-20261216.md)。
- 在采样释放后直接调用 `TryCommitShot`，内部调用 `TryReleaseShot`。首杆使用开局快照，续杆取世界服务的停球快照。调用方保留成功返回的 `FSnookerCommittedShot`，其中包含杆号、输入、击球前台面和比赛状态。
- 接受后进入 `Simulating`。提交失败保留 `CommitShot` 和错误信息，不自动重试。未接入地图玩法，未处理 INT-016 的恢复和规则结果。
- UE 5.8.4 Development 和 DebugGame 各 20/20，零警告、零跳过。PIE 模拟鼠标和手柄各一次真实击球，回调重入和后续操作均被拦截。未手测实体外设。两套构建、Editor 和驱动退出 0。
- 独立 Release 96/96，退出 0。Debug 首轮 95/96，CTest 退出 8。`ai_basic_scoring` 在并发构建期间超过 120 秒，同一二进制单独复验 60.54 秒通过，退出 0。保留原上限，超时复验 1/3，UE 修复 0/3。
- 用户未提交网格 SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`，隔离测试使用提交版。沙箱内 Git 凭据和管道受限，已在本机复核。
- 验收后获取上游和 LFS，提交前与起始基线无分歧，`git lfs fsck --objects` 通过。下次查询实时 Git 确认发布状态。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-015-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-015 验收记录与实时 Git。先确认下一项及范围。若选择 INT-016，仅处理球停后的规则结果与观察恢复，验证未停球不能开始下一杆及异常恢复路径。
```

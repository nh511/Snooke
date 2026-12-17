# PRE-002 入位摄像机交接

2026-12-17，`$project-harness` Standard，起始基线 `b41729a478af26390500e4eec8d40c0a6d45e329`。
开工时 HEAD 与 GitHub main 一致。PRE-001 主表与验收记录一致，核对了两份 11/11 Editor 报告和独立 Debug、Release 各 96/96 的日志。

**PRE-002 DONE**，无剩余验收。主表 DONE 103/121、REVIEW 1、TODO 17、IN_PROGRESS 0、BLOCKED 0。

- [摄像机约定](../DECISIONS.md#approach-camera-pre-002-2026-12-17)、[实验台操作](../../UnrealProject/Content/Snooker/Maps/README.md#approach-the-shot)和[验收记录](../evidence/pre002-20261217.md)。
- 在 `Map_PhysicsLab` 输入 `Snooker.Lab.Preset ball-collision`、`Snooker.Lab.Walk`。球停后按 2 锁定红球，按 E 入位，按 Q 返回。只移动摄像机，不确认站位、不击球。未实现跟球或回放镜头。
- UE 5.8.4 Development 和 DebugGame 各 16/16，独立 Debug 和 Release 各 96/96。首轮通过，修复重试 0/3。D3D12 四张截图见 `build/p2w/render1/`。均为本机证据，按键由程序模拟。
- 验收后获取了上游和 LFS，提交前无分歧，`git lfs fsck --objects` 通过。下次重新查询实时 Git。
- 用户网格 SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。隔离副本使用提交版，勿暂存用户修改。后续 UE 构建前检查 C 盘空间，本次将临时目录及 UBA 缓存指向 E 盘。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-17-pre-002-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 PRE-002 验收记录与实时 Git。下一项尚未指定，先确认任务和范围再实施，不自动扩展到跟球或回放。
```

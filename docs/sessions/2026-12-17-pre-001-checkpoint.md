# PRE-001 自由观察摄像机交接

2026-12-17，`$project-harness` Standard，起始基线 `1d1de860aad8d4f03275bfd91d5273e9f125409a`。
开工时本地 HEAD 与 GitHub main 一致。核对了 INT-016 主表、两份 25/25 Editor 报告和独立 Debug、Release 各 96/96 的最终日志。

**PRE-001 DONE**，无剩余验收。主表 DONE 102/121、REVIEW 1、TODO 18、IN_PROGRESS 0、BLOCKED 0。

- [摄像机约定](../DECISIONS.md#free-observation-camera-pre-001-2026-12-17)、[实验台操作](../../UnrealProject/Content/Snooker/Maps/README.md#switch-the-walking-view)和[验收记录](../evidence/pre001-20261217.md)。
- 在 `Map_PhysicsLab` 输入 `Snooker.Lab.Walk`。V 切换眼高与拉远视角，C 蹲下，1 至 4 锁定，Q 解除。镜头沿视线收放，新增墙体要阻挡 Pawn 和 Camera。未实现入位或跟球镜头。
- UE 5.8.4 Development 和 DebugGame 各 11/11，独立 Debug 和 Release 各 96/96。NullRHI 的玩家视口为 0×0，拆分诊断后改用实际相机和 UE 投影矩阵检查 1280×720 取景。Framing 修复重试 2/3。D3D12 截图用单帧 V 输入复核，见 `build/p1w/render2/`。
- 验收后已获取上游与 LFS，提交前双方无分歧，`git lfs fsck --objects` 通过。下次重新核验实时 Git。
- 用户网格 SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。隔离副本使用提交版，勿暂存用户网格。
- 本次验收期间 C 盘空间不足，Zen 本地缓存写入曾返回 507。后续运行前检查剩余空间，临时目录和 UBA 缓存可指向 E 盘。没有清理用户文件或修改全局设置。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 $project-harness Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-17-pre-001-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 PRE-001 验收记录与实时 Git。先确认下一项及范围再实施。若选择 PRE-002，仅处理入位摄像机。
```

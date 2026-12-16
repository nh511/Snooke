# INT-004 站立与蹲下交接

2026-12-16，`$project-harness` Standard。起始基线 `79b3d30c1cde9f120cac8e37ff1f9a6bc3697c23`。已核对 INT-003 验收报告与 Git，用户确认仅做 INT-004。

**INT-004 已验收（DONE）。** 在 Map_PhysicsLab 进入 [Snooker.Lab.Walk](../../UnrealProject/Content/Snooker/Maps/README.md#walk-around-the-table)，按住 C 使视线降低 55 cm，移速上限从 180 降到 90 cm/s。松开后空间足够才起身。见[设计决策](../DECISIONS.md#walking-stance-int-004-2026-12-16)和[验收与复验](../evidence/int004-20261216.md)。

- UE 5.8.4 Development、DebugGame 各 6/6，独立 Debug、Release 各 96/96。真实 Editor 使用 NullRHI 和模拟按键，核验相机位置和胶囊净距。未做实体键鼠或画面手测。验收失败 0 次，修复重试 0/3，剩余验收 0。
- 主表 DONE 89/121、REVIEW 1、TODO 31、IN_PROGRESS 0、BLOCKED 0。未实施 INT-005。
- 保留用户未提交的 `SM_FoundationExample.uasset`，SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。未改核心、地图或输入资产。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 `$project-harness` Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-004-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-004 验收记录与实时 Git。先与用户确认下一项及验收范围。若选择 INT-005，仅实现母球、目标球、袋口或库边的观察目标锁定，验收切换目标不修改物理球局状态。确认前不实施。
```

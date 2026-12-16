# INT-003 自由移动交接

2026-12-16，`$project-harness` Standard。起始基线 `072d2ae488ee6bcec47060b8277a11cd05f3f644`。已核对 INT-002 的验收报告并由用户确认 INT-003 范围。

**INT-003 已验收（DONE）。** 在 Map_PhysicsLab 中用 `Snooker.Lab.Walk` 切换俯视和步行。WASD 和鼠标驱动玩家胶囊。实验桌只新增 Pawn 查询碰撞，未改核心、地图或输入资产。见[操作说明](../../UnrealProject/Content/Snooker/Maps/README.md#walk-around-the-table)、[设计决策](../DECISIONS.md#free-walking-int-003-2026-12-16)和[验收与复验](../evidence/int003-20261216.md)。

- UE 5.8.4 Development、DebugGame 各构建通过，INT003 各 4/4，零警告，VAL002 各 2/2。独立 Debug、Release 各 96/96。使用引擎模拟键鼠事件，未做实体键鼠手测。实验地图没有外墙，薄墙为 PIE 中创建的真实阻挡盒。
- 加严检查后失败 1 次，修复重试 1/3 成功。原因包括副本时间戳导致增量漏编、控制器帧末清零未覆盖和长帧扫掠回退。完整记录见验收文件。剩余验收 0。
- 保留用户未提交的 `SM_FoundationExample.uasset`，SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。
- 主表 DONE 88/121、REVIEW 1、TODO 32、IN_PROGRESS 0、BLOCKED 0。未实施 INT-004。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 `$project-harness` Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-003-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-003 验收记录与实时 Git。先与用户确认下一项及验收范围。若选择 INT-004，仅实现站立与蹲下、镜头高度和移速切换，验收蹲下后视线降低且胶囊体和镜头不穿桌。确认前不实施。
```

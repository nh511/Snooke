# INT-005 观察目标锁定交接

2026-12-16，`$project-harness` Standard。起始基线 `a4fdc574b14f67af756da7fea21d73deaa0a62c0`。核对 INT-004 报告和实时 Git 后，用户确认仅实施 INT-005。

**INT-005 已验收（DONE）。** 在 Map_PhysicsLab [步行模式](../../UnrealProject/Content/Snooker/Maps/README.md#lock-the-walking-camera)按 1、2、3、4 分别锁定母球、目标球、袋口、直库，重复按键轮换，Q 取消。切换前、按下后和松开后的物理快照逐字节一致。见[设计决策](../DECISIONS.md#observation-targets-int-005-2026-12-16)和[验收记录](../evidence/int005-20261216.md)。

- UE 5.8.4 Development、DebugGame 各 8/8，独立 Debug、Release 各 96/96。Editor 使用 NullRHI 和模拟按键，未手测实体键鼠或渲染画面。
- 首轮 Development 测试链接缺少 SnookerPhysicsCore，LNK2019。补齐 Editor 私有依赖及异常配置后通过。失败 1 次，修复重试 1/3，剩余验收 0。
- 主表 DONE 90/121、REVIEW 1、TODO 30、IN_PROGRESS 0、BLOCKED 0。未实施 INT-006。
- 用户未提交的 `SM_FoundationExample.uasset` SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。验收副本使用提交版资源。未修改核心、地图或输入资产。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 `$project-harness` Standard 模式。先运行 git status --short --branch、git log -1 --oneline、git ls-remote origin refs/heads/main，保留用户未提交的 SM_FoundationExample.uasset。
阅读 docs/PROJECT_STATE.md、docs/sessions/2026-12-16-int-005-checkpoint.md 和 docs/TASK_STATUS.md 主表，核对 INT-005 验收记录与实时 Git。先与用户确认下一项及验收范围，确认前不实施。若选择 INT-006，核对 INT-005 和 PHY-021，仅根据击球线生成站位候选点和朝向，验收候选点避开桌体、球和不可达区域。
```

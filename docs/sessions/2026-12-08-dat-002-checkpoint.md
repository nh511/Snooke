# DAT-002 球桌资产交接

- 本次目标是完成 `UTableDefinitionAsset`，并通过两套尺寸配置验证 CLI 和真实 UE5.8.4 读取一致。起始基线为 `b47e3ce8733cee646899975c0747396f04b00dff`，直接依赖 FND-005 已完成。
- UE 资源通过一个多行可编辑字段持久化完整的 `snooker-table-v1` 文本，覆盖桌面与布面边界、库边、袋口、球点和初始球位。原始核心解析器负责校验与导入。独立工具 `snooker_table_definition <input.snooker> <output.snooker>` 读取同份配置并输出完整规范文本。
- 新增的 DAT002 Automation 入口在磁盘上保存标准桌和训练桌，卸载原包，重载资产，再与独立程序产生的结果对照。两份样例的编辑方式、验证命令与本机日志位置见[验收证据](../evidence/dat002-20261208.md)。
- 工作区网格 `SM_FoundationExample.uasset` 的 SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。验收工程使用已提交的 LFS 网格。任务范围仅为 DAT-002。

## 结论

DAT-002 为 **DONE**，原始验收剩余 0 项。UE5.8.4 CL 58902052 Development / DebugGame 均构建成功，`Snooker.Data.TableDefinition.AssetRoundTrip` 和 `Snooker.Data.TableDefinition.InvalidInputs` 在两种配置下均成功。标准桌 722 字节、训练桌 489 字节，四组 CLI/UE 比较全部一致。独立 C++17 Debug / Release 各通过 96/96。

本次业务构建与验收首次通过，修复重试 0/3。额外 CLI 负例首次遇到 Windows 沙箱进程管道权限错误，获准后运行成功；输入、输出哈希与预期退出码记录在证据中。项目主表统计 DONE 79/121、REVIEW 7、TODO 35、IN_PROGRESS 0、BLOCKED 0。本次停在 DAT-002，后续任务须另行授权。

## 下一会话提示词

```text
在 E:\workSpace\Snooke 使用 `$project-harness` 的 Standard 模式。本会话只处理 DAT-003（布面参数资产）。
先核对本地和 GitHub 的 Git 状态，保留用户未提交的 `SM_FoundationExample.uasset`。阅读 `docs/PROJECT_STATE.md`、DAT-002 checkpoint，以及 `docs/TASK_STATUS.md` 和 `docs/EXECUTABLE_TASKS.md` 中的 DAT-003 条目。
复用独立核心已有的 `ClothProfile`，完成 `UClothProfileAsset` 及缺失的验收。验证独立物理测试可切换布况，运行 Debug 和 Release 回归，并使用真实 UE5.8.4 构建和验证资产。
验收后更新任务台账、状态卡和 checkpoint，单独提交。推送前先下载并合入 GitHub 新提交和所需 LFS 对象，推送后核对远端。停在 DAT-003，在最终回复末尾给出可复制的下一会话提示词。
```

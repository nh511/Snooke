# COR-004 配置格式验收收尾

- 日期为 2026-12-01（Asia/Shanghai），本次唯一任务为 COR-004 状态核实，结论为 **DONE**。
- 核对基线为 `4b7f2af55941d66aa51f8e02b416a9876202b9dc`。起始实时 GitHub main 查询返回该提交。
- 验收依据为 [原始任务](../EXECUTABLE_TASKS.md) COR-004、现有实现及 [COR-010 checkpoint](2026-12-01-cor-010-checkpoint.md) / [验收证据](../evidence/cor010-20261201.md)。

## 1. Schema、版本和默认样例

原始 [CoreConfig v2 schema](../CONFIG_FORMAT.md) 与 [默认样例](../../data/default.snooker) 包含七类配置、`snooker-config-v2` 及参数版本 `engineering-v1`。历史 `cor004-config` Debug/Release 12/12 保留在 [任务记录](../TASK_STATUS.md)。

运行时共享参数包由 [PhysicsBundle 别名](../../PhysicsCore/include/Snooker/Service/ISnookerPhysicsService.h) 指向 PocketSimulationConfig，其 [结构](../../PhysicsCore/include/Snooker/Service/PocketSimulation.h) 和 [序列化/解析器](../../PhysicsCore/src/Physics/PocketSimulation.cpp) 定义字段顺序、版本、嵌套格式、上限、有效性与事务读取。当前默认工程样例为 [six-pocket-engineering.bundle](../../data/bundles/six-pocket-engineering.bundle)，schema 为 `snooker-physics-bundle-v2`，参数版本为 `six-pocket-engineering-v2`。既有 Debug/Release 的 `core_config`、`validation_config`、`physics_bundle_byte_match` 均通过，后者检查从源配置生成的完整 bundle 与入库样例逐字节一致。

## 2. 七类参数覆盖

| 原始要求 | 当前 PhysicsBundle 对应字段 |
|---|---|
| 桌面 | Table 的 table/cloth 边界、库边/袋口布局、点位与 placements |
| 球 | placements 中 ball 的 ID、类型、位置、半径、质量、材质，以及 BallCollision 接触参数 |
| 布面 | Cloth 的滑动、滚动、自旋和睡眠阈值/持续时间，含配置版本及 condition |
| 库边 | Cushions 的版本化 profile，含恢复系数、摩擦、接触高度和轮廓参数 |
| 袋口 | Pockets 的版本化 profile，含开口、袋角、坡度、袋底深度和接触参数 |
| 球杆 | Cue 的版本化 profile，含长度、质量、杆头半径、拉杆、冲量、前进速度、偏移及恢复系数 |
| 求解器 | FixedStep、Gravity、Substeps、Geometry 容差/细分/闭合校验及 Safety 限值 |

## 3. CLI 与真实 UE 读取同一参数

[CLI prepare/Load](../../tools/parity.cpp) 从上述默认 bundle 生成每场景 `parameters.bundle`，随后重新读取该文件生成参考。[真实 UE Automation LoadScene](../../UnrealProject/Plugins/SnookerPhysics/Source/SnookerPhysicsUE/Private/Tests/SnookerParityTests.cpp) 从同一输入目录读取同一文件，调用共享 `PhysicsBundle::Deserialize`，交给真实 World 的 [TryConfigureService](../../UnrealProject/Plugins/SnookerPhysics/Source/SnookerPhysicsUE/Private/SnookerPhysicsSubsystem.cpp) 创建并独占原始服务。[导出记录](../../tools/parity/PhysicsParity.h) 的 `parameters.serialized` 包含完整参数文本。

COR-010 证据第 5/6 项记录真实 UE5.8.4 CL58902052 Development/DebugGame 构建及各 13/13 Automation 通过，核心 Debug/Release 各 96/96。本次只读复核其 `final/automation-{Development,DebugGame}/report/index.json`、`command.json` 和四场景输入/导出。八组均满足输入文件文本 = CLI `parameters.serialized` = UE `parameters.serialized`。正常参数版本为 `six-pocket-engineering-v2`，timeout 使用已记录的 `-cor010-timeout` 版本。

原始文件均位于本机 `build-evidence/cor010-20261201/`。相关 CTest 记录为 `final/source/build-evidence/cor010-final-core/test-{Debug,Release}.txt`。本次复用既有运行结果，并完成参数证据读取核对。

## 4. 原始验收覆盖与状态

七类配置、schema、默认样例、版本及同参数文件的 CLI/真实 UE 读取均有对应实现和证据，原始验收剩余 0。关闭依据为 PhysicsBundle v2 的共享读取链路，CoreConfig v2 的原始文件保留其独立格式证据。DAT-001 的 UBallDefinitionAsset 是下一候选。

主表更新 COR-004 为 DONE，状态卡指向本摘要。按任务书 121 个唯一任务及主表重新统计为 DONE 77、REVIEW 9、TODO 35、IN_PROGRESS/BLOCKED 0。历史 checkpoint 的统计保留其记录日期。

本次修改为文档收尾，检查 UTF-8、58 个相对引用、格式和状态一致性。用户 `SM_FoundationExample.uasset` 的工作区 SHA256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`，与起始记录一致，暂存白名单仅含本次文档。

发布前 `git fetch origin main`、`git lfs fetch origin main`、`git lfs fsck --objects` 及 `git merge --ff-only origin/main` 均 exit 0。该次查询上游为核对基线，HEAD 与 origin/main 差异 0/0。最终提交及实时远端结果以提交、push 后的 Git 查询为准。

业务代码修复次数为 0。起始沙箱内实时远端查询遇到 Schannel 凭据限制，受控提权后成功。全工作区 diff 检查遇到用户 LFS 资源触发的沙箱 signal pipe 权限限制，文档检查按本次文档白名单执行。任务停在 COR-004 收尾。

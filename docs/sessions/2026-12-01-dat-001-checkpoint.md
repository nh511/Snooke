# DAT-001 · UBallDefinitionAsset

2026-12-01 开始，2026-12-04 接续。基线为 `cbc1c80cfddc32519701315dd7a533b7740fb647`。[原始任务](../EXECUTABLE_TASKS.md#dat-001-定义球数据结构)要求独立球定义可持久化、重载、打印，并可从真实 UE DataAsset 导入。完整命令、字段映射和原始日志索引见[验收证据](../evidence/dat001-20261201.md)。

## 实现范围

- `UBallDefinitionAsset` 提供 `BallId`、`BallType`、`RadiusCentimeters`、`MassKg`、`InitialPositionCentimeters`、`MaterialProfileId`、材质软引用 `Material` 和 `SchemaVersion`。
- `TryToCore` 复用核心八类球的文本解析和字段校验。ID 保留非零 uint32；位置采用 COR-008 台面局部坐标换算，半径 cm 转 m，质量保留 kg。只有表现无关的材质参数标识写入核心。成功交付完整定义，失败保留调用方输出并返回明确错误。Editor 使用相同的导入校验。
- `SchemaVersion` 与核心 bundle 读写器共用 `snooker-physics-bundle-v2`。类默认对象的标识为空，新建球资产写入当前标识，加载时保留磁盘值。未知或缺失标识会被拒绝。单球记录沿用原格式。核心只调整所需的接口可见性、共享版本常量和单 token 校验。
- 范围限于定义、导入与测试。其他 DataAsset、实验地图、可视化、物理算法、规则、AI、Actor、Blueprint、角色、动画、UI、音效和打包均未开展。

## 验收与资源

- 独立 C++17 Debug 和 Release 全量 CTest 各 96/96，通过八类球读写打印、非法字段和默认 bundle 字节一致性回归。
- UE 使用 5.8.4 CL 58902052。两项 Automation 名称为 `Snooker.Data.BallDefinition.AssetRoundTrip` 和 `Snooker.Data.BallDefinition.InvalidInputs`。前者真实保存、卸载、从磁盘重载八种合法球和一份无版本资产；后者覆盖非法 ID、枚举、半径、质量、非有限数值、参数标识和未知版本。
- 工作区用户网格 SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。隔离工程只使用 Git LFS 已提交对象。暂存采用具体文件白名单。

## 失败与重试记录

Development 与 DebugGame 分别在干净工程中完成构建并通过上述两项测试，各 2/2。两个 Editor 报告均为零警告、零错误。UBT、Editor 与驱动退出码均为 0。独立核心和 UE 业务验收均首次通过，累计业务修复重试 **0/3**。DAT-001 原始验收剩余 **0**，状态为 **DONE**。

初次归档命令 `git archive --format=tar -o <日志目录>/ue-baseline.tar HEAD -- UnrealProject PhysicsCore RulesCore CMakeLists.txt tools/parity/PhysicsParity.h tools/ue/Test-Automation.ps1` 在沙箱中退出 128。Git LFS 的 shell 无法创建 signal pipe，原始错误为 `couldn't create signal pipe, Win32 error 5`。使用获准权限在相同输入上重新归档并校验 LFS 对象，退出 0。源码调整为零，记录于本机 `source-state.txt`。这次为环境权限重试 1 次。

## 后续任务边界

DAT-002 主表现为 REVIEW。其原始条目列出的直接依赖是 FND-005，阶段 A 的建议实施顺序把 DAT-001 放在 DAT-002 前面。球桌配置中的球位可复用现有 `BallDefinition`。下次若单独授权 DAT-002，先对照其原始条目和主表现有证据，核查 UE 球桌 DataAsset 与命令行读取同一套尺寸配置的缺口。

本次停在 DAT-001。任务书和主表的唯一任务统计为 DONE 78/121、REVIEW 8、TODO 35、IN_PROGRESS 0、BLOCKED 0。

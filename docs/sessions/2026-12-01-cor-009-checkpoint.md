# COR-009 原始核心源码 Plugin 编译 checkpoint

- 日期：2026-12-01（Asia/Shanghai）；唯一目标 COR-009，不实现服务后端，不开始 COR-010。
- 输入基线：`c0f9afbd1bccdf0af1872641605fa7eff0c5dac3`，分支 `main`。
- 初始实时 fetch / ls-remote 成功，GitHub main 等于输入基线，ahead/behind 0/0。
- 当前状态：DONE；全部实现/验收通过，停在 COR-009。
- 首次验收失败 1；修复重试 1/3 成功，无新增失败。Git 沙箱工具权限问题在受控提权后解决，非构建失败。

## 实现与范围

`SnookerPhysicsCore.Build.cs` 使用本机 UE5.8.4 UBT `ConditionalAddModuleDirectory`
直接纳入 `PhysicsCore/src`（33 个）和 `RulesCore/src`（18 个）原始翻译单元。
不复制核心源码/头、不使用预编译核心静态库、不生成源码包装文件。
详细编译约束见 [UE_INTEGRATION](../UE_INTEGRATION.md#cor-009-shared-source-compilation)。

独立 CMake 保持 C++17。UE Core 使用 C++20、NoPCH、Unity=false、RTTI=false、
Exceptions=true、Precise；adapter 同步异常/STL 配置。现有 Target V7/Unreal5_8 不变。
最小独立导出宏仅标记 DebugOptions；移除 adapter 原 parser include TU，确保单一归属。
真实后端、整杆模拟、事件/故障转发及 UE/CLI 最终结果对照均未实现。

## 新鲜输入与用户文件

本机证据根：`build-evidence/cor009-20261201/`；隔离 `source/` 包含 390 项显式输入。
三项资源使用 HEAD LFS 对象，源码来自本次工作文件且逐项记录 SHA-256。
初始副本无 build、Intermediate、Binaries、Saved 或 DDC。
完整 CMake 验收必须读取既有 tests/data（含原基线）和两份测试直接引用的文档；
仅用于完整回归，不修改基线、不扩展实现范围。

用户网格工作文件不覆盖、不回退、不暂存，初始 SHA-256：
`6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。
隔离副本使用提交资源 `298194ed5b5af45d6ee43979c1ae5c15f2693bf785204bb6325da9e148cf8eb4`。

## 验收结果

| 单独检查 | 结果 / 退出码 |
|---|---|
| UE5.8.4 Development | build=0，86 actions，302.40s |
| UE5.8.4 DebugGame | build=0，86 actions，259.40s |
| 独立 C++17 Debug | configure/build/CTest=0，95/95，404.35s |
| 独立 C++17 Release | build/CTest=0，95/95，54.40s；总 driver=0 |
| COR-007 Automation | 两配置各 3/3 Success |
| COR-008 Automation | 两配置各 4/4 Success，原容差未改 |
| COR-009 链接/加载 Automation | 两配置各 1/1 Success；合计各 8/8，零 warning/failed/notRun，Editor/driver=0 |
| 原始对象编译与链接 | 两配置各 51/51 原源码路径和对象；parser 单一编译归属及 DLL export/import 通过 |
| 核心/UE 隔离与所有权 | 108 个核心源码/头无 Unreal include，源码同内容副本 0；Subsystem/组件/转换和服务/事件/故障协议未改 |
| 新鲜构建与输入 | 修复轮全新 390 输入副本与全新产物，逐项 SHA-256 通过，Cold DDC 无回退/flush 失败 |
| 用户网格 | 原工作 hash 不变，不暂存、不提交 |

命令、测试名、12 项逐项核验与证据路径见 [验收证据](../evidence/cor009-20261201.md)。
未改断言、容差或 baseline，未删除失败测试。初轮日志保留。

## 发布与停止位置

2026-12-01 验收后的发布前查询：fetch、实时 ls-remote、LFS fetch/fsck 均 exit 0，
远端 main 仍为输入基线，ahead/behind 0/0，`merge --ff-only` 显示无需更新。
diff、UTF-8、47 个相对引用、状态统计检查通过；按显式路径暂存 COR-009 源码、测试和文档，
排除 build/build-evidence/UE 产物和用户网格。
发布命令与实时远端结果保存在本机证据，不把 commit/clean/synced 写成永久事实。

COR-010 剩余范围为相同版本配置、快照和 ShotInput 下的真实事件序列及最终球位对照；
需要未来服务后端、生命周期及独立事件/故障转发实现。本次未实现后端、整杆模拟或结果对照。
DAT、PHY、Rules 业务、资源、角色、动画、UI、音效及打包均未开始。下一会话须另行授权。

## 失败账本（跨会话累计）

| 尝试 | 原始错误 / 退出码 | 根因 | 修复与影响 |
|---|---|---|---|
| 初轮 UE Development | `DebugOptions.h(18,25): error C2079: “DebugOptions”使用未定义的 struct“Snooker::DLLEXPORT”`；UBT/build=6，外层 driver=1，297.75s | 原 API 宏间接展开为 UE `DLLEXPORT`，原始 NoPCH TU 没有 UE 平台头定义；后续语法错误为级联错误 | 不引入 UE 头；改为公共 SHARED/私有 BUILD 宏及原生 `__declspec`/visibility，独立与 Monolithic 为空。初轮未进入 DebugGame/Automation；不启动下游 |
| 修复重试 1/3 | 两配置 build/Automation 与核心 Debug/Release/总 driver 均 0 | 同上定向修复 | `retry1/source/` 新副本、全新 core-binary 与 UE 生成目录；两套完整验收重跑，保留初轮日志 |

初轮日志：`build-evidence/cor009-20261201/build-Development.log`、`ue-exit-codes.txt`。
修复轮日志根：`build-evidence/cor009-20261201/retry1/`。

## 共享源码清单

以下 51 项与根 CMake 列表一致，由 UBT 从原始目录直接发现，不是 Plugin 副本。

```text
PhysicsCore/src/Data/BallDefinition.cpp
PhysicsCore/src/Data/ClothProfile.cpp
PhysicsCore/src/Data/CoreConfig.cpp
PhysicsCore/src/Data/CushionProfile.cpp
PhysicsCore/src/Data/PocketProfile.cpp
PhysicsCore/src/Data/TableDefinition.cpp
PhysicsCore/src/Physics/AngularUpdate.cpp
PhysicsCore/src/Physics/BallContact.cpp
PhysicsCore/src/Physics/BallPairs.cpp
PhysicsCore/src/Physics/BallResponse.cpp
PhysicsCore/src/Physics/BallState.cpp
PhysicsCore/src/Physics/ClothFriction.cpp
PhysicsCore/src/Physics/CushionContact.cpp
PhysicsCore/src/Physics/CushionResponse.cpp
PhysicsCore/src/Physics/PhysicsFault.cpp
PhysicsCore/src/Physics/PhysicsService.cpp
PhysicsCore/src/Physics/PhysicsSnapshot.cpp
PhysicsCore/src/Physics/PocketContact.cpp
PhysicsCore/src/Physics/PocketSimulation.cpp
PhysicsCore/src/Physics/PocketState.cpp
PhysicsCore/src/Physics/RollingResistance.cpp
PhysicsCore/src/Physics/Touching.cpp
PhysicsCore/src/Replay/CollisionLog.cpp
PhysicsCore/src/Replay/PhysicsShotRecord.cpp
PhysicsCore/src/Replay/ReplayController.cpp
PhysicsCore/src/Replay/ShotRecord.cpp
PhysicsCore/src/Replay/ShotReplay.cpp
PhysicsCore/src/Shot/CueImpulse.cpp
PhysicsCore/src/Shot/CueProfile.cpp
PhysicsCore/src/Shot/ShotInput.cpp
PhysicsCore/src/Table/BallPlacement.cpp
PhysicsCore/src/Table/TableGeometry.cpp
PhysicsCore/src/Validation/DebugOptions.cpp
RulesCore/src/BallOn.cpp
RulesCore/src/BallValues.cpp
RulesCore/src/ColorRespot.cpp
RulesCore/src/CueBallFoul.cpp
RulesCore/src/FinalColors.cpp
RulesCore/src/FirstContact.cpp
RulesCore/src/FoulValue.cpp
RulesCore/src/FrameEnd.cpp
RulesCore/src/FrameOpening.cpp
RulesCore/src/FrameSave.cpp
RulesCore/src/FreeBall.cpp
RulesCore/src/MatchState.cpp
RulesCore/src/Migration.cpp
RulesCore/src/Miss.cpp
RulesCore/src/MultiBallShot.cpp
RulesCore/src/ShotPhysicsResult.cpp
RulesCore/src/ShotScoring.cpp
RulesCore/src/TurnSwitch.cpp
```

# COR-008 UE 类型转换层 checkpoint

- 日期：2026-12-01（Asia/Shanghai）；唯一目标 COR-008。
- 输入基线：`77f906118239d91c88d59eefc743e8a874719560`，分支 `main`。
  初始授权外 fetch/ls-remote exit 0，实时 main 与 HEAD 相同，ahead/behind 0/0；这是本次查询记录。
- 当前状态：DONE；全部验收完成，停在 COR-008。
- 统计：74/121 DONE、10 REVIEW、0 IN_PROGRESS、0 BLOCKED、37 TODO。
- 首次验收失败 1；修复重试 1/3 成功，无源码、断言、容差或基线变更。

## 转换与所有权

Plugin `SnookerPhysicsUE` 的 `SnookerTypeConversions.h/.cpp` 提供
`SnookerUE::Conversions` 十二个显式双向转换：Position、LinearVelocity、PolarVector、
AxialVector、Quaternion、Transform。公共 API 引用仓库原 `CoreTypes.h`；不复制核心文件，
不向任何核心引入 Unreal 头，不新增模拟源编译或后端。

核心是 SI/double、台心原点、右手 XY 平面及 +Z 向上；UE 台面局部轴遵循核心 +X、-Y、+Z，
是反射 `M=diag(1,-1,1)`，det=-1。位置/线速度 `100*M`（m/cm、m/s/cm/s）；
极向量方向 `M`，轴向量角速度 `det(M)*M=(-x,y,-z)`，rad/s 不缩放。
旋转 `R_UE=M*R_core*M`，故四元数 `(-x,y,-z,w)`；平移按位置规则，Scale 无量纲不变，
允许非均匀、负和零值（零值不承诺可逆）。世界放置独立处理，不二次缩放厘米。

函数无状态、可在任意线程转换调用者拥有的数值，不写核心模拟或规则状态。
`Success` 是唯一成功结果；`NonFiniteInput`、`NonUnitQuaternion`、`NonFiniteResult`
明确拒绝非法值且保持完整输出，无归一化/截断/物理故障。四元数沿用核心平方范数容差 `1e-9`。
服务的 shot/step/snapshot 原公共接口保留 SI，仍明确拒绝未接入的真实模拟。

完整契约见 [UE_INTEGRATION](../UE_INTEGRATION.md#cor-008-type-conversion-boundary)，
命令、日志和失败记录见 [验收证据](../evidence/cor008-20261201.md)。

## 验收结果与重试

| 检查 | 结果 / 退出码 |
|---|---|
| 核心配置、Debug 构建 | 独立新源码副本；configure=0、build=0 |
| 核心 Debug CTest 初轮 | 94/95，422.17s；CTest=8，原 driver=1 |
| Debug 修复重试 1 | 沙箱外只重跑 `core_debug_cli`，1/1 成功，23.23s，CTest=0；合计 95 项成功覆盖 |
| 核心 Release | 新鲜全量构建=0，CTest 95/95、50.85s、exit 0；核心修复/续跑 driver=0 |
| UE5.8.4 Development | CL58902052，36 actions，229.98s，build=0 |
| UE5.8.4 DebugGame | 同版本，36 actions，188.57s，build=0 |
| Development Automation | 4/4 Success，零 warning/failed/notRun，Editor=0、driver=0 |
| DebugGame Automation | 4/4 Success，零 warning/failed/notRun，Editor=0、driver=0；实际 DebugGame exe/DLL 通过 |
| UE 总验收入口 | exit 0 |
| 核心 Unreal include 扫描 | 零匹配，rg=1 为无匹配语义 |

失败原文：Node `spawnSync .../Debug/snooker_physics_lab.exe EPERM`。
根因是沙箱内 Node 子进程执行权限，不是数值断言或核心回归；修复在沙箱外运行同一新二进制，
只重跑失败项，不重复原已通过 94 项。保留初始 CTest=8 和入口=1，不覆盖原日志；原入口停止了
Release 阶段，修复入口已完成首次 Release 全量构建/测试。失败与重试预算保留为 1 次 / 1/3。
初始 Git/CIM/LFS 工具权限错误另见证据和本机 `tooling-failures.txt`，不混淆为数值测试失败。

精确测试名（Development/DebugGame 各运行一次）：

- `Snooker.Integration.COR008.Vectors`
- `Snooker.Integration.COR008.Quaternions`
- `Snooker.Integration.COR008.Transforms`
- `Snooker.Integration.COR008.InvalidInputs`

覆盖双向往返、米/厘米、轴方向/手性、极/轴向量、独立 Rodrigues 旋转、q/-q、组合旋转、
TransformPoint 一致性、非有限输入/溢出/非单位四元数与失败输出保持。
核心/四元数往返容差 `1e-12`；UE 厘米几何一致性 `1e-9`；失败输出保持用 0 容差。

## 隔离输入与用户资源

UE 使用全新 `build-evidence/cor008/source/`，89 项显式输入；86 个工作源码输入 SHA-256
与副本/manifest 一致，三项资源只在副本恢复 HEAD LFS 版本。没有复制旧 build、Intermediate、
Binaries、Saved 或 DDC；Automation 使用 Cold DDC。核心使用独立的
`build-evidence/cor008-core/source/` 与 `binary/`，341 个输入逐项 hash 一致。
341 项均与初始副本 manifest 一致；当前工作输入有 340 项相同，唯一差异是复制较早的
UE-only Automation driver（副本匹配输入基线 `77f9061`，当前匹配 UE 验收副本），不参与核心构建/测试。

用户 `UnrealProject/Content/Snooker/Meshes/SM_FoundationExample.uasset` 保留，
不覆盖、不回退、不暂存；工作目录 SHA-256 始终为
`6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。
隔离 UE 副本的提交版本 SHA-256 是
`298194ed5b5af45d6ee43979c1ae5c15f2693bf785204bb6325da9e148cf8eb4`。

## 停止位置与下一次阅读

全部验收后重新 fetch，发布前实时 main 仍是输入基线，ahead/behind 0/0，无待整合提交；
LFS fetch/fsck 和全量 diff check 均 exit 0。UTF-8、文档引用、状态及源码输入一致性检查通过。
本次暂存只包含转换源码、测试入口和对应设计/证据/状态/交接文档，用户网格与生成物不进入提交。
提交、推送、实时 GitHub ref 核验的本机记录位于 `build-evidence/cor008/`；后续必须重新查询 Git。

本次只完成 COR-008。COR-009 原模拟源编译、真实服务生命周期和事件/故障转发未开始；
COR-010 UE/CLI 实际整杆事件/球位对照未开始。DAT、PHY、Rules、角色、动画、UI 和打包不在范围内。
新的任务授权后先核对实时 Git，读 PROJECT_STATE、本 checkpoint、目标状态行和目标验收；
转换相关入口为 `SnookerTypeConversions.h/.cpp`、`SnookerConversionTests.cpp`、
FND-005 坐标规范与 `tools/ue/Test-Automation.ps1`。不自动启动下一任务。

# COR-007 Plugin 公共接口 checkpoint

- 日期：2026-12-01（Asia/Shanghai）；唯一目标 COR-007。
- 输入基线：`8cb3863`。开始时 fetch 后 HEAD 与 origin/main ahead/behind 0/0；这是本次查询记录。
- 当前状态：DONE。UE5.8.4 CL58902052 Development/DebugGame 构建通过，两组真实 Automation
  各 3/3，Editor/driver 全部 exit 0；新鲜核心 C++17 Debug/Release 各 95/95，全部入口 exit 0。
- 统计：73/121 DONE、10 REVIEW、0 IN_PROGRESS、0 BLOCKED、38 TODO。
- 验收失败 0；修复重试 0/3。没有放宽断言、变更容差或基线。

## 公共接口与所有权

- `USnookerPhysicsSubsystem`：每个 Game/PIE/GamePreview 世界自动创建一个，Editor/EditorPreview
  不创建。无自动 tick。COR-009 将由此唯一持有真实 `ISnookerPhysicsService`，当前没有后端实例。
- `USnookerBallComponent` / `USnookerTableComponent`：Actor 所有的 SceneComponent，注册期间
  弱绑定当前世界 Subsystem，注销/世界结束后返回 null；球 ID 只是呈现绑定。组件无解算和规则状态。
- `TryBeginShot` / `TryStep` / `TryGetSnapshot` 使用原核心数据类型。当前返回 false 和不可用原因，
  保留输入/输出；不伪造 Settled、snapshot、物理事件或故障。Blueprint 暴露可用性及组件绑定。
- 事件与 `PhysicsFault` 分别使用私有 native delegate，通过 Add/Remove + handle 订阅。
  外部不能广播，deinit 清理监听。真实转发的顺序、一次性消费、故障锁存和重入防护留给 COR-009。

完整设计见 [UE_INTEGRATION](../UE_INTEGRATION.md)，命令/日志/退出码见
[验收证据](../evidence/cor007-20261201.md)，测试入口见 [UE_AUTOMATION](../UE_AUTOMATION.md)。

## 上下游契约

- 上游 FND-002：实际 UE5.8.4 与模块/构建入口；COR-002：三个独立 C++17 核心及单向依赖。
  FND-006/007/008 的日志、Automation 和只读调试组件继续提供基础设施。
- PhysicsCore 所有模拟结果；RulesCore 所有分数、犯规、轮次和规则状态。核心没有 Unreal 头。
  Plugin 公共层使用仓库原头文件，没有复制共享 `.h/.cpp`，没有 Chaos 球台解算。
- COR-008：原 SI/轴向协议与 FVector/FQuat/FTransform 包装及真实 UE 往返测试。
- COR-009：编译仓库原模拟源，构造/销毁真实服务并调用原协议；实现事件顺序、去重、故障和重入
  防护，更新 availability，验证 Development/DebugGame 与独立 C++17。
- COR-010：同一配置/快照/输入的真实 UE/CLI 事件及最终球位对照。本次没有实现或声称这些验收。

## 验收与用户修改

UE 使用无旧生成物的 `build-evidence/cor007/source/`；核心使用独立的
`build-evidence/cor007-core/source/`。公开头、实现、测试、Build.cs 和 driver 的 9 个文件
已逐一核对 SHA-256，与 UE 隔离副本一致。三项 Automation 的精确测试名和覆盖范围见证据。
核心 Debug CTest 483.15s、Release 53.38s；331 个核心/测试/数据/CLI 输入文件与工作目录
一致。核心 Unreal include 检查零匹配（rg exit 1 的无匹配语义），无反向 UE 依赖。

保留用户修改的 `UnrealProject/Content/Snooker/Meshes/SM_FoundationExample.uasset`，不覆盖、
不回退、不暂存；工作目录 SHA-256 为 `6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。
只有隔离副本使用提交中的 LFS 原件。生成目录、日志及本机状态不提交。

## 下一会话最小阅读集合

本会话完成后停在 COR-007，不自动开始后续任务。新的授权到来后，先按 AGENTS.md 检查实时 Git，
再读 PROJECT_STATE、本 checkpoint 最终结论、TASK_STATUS 对应行和 EXECUTABLE_TASKS 的目标/直接契约。

若下一目标为 COR-008，代码从以下集合开始，按具体依赖扩展：

1. `docs/UE_INTEGRATION.md` 的公共接口及 COR-008 段落。
2. `PhysicsCore/include/Snooker/Math/SnookerCoordinateConvention.md` 与 `SnookerUnits.h`。
3. `UnrealProject/Plugins/SnookerPhysics/Source/SnookerPhysicsUE/Public/SnookerPhysicsSubsystem.h`。
4. 同模块 `Private/Tests/SnookerInterfaceTests.cpp` 与 `SnookerFoundationTests.cpp`。
5. `tools/ue/Test-Automation.ps1`；需要模块依赖时再读同模块 Build.cs。

## 收尾与停止位置

COR-007 无剩余验收。本次验收后已重新执行 `git fetch origin main`，与上游 ahead/behind
为 0/0，无待整合上游提交；`git lfs fetch origin main` 和 `git lfs fsck --objects origin/main`
均成功。该结果是 2026-12-01 本次发布前查询记录，后续必须重新查询 Git。

提交仅包含 COR-007 源码、测试入口和设计/证据/状态/交接文档。推送及实时 ref 核对的
机器日志保留于 `build-evidence/cor007/`。本会话完成后停止，不启动 COR-008；
后续需新会话读取上述最小集合并检查实时 Git，保留用户资源修改。

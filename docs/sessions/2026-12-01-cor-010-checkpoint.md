# COR-010 UE / CLI 对照 checkpoint

- 日期：2026-12-01（Asia/Shanghai）；唯一目标COR-010，当前 **DONE**，停止在本任务。
- 输入基线：main，`0b6154339154d01f9d7ed4859f7a2888cd41c32b`，包含COR-008/009。
- 初始受控提权后的实时fetch/ls-remote成功，GitHub main等于输入基线，behind/ahead0/0。
- 完整命令、15项单独验收、参数版本和原始日志位置见 [COR-010证据](../evidence/cor010-20261201.md)。

## 实现

真实World Subsystem通过原始CreatePhysicsService工厂配置并独占ISnookerPhysicsService，
显式转发BeginShot、Step、IsSettled、GetEvents、SaveSnapshot及独立GetFault。
新增Ready、事务配置/查询、回调重入保护、事件按序一次转发及故障一次通知；未配置行为保留。
Ball/Table只做呈现绑定，核心/规则职责不变，无Chaos球桌求解或规则/分数写入。

新增独立C++17 snooker_parity、共享纯传输parity-v1结构化导出、首差异Node比较器、
独立CTest及真实UE Automation。完整记录包含输入、全部中间事件、最终快照/落袋、结果和故障。
NormalRelativeSpeed只采集已有响应前诊断；legacy event/PhysicsShotRecord-v2字节不变。
工厂及必要序列化边界用原生Export宏跨DLL，核心没有Unreal头。

## 先完成的最小链路

先在retry1新副本完成single-ball真实UE/CLI端到端：Development build0，Automation9/9，
Editor/driver0，134有序字段容差0相等。之后才扩展multi-ball、pocket-pot、timeout与BoundaryContract。

## 最终验收

| 检查 | 结果 |
|---|---|
| UE5.8.4 CL58902052 Development | build0，87 actions，285.20s；Automation13/13，Editor/driver0 |
| UE5.8.4 DebugGame | build0，87 actions，239.23s；Automation13/13，Editor/driver0 |
| 独立CMake Debug | configure/build/CTest0，96/96，385.40s |
| 独立CMake Release | build/CTest0，96/96，55.10s；总core driver0 |
| 正常single-ball | Settled，580步3事件，134字段exact |
| 多球与碰库 | Settled，1611步10事件，324字段exact |
| 真实目标球2进袋 | Settled，483步550事件，7838字段exact，终态Potted |
| 独立Timeout故障 | 最后完成步2/1事件，fault步3，145字段exact；不生成Fault事件 |
| 输入拒绝/生命周期 | 3拒绝事务、3杆重入/只读、晚订阅和事件去重、故障重复Step去重及新杆重置通过 |
| 实际输入扰动 | 两配置compare预期1、driver0；step0/ball1/input.forwardSpeed/CLI0.3/UE0.25 |
| 原始核心来源 | 两配置各51/51原始编译和DLL对象；无核心副本，118个核心源码/头无UE include |
| 全新输入和缓存 | final/source395项显式输入及SHA256匹配；无旧产物，Editor Cold DDC无flush失败/graph fallback |

正常参数schema bundle-v2/版本six-pocket-engineering-v2；timeout配置版本另加-cor010-timeout，
时限0.01s，初始快照参数字段一致。快照v3；ShotInput是既有无版本14-token布局，
parity-v1明确标记。固定步长1/240s，相同终止条件，所有CLI/UE比较容差0，无跨编译器例外。

## 用户文件与提交边界

用户网格 `UnrealProject/Content/Snooker/Meshes/SM_FoundationExample.uasset` 从未覆盖/回退/暂存。
初始及验收SHA256：`6ac3742ff06e83a2878556792d59caee11289977afd11cba3e3a95530221f900`。
隔离副本使用HEAD LFS资源，网格SHA256：
`298194ed5b5af45d6ee43979c1ae5c15f2693bf785204bb6325da9e148cf8eb4`。
提交仅含COR-010源代码、测试和文档；build/build-evidence/UE产物/用户设置和网格均排除。

## 失败与重试（跨会话账本）

- 初轮UE：LNK2019 PhysicsEvent::Serialize、LNK1120，build6、外层driver1。
  根因是新测试调用的已有非inline serializer缺DLL导出；仅在ISnookerPhysicsService.h补SNOOKER_CORE_API。
  该轮停止DebugGame/Automation，初轮日志保留在first/。
- 初轮CLI configure/build0，但CTest8/driver8；明确spawn probe为Node spawnSync EPERM。
  未改代码/断言，相同二进制允许子进程后1/1通过；沙箱权限问题与物理结果分开记录。
- 修复重试1/3：新retry1副本通过首条真实链路。最终新final副本全部验收通过，无新增代码失败/修复。
- 初始Git沙箱FETCH_HEAD/Schannel错误在受控提权后解决，不宣称初轮已同步。
- 文档收尾读取WinPS UTF16原始日志曾触发UTF8解码guard；在写文档前中止，改为BOM识别后通过。
  此为日志处理，不是代码或验收失败，未重跑已通过的测试。

原始日志根 `build-evidence/cor010-20261201/`，不提交日志与二进制。
代码验收失败1次、沙箱运行失败1次，修复重试1/3成功，没有删除测试/放宽容差/修改baseline。

## 发布核对与停止位置

验收后按仓库流程fetch、整合上游、LFS fetch/fsck、检查diff/暂存白名单、提交并push，
再以fetch和实时ls-remote核对GitHub；查询原始结果保存在本机发布日志，不能将缓存tracking ref当实时证明。
本checkpoint不写永久的latest commit/clean/synced结论，发布提交号以Git实时查询为准。

总状态：DONE76/121、REVIEW10、TODO35、IN_PROGRESS/BLOCKED0。
其他REVIEW是COR-004、DAT-001至006、VAL-001、VAL-002、REL-001；剩余验收见主表/执行任务。
DAT、PHY、Rules业务、角色、动画、UI、音效、打包均未扩展。停在COR-010，不自动开始其他任务。

发布前查询已通过：2026-12-01 fetch、实时ls-remote、LFS fetch/fsck和merge --ff-only均exit0，
远端main为输入基线，behind/ahead0/0；UTF-8、52个相对引用、格式与76/10/35状态统计通过。
最终commit/push与实时ref查询输出保存在本机 `final/publish-git.txt`，以该次查询为准。

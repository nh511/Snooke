# FND-006 UE 日志接入 checkpoint

- Date: 2026-11-30（Asia/Shanghai）
- Branch: main
- Baseline commit: `0806203`，本任务实现与验收基于其上的工作树。
- Working-tree changes: 仅下列 FND-006 文件；提交归属用本 checkpoint 的 Git 历史查询。
- Remote verification: 2026-11-30 已用 `git ls-remote origin refs/heads/main` 核实实现提交 `c4322f6` 发布；详情见下方。
- Status: DONE；70/121 DONE，12 REVIEW，39 TODO。

## Goal 与完成项

复用现有独立 Logger，将 Physics、Rules、Shot、Replay、Validation、Interaction
转发为 UE 原生日志；保留 ShotId/UTF-8，验证核心与 UE 两层过滤、级别与正式版本降量。
独立核心没有新增 Unreal 头文件或复制源码。独立核心原始日志头由 Build.cs 直接引用。
Production sink 最低 Warning，Test/Shipping 自动强制；诊断命令不编译进正式版本。

## Modified files

- Plugin `SnookerPhysicsUE.Build.cs`、`Private/SnookerPhysicsUEModule.cpp`。
- Plugin `Public/SnookerUELog.h`、`Private/SnookerUELog.cpp`。
- `tools/ue/Test-Logging.ps1`；`docs/UE_LOGGING.md`。
- `docs/TASK_STATUS.md`、`docs/PROJECT_STATE.md`、本 checkpoint 和验收证据。

## Tests and evidence

完整命令、退出码与案例解释见 [验收证据](../evidence/fnd006-20261130.md)。
本机原始记录 present 于忽略目录 `build-evidence/fnd006`、`build-evidence/fnd006-core-a0`。

- UE5.8.4 CL58902052：Editor Win64 Development 与 Game Win64 Shipping 构建退出 0。
- `tools/ue/Test-Logging.ps1 -EngineRoot E:/UE_5.8 -Evidence build-evidence/fnd006/editor-a2`：
  七组真实 Editor 退出均为 0，总 driver 0；记录数 18/24/18/6/12/0/12。
  参数向量、Editor 日志和退出码保留；加载 DLL 确认来自本工作区。
- `tools/Test-Current.ps1 -Run fnd006-core-a0 -CMake E:/CMake/bin/cmake.exe`：
  configure、双配置 build、双配置 CTest 全部 0；Debug 94/94（361.36 秒），
  Release 94/94（54.47 秒）。原有日志/文件 sink 测试包含在内。
- Shipping 实际定义为 `UE_BUILD_SHIPPING=1`、`USE_LOGGING_IN_SHIPPING=0`；
  EXE 不含诊断命令/消息字符串。未宣称 Shipping cooked 游戏运行已验收。

## Failures and root causes

- 启动 fetch 沙箱写权限失败；所需执行权限下重试成功。
- UE build：a0 沙箱 .NET 启动退出 `-532462766`；a1 编译退出 6，根因为
  UE_LOG 类别需编译期绑定及 LogLevel 名称歧义；a2 修复后成功。修复重试 2/3。
- Editor harness：a0 用 Quit 未关闭，只终止核实属于本任务的 PID3784，driver 1；
  a1 改为 QUIT_EDITOR 但 PowerShell 5.1 句柄丢失导致空退出码，driver 1；
  a2 保留 Handle 并 Refresh 后全部成功。修复重试 2/3；180 秒超时保护已加入。
- 历史独立日志测试路径控制字符问题重试 1 已解决。本次无未解决根因。
- 未跳过测试、改变容差、基线或核心协议。没有达到重复阻塞失败四次的情况。

## Remaining acceptance 与直接上下游契约

- 本次 FND-006 无剩余验收；使用同一 shot=42 的诊断记录验证日志通路，不模拟击球。
- 上游：FND-001 工程与既有纯 C++17 Logger；FND-002 的真实 UE 安装/模块构建。
- 输出：`SnookerUE::MakeLogger` 返回既有 `Snooker::Logger`，类别和核心格式不变；
  UE 消息为 `[shot=<uint64>]`，级别映射见使用文档。调用者负责 Logger 同步。
- 下游：FND-007 保留 UE Automation 框架；FND-008 保留 Developer Settings/可视化。
  COR-007..010 保留 Subsystem、类型转换、核心 .cpp 编译和真实击球结果对照。
- 不启动以上任务；不修改球状态、规则、分数或 PhysicsFault 通道。

## 发布与下一步

2026-11-30 按 VERSION_CONTROL.md 发布前执行 `git fetch origin main`，双方独有提交
为 `0/0`，无需合并；`git lfs pull origin` 完成，`git lfs fsck --objects` 为 OK，
无新增 LFS 对象。十个文件通过 UTF-8、引用、格式、状态一致性及密钥模式检查，
暂存清单无生成目录。提交 `c4322f6fef9984ae907d9ff7ec177a74c6c7ed2b` 后
`git push origin main` 成功，实时 `git ls-remote origin refs/heads/main` 返回同一哈希。
本机记录在 `build-evidence/fnd006/publish-implementation.json`。
本段是该次发布快照；本 checkpoint 的发布补记提交通过 Git 历史查询，后续仍需核对实时 Git。

本次停在 FND-006。下一会话先核对实时 Git，读取 PROJECT_STATE 和此 checkpoint；
仅在用户授权后选择 FND-007 或 FND-008。优先读其台账与任务契约，不读取全部历史
日志、无关模块或基线 CSV。

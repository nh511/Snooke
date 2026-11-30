# FND-006 UE 日志接入

`SnookerPhysicsUE/Public/SnookerUELog.h` 的 `SnookerUE::MakeLogger` 返回现有的
`Snooker::Logger`，同步 sink 将记录转发到 UE 原生日志。Build.cs 直接引用仓库
`PhysicsCore/include`；核心日志头文件没有 Unreal 依赖，也没有复制源码。

| 核心类别 | UE 类别 |
| --- | --- |
| Physics | LogSnookerPhysics |
| Rules | LogSnookerRules |
| Shot | LogSnookerShot |
| Replay | LogSnookerReplay |
| Validation | LogSnookerValidation |
| Interaction | LogSnookerInteraction |

Trace → Verbose，Info → Log，Warning/Error 保持对应级别，Off 不输出。
每条 UE 记录保留 `[shot=<uint64>]`，消息按 UTF-8 转换，消息中的 `%` 作为文本处理。
独立命令行和文件继续使用原来的 `Logger::StreamSink`，格式不变。

```cpp
#include "SnookerUELog.h"

auto Log = SnookerUE::MakeLogger(); // Development 默认 Info
Log.SetMinimum(Snooker::LogCategory::Physics, Snooker::LogLevel::Warning);
Log.SetMinimum(Snooker::LogCategory::Replay, Snooker::LogLevel::Off);
Log.Write(Snooker::LogCategory::Shot, Snooker::LogLevel::Info, ShotId, "shot submitted");
```

调用者持有 Logger，负责其配置与写入的同步；sink 不捕获 UObject 或模块实例。
业务只应在实际事件发生时写记录。日志接口不提交击球，也不修改球、规则或分数。

## 类别过滤与日志量

核心 `SetMinimum` 和 UE 类别过滤依次生效。开发时要看到 Trace，既要将核心阈值
设为 Trace，也要通过 UE `Log` 控制台命令或启动参数将对应类别设为 Verbose：

```text
Log LogSnookerPhysics Warning
Log LogSnookerReplay off
-LogCmds="LogSnookerPhysics Warning,LogSnookerShot Verbose,LogSnookerReplay off"
```

`MakeLogger(LogLevel::Trace, ELogProfile::Production)` 可在 Development 中检查
正式版本策略：最低 Warning，即使随后用 SetMinimum 降低阈值，sink 仍拦截
Trace/Info。Test/Shipping 编译自动强制采用这个策略。项目未启用
`bUseLoggingInShipping`；UE Shipping 还可以在编译期完全移除 UE_LOG 输出。
不为日志验收修改引擎或启用正式版本详细日志。

## 本任务验证入口

开发 Editor 提供 `Snooker.Log.Probe default|trace|core-filter|production`，生成同一
`shot=42` 下六类、四级和 Off 的诊断输入，包含中文与百分号。此命令不模拟击球，
不验证物理结果；真实击球服务及 UE/独立结果对照仍属于 COR-007 至 COR-010。
Test/Shipping 不编译此诊断命令。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/ue/Test-Logging.ps1 -EngineRoot E:/UE_5.8 -Evidence build-evidence/fnd006/editor-new
```

该脚本核实实际 5.8.4 安装，启动真实 `UnrealEditor-Cmd.exe`，执行七组日志验证，
通过 `QUIT_EDITOR` 退出，逐条比较类别、级别、ShotId、UTF-8 内容和记录数。
命令参数、Editor 退出码与日志保存在新证据目录；每个进程有 180 秒超时保护。
这是 FND-006 定向验收，不建立 FND-007 的 UE Automation 框架。

本机结果与完整命令见 [验收证据](evidence/fnd006-20261130.md)。

# FND-008 开发者调试开关

目标引擎为 UE **5.8.4**。Development / DebugGame 提供以下入口，Shipping / Test
不注册这些变量或命令，也不执行诊断文件读取和绘制。验收结果见
[FND-008 evidence](evidence/fnd008-20261130.md)。

真实 RHI 已验证五个单项、`all` 和 `none`。碰撞十字使用厘米单位，步骤文字使用引擎的
UnlitText 材质，避免依赖场景照明。

## 同一套核心协议

UE 编译仓库原始 `PhysicsCore/src/Validation/DebugOptions.cpp`，不复制实现。
独立 `snooker_simulate --debug=<选项>`、`debug.json` 和 UE 都使用
`Snooker::DebugOptions::Parse`、`DebugFlag` 和 `snooker-debug-v1`。

| 核心标准名称 | DebugFlag / bit | UE 逐项变量 | 显示 |
|---|---|---|---|
| `trajectory` | `Trajectory` / 1 | `Snooker.Debug.Trajectory` | 青色轨迹线 |
| `collision-points` | `CollisionPoints` / 2 | `Snooker.Debug.CollisionPoints` | 红色碰撞点及三轴短十字 |
| `contact-normals` | `ContactNormals` / 4 | `Snooker.Debug.ContactNormals` | 黄色接触法线箭头 |
| `sleeping` | `SleepingState` / 8 | `Snooker.Debug.Sleeping` | 绿色睡眠 / 橙色活动球轮廓 |
| `physics-steps` | `PhysicsStepCount` / 16 | `Snooker.Debug.PhysicsSteps` | 白色世界文字 `Physics step: N` |

`all` 为 mask 31，`none` 为 mask 0。逗号列表从左向右解析；例如
`all,none,trajectory` 仅启用轨迹。保留既有别名 `paths`、`collisions`、`contacts`、
`normals`、`contact-normal`、`sleep`、`sleeping-state`、`steps`、`step-count`。
值不区分大小写；空值、空 token、未知名称和带空格的 token 被拒绝。
解析失败保留此前有效选项，不改变物理或规则状态。

## 配置和运行时操作

等价开发者配置入口为 `UnrealProject/Config/DefaultSnookerDebug.ini`：

```ini
[Snooker.Debug]
Options=none
```

启动时先读取这个配置，再依次处理每个 `--debug=` 参数，后一个替换前一个。
例如给 Editor 启动参数添加 `--debug=trajectory,physics-steps`，有效 mask 为 17。
无效配置或启动选项拒绝整个更新；首次启动保持默认 none，并记录原因。

在 UE 控制台执行：

```text
Snooker.Debug.Options all
Snooker.Debug.Trajectory 0
Snooker.Debug.Trajectory 1
Snooker.Debug.Trajectory -1
Snooker.Debug.Options none
```

五个逐项变量均接受 `0` 关闭、`1` 开启、`-1` 继承聚合选项。
逐项变量覆盖聚合选项；重新设置 `Snooker.Debug.Options` 会将所有逐项变量重置为
`-1`，因此 `all` / `none` 始终完整生效。无效变量值保留此前有效状态。
变量变化立即重绘已加载诊断，关闭时清除相应类别；不清理其他系统的绘制。

`Snooker.Debug.Reload` 重新读取 ini 和原启动参数，重置逐项覆盖。
`Snooker.Debug.Clear` 移除当前世界中本模块持有的诊断显示对象。

## 读取真实核心导出

先用独立工具生成调试数据；以下路径需替换为本机新构建目录和空输出目录：

```powershell
& <core-binary>/Release/snooker_physics_lab.exe data/bundles/six-pocket-engineering.bundle <lab-output> ball-collision
& <core-binary>/Release/snooker_simulate.exe data/bundles/six-pocket-engineering.bundle <lab-output>/ball-collision/initial.snapshot <lab-output>/ball-collision/shot.input <simulation-output> --debug=all
```

在 Editor 世界中执行，路径含空格时加双引号：

```text
Snooker.Debug.LoadExport "<simulation-output>"
Snooker.Debug.Options all
Snooker.Debug.Options none
```

该命令只读 `debug.json`、`viewer.json` 和 `trajectory.csv`；校验 schema、开关元数据
与核心协议的一致性，再导入轨迹、接触点/法线、最终睡眠状态和最终物理步数。
加载成功后采用该 `debug.json` 的选项并重置逐项覆盖，其他已显示世界也随之更新。
加载失败保留此前显示及选项。坐标复用原核心 SI/UE 基础约定，显示位置单位为厘米。

这是离线诊断数据显示入口。UE 仅显示不可变的 `FDebugFrame`，不运行物理模拟、
不提交击球，不修改球/规则/得分/PhysicsFault，也不构成 COR-007 至 COR-010 的服务接入。
诊断组件由本模块单独拥有，支持世界清理和模块关闭。

## 验证入口

完整独立验证仍使用 `tools/Test-Current.ps1`，Debug / Release 各运行全部 CTest。
`core_debug_options` 覆盖全部 32 mask，`core_debug_cli` 运行真实模拟器并检查
`debug.json` 与开关不改变最终物理快照。

UE 构建后使用 `tools/ue/Test-DebugOptions.ps1`。传入 `-Render` 执行真实 RHI
像素检查和八张 none / 五单项 / all / 再次 none PNG；不传则使用 NullRHI，仅验证配置、
映射和世界组件，不构成像素验收。`tools/ue/Test-DebugShipping.ps1` 检查实际
Shipping 宏、可执行文件标记及插件对象符号。

精确测试名、命令、退出码、新源码来源和失败重试记录见验收证据；不把独立核心测试、
世界组件检查和渲染检查互相替代。

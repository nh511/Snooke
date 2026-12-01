# FND-007 自动化测试入口

独立核心与 UE Automation 是两个入口，必须分别记录结果。目标引擎为实际安装的
UE **5.8.4**；脚本读取 `Engine/Build/Build.version` 验证补丁版本。

## 独立 C++17 / CTest

在仓库根目录运行，给新验收选择不存在的 build 和 evidence 名称：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/Test-Current.ps1 -Run fnd007-core-new -CMake E:/CMake/bin/cmake.exe -BuildDirectory E:/workSpace/Snooke/build-fnd007-new
```

此入口依次 configure、build Debug、CTest Debug、build Release、CTest Release，任一步非零
即失败；完整输出和每步退出码在 `build-evidence/<Run>/`。省略 `-BuildDirectory` 时保留
既有 `build/` 行为。纯核心入口不需要 UE。本次验收还使用无生成目录的源码副本，见
[checkpoint](sessions/2026-11-30-fnd-007-checkpoint.md)。

`core_units` 检查正常单位契约。`UnitsFailureExit` 对同一可执行文件给出故意错误的数值
期望，CTest 的 `WILL_FAIL` 只验证该进程确实失败，不修改数值断言。独立观察真实失败：

```powershell
& ./build-fnd007-new/Debug/snooker_test_units.exe --expect-centimeters 99
$LASTEXITCODE # 必须为 1，输出 FAIL expected centimeters mismatch
```

Release 使用相同参数也应返回 1。验收时另在临时 `CTestTestfile.cmake` 中注册这个命令，
不设置 `WILL_FAIL`，确认 CTest 本身返回 8；该故意失败的探针不加入正常回归套件。
可重复执行双配置失败码检查，driver 在观察到预期失败码后返回 0：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/Test-CoreFailureExit.ps1 -BuildDirectory E:/workSpace/Snooke/build-fnd007-new -CTest E:/CMake/bin/ctest.exe -Evidence build-evidence/fnd007-failure-new
```

## UE Editor / Automation

先构建 Editor，再运行脚本。以下示例以本机安装路径为例，在仓库根目录执行：

```powershell
& E:/UE_5.8/Engine/Build/BatchFiles/Build.bat SnookerEditor Win64 Development -Project=E:/workSpace/Snooke/UnrealProject/Snooker.uproject -WaitMutex -NoHotReloadFromIDE
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/ue/Test-Automation.ps1 -EngineRoot E:/UE_5.8 -Evidence build-evidence/fnd007-editor-new
```

脚本实际启动 `UnrealEditor-Cmd.exe`，参数向量写入 `command.json`：

```text
<Snooker.uproject> -Unattended -NullRHI -NoSound -NoSplash -Culture=en -NoLogTimes -DDC=Cold
-AbsLog=<evidence>/editor.log -ReportExportPath=<evidence>/report
-ExecCmds="Automation RunTests Snooker.Foundation.FND007.,Automation Quit"
```

`Automation Quit` 排队等待测试结束，并将测试错误反映到进程退出码；不能替换成立即
退出 Editor 的命令。默认 300 秒超时，脚本仅终止自己启动的进程。英文 culture 避免
本机已记录的引擎本地化 smoke 自测问题，不修改项目语言设置或引擎测试。
`-DDC=Cold` 使用引擎提供的空白独立缓存 sandbox，启动时清空该 sandbox，
不依赖已有本地/共享 DDC，也不清空常用缓存；定义来自该安装的 `BaseEngine.ini`。

插件中的 `WITH_DEV_AUTOMATION_TESTS` 注册以下 EditorContext / ProductFilter 测试：

| 完整测试名 | 断言 |
|---|---|
| `Snooker.Foundation.FND007.ModuleLoading` | SnookerGame、SnookerEditor、SnookerPhysicsCore、SnookerPhysicsUE 已在启动后加载；DLL 路径属于本次项目目录 |
| `Snooker.Foundation.FND007.BasicUnits` | 原仓库头文件的一米等于 100 厘米、负值和零值单位契约 |

可在 Editor 的 Session Frontend / Automation 中以 `Snooker.Foundation.FND007` 搜索。
测试不加载缺失模块来掩盖启动失败，不编译核心 `.cpp`，不建立服务适配层、不修改球或规则状态。

脚本同时要求 Editor 退出 0、报告恰好包含两个指定测试且均为 Success、没有失败/未运行项，
以及日志有 `**** TEST COMPLETE. EXIT CODE: 0 ****`。缺失报告或零测试不能通过。
`editor.log` 包含测试名称与 Success/Fail；`report/index.json` 保存结构化结果；
`exit-codes.txt` 分别保存 Editor 与 driver 退出码；`summary.txt` 保存简短结果。

全新环境验收应先从 Git 清单恢复源码和 LFS 资源，再构建；不要复制旧的 `build`、
`Binaries`、`Intermediate`、`Saved` 或 DerivedDataCache。本机 FND-007 新副本的命令、
退出码和原始日志路径记录在 [验收证据](evidence/fnd007-20261130.md)。

## FND-008 调试开关与世界绘制

FND-008 使用 [Test-DebugOptions.ps1](../tools/ue/Test-DebugOptions.ps1)，配置和操作见
[UE_DEBUG_OPTIONS.md](UE_DEBUG_OPTIONS.md)。该入口先由给定的新核心构建生成真实
两球碰撞导出，再运行上述 FND-007 两项及以下五项，严格要求全部七项 Success：

- `Snooker.Foundation.FND008.ConfigAndCommandLine`
- `Snooker.Foundation.FND008.RuntimeMapping`
- `Snooker.Foundation.FND008.WorldDrawing`
- `Snooker.Foundation.FND008.ExportedDiagnostics`
- `Snooker.Foundation.FND008.RenderedDiagnostics`

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/ue/Test-DebugOptions.ps1 -EngineRoot E:/UE_5.8 -CoreBinary <fresh-core-binary> -CoreConfiguration Debug -Evidence <new-evidence-directory> -Configuration Development -Render -TimeoutSeconds 1800
```

`-Render` 省去 NullRHI，额外要求真实 SceneCapture2D 读回、八张 PNG 和像素测量记录；
绘制 fixture 只用于展示路径验收，真实物理数据的只读导入由 ExportedDiagnostics 单独验证。
不传 `-Render` 时仍运行组件和映射断言，但 RenderedDiagnostics 明确不给出像素证据。
`-Configuration DebugGame` 使用实际 `UnrealEditor-Win64-DebugGame-Cmd.exe`，
并核对实际加载的 DebugGame 插件 DLL。
两种模式都沿用独立 Cold DDC、Automation Quit 和严格退出码/报告校验。
具体像素、退出码和恢复轮结果见 [FND-008 evidence](evidence/fnd008-20261130.md)。

## COR-007 公共接口与生命周期

复用同一个 [Test-Automation.ps1](../tools/ue/Test-Automation.ps1)，通过
`-Suite COR007` 选择以下三项真实 Editor Automation：

| 完整测试名 | 断言 |
|---|---|
| `Snooker.Integration.COR007.SubsystemLifecycle` | Game/PIE/GamePreview 自动创建、世界隔离、Editor/EditorPreview 排除、真实世界销毁、监听移除及释放；实际插件 DLL 属于本次项目 |
| `Snooker.Integration.COR007.ComponentLifecycle` | 真实 Actor 的球/台组件注册、注销、重新注册、销毁与世界结束后的弱绑定清理；无组件模拟 tick |
| `Snooker.Integration.COR007.UnavailableService` | 初始化及销毁后均拒绝未接入的 shot/step/snapshot；不改输出，不伪造成功、事件或物理故障 |

从无生成物的隔离源码副本运行，构建及脚本必须指向同一副本。副本中的示例资源使用
提交版本，不覆盖工作目录里用户保存的资源。例如：

```powershell
& E:/UE_5.8/Engine/Build/BatchFiles/Build.bat SnookerEditor Win64 Development -Project=<source>/UnrealProject/Snooker.uproject -WaitMutex -NoHotReloadFromIDE
powershell.exe -NoProfile -ExecutionPolicy Bypass -File <source>/tools/ue/Test-Automation.ps1 -EngineRoot E:/UE_5.8 -Suite COR007 -Configuration Development -Evidence <new-development-evidence> -TimeoutSeconds 600
```

DebugGame 先构建 `SnookerEditor Win64 DebugGame`，再传 `-Configuration DebugGame`。
此配置使用专用 `UnrealEditor-Win64-DebugGame-Cmd.exe`，并要求日志实际出现
`UnrealEditor-SnookerPhysicsUE-Win64-DebugGame.dll`。两种配置都严格核对三项
Success、零失败/未执行、完成标志和 Editor/driver 退出码；命令向量、引擎版本、套件和
配置写入 `command.json`。测试使用 NullRHI，不声称渲染验收或真实物理模拟已经接入。
类型转换、共享模拟源码编译、UE/CLI 对照分别属于 COR-008/009/010。

## COR-008 type conversions

`-Suite COR008` runs four actual Editor tests from `SnookerConversionTests.cpp`:

| Full test name | Assertions |
|---|---|
| `Snooker.Integration.COR008.Vectors` | Real Plugin DLL provenance; Vec3d/FVector round trips, all basis axes, m/cm and m/s/cm/s, polar/axial mapping and angular cross-product consistency |
| `Snooker.Integration.COR008.Quaternions` | Quatd/FQuat round trips, axis and compound rotations, q/-q and basis-conjugated vector rotation |
| `Snooker.Integration.COR008.Transforms` | Transformd/FTransform round trips; translation units, dimensionless nonuniform/negative/zero scale, transformed-point consistency |
| `Snooker.Integration.COR008.InvalidInputs` | Nonfinite values, overflow, zero/nonunit quaternions, exact error results and unchanged output on failure |

Use a new explicit source snapshot without generated project files, restore the committed LFS
assets in that snapshot, and build `SnookerEditor Win64 Development` and `DebugGame` separately.
Run the driver for each configuration, pointing to that same snapshot:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File <source>/tools/ue/Test-Automation.ps1 -EngineRoot E:/UE_5.8 -Suite COR008 -Configuration Development -Evidence <new-development-evidence> -TimeoutSeconds 600
powershell.exe -NoProfile -ExecutionPolicy Bypass -File <source>/tools/ue/Test-Automation.ps1 -EngineRoot E:/UE_5.8 -Suite COR008 -Configuration DebugGame -Evidence <new-debuggame-evidence> -TimeoutSeconds 600
```

The driver verifies the installed engine is exactly 5.8.4, requests Cold DDC, checks exactly
four Success results, zero failures/unrun tests, the completion marker and Editor/driver exits 0.
DebugGame additionally verifies the actual DebugGame Plugin DLL was loaded. Vector/quaternion
round trips use absolute component tolerance `1e-12`; transformed UE points use `1e-9` cm.
Quaternion input validation retains the independent core squared-norm tolerance `1e-9`.
These are conversion tests, with no connected physics service or UE/CLI simulation parity.

## COR-009 shared source compilation

Build fresh `SnookerEditor Win64 Development` and `DebugGame` with the actual UE5.8.4 install,
then run the same driver with `-Suite COR009` for each configuration. This selects exactly
eight tests: all three COR-007 lifecycle/unavailable-service cases, all four COR-008 conversion
cases, and `Snooker.Integration.COR009.SharedSourceLinkage` from the Core module.

The new case checks the already-loaded Core DLL path and executes original, non-inline PhysicsCore
parsing and RulesCore ball-value lookup without a backend or shot. The report must contain all eight
as Success, with Editor/driver exits 0 and the existing real DebugGame DLL/completion checks.
Compile/link response files separately prove that all 51 original core TUs enter the DLL; the
Automation smoke does not replace that source audit or claim COR-010 simulation parity.

## COR-010 real UE/CLI parity

Use a fresh isolated source copy with the original core directories and committed LFS
resources. Keep user-modified assets outside the verification copy. Configure/build the
independent CMake targets in new output directories, then build both actual UE5.8.4 Editor
configurations. The integrated Automation driver requires a separately built CLI:

```powershell
& E:/UE_5.8/Engine/Build/BatchFiles/Build.bat SnookerEditor Win64 Development -Project=<source>/UnrealProject/Snooker.uproject -WaitMutex -NoHotReloadFromIDE
& E:/UE_5.8/Engine/Build/BatchFiles/Build.bat SnookerEditor Win64 DebugGame -Project=<source>/UnrealProject/Snooker.uproject -WaitMutex -NoHotReloadFromIDE
powershell.exe -NoProfile -ExecutionPolicy Bypass -File <source>/tools/ue/Test-Automation.ps1 -EngineRoot E:/UE_5.8 -Suite COR010 -CoreBinary <fresh-core-binary> -CoreConfiguration Release -Configuration Development -Evidence <new-development-evidence> -TimeoutSeconds 600
powershell.exe -NoProfile -ExecutionPolicy Bypass -File <source>/tools/ue/Test-Automation.ps1 -EngineRoot E:/UE_5.8 -Suite COR010 -CoreBinary <fresh-core-binary> -CoreConfiguration Debug -Configuration DebugGame -Evidence <new-debuggame-evidence> -TimeoutSeconds 600
```

The driver generates the canonical CLI bundle, initial snapshot, shot input and independent
reference records before launching Editor. `-SnookerParityInputs=<inputs>` and
`-SnookerParityOutput=<output>` pass those exact files and a fresh export destination to
Automation. The World Subsystem creates/owns the real service and forwards its native API;
no test backend or Chaos scene supplies the result. Each configuration also runs the eight
COR-007/008/009 regression cases. COR009's selector is now an explicit union of its three
prefixes, so it does not accidentally select the input-dependent COR010 cases.

COR010 covers `SingleBall`, `MultiBall`, `PocketPot`, `Timeout` and `BoundaryContract` under
`Snooker.Integration.COR010.`. Boundary checks cover service/input/frame rejection, output
preservation, callback reentrancy and event/fault deduplication. Physical faults use the core's
separate PhysicsFault channel; rejected input does not create a fault.

Each export is `snooker-parity-v1`, including parameter version/canonical bytes, initial
snapshot, all ShotInput fields, ordered events with contact-normal relative speed, complete
final snapshot/pocket states, outcome and independent fault data. UE and the external Node
comparator both require tolerance **0**. The driver also perturbs the serialized reference
shot input, reruns the real CLI, and requires the first difference against the actual UE
export to identify the changed input field. Its expected difference exit 1 is recorded
separately; genuine test/build/comparison failures still fail the driver.

Standalone reproduction without Editor:

```powershell
& <core-binary>/Release/snooker_parity.exe prepare <source>/data/bundles/six-pocket-engineering.bundle <new-input-root> all
& <core-binary>/Release/snooker_parity.exe run <new-input-root>/multi-ball <new-output.json>
node <source>/tools/parity/compare-parity.cjs <new-input-root>/multi-ball/reference.json <new-output.json>
```

`cor010_parity` is the independent CTest entry. It checks deterministic repeats, actual ball/
cushion contacts, real object-ball potting, independent Timeout, actual input perturbation,
and first-difference diagnostics for event ordering/payloads and terminal/fault fields.
Use [the COR-010 evidence](evidence/cor010-20261201.md) for actual commands, versions, results
and failure/retry counts; documentation alone is not an acceptance claim.

# 新电脑环境检查与 FND-002 阻塞记录（2026-11-30）

以下初次检查记录保留；用户随后授权安装，恢复进展见文末“工具补齐”。

本记录区分本机检查结果与历史机器验收。未完成独立核心回归或任何 UE 编辑器验收，不修改任务完成数量。

## 仓库与工具检查

| 检查项 | 实际结果 |
|---|---|
| 工作目录 | `E:\workSpace\Snooke`，初始为空目录 |
| 仓库恢复 | `git clone --branch main --single-branch https://github.com/nh511/Snooke.git .`，重试一次后 exit 0 |
| 分支/提交 | `main`，HEAD `4ae8027`，克隆后工作区干净 |
| 分支差异 | `git rev-list --left-right --count origin/main...main`：`0 0`，exit 0；无需 pull |
| Git | `2.54.0.windows.1` |
| Git LFS | `3.7.1`；普通权限索引刷新受限，提升执行权限后 `git lfs status` / `git lfs pull` 均 exit 0，无待恢复对象报告 |
| UE 完整版本 | `5.8.4-58902052+++UE5+Release-5.8`，非 Preview/源码替代版本 |
| UE 安装目录 | `E:\UE_5.8` |
| VS2022 | 未发现安装注册信息、默认安装目录、vswhere 或实例记录，尚无可用版本 |
| MSVC | `cl` 不在 PATH，未发现 VS2022 实例；版本未取得 |
| Windows SDK | 注册表 KitsRoot10 为 `C:\Program Files\Windows Kits\10\`，该目录只有 Catalogs；该路径及 x86 默认路径均无 Include，无法验证可用 SDK 版本 |
| CMake | PATH 及标准 CMake 安装目录未发现可执行文件，版本未取得 |
| Node.js | `v20.13.1`，`C:\Program Files\nodejs\node.exe` |
| UnrealVersionSelector | `D:\Epic Games\Launcher\Engine\Binaries\Win64\UnrealVersionSelector.exe` 存在，尚未运行 |
| UE 构建入口 | `E:\UE_5.8\Engine\Build\BatchFiles\Build.bat` 存在 |
| UBT | `E:\UE_5.8\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll` 存在 |
| 编辑器 | `E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe` 存在，尚未启动 |
| GenerateProjectFiles | UE 根目录及 `Engine\Build\BatchFiles` 均未发现 `GenerateProjectFiles.bat`，恢复后使用真实 VersionSelector/UBT 入口 |

最近五个提交：

```text
4ae8027 文档: 添加UE5新电脑开发交接索引
8e13c28 健康检查: 修复构建告警并同步核心文档
51d6fbd 文档: 添加项目README
80e282c 独立核心: 完成五项无UE调试验证与性能任务
7c13d84 文档: 归档关键验收摘要日志与浏览器截图
```

引擎信息直接读取 `E:\UE_5.8\Engine\Build\Build.version`，与 LauncherInstalled.dat 一致：Major 5、Minor 8、Patch 4、Changelist 58902052、CompatibleChangelist 55116800、IsPromotedBuild 1、BranchName `++UE5+Release-5.8`。Launcher 中 Fab/Bridge 的 5.8.0 字段是插件版本元数据，不作为引擎版本。

## 核心验证首次失败

实际执行命令：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/Test-Current.ps1 -Run new-machine-core
```

退出码 `1`，完整错误：

```text
Pass -CMake with an installed cmake.exe path
At E:\workSpace\Snooke\tools\Test-Current.ps1:15 char:61
+ ... ath $CMake)) { throw 'Pass -CMake with an installed cmake.exe path' }
+                    ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    + CategoryInfo          : OperationStopped: (Pass -CMake wit... cmake.exe path:String) [], RuntimeException
    + FullyQualifiedErrorId : Pass -CMake with an installed cmake.exe path
```

根因：验证脚本找不到已安装的 CMake，不是物理/规则代码回归。进一步检查还未发现可用 VS2022/MSVC 和 Windows SDK Include，单独补 CMake 仍不能证明能够编译。

| 环节 | 本机执行结果 |
|---|---|
| 脚本前置工具发现 | 失败，exit 1 |
| CMake configure | 未执行 |
| Debug build / CTest | 未执行；没有本机 94/94 证据 |
| Release build / CTest | 未执行；没有本机 94/94 证据 |

诊断已检查 PATH、标准安装目录、VS 安装注册信息、vswhere、VisualStudio Packages 实例目录、SDK 注册根路径和 Include。需要人工安装/提供工具链位置，未擅自安装系统工作负载。该失败只发生一次，尚未重试；按外部环境操作停止条件暂停任务序列，未通过修改测试或绕过 Debug/Release 继续开发。

恢复后用新运行名执行，例如 `-Run new-machine-core-a1`；原脚本已创建 `build-evidence/new-machine-core`，重复使用原运行名会触发 Evidence already exists。本次本地计划/发现/进度放在该生成目录，均不提交。

## FND-002 实施计划（待执行）

1. 安装/确认 VS2022 的 C++ 桌面及 UE 开发所需工具、MSVC v143、受 UE5.8.4 支持的 Windows SDK、CMake 3.20+；记录实际版本，安装由用户操作。若已有自定义安装，提供其真实位置后重新发现。
2. 先重新运行独立核心脚本，要求 configure、Debug build/CTest、Release build/CTest 全部 exit 0，各 94/94，不放宽容差。
3. 在 TASK_STATUS 将 FND-002 标记 IN_PROGRESS；用实际 VersionSelector 关联已经核实的 `E:\UE_5.8`。读取关联结果，不手工伪造 EngineAssociation 或 GUID。
4. 用真实安装的 VersionSelector 生成工程文件，记录关联值、命令、输出和退出码。
5. 依次构建 SnookerEditor Win64 Development 和 DebugGame，记录 MSVC/SDK 的实际选择及每次退出码。
6. 启动真实编辑器，确认 SnookerGame、SnookerEditor、SnookerPhysicsCore、SnookerPhysicsUE 均加载，EnhancedInput 可用，留存启动日志/验收证据。
7. 所有条件通过后才将 FND-002 标记 DONE、单独提交，再进入 FND-003。后续遵循用户的阶段 A/B/C/D 顺序。

以下命令只是恢复后计划，**本次未执行，退出码不存在**。关联步骤需实际选择已核实引擎，不预设虚构标识。

```powershell
$selectorPath = 'D:\Epic Games\Launcher\Engine\Binaries\Win64\UnrealVersionSelector.exe'
$projectPath = 'E:\workSpace\Snooke\UnrealProject\Snooker.uproject'
& $selectorPath /switchversion $projectPath
& $selectorPath /projectfiles $projectPath
& 'E:\UE_5.8\Engine\Build\BatchFiles\Build.bat' SnookerEditor Win64 Development "-Project=$projectPath" -WaitMutex -NoHotReloadFromIDE
& 'E:\UE_5.8\Engine\Build\BatchFiles\Build.bat' SnookerEditor Win64 DebugGame "-Project=$projectPath" -WaitMutex -NoHotReloadFromIDE
& 'E:\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' $projectPath -log
```

本次未执行上述 UE 命令，未启动 GUI。

## 状态边界

- 已实现：仅更新环境证据和任务阻塞说明；功能源码、核心算法、参数、基线、uproject 版本关联均未修改。
- 已测试：仓库克隆/提交对齐、Git LFS 恢复、引擎版本和构建入口文件存在性；Node JSON 描述符/模块 Build.cs 路径检查 exit 0（仅结构验证）；文档 UTF-8、密钥/口令模式扫描和 `git diff --check` 均通过。核心验证前置检查失败。
- 已在 UE5 中验收：无。
- 尚未验证：核心 Debug/Release 94/94、项目关联与工程生成、两个 UE 构建、编辑器启动、四个模块加载、EnhancedInput。
- 当前阻塞：未发现可用 VS2022/MSVC、Windows SDK 和 CMake；需要用户完成安装或提供现有自定义安装路径。

## 其他失败与修复

- 初次 `git status`、`git log`、`git rev-list`、`git lfs status` 在空目录返回非 Git 仓库；README/交接文档也不存在。核实空目录后克隆指定仓库解决，未递归遍历项目。
- 首次 clone：`fatal: unable to access 'https://github.com/nh511/Snooke.git/': schannel: AcquireCredentialsHandle failed: SEC_E_NO_CREDENTIALS (0x8009030e)`，exit 1。末尾系统中文在命令输出中乱码，原样信息未写回任何源文件。相同克隆命令提升执行权限后 exit 0，未改变 TLS/Git 全局配置。
- 普通权限 `git lfs status`：`Failed to run git update-index: error running C:\Program Files\Git\mingw64\libexec\git-core\git.exe 'update-index' '-q' '--refresh': '' 'exit status 128'`。提升执行权限后 status/pull 均 exit 0，未修改全局 Git 配置。

## 工具补齐（用户随后授权）

用户要求补齐缺少工具，可选安装/下载位置放 E 盘根目录。本次从微软和 CMake 官方地址下载，没有升级 UE、替换核心或安装 Preview 工具链。

| 工具 | 实际安装与验证结果 |
|---|---|
| CMake / CTest | 4.4.4，`E:\CMake\bin`，已加入当前用户 PATH |
| VS2022 Build Tools | 17.14.45（安装版本 17.14.37906.3），`E:\VS2022`，vswhere 显示完整、可用、非预览、无需重启 |
| MSVC v143 | 编译器 19.44.35230.0；目录 `E:\VS2022\VC\Tools\MSVC\14.44.35207`（目录族版本与编译器修订号不同）；CMake 已识别实际编译器 |
| Windows SDK | 10.0.26100.0；`C:\Program Files (x86)\Windows Kits\10`，Windows.h 与 x64 kernel32.lib 存在 |
| 共享/下载目录 | `E:\VSShared`、`E:\VSCache`、`E:\ToolDownloads` |
| 安装器 | 系统位置 `C:\Program Files (x86)\Microsoft Visual Studio\Installer` |

SDK 最终由微软安装器使用系统 SDK 根路径；虽然安装日志传入 `ProgramFilesOrSharedDriveSdkPath=E:\Windows Kits\10`，最终文件/注册表落在上述 C 盘位置，不能把候选路径当成实际安装成功。微软说明部分 SDK 会覆盖自定义共享路径：[安装位置](https://learn.microsoft.com/en-us/visualstudio/install/change-installation-locations?view=visualstudio)、[命令行路径参数](https://learn.microsoft.com/en-us/visualstudio/install/use-command-line-parameters-to-install-visual-studio?view=vs-2022)。没有手工搬动系统 SDK 或修改其注册表。

官方来源：`https://aka.ms/vs/17/release/vs_buildtools.exe`、[CMake 官方下载](https://cmake.org/download/)。CMake 4.4.4 ZIP 的 SHA256 为 `BACE36E94B31C68AB6FA295F26DFA11219E0701CF7C94B0284A7D1CB13DAC536`，与官方清单一致；微软 bootstrapper 的 Authenticode 为 Valid，签名 Microsoft Corporation，产品 Visual Studio 2022。

实际安装参数：

```text
E:\ToolDownloads\vs_buildtools.exe --quiet --wait --norestart --installPath E:\VS2022 --path cache=E:\VSCache --path shared=E:\VSShared --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.Tools.x86.x64 --add Microsoft.VisualStudio.Component.VC.ATL --add Microsoft.VisualStudio.Component.Windows11SDK.26100
```

第一次管理员启动等待后返回“操作已被用户取消”，未启动组件安装。用户反馈未看到提示，改用可见管理员控制窗口重试一次，安装完成 exit 0；未重启系统。安装状态、bootstrapper/完整安装/SDK 日志保存于生成目录 `build-evidence/new-machine-tools`，不提交。E 盘根目录保留 `Install-SnookerTools.cmd` / `.ps1` 便于需要时重新进入微软安装器，脚本已做 PowerShell 语法检查。

实际重新运行：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/Test-Current.ps1 -Run new-machine-core-a1 -CMake E:\CMake\bin\cmake.exe
```

CMake configure 已通过，识别 MSVC 19.44.35230.0。初次 Debug 93/94 暴露系统 Git 自动换行问题：二进制读取的袋口夹具由 LF 被检出成 CRLF。仓库补充 `data/** text=auto eol=lf`；从 Git 新检出 15 个小型袋口夹具并逐字节验证等于原始 HEAD blob，未修改任何基线数值或读取/改写 CSV。定向测试通过，完整 `new-machine-core-a2` 的 configure、Debug build/test、Release build/test 全部 exit 0，Debug **94/94**（305.81 秒），Release **94/94**（47.19 秒）。

为了满足 E 盘要求，又用同一官方 SDK 安装器显式尝试 `/installpath E:\WindowsKits\10`：卸载本次新装 SDK exit 0；E 盘安装被拒绝，exit 1001。完整错误为：

```text
ERROR: Cannot set the path to E:\WindowsKits\10 because another installation has already been detected. Additional programs will have to be installed to the previously selected install path C:\Program Files (x86)\Windows Kits\10\.
```

这直接证明已有 Kit 根路径限制，而非仅凭 VS 默认路径推测 SDK 必须放 C 盘。遵循用户允许的强制 C 盘例外，使用同一已验签安装器恢复 SDK 到原有 C 盘根目录，exit 0；未改注册表、未移动文件、未卸载其他已有组件、未重启。SDK 版本和路径与完整回归时一致，恢复后另做 Debug/Release 两配置构建和定向复查；日志在 `build-evidence/new-machine-tools/post-sdk-*`。显式 E 盘失败及恢复日志同样保留在该目录。

SDK 恢复后的 Debug/Release 构建及定向 CTest（core_main、core_units、baseline_pocket_cases）各 3/3，全部 exit 0。完整回归结果仍引用上面的 `new-machine-core-a2`；不把定向 3/3 写成又一次全量 94/94。

## FND-002 实际执行与当前阻塞

- 官方 `UnrealVersionSelector.exe /switchversionsilent <project> 5.8`：exit 0。实际引擎 Launcher AppName 为 UE_5.8，安装目录已核实为 UE5.8.4；`EngineAssociation=5.8` 是官方工具写入的真实安装标识，不是手工伪造 GUID。
- 实际执行 `E:\UE_5.8\Engine\Build\BatchFiles\Build.bat -projectfiles -project=E:\workSpace\Snooke\UnrealProject\Snooker.uproject -game -engine -progress -2022`：exit 0，产生 VS2022 工程文件，但报告目标解析错误，不能按退出码伪标验收通过。完整日志 `build-evidence/fnd002-a0/generate.txt`。
- 第一处错误：旧 Target 默认设置与 UnrealEditor 共享产物的严格符合性/警告等级不一致。已依据本机 UBT 源码将两个 Target 固定为 V7、Unreal5_8，未使用强制覆盖或 Unique 环境绕过检查。
- 第二处错误：`Unable to instantiate module 'SwarmInterface': Could not find NetFxSDK install dir; this will prevent SwarmInterface from installing. Install a version of .NET Framework SDK at 4.6.0 or higher.`
- 实际 UBT `-Mode=QueryTargets -Project=<project> -Output=<evidence>/targets.json -DontIncludeParentAssembly -NoLog`：exit 0，列出 Snooker/Game 和 SnookerEditor/Editor，说明修正后的规则可编译/查询；这不是 UE C++ 构建或编辑器验收。
- UBT 同时明确警告 `CppStandardVersion.Cpp17` 已在 UE5.8 弃用、不能用于编译 UE 模块，故仅将 UE 核心模块外壳设为 C++20。独立三核心 C++17、源文件和 CMake 未改。
- 最终 C++20 模块规则再次运行 UBT QueryTargets：exit 0，无前述弃用警告，两目标名称/类型检查通过。日志 `build-evidence/fnd002-a1/query-targets-final.txt`；另通过 UTF-8、描述符/模块路径、独立 C++17 声明、密钥/口令模式扫描与 diff 检查。
- 生成的 `.sln`、`.slnx`、`.vsconfig`、Intermediate/Binaries 等均不提交。UE 自带 .NET10 用于 UBT；VS2022 不支持的 .NET10 辅助 Automation 工程不代表需要替换 VS2022 或升级/替换 UE。

计划为现有 E:\VS2022 实例补装 `Microsoft.Net.Component.4.8.SDK` 和 `Microsoft.Net.Component.4.8.TargetingPack`，使用已经验证微软签名的 E:\ToolDownloads\vs_buildtools.exe。两次 Windows 管理员启动请求均返回“操作已被用户取消”，尚未进入该组件安装。第二次外层启动器在 Start-Process 出错后错误地打印空退出码，不能把其外层 shell 的 0 当作安装成功；未产生安装状态文件，也未发现 NetFxSDK 注册项。

已准备可手动双击的 `E:\Install-NetFxSDK.cmd` 和对应 `.ps1`，包含管理员检查、微软签名检查、安装退出码和 SDK 头文件验证；外层入口已修正为遇到启动失败立即报错。需要用户在桌面启动/允许 Windows 管理员确认；若需要管理员密码，应由用户在 Windows 系统提示中输入。安装成功会写出 `E:\ToolDownloads\NetFxSDK-install-status.json`。

当前状态：**FND-002 BLOCKED**。外部管理员操作是停止条件，未达到或虚构四次相同编译失败；不再反复弹出 UAC，不推进 FND-003。待 SDK 实际安装并验证后，重新生成工程、依次运行前述 Development/DebugGame 构建和编辑器验收。尚未执行两个 UE C++ 构建命令，也未启动编辑器/确认四模块和 EnhancedInput，因此没有任何 UE 编辑器验收通过记录。

## 用户完成管理员确认后的恢复记录

用户随后双击手动入口并允许 Windows 管理员提示。检查 `E:\ToolDownloads\NetFxSDK-install-status.json` 为 InstallerSucceeded、ExitCode 0；vswhere 确认 E:\VS2022 包含 .NET Framework 4.8 SDK/TargetingPack。SDK 注册根目录为 `C:\Program Files (x86)\Windows Kits\NETFXSDK\4.8`，`Include\um\mscoree.h`、`Lib\um\x64\mscoree.lib` 以及 4.8 引用程序集 mscorlib.dll 均实际存在。此前管理员阻塞解除，FND-002 恢复 IN_PROGRESS；前一节 BLOCKED 是该操作之前的历史记录。

随后实际执行（完整输出 `build-evidence/fnd002-a2`）：

| 验收环节 | 退出码 / 结果 |
|---|---|
| UE5.8.4 重新生成 VS2022 工程 | 0；之前目标设置与 SwarmInterface/NetFxSDK 错误均未再出现 |
| SnookerEditor Win64 Development | 0；21 个构建动作，128.90 秒 |
| SnookerEditor Win64 DebugGame | 0；21 个构建动作，111.57 秒 |

两个构建都实际使用 MSVC toolchain 14.44.35230（编译器 19.44.35230）、Windows SDK 10.0.26100.0；四模块的 Development/DebugGame DLL 均已由 UBT 编译/链接。结果不代表独立核心算法已经集成到 Plugin（仍由 COR-009 负责）。

正在执行 `Test-Current.ps1 -Run fnd002-ue-final -CMake E:\CMake\bin\cmake.exe` 完整 Debug/Release 回归，之后进行实际编辑器与模块加载验收。当前仍未标记 DONE。

后续最终验收已完成：该回归 Debug/Release 各 94/94、所有退出码 0；真实 GUI 与四模块/EnhancedInput 全部加载。初次中文进程的引擎自测试本地化问题保留原始日志，英文 Culture 对照及最终共享配置复核均为引擎启动冒烟 429/429、0 错误。最终两配置复核/工程生成也均 exit 0。**FND-002 已更新为 DONE**，完整可复现命令及未完成边界见 [最终验收记录](fnd002-20261130.md)。本节先前 IN_PROGRESS/BLOCKED 描述均为按时间保留的过程记录。

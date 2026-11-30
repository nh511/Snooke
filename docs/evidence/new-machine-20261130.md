# 新电脑环境检查与 FND-002 阻塞记录（2026-11-30）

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

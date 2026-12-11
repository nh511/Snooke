# UE 资源目录与真实样例

FND-003 的目录与命名契约由 `tools/ue/resource-layout.json` 统一声明。
UE 包位于 `/Game/Snooker`，对应 `UnrealProject/Content/Snooker`。

| 目录 | 前缀 | 用途 |
|---|---|---|
| Maps | Map_ | 地图 |
| Meshes | SM_、SK_ | 静态/骨骼网格；Source 子目录保留模型导入源 |
| Materials | M_、MI_、T_、MF_ | 材质、实例、贴图、材质函数 |
| Animation | ABP_、Anim_、CR_、AM_ | 动画蓝图、序列、Control Rig、蒙太奇 |
| Audio | S_、SC_ | 声音及 Sound Cue |
| UI | WBP_ | UMG Widget Blueprint |
| Data | DA_、IA_、IMC_ | UE 数据资产与 [Enhanced Input 映射](../UnrealProject/Content/Snooker/Data/README.md)。独立核心参数仍在仓库 data 中 |
| Debug | BP_Debug_、M_Debug_ | 调试资源 |

源代码分别留在 `UnrealProject/Source`、`UnrealProject/Plugins`、`PhysicsCore`、`RulesCore`、`AICore`；资源不可散落在 Content 根目录。Wavefront `.obj` 是模型数据，位于 Meshes/Source，并固定 LF 以保持导入源哈希稳定。

## 真实样例

| 包 | 类 | 验证用途 |
|---|---|---|
| Materials/M_FoundationExample | Material | 带 PreviewColor 参数的无光照材质 |
| Meshes/SM_FoundationExample | StaticMesh | 从仓库自建 50 cm OBJ 立方体导入，保留可移植源文件 |
| Maps/Map_FoundationExample | World | 唯一 FoundationExample 静态立方体引用上述网格与材质 |

三个样例资源由 UE5.8.4 实际创建并保存。地图、几何边界、导入源路径和保存后的对象引用通过 UE API 验证。另有供物理实验使用的 `Maps/Map_PhysicsLab`，四个开发者命令见[地图说明](../UnrealProject/Content/Snooker/Maps/README.md)。

## 重现与验证

`tools/ue/foundation_resources.py` 仅在专用 UE Editor 进程使用。默认 validate；create 对已有包只加载和检查，不覆盖未知资源。切换地图前要求没有未保存的地图修改。报告由 `SNOOKER_RESOURCE_REPORT` 指定，须放在 Content 外。

推荐入口会检查真实安装的 UE5.8.4 Release，并保存退出码、报告和完整日志：

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/Test-UEResources.ps1 -EngineRoot E:\UE_5.8 -Run resource-check -Mode validate
```

```powershell
$env:SNOOKER_RESOURCE_MODE = 'validate' # 首次创建使用 create
$env:SNOOKER_RESOURCE_REPORT = '<evidence-dir>\report.json'
& '<UE5.8.4>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' '<repo>\UnrealProject\Snooker.uproject' '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities' -run=pythonscript '-script=<repo>\tools\ue\foundation_resources.py' -unattended -NullRHI -nosound -nop4 -Culture=en
```

这两个官方插件只通过该工具进程的命令行启用，没有加入游戏运行时功能。资源生成的 commandlet 与真实 GUI 验收分别记录；不会把 NullRHI 创建过程当成可见编辑器验收。

目录检查是独立的无编译器 CTest 项目，核心 CMake/CTest 无需依赖 UE 资源：

```powershell
cmake -S tests/ue-resources -B build-evidence/resource-layout
ctest --test-dir build-evidence/resource-layout -C Debug --output-on-failure --no-tests=error
```

该检查核实八目录、命名前缀、真实包头、导入源存在、Content 无源码以及根目录无散落资产；LFS 指针未恢复会明确失败。FND-004 增加 ue_lfs_packages，比较已提交资源的 LFS SHA-256 和大小；需要 Git 仓库上下文，详见 [版本控制恢复](VERSION_CONTROL.md)。真实包类型/地图引用由 UE 脚本复查，不能只凭文件名或包头替代。

OBJ 通过 UE 的 FBX 导入器导入时会提示缺少 FBX 平滑组；样例为硬边立方体，导入成功并有非零几何边界。该提示原样保留于验收日志，不修改测试期望消除提示。

官方工具说明：[Epic Editor Python](https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python)。本机 API 兼容性以实际 UE5.8.4 头文件与运行结果为准。

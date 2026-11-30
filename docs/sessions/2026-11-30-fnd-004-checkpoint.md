# 2026-11-30 FND-004 checkpoint

FND-004 已完整通过本次验收。项目处于阶段 A，已完成 69/121。FND-002 与 FND-003 的 DONE 结论经原始构建日志、编辑器审计和资源重载结果核实。

## Git 与工作区

- 开始验收和 UE 构建所用提交为 `2b6a27225386417263f8442019bf4ac04c3ba392`，分支为 `main`。独立核心双配置通过结果使用克隆内验证提交 `ca0941394413a1d5bba0d92777a761644521c8a6`，相对前者仅增加了导出工具换行修复。本 checkpoint 所在提交可用 `git log -1 -- docs/sessions/2026-11-30-fnd-004-checkpoint.md` 查询。
- 恢复前原工作区已有 FND-004 的 `.gitignore`、`docs/TASK_STATUS.md`、`docs/UE_RESOURCE_LAYOUT.md`、`docs/VERSION_CONTROL.md`、`tests/ue-resources/CMakeLists.txt` 五个未暂存修改，以及未跟踪的 `tools/ue/verify_lfs_packages.cjs`。验收收尾将这些变更、导出工具修复和状态与证据文档纳入同一任务提交。
- 克隆工作树在构建前和验收后均干净，原始记录留在忽略的 `build-evidence/fnd004`。未采用原工作区的生成物。
- 核对时本地跟踪引用为 `4ae8027`，实时 GitHub main 为 `6746472a897e8481ba4b3724f854e509e30013ec`。开始验收时本地与远端从 `4ae8027` 分别有 4 个和 2 个独有提交。远端状态卡的 66/121 属于旧环境，本地状态卡现以验收证据和任务表为准。

## LFS 恢复

克隆初始 LFS 对象数为 0。`git lfs pull` 从本机文件远端下载对象并恢复工作树。以下三个路径相对于 `UnrealProject/Content/Snooker`。大小和 SHA-256 与提交指针一致，编辑器关闭后复核仍通过。

| 文件 | 字节 | SHA-256 |
| --- | ---: | --- |
| Materials/M_FoundationExample.uasset | 5336 | `d4866d671eaae126dd56e100f2c970ef707a095fc7f29532308d0205b5a5d100` |
| Meshes/SM_FoundationExample.uasset | 13044 | `298194ed5b5af45d6ee43979c1ae5c15f2693bf785204bb6325da9e148cf8eb4` |
| Maps/Map_FoundationExample.umap | 8846 | `c28143757996ea2c3b141d4b802b646d6f28c2a9eb5769d0fbed355cb9b4c217` |

## 验收记录

- 实际 Unreal Engine 为 `5.8.4-58902052+++UE5+Release-5.8`。八份工程、插件、Target.cs 和 Build.cs 配置与原工作区一致。
- 使用 UE 自带 `Build.bat -projectfiles -project=<克隆的 Snooker.uproject> -game -engine -progress -2022` 生成工程，退出 `0`。使用 `Build.bat SnookerEditor Win64 Development -Project=<克隆的 Snooker.uproject> -WaitMutex -NoHotReloadFromIDE` 从克隆源码编译，退出 `0`。
- `UnrealEditor.exe` 在新缓存下打开克隆地图。四个 Snooker DLL 的实际路径均位于克隆，EnhancedInput 已加载，三份资源和地图引用通过。启动冒烟 429 项通过，GUI 正常退出 `0`。
- 在克隆运行 `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/Test-Current.ps1 -Run fnd004-clean-core-a2 -CMake E:\CMake\bin\cmake.exe`。全新构建目录的 configure、Debug build、Debug CTest、Release build 和 Release CTest 均退出 `0`。Debug 94/94（334.98 秒），Release 94/94（47.28 秒）。
- 首轮 Debug 93/94（CTest exit `8`）。Windows 文本流将导出换行转为 CRLF，二进制写入修复后严格逐字节定向测试 1/1，随后从空构建目录完整重跑。参考数据与测试期望保持原样。
- 额外资源布局与哈希 CTest 2/2。完整命令与原始日志索引见 [FND-004 验收证据](../evidence/fnd004-20261130.md)。

## 剩余事项

本地恢复验收无未解决错误。GitHub HTTPS 的三份资源下载，以及两边提交的同步，留到后续发布流程。阶段 A 的 FND-006、FND-007、FND-008 保持 REVIEW，本轮在 FND-004 停止。

# FND-007 UE Automation Tests checkpoint

- Date: 2026-11-30（Asia/Shanghai）
- Branch: main
- Baseline commit: `5324272d92517b244e2ce217211d71802b836916`，本次验收基于其上的 FND-007 工作树。
- Working-tree changes: 下列九个任务文件；实际提交归属通过本 checkpoint 的 Git 历史查询。
- Remote verification: 会话开始 fetch 后差异 `0/0`，实时 ls-remote main 为上述基线；发布后实时核对记录见本机 `build-evidence/fnd007-a0/publish.json`，后续会话重新查询 Git。
- Status: DONE；71/121 DONE，11 REVIEW，39 TODO，无剩余 FND-007 验收。

## Goal 与完成项

保留独立 C++17/CTest 入口，增加可选新 build 目录与双配置真实失败码探针。
插件注册两个真正 UE Automation 测试；脚本以 Automation Quit 等待测试并传播错误，
验证指定测试名、数量、状态、报告、完成标记和退出码。完整入口说明见
[UE_AUTOMATION.md](../UE_AUTOMATION.md)，详细命令和原始证据见
[验收证据](../evidence/fnd007-20261130.md)。

## Modified files

- `tools/Test-Current.ps1`、`tools/Test-CoreFailureExit.ps1`、`tools/ue/Test-Automation.ps1`。
- Plugin `Source/SnookerPhysicsUE/Private/Tests/SnookerFoundationTests.cpp`。
- `docs/UE_AUTOMATION.md`、`docs/evidence/fnd007-20261130.md`。
- `docs/TASK_STATUS.md`、`docs/PROJECT_STATE.md`、本 checkpoint。

## Tests and evidence

UE **5.8.4 CL58902052**，安装根 `E:/UE_5.8`。全新源码副本为
`build-evidence/fnd007-a0/source`，构建开始前未复制任何生成目录；核心 binary 也是新目录。
原始日志、Git 源码清单和测试源码哈希均 present 于 `build-evidence/fnd007-a0/`。

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File build-evidence/fnd007-a0/source/tools/Test-Current.ps1 -Run fnd007-core -CMake E:/CMake/bin/cmake.exe -BuildDirectory E:/workSpace/Snooke/build-evidence/fnd007-a0/core-binary
& E:/UE_5.8/Engine/Build/BatchFiles/Build.bat SnookerEditor Win64 Development -Project=E:/workSpace/Snooke/build-evidence/fnd007-a0/source/UnrealProject/Snooker.uproject -WaitMutex -NoHotReloadFromIDE
powershell.exe -NoProfile -ExecutionPolicy Bypass -File build-evidence/fnd007-a0/source/tools/ue/Test-Automation.ps1 -EngineRoot E:/UE_5.8 -Evidence E:/workSpace/Snooke/build-evidence/fnd007-a0/editor-a0
powershell.exe -NoProfile -ExecutionPolicy Bypass -File build-evidence/fnd007-a0/source/tools/Test-CoreFailureExit.ps1 -BuildDirectory E:/workSpace/Snooke/build-evidence/fnd007-a0/core-binary -CTest E:/CMake/bin/ctest.exe -Evidence E:/workSpace/Snooke/build-evidence/fnd007-a0/failure-a0
```

| 验收项 | 结果 | 退出码 |
|---|---|---|
| 核心 configure / Debug build / Release build | 全部成功 | 各 0 |
| Debug CTest | 94/94，310.99 秒 | 0 |
| Release CTest | 94/94，47.77 秒 | 0 |
| 核心 driver | 成功 | 0 |
| 故意错误数值，Debug / Release 原始进程 | 各输出 FAIL expected centimeters mismatch | 各 1（预期） |
| 不设置 WILL_FAIL 的 Debug / Release CTest | 各 0/1，测试明确 Failed | 各 8（预期） |
| 失败传播 driver | 预期码全部匹配 | 0 |
| 新源码 UE Editor Development build | 25 actions，164.63 秒 | 0 |
| `Snooker.Foundation.FND007.BasicUnits` | Success，0 errors / warnings | Editor 0 |
| `Snooker.Foundation.FND007.ModuleLoading` | Success，四个 DLL 均来自本次副本 | Editor 0 |
| UE Automation driver | 报告 2/2，0 failed / notRun / inProcess；冷 DDC | 0 |

## Failures and root causes

- 非预期构建/测试失败：0；修复重试 **0/3**。故意失败探针属于预期验收。
- 初次 Git fetch 的沙箱写权限和 ls-remote 的凭据访问失败；所需权限下重试 1 次成功。
- 执行前检查发现 NoShared 仍使用本地缓存，改用安装自带 Cold sandbox；不是测试失败。
- 未放宽断言、容差或基线，未删除失败测试。没有未解决阻塞或外部操作要求。

## Direct upstream/downstream contracts 与剩余验收

- FND-007 无剩余验收；独立 CTest 与 UE Automation 结果分别记录。
- 上游：FND-001 CMake/CTest、FND-002 实际引擎/模块、FND-006 插件与进程句柄处理方式。
- 输出：EditorContext / ProductFilter 下 `Snooker.Foundation.FND007.*` 两项测试与运行脚本。
- 核心三个库零源码变更、零新增 UE 头文件；只引用原始数学头，不复制核心源码。
- 不编译核心 `.cpp` 到插件，不建立类型转换或 service adapter，不改变球/规则/分数。
- FND-008 和 COR-007/008/009/010 均未开始；本次停在 FND-007。

## Next session: start here

先核对实时 Git，再读 PROJECT_STATE 及本 checkpoint。下一候选 FND-008，需下一次授权。
仅在获授权后读取其台账和任务契约；不读取全部历史日志、无关模块或基线 CSV。

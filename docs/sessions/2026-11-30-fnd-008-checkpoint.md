# FND-008 开发者调试开关 checkpoint

- 日期：2026-11-30（Asia/Shanghai）
- 分支：main；验收基线 `6205b0fd553bc2b9cb948ede72e5d2e65f92385b`。
- 唯一目标：FND-008。COR-007 / 008 / 009 / 010 未开始。
- 当前状态：**DONE**。用户“根据你说的来修改”授权恢复 B 轮，原验收全部通过。A 轮 3/3 历史保留。
- 统计：72/121 DONE、10 REVIEW、39 TODO。

实现、精确测试名、各命令 / 退出码 / 证据路径见
[验收证据](../evidence/fnd008-20261130.md)；开关名及优先级见
[使用说明](../UE_DEBUG_OPTIONS.md)。

## 已完成

- 原 DebugOptions canonical 名称 round-trip 修复；32 组合及真实 CLI/debug.json 测试。
- Debug 原 94 项通过，唯一 Node EPERM 以所需权限专项重试后通过；合计 95 项。
- Release 95/95；实际 UE5.8.4 CL58902052 Development / DebugGame / Shipping 构建通过。
- Shipping 实际生成宏、EXE 标记与 Plugin 对象 UNDEF 符号检查通过。
- UE ini / --debug / 聚合与逐项 CVar、自有世界绘制、真实核心导出读取已实现。
- 专用 DebugGame Editor 7/7 Success，Editor / driver 0，实际 DLL 检查通过；NullRHI 不作像素结论。

## 失败和计数

原错误均保留于 `build-evidence/fnd008-a0/`：UE 首次 build C1083 exit 6，
第 1 次修复 `String/LexFromString.h` 后 exit 0；核心 Debug CLI 首次 EPERM，
第 2 次修复执行权限后 exit 0。验收修复重试已用 **3/3**。
另记录一次 driver 静态语法预检修正，不属于已通过的构建结果。

Development RHI 初次启动在冷 TSR shader 编译期间超过 600 秒（driver 1），
未进入 Automation；未形成像素结论。DebugGame 首次 driver 虽测试 7/7，但使用了
Development exe，加 -debug 不能选择真实 DebugGame DLL；原 driver 1 已保留。
最终第 3/3 轮改用专用 DebugGame-Cmd.exe 后已通过，同时以独立运行和
1800 秒冷启动预算进行 Development RHI；启动成功后真实执行 7 项，6 项 Success，
`RenderedDiagnostics` 六条断言失败，Editor **255** / driver **1**。

## 最终阻塞与证据

- 原始目录：`build-evidence/fnd008-a0/editor-development-r1/`。
- 8 张 PNG、`render/pixel-counts.txt`、`report/index.json` 和 `editor.log` 均保留。
- 轨迹 234 像素、法线 224、睡眠 1082、all 1540；初始 / 最终 none 均为 0。
- **碰撞点 0 像素、步数文字 0 像素，all 中 red / white 也均为 0。**
- 真实导出读取为 2001 轨迹段、1 接触、2 球、step 1509；配置和组件测试通过，
  不代表最终显示通过。
- 只读源码推导：点 size 9 在 512 宽 / OrthoWidth 200 / W=1 的正交捕获中约 0.09 像素，
  存在亚像素不覆盖风险；见引擎 `BatchedElements.cpp:861–867,916–917`。
  未运行修复复验。文字底层原因仍未定位；不能伪称是字体 / 材质 / shader 问题。
- 未放宽断言、改容差 / 基线、删失败例；没有第四轮修复。

## A 轮停止位置（由下方恢复 B 轮接续）

1. 本轮已经停止，不再实现或重跑。独立核心、UE 配置 / 运行时、3D 显示分开记录。
2. 需要开发者在 UE5.8.4 对照截图与报告定位点尺寸、TextRender 字体 / 材质 / 网格 /
   可见性 / 相机。继续修复须重新明确授权；不能通过更改像素断言接受黑图。
3. 恢复后仅处理 FND-008 失败路径，保持原 none / 单项 / all / 组合 / Shipping 门禁，
   用新源码副本和冷 DDC 复验；不依赖旧生成物。
4. 全部原验收通过后才允许 DONE、提交推送及实时远端核对；本轮不满足条件。

源码 / 日志均取自新副本；原清单、资源哈希、UE 源哈希和无生成目录证明已保存。
不提交任何 build、build-evidence、Binaries、Intermediate、Saved 或缓存目录。

## 停止时校验（2026-11-30）

文档 UTF-8 / 本地引用 / 围栏、任务统计和 `git diff --check` 均通过。
本机 `build-evidence/fnd008-a0/final-checks.json` 记录 21 个任务变更文件、
0 暂存、0 生成目录文件。停止时分支 main、HEAD 仍为上述基线；实时
`git ls-remote origin refs/heads/main` 也返回 `6205b0fd553bc2b9cb948ede72e5d2e65f92385b`。
这是本次停止时的查询，后续会话必须重新读取 Git；工作区保留未提交变更。

## 用户授权恢复 B 轮（2026-11-30）

- 范围：修复点 / 文字可见性，登记 Epic 启动器正式项目，最终构建正式工作目录并在可见
  Editor 加载真实导出验收；仅 FND-008。旧 A 轮 3/3 不删除、不改写。
- 新工作目录：`build-evidence/fnd008-b0/source`，显式 Git 清单复制。`core-binary` 全新，
  Debug / Release 已重建并验证。实际引擎为 UE5.8.4 CL58902052。
- 源码：碰撞点保留原 point 并增加每轴半长 0.75cm 的红十字；文字使用引擎现成 UnlitText。
  默认文字材质为 DefaultLit，原无灯 FinalColor 捕获会使它变黑；仍须真实 RHI 复验。
  新增 font / material / GPU 资源就绪检查，原 8 张图片及所有像素断言保持。
- B 轮构建、核心和 Editor 验收通过，代码修复重试 0/3。A 轮计数保留。
- 启动器初次登记被运行中应用覆盖；退出后写入 `CreatedProjectPaths=E:/workSpace/Snooke`
  并重启。配置持久化且实际“我的工程”列表显示 Snooker。原设置及截图在 `build-evidence/fnd008-b0/launcher/`。
- 用户确认“已保存，允许关闭并重开 Editor”。正式工程已重建并打开新的可见 Editor。
- 用户保存的 `SM_FoundationExample.uasset` 出现新改动：保留，禁止混入 FND-008 提交。
- 正式可视验收使用已有 FoundationExample map；临时隐藏遮挡诊断的示例方块，不保存地图。
  不创建 PhysicsLab / Gameplay 地图，不启动 COR。

B 轮已完成全新核心 Debug / Release 95/95、三种 UE 构建、Shipping 裁剪及两组 Editor
Automation（各 7/7，均 exit 0）。真实 D3D12 单项捕获测得红色标记 44 像素、白色文字
262 像素，`all` 中两者均保留，初末 `none` 均为 0。正式项目 Development 重建 exit 0，
可见 Editor 加载正式目录 DLL 并实际切换记录八帧，预览 driver exit 0。窗口保持 `all`。
预览脚本设置实时视口时触发一次 UE 非致命 ensure，随后完成全部截图且地图没有保存。
详情见 [证据](../evidence/fnd008-20261130.md)。FND-008 已完成，等待下一任务授权。

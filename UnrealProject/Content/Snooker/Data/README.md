# Snooker 数据资产

`DA_` 用于 UE 数据资产。独立核心参数保留在仓库的 `data/` 目录中。

## 键鼠输入

本地玩家通过 [DefaultInput.ini](../../../Config/DefaultInput.ini) 自动加载
`/Game/Snooker/Data/Input/IMC_Snooker`。输入动作位于同一目录。

| 动作 | 默认操作 | 输出 |
|---|---|---|
| IA_Move | W、A、S、D | 二维轴，X 向右、Y 向前。相反方向相抵 |
| IA_Look | 移动鼠标 | 二维观察增量 |
| IA_Crouch | C | 按下和松开 |
| IA_Approach | E | 入位请求 |
| IA_Aim | 按住鼠标右键拖动 | 二维瞄准增量 |
| IA_Spin | 按住鼠标中键拖动 | 二维打点增量 |
| IA_Pullback | 按住鼠标左键向后拖动 | 二维鼠标增量，向后为负 Y，保留横向偏移 |
| IA_Cancel | Q 或 Esc | 取消请求。在编辑器中优先用 Q，Esc 可能结束 PIE |

`IA_AimHold`、`IA_SpinHold`、`IA_PullbackHold` 分别表示对应鼠标键的按住状态。
组合触发器要求同时存在位移。拖动时检查主动作的 `Triggered` 事件，避免把共享鼠标轴的原始值当成其他动作。
鼠标停下可以结束一次位移，松开左键应根据 `IA_PullbackHold` 判断。输入层不计算力度或提交击球。

在 Editor 的 Automation 面板按 `Snooker.Interaction.INT002.Keys` 筛选，
可以分别运行上述八个动作的 PIE 用例。每项都从绑定的键或鼠标轴开始验证。
用 `Snooker.Interaction.INT002.Assets` 核对已保存的动作类型和引用。

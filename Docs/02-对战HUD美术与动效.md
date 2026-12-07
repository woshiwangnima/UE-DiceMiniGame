# 对战 HUD：美术、材质与动效

> 对齐参考图：`C:\Users\Administrator\Desktop\WSW\DiceMiniGame\游戏界面参考图.png`（《咩咩启示录》距骨骰）。
> 本文只讲「画面怎么搭起来、动效怎么放、性能怎么省」；规则与数据结构见 `01-UMG与C++代码地图.md`。

## 1. 画面分区

```
┌───────────────────────────────────────────────────────────────────────┐
│                                                   ┌──────────────┐    │
│                      ┌───────────────┐            │  对手骰池     │ 对手机位 │
│                      │  对手棋盘       │            └──────────────┘    │
│                      │ （向上堆）      │                                │
│  对手角色牌 ──────────┤   ─ 轮次/阶段 ─  ├────────── 玩家角色牌          │
│                      │  玩家棋盘       │                                │
│                      │ （向下堆）      │                                │
│   ┌──────────┐       └───────────────┘                                │
│   │ 玩家机位  │  我方骰池                                 日志          │
└───┴──────────┴────────────────────────────────────────────────────────┘
```

* **中央石板**：`M_UI_Slab`，上下出血（anchor 的 Y 是 -0.02 / 1.02），视觉上顶出画面。
* **列分**：贴着石板中缝——向上堆的列把分数放**底部**，向下堆的放**顶部**（`UDiceColumnWidget::BuildDefaultLayout`）。
* **角色牌**：`UDiceCharacterPlateWidget`，纹章（`M_UI_Rune`）+ 名字 + 总分（分数滚动）+ 骰袋。
  双方角色牌锚点 Y 完全一致（`0.350 → 0.620`），所以纹章/名字/分数天然对齐；
  轮到谁行动，谁的名字做上下浮动（`SetActive` → `StartNameFloat`，2s 正弦 5px）。
* **机位窗**：`UDiceCameraPaneWidget`，左下 = 玩家视角，右上 = 对手视角，
  画面来自 `ADiceRollTableView` 的 `SceneCaptureComponent2D` → `UTextureRenderTarget2D`。
* **骰池**：HUD 在我方机位下方、敌方机位上方各摆一行视角标签和紧凑骰池。
  取景画面不参与命中测试；抽到的骰子过多时，操作行可横向滚动。
  仅行动方自己的骰池可点，对方骰池只读。点己方骰子后即可预览，点击己方合法列放置并换手。
* **骰袋**：`UDiceCharacterPlateWidget` 分数下方的横向列表，`[骰子图标][×数量]`，
  顺序固定 D4→D10、数量为 0 不显示。数据来自 `FDiceMatchSnapshot::Bags`（`FDiceBagState`：
  `TMap<EDiceType,int32>`）；快照没带（或全为 0）时沿用上一次，避免列表闪烁。
* 布局全部用 `CanvasPanel` 的**归一化锚点**，不写死像素，所以 1080p / 1440p / 21:9 都按比例走。

布局代码只有一处：`UDiceHUDWidget::BuildDefaultLayout()`。
`bUseNativeChildWidgets = true`（默认）会忽略蓝图里配的 `*WidgetClass`，
保证换皮不会让旧 WBP 的设计器布局悄悄绕过新外观；要自己摆布局就把它关掉。

## 2. 材质（Shader）

生成脚本：`Scripts/build_ui_materials.py`（幂等，可重复跑）。
产物在 `Content/UI/Materials`，全部是 **Material Domain = User Interface / Unlit / Translucent**，
图形算法写在单个 `MaterialExpressionCustom` 的 HLSL 里——节点少、编译快、改数值不用连线。

| 材质 | 用在哪 | 算法要点 | 采样数 |
| --- | --- | --- | --- |
| `M_UI_InkField` | 全屏背景 | 到边缘的距离场 + 两层 sin 噪声扰动 → 血墨有机边框；中心压暗；`T` 驱动缓慢蠕动 | 0 |
| `M_UI_Slab` | 中央石板 | 圆角 SDF + 两种频率石纹 + 裂纹脊线 + 内暗角 + 边缘高光 | 0 |
| `M_UI_DieTile` | 骰子格 | 圆角 SDF + 骨面纸纹 + 墨边带状渐变 + 内阴影 + `Glow` 外发光 | 0 |
| `M_UI_PaneFrame` | 机位窗 | 圆角遮罩 + 暗角 + 扫描线 + 玻璃调色 + 滚动扫光 + 角标刻痕 + `Reveal` 显影 | 1 |
| `M_UI_Rune` | 角色纹章 | 极坐标：同心环 + `sin(angle*7)` 放射刻痕 + 内环刻文 | 0 |
| `M_UI_Panel` | 骰池 / 提示底板 | 圆角 SDF + 颗粒 + 细描边 | 0 |

### 2.1 约定（重要）

* **预乘 alpha**：所有材质输出 `float4(col * a, a)`。UMG 的 `Border/Image` 用 Slate 预乘混合，
  输出非预乘会在圆角处出现一圈亮边。
* **都乘 `VertexColor`**：C++ 侧用 `SetColorAndOpacity` 就能整体调色（
  比如骰池的非行动方压暗、机位窗非行动方变灰）。
* **参数全部可在运行时改**：C++ 通过 `UMaterialInstanceDynamic` 设
  `Fill / Ink / GlowColor / Glow / Seed / CaptureTexture / Reveal / SrcWeight …`。
* **材质缺失不崩**：`UDiceUIThemeSettings` 里是 `TSoftObjectPtr`；资产不在时
  `DiceUI::MakeMaterialImage` 退化成 `FSlateBrush` 圆角纯色笔刷（`OutlineSettings` 描边）。

### 2.2 重新生成材质

```bat
:: 编辑器里：Window → Output Log → Cmd
py exec(open("Z:/Unreal Projects/DiceMiniGame/Scripts/build_ui_materials.py").read())
```

或临时把脚本加进 `[/Script/PythonScriptPlugin.PythonScriptPluginSettings]` 的 `+StartupScripts`。

## 3. 动效

全部走 `UDiceUIAnimator`（`Source/DiceMiniGame/Private/UI/DiceUIAnimator.cpp`）：

* **为什么不用 `NativeTick`**：`UUserWidget` 的 Tick 是控件级判定，几十个格子常驻会每帧虚调用。
  这里的做法是「有补间才挂一个 `FTSTicker`，补间跑完立刻摘掉」，空闲时**零 tick**。
* API：`Play(Duration, Ease, Update, Finish, Delay)` / `PlayLoop(Period, Ease, Update)`。
* 缓动：`EDiceEase`（Linear / OutCubic / InCubic / InOutSine / OutBack / OutElastic），
  求值函数是同头文件的 `DiceEase::Evaluate()`。
* 统一入口 `DiceUI::Play()` 会按主题的 `bEnableAnimations` / `AnimSpeed` 缩放时长；
  关掉动效时直接跳终态（晕动敏感 / 低配）。

| 事件 | 表现 | 时长 |
| --- | --- | --- |
| 落骰 | 1.32 → 1.0 缩放 + -8° → 0° 旋转（OutBack 过冲）+ 高光闪一下 | 0.24s |
| 被摧毁 | 1.0 → 0.74 缩放 + 反向旋转 + 淡出，结束显示空格 | 0.18s |
| 预览呼吸 | `Glow` 0.30 ↔ 0.92 循环（绿=合法 / 红=会被摧毁 / 金=免疫） | 1.1s |
| 列分变化 | 分数 1.35 → 1.0 弹一下 | 0.26s |
| 总分变化 | 角色牌数字滚动（0.38s OutCubic）+ 1.16 缩放 | 0.38s |
| 机位显影 | `Reveal` 0→1 + 0.94→1.0 推镜 + 透明度 0.35→1 | 0.42s |
| 行动方切换 | 非行动方机位窗变灰 + 角色牌压暗（InOutSine） | 0.24s |
| 新回合 | 中央大字「第 N 轮」：0.82→1.0 弹入，停留后淡出 | 0.24s + 1.1s |

## 4. 性能

* 补间：空闲 0 tick；同时活跃的补间通常 < 5 个，每次只是设 `RenderScale` / 一个材质参数。
* 材质：5 个材质里 4 个**零贴图采样**，全是 ALU；唯一的采样是机位窗的 RT。
* 机位窗 RT 尺寸由 `ADiceRollTableView::RenderTargetSize`（默认 512）决定，
  两路 SceneCapture 是这条链上最贵的部分——不需要时把 `SetRenderTarget(nullptr)`。
* 骰子格数 = 6 列 × 列高，`EnsureSlots` 复用已有控件，不重复 `CreateWidget`。
* 全屏背景只有一个 4 顶点 quad + 二十来条指令；`M_UI_Slab` 也只覆盖中间一条。

如果要再省：`Project Settings → Game → Dice UI 主题` 把 `bEnableAnimations` 关掉，
或把 `M_UI_InkField` 换成静态贴图（材质换成无 `T` 依赖版本）。

## 5. 主题参数（Project Settings → Game → Dice UI 主题）

`UDiceUIThemeSettings`（`Public/DiceMiniGame/UI/DiceUIThemeSettings.h`）暴露了：

* 调色板：`InkBlack / InkRed / StoneWarm / StoneShadow / Bone / Gold / TextBright / TextDim / TextInk / Danger / Safe`
* 布局：`CellSize / CellGap / ColumnSpacing` + 各字号
* 动效：`bEnableAnimations / AnimSpeed / DieSlamDuration / PreviewPulsePeriod / PaneRevealDuration`
* 材质软引用：`InkFieldMaterial / SlabMaterial / DieTileMaterial / PaneMaterial / RuneMaterial / PanelMaterial`

全部是 `config`，可以直接写 `Config/DefaultGame.ini` 做多套皮肤。

## 6. 机位窗接口（与镜头模块的约定）

```cpp
// HUD 侧
HUD->SetCameraTextures(RollTable->GetPlayerRenderTarget(), RollTable->GetOpponentRenderTarget());
HUD->PlayRollReveal();          // 掷骰开演：两窗显影
PlayerPane->SetActive(false);   // 非行动方压暗（HUD 会按 CurrentPicker 自动调）
```

机位窗只认 `UTextureRenderTarget2D*`，不关心它是 SceneCapture、RetainerBox 还是预渲染序列。
没绑定 RT 时 `SrcWeight = 0`，只显示空窗边框，不会闪白。

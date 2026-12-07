# UMG / C++ 代码地图

> 对齐 `C:\Users\Administrator\Desktop\WSW\DiceMiniGame\Docs\GDD_DiceMiniGame.md` v0.2。
> 目前是**第一版骨架**：规则层 + 显示层已通，对局状态机（`UMatchStateMachine`）、
> AI、物理掷骰、技能还没接。

## 1. 分层

```
GDD 章节          本工程实现                              状态
─────────────────────────────────────────────────────────────
16.1 UScoreService  →  UDiceScoreLibrary（纯函数）         ✅ 计分/落点/摧毁/形状
16.3 FRollRecord    →  FDiceRoll / FDiceColumnState /
                       FDiceBoardState / FDiceMatchSnapshot  ✅
8.1 / 8.3 角色       →  FDiceCharacterLoadout              ✅ 结构（数据资产未建）
12.1 HUD            →  UDiceHUDWidget                      🚧 有默认布局，待美术化
12.4 可访问性配色    →  UDiceScoreLibrary::GetDiceColor     ✅
12.3 信息透明        →  HUD 列分/总分/骰池/日志             ✅
6.4 预览            →  EDicePreviewState + PreviewPlacement ✅
16.1 UMatchStateMachine / UDraftComponent / UBoardComponent / AI / 技能 / 物理  
                                                             ❌ 未做
```

## 2. 目录约定

```
Source/DiceMiniGame/
  DiceMiniGame.Build.cs
  Public/DiceMiniGame/         ← 对外接口（其他模块只能 include 这里）
    DiceMiniGame.h             ← 模块公共头
    Enums/                     ← 一个枚举一个头文件
    Types/                     ← USTRUCT 数据结构，一个类型一个头文件
    Libraries/                  ← 规则/工具（BlueprintFunctionLibrary）
    UI/                        ← UMG 控件类
    Actors/                    ← Actor
    Logging/                   ← 日志分类
  Private/                     ← 实现，外部不可见
    DiceMiniGame.cpp
    Libraries/  UI/  Actors/  Logging/
```

include 路径带模块名前缀，避免与引擎头文件撞名：`#include "DiceMiniGame/Enums/DiceType.h"`。

## 3. C++ 类清单（`Source/DiceMiniGame/`）

| 文件 | 类 / 类型 | 职责 |
| --- | --- | --- |
| `Public/.../Enums/DiceType.h` | `EDiceType` + `namespace DiceType` | 骰型枚举；**面数等"枚举自己的方法"用同头文件 constexpr 自由函数**（`DiceType::GetSides()` / `GetMaxFace()` / `IsValid()`），UENUM 不能带成员函数 |
| `Public/.../Enums/DicePhase.h` | `EDicePhase` | 掷骰 / 选骰 / 放置 / 结算 / 终局 |
| `Public/.../Enums/DiceScoreMode.h` | `EDiceScoreMode` | 标准 `v×n²` / 高列软上限 |
| `Public/.../Enums/DicePreviewState.h` | `EDicePreviewState` | 无 / 合法 / 将被摧毁 / 免疫 |
| `Public/.../Enums/DiceStackDirection.h` | `EDiceStackDirection` | 向上堆（对手）/ 向下堆（玩家） |
| `Public/.../Types/DiceRoll.h` | `FDiceRoll` | 一枚骰子（纯数据，只有 `IsFaceValid()` 这种自校验，不含骰型元数据） |
| `Public/.../Types/DiceColumnState.h` | `FDiceColumnState` | 一列：列高 + 从底到上的骰子 |
| `Public/.../Types/DiceBoardState.h` | `FDiceBoardState` | 一侧棋盘（3 列） |
| `Public/.../Types/DiceMatchSnapshot.h` | `FDiceMatchSnapshot` | HUD 唯一输入 |
| `Public/.../Types/DiceCharacterLoadout.h` | `FDiceCharacterLoadout` | 角色：骰袋权重 / 形状 / 自由放置 / 底部免疫 / 额外投掷 |
| `Public/.../Types/DiceGridPos.h` | `FDiceGridPos` | 格位坐标（GDD 16.2） |
| `Public/.../Libraries/DiceTypeLibrary.h` | `UDiceTypeLibrary` | 骰型的蓝图访问层：`GetSides` / `GetMaxFace` / `GetAllTypes` / 标签 / 配色 |
| `Public/.../Libraries/DiceScoreLibrary.h` | `UDiceScoreLibrary` | **规则只在这里**：列分 / 总分 / 逐列分、`MakeBoard`、`FindLowestEmptyRow`、`IsLegalPlacement`、摧毁判定、形状与阶段格式化 |
| `Public/.../Enums/DiceEase.h` | `EDiceEase` + `DiceEase::Evaluate()` | UI 补间缓动 |
| `Public/.../UI/DiceUIThemeSettings.h` | `UDiceUIThemeSettings` | **HUD 美术参数**（调色板/字号/动效/材质软引用），Project Settings → Game |
| `Public/.../UI/DiceUIAnimator.h` | `UDiceUIAnimator` | 轻量补间器（FTSTicker，空闲零开销） |
| `Public/.../UI/DiceDieWidget.h` | `UDiceDieWidget` | 单个格子（材质骨面 + 落骰/摧毁/预览动效） |
| `Public/.../UI/DiceColumnWidget.h` | `UDiceColumnWidget` | 一列（`CellSize` 固定格子尺寸） |
| `Public/.../UI/DiceBoardWidget.h` | `UDiceBoardWidget` | 一侧棋盘 |
| `Public/.../UI/DicePoolWidget.h` | `UDicePoolWidget` | 公共骰池 |
| `Public/.../UI/DiceCharacterPlateWidget.h` | `UDiceCharacterPlateWidget` | 角色牌（纹章 + 名字 + 总分滚动） |
| `Public/.../UI/DiceCameraPaneWidget.h` | `UDiceCameraPaneWidget` | 机位窗（RT + 显影动效） |
| `Public/.../UI/DiceHUDWidget.h` | `UDiceHUDWidget` | 对局 HUD（石板布局 / 行动方高亮 / 中央大字） |
| `Public/.../Actors/DiceHUDDemoActor.h` | `ADiceHUDDemoActor` | 演示入口 |
| `Public/.../Logging/DiceLog.h` | `LogDice` | 日志分类（`UE_LOG(LogDice, Log, ...)`） |


> 美术、材质、动效与性能的细节见 `Docs/02-对战HUD美术与动效.md`。

### 设计约定

1. **UI 不算分**：所有数字来自 `UDiceScoreLibrary`，HUD 只显示。
2. **Widget 之间不互相找**：父控件通过 `TSubclassOf<>` 生成子控件（`BoardWidgetClass` → `ColumnWidgetClass` → `DieWidgetClass`），
   在 WBP 的类默认值里串起来（已配好）。
3. **BindWidget 全部是 Optional**：蓝图想自定义外观就摆同名控件（`Frame` / `TypeText` / `FaceText` / `BadgeText` / `DieContainer` / `ScoreText` …），
   不想管就留空，C++ 会在没有设计器布局时自己搭一套（`bAutoBuildDefaultLayout`）。
4. **蓝图事件**：`OnDieRefreshed` / `OnColumnRefreshed` / `OnBoardRefreshed` / `OnPoolRefreshed` / `OnMatchRefreshed`，
   动效/音效在蓝图里挂。
5. **一个头文件一个反射类型**：UENUM / USTRUCT / UCLASS 各自独立成文件，文件名 = 类型名去掉前缀，
   方便 include 定向、编译增量、代码评审。
6. **Public 只放接口**：`.cpp`、实现细节、私有成员辅助函数全部在 `Private/`。


## 4. 蓝图资产（`Content/`）

| 资产 | 父类 | 设计器里有什么 |
| --- | --- | --- |
| `UI/WBP_DiceDie` | `UDiceDieWidget` | `Frame`(Border) → `Body`(VerticalBox) → `TypeText` / `FaceText` / `BadgeText` |
| `UI/WBP_DiceColumn` | `UDiceColumnWidget` | `Root`(VerticalBox) → `ColumnTitleText` / `DieContainer`(VerticalBox) / `ScoreText` |
| `UI/WBP_DiceBoard` | `UDiceBoardWidget` | `Root`(VerticalBox) → `PlayerTitleText` / `ColumnContainer`(HorizontalBox) / `TotalScoreText` |
| `UI/WBP_DicePool` | `UDicePoolWidget` | `Root`(VerticalBox) → `PoolTitleText` / `DieContainer`(HorizontalBox) / `PoolHintText` |
| `UI/WBP_DiceHUD` | `UDiceHUDWidget` | **空的**（布局由 C++ 默认布局生成，见 `bAutoBuildDefaultLayout`） |
| `BP_DiceHUDDemo` | `ADiceHUDDemoActor` | `HUDWidgetClass = WBP_DiceHUD`，`bLoadDemoData = true` |

类默认值已经串好：
`WBP_DiceHUD.BoardWidgetClass = WBP_DiceBoard`、`PoolWidgetClass = WBP_DicePool`；
`WBP_DiceBoard.ColumnWidgetClass = WBP_DiceColumn`、`DieWidgetClass = WBP_DiceDie`；
`WBP_DiceColumn.DieWidgetClass = WBP_DiceDie`；`WBP_DicePool.DieWidgetClass = WBP_DiceDie`。

## 5. 怎么看到它

1. 打开任意关卡（`Untitled` / `/Engine/Maps/Templates/OpenWorld` 都行）。
2. 内容浏览器 → `Content/BP_DiceHUDDemo` → 拖进关卡。
3. 按 **Play**。

画面上应该是：顶部信息条 → 对手棋盘（上方，向上堆）→ 中间列分对照 → 玩家棋盘（下方，向下堆）→
底部左边骰池、右边日志。演示数据用的是 GDD 4.4 的例子：玩家 139 分（26 / 90 / 23）、
对手 33 分、骰池 4 枚。

参考截图：`Saved/dice_hud_demo3.png`（也复制到了桌面 `dice_hud_预览.png`）。

## 6. 下一步（按依赖顺序）

1. **对局状态机**：`UDiceMatchStateMachine`（掷骰 → 选骰 → 放置 → 结算 → 终局），
   把 `FDiceMatchSnapshot` 真正驱动起来，替换 `LoadDemoMatch()`。
2. **棋盘逻辑组件**：`UBoardComponent`（落子、摧毁、终局判定），UI 通过它发起落子。
3. **骰袋 / 掷骰**：`FRandomStream` + 权重表（`FDiceCharacterLoadout::DiceBagWeights`），出 `FDiceRoll`。
4. **角色数据资产**：`UDiceCharacterDataAsset : UPrimaryDataAsset`，配 6 个角色（圣羊/石匠/灵猫/赌徒鼠/巫祝/拾荒鼠）。
5. **HUD 美术化**：给 `WBP_DiceHUD` 摆真布局（石板、角色立绘、按钮），关掉 `bAutoBuildDefaultLayout`。
6. **3D 骰子**：`ADiceActor` + 物理 + 吸附（GDD 6.2），给 HUD 之外的表现层用。

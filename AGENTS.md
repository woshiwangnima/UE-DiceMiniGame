# DiceMiniGame

UE 5.8.4 C++ 项目。启动和打包见 README.md。

已实现：单人 AI 挑战、同机双人、五名角色及技能、独立骰袋、棋盘和积分设置、物理掷骰与 HUD。当前唯一待实现的玩法是局域网联机。

- 对局规则在 `Source/DiceMiniGame/Private/Match`；预览与落子共用计分库，表现层不决定骰点。
- 在原工程编译 `DiceMiniGameEditor`；自动化测试前缀为 `DiceMiniGame.`。
- 提交源码及所需资产，不提交缓存、IDE 配置、签名文件或发行包。

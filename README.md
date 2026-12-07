# DiceMiniGame

五种骰型、五名角色，可进行单人 AI 挑战或同机双人对局。暂不支持局域网联机。

## 从源码运行

1. 安装 Unreal Engine **5.8.4** 和该版本支持的平台 C++ 工具链（Windows：Visual Studio 的 C++ 游戏开发工作负载及 Windows SDK；macOS：Xcode；Linux：UE 对应的 Clang 工具链）。
2. 克隆仓库，打开 `DiceMiniGame.uproject`。如提示缺少模块，允许本地构建，或先构建 `DiceMiniGameEditor / Development`。
3. 在编辑器中点击 Play。蓝图、数据资产和 UI 材质已包含，不用运行材质生成器。MCP 不是运行依赖。

## 桌面发行包

在目标平台准备好 UE、C++ 工具链和 Python 3，然后运行：

```sh
python Scripts/package_release.py --engine "路径/UE_5.8" --version v1.0.0
```

脚本以 Shipping 配置构建当前平台，在 `Artifacts/` 生成带平台名的压缩包和 SHA-256。Windows 使用 zip；Linux/macOS 使用 tar.gz 保留执行权限。每个平台需单独实机验证；macOS 对外分发另需签名、公证。

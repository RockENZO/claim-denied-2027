# Claim Denied 2027

Your suitcase gets a free flight. You count as excess baggage.

![The first jump at Adelaide airport](Preview.png)

原创 macOS 单人街机试玩版。行李箱是座驾，机场是片场，保险公司是裁判。

## 开玩

在本机双击 Claim Denied 2027.app。源码构建需要 macOS 和 Apple Swift 工具链。本次使用 Apple Silicon、macOS 27.3 和 Swift 6.4.4。使用本地签名，未公证。

安装好 Command Line Tools 后在仓库目录运行

```sh
./test.sh
./build.sh
open "Claim Denied 2027.app"
```

- 空格在当前力度起跳。第一关试试力度条六成左右，先别转。
- A / D 或左右键同时改变水平速度和旋转。短按微调，长按翻圈。
- 以箱子中心落在平台水平范围内为准。命中得 500 分，靠中心再加最多 500 分，每整圈加 250 分，正立加 300 分。错过平台计零分。
- 结算时空格进入下一关或重试。第三关后回到第一关。R 重来，数字 1–3 选关，M 切换音效，关闭窗口退出。各关最高分保存在本机。

[制作计划](PLAN.md) · [Swift 物理模型](Sources/Model.swift) · [场景与输入](Sources/main.swift)

运行 `"Claim Denied 2027.app/Contents/MacOS/Claims" --preview` 可用 SpriteKit 重新生成首关预览图。

# 游戏合集

克隆仓库后，按下表在本机打开游戏。三个目录可以独立使用，移动时请保留各自的目录结构。

| 游戏 | 启动方式 | 说明 |
| --- | --- | --- |
| 风栖学院 | 用浏览器打开 [开始飞行.html](风栖学院/开始飞行.html)，选择苏州水巷或魔法学院 | [选图与操作](风栖学院/work/hub/README.md) |
| 东北人家 | 用浏览器打开 [dongbei.html](game-g/dongbei.html)，也可直接进入 [辽宁全境](game-g/辽宁全境.html) 或 [河西老宅](game-g/河西老宅.html) | [玩法与按键](game-g/dongbei/README.md) |
| 一口老街 | 在 Mac 上双击 [试玩开发版.command](fengjisoo/试玩开发版.command)，首次运行需要 Xcode 命令行工具 | [Mac 版操作](fengjisoo/README.md) · [网页版说明](fengjisoo/Web/README.md) |

`game-g` 还保留了 [挖平这座山](game-g/index.html)、[融化南极](game-g/antarctica.html) 和 [南极除雪](game-g/snow.html) 的独立入口。

## 在浏览器里玩一口老街

从仓库根目录运行以下命令，用已有的 WebAssembly 文件生成本地站点。随后打开 <http://127.0.0.1:8000/>。

```sh
cd fengjisoo
python3 Web/tools/site.py
python3 -m http.server 8000 --bind 127.0.0.1 --directory .work/weblab/public
```

## 开发与测试

以下命令均从仓库根目录执行。网页项目可使用 Node.js 24，双地图浏览器测试还需要 Chrome。

```sh
# 风栖学院
npm ci --prefix 风栖学院/work
npm --prefix 风栖学院/work/sky test
node 风栖学院/work/hub/test.mjs

# 东北人家及同目录下的其他游戏
npm ci --prefix game-g
npm --prefix game-g test

# 一口老街
make -C fengjisoo -j 4 player test
npm ci --prefix fengjisoo/.work/weblab/npm
node fengjisoo/Web/test/mouse.mjs
```

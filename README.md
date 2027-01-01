# 游戏合集

克隆仓库后，按下表在本机打开游戏。三个目录可以独立使用，移动时请保留各自的目录结构。

| 游戏 | 目录 | 启动方式 | 说明 |
| --- | --- | --- | --- |
| 东北人家 | [`dongbei-village`](dongbei-village/) | 用浏览器打开 [dongbei.html](dongbei-village/dongbei.html)，也可直接进入 [辽宁全境](dongbei-village/辽宁全境.html) 或 [河西老宅](dongbei-village/河西老宅.html) | [玩法与按键](dongbei-village/dongbei/README.md) |
| 一口老街 | [`old-street`](old-street/) | 在 Mac 上双击 [试玩开发版.command](old-street/试玩开发版.command)，首次运行需要 Xcode 命令行工具 | [Mac 版操作](old-street/README.md) · [网页版说明](old-street/Web/README.md) |
| 风栖学院 | [`windmere-flight`](windmere-flight/) | 用浏览器打开 [开始飞行.html](windmere-flight/开始飞行.html)，选择苏州水巷或魔法学院 | [选图与操作](windmere-flight/work/hub/README.md) |

`dongbei-village` 还保留了 [挖平这座山](dongbei-village/index.html)、[融化南极](dongbei-village/antarctica.html) 和 [南极除雪](dongbei-village/snow.html) 的独立入口。

## 在浏览器里玩一口老街

从仓库根目录运行以下命令，用已有的 WebAssembly 文件生成本地站点。随后打开 <http://127.0.0.1:8000/>。

```sh
cd old-street
python3 Web/tools/site.py
python3 -m http.server 8000 --bind 127.0.0.1 --directory .work/weblab/public
```

## 开发与测试

以下命令均从仓库根目录执行。网页项目可使用 Node.js 24，双地图浏览器测试还需要 Chrome。

```sh
# 风栖学院
npm ci --prefix windmere-flight/work
npm --prefix windmere-flight/work/sky test
node windmere-flight/work/hub/test.mjs

# 东北人家及同目录下的其他游戏
npm ci --prefix dongbei-village
npm --prefix dongbei-village test

# 一口老街
make -C old-street -j 4 player test
npm ci --prefix old-street/.work/weblab/npm
node old-street/Web/test/mouse.mjs
```

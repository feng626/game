# 风栖学院 · 苏州水巷

这是苏州一张地图的本地实机预览。用启用硬件加速的新版浏览器打开 [苏州水巷·实机试玩.html](./local/苏州水巷·实机试玩.html) 即可。画面由浏览器中的三维场景实时渲染。模型、着色器、贴图、汉字匾额和环境声音都在页面内，试玩无需联网、账户或本地服务器。

[离线试玩](./local/苏州水巷·实机试玩.html)　[完整飞行录像](./local/苏州水巷·实机飞行.mp4)　[开场原图](./local/苏州水巷·实机截图.png)

## 试飞

开场先悬停在柳荫下。点「沿河巡游」或按回车，从石桥下贴水飞入，越过屋脊绕塔，穿过月洞门和荷塘水亭，再沿横河转进灯市。整圈约 87 秒，回到起点后悬停。点右上角菜单可以直接从四个路段开始看。巡游中按方向键、W 或点「接管飞行」可以接手当前的速度和航向。

| 录像章节 | 开始时间 | 沿途景物 |
| --- | --- | --- |
| 水巷石桥 | 00:00 | 从柳树下起飞，沿着临河茶楼飞过第一座拱桥，贴水掠过摇橹船。 |
| 塔影人家 | 00:14 | 越过屋檐，绕过古塔后回望河网与民居。 |
| 月洞荷池 | 00:31 | 穿过月洞门和荷池水亭，再转进横河。 |
| 沿河灯市 | 00:53 | 穿过牌楼与彩灯，从两侧的小摊和茶座中间飞过。 |
| 回望水巷 | 01:04 | 越过屋脊回到出发的石阶。这段回程只在录像中单列。 |

| 操作 | 键盘与鼠标 |
| --- | --- |
| 开始巡游，巡游中接手 | 回车 |
| 加速，按住冲刺 | W，Shift |
| 减速至悬停 | 按住 S，仍可原地转向和升降 |
| 左右转向 | A / D 或 ← / → |
| 升降 | ↑ / ↓ 或 E / Q，空格也可爬升 |
| 用鼠标操纵 | 左键拖动控制转向和升降，右键拖动环顾 |
| 开关慢飞 | Z |
| 切换跟随、第一人称、远景 | C |
| 隐藏或恢复界面 | H |
| 开关环境声 | M，初始静音 |
| 全屏 | F，需浏览器支持 |
| 暂停、继续，调整画质 | P 或 Esc |
| 回到柳荫下 | R |

触屏建议横屏。拖动空白区域控制方向和升降，右下角可长按加速或悬停。声音和视角可在右上角切换。自由飞行时松手仍会保持巡航。

## 取景与素材

地图采用艺术化的苏州水巷布局。河道、拱桥、临水茶楼、园林和塔院按连续低空飞行的需要安排，场景中的距离和店名为创作设定。构图以本次选定的概念图为参考。

- [苏州古城平江路](https://english.suzhou.gov.cn/szsenglish/szoldtown/202411/053d9780504b40b49ef016963baab237.shtml) 与 [平江路上古桥趣闻](https://dfzb.suzhou.gov.cn/dfzb/fzxh/200912/172b306a013345eda47bec40af6fd85b.shtml) 供取景参考。
- 材质清单见 [assets/sources.txt](./assets/sources.txt)。[Poly Haven](https://polyhaven.com/license) 的 CC0 材质、天空和树冠素材经过压缩与重采样。具体来源写在试玩文件的许可说明中。
- 环境声和飞行音效沿用原游戏的 Sound 生成素材，由 Web Audio 根据离水高度、附近街巷、转向和速度进行混音。
- 引擎和太湖石体积建模使用 [Three.js](../THREE-LICENSE.txt)。

## 在工程内复现

在本目录执行下面的命令。试玩文件已生成，无需为试玩重新构建。构建使用上级工程已有的 Node.js、Three.js 与 esbuild。自动测试另用 Chrome 和 Playwright，录像需要 WebCodecs 与 FFmpeg。

```sh
node build.mjs --play
node test/run.mjs live desktop 1536x864 2
node test/run.mjs liveTouch mobile 393x852 0 2
node test/run.mjs liveRoute flight 1920x1080 2
node build.mjs
node test/run.mjs path route 1280x720 1
node test/run.mjs free handoff 1280x720 1
node test/run.mjs market crowd 1536x864 2
node test/run.mjs alleys houses 1366x768 1
node test/run.mjs record full 1920x1080 2
node test/chapters.mjs stills/full.mp4 stills/full-index.mp4
node test/video-check.mjs stills/full-index.mp4
```

以 live 开头的检查打开用户试玩文件，其余检查用相同场景的调试构建。录像按固定的 1/60 秒更新游戏，将 WebGL 画布帧和同一套环境声混音封装为 MP4。实际流畅度以本机的 liveRoute 检查为准。

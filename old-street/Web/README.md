# 一口老街网页版

[直接开始游戏](https://yikoulaojie.pages.dev/)　·　[WebGL 2 兼容入口](https://yikoulaojie.pages.dev/?gl=1)

正式地址为 `yikoulaojie.pages.dev`。在同一浏览器打开这个地址继续旅程。挑战赛和十站通票有独立的运行状态，不会替换旅程。若朋友试玩，可以分享正式链接。

Mac 启动程序、资源和本机存档继续由原工程管理。Web 下的适配层只读取 Game、Assets 与 MacPlayer 的共享逻辑。旅程保存在当前浏览器、当前网站的 IndexedDB 中。不同域名有各自的进度。

## 试玩

- 首次进入后按住 **W + J**，从收音机出来，拆凳脚、接小巴、上街。也可用 **W + 鼠标左键** 边走边咬。
- 桌面端进入或继续游戏后，直接移动鼠标就能水平 **360°** 环视、上下看，滚轮调整距离。按 **Tab** 临时释放鼠标，游戏继续。再按 **Tab** 或点击场景恢复环视。游戏设置中可调灵敏度，也能关闭「鼠标自由环视」切回右键拖动。
- **Esc** 或 **P** 暂停并释放鼠标。切换标签页也会暂停。浏览器未锁定鼠标时，移动鼠标仍能环视，靠近左右边缘可连续转向。
- 靠近可分割物体时点 J，再按住 **K + S** 后退，左右甩动，松开 K 抛出。按 **空格** 跳，**B** 使用形态特技，**F** 对准目标。
- **5** 打开挑战赛，选「屋檐接力」试拆楼。游戏中用 **[** 和 **]** 换形。**英文句号** 打开十站通票，随心吞可选起始形态。**英文逗号** 打开设置。
- **V** 切画质，**T** 显示帧率，**9** 平稳镜头，**H** 隐藏界面，**O** 取景，**G** 形态图鉴。**M** 静音，**N** 单独切换配乐。
- 在支持 WebGPU 的桌面浏览器上默认使用精细档。在完整站点地址后追加 `?gl=1` 可以单独启动 WebGL 2 兼容版。兼容版采用单倍采样，减少阴影贴图和光晕层级。
- 建议使用电脑。手机或平板建议横屏，左手摇杆移动，右手长按「咬」，在空白处滑动转向。设备需要支持 WebAssembly SIMD 和 WebGPU 或带浮点颜色附件的 WebGL 2。

## 鼠标环视验证

在正式站的 Chrome 前台标签页上，点「开始挑战」后会自动进入环视。用「屋檐接力」实测，角色前进时镜头能连续越过 0°，两次按 Tab 可在计时中释放和重新锁定鼠标。按住 W 和左键完成 20 连吞并产生 6 个动态切面。Esc 和 P 能进入暂停菜单，回主菜单后主线进度保持不变。页面在后台打开时，浏览器可能拒绝锁定，切到前台点击场景即可重试。

`node Web/test/mouse.mjs` 使用模拟的浏览器输入驱动实际的 WebAssembly 引擎，检查主线室内、街区、挑战起点和通票室内四个场景的整圈旋转、镜头矩阵、连咬和失焦释放。该测试不会访问浏览器存档。

## 首发核对

在这台 Mac 的 Chrome 上，Cloudflare 预览版通过了从文具盒咬开收音机、变成发条小巴、连续驶入江桥街的测试。吞下 15 件后暂停并刷新，继续旅程回到同一街区。随后在正式域名测试了「屋檐接力」，出现 21 连吞和 5 个动态切面。游戏启动时采用 WebGPU 精细档和 4 倍采样。帧率随分辨率与场景变化。

手机界面仅在桌面浏览器的窄屏和横屏尺寸下检查过。手机真机的帧率与手柄实体按键尚未验证。WebGL 2 兼容路径在本机开发服务器上检查过。

## 本地构建

以下命令均从项目根目录执行。工具依赖位于项目的 `.work/weblab`，不需要更改系统编译器。构建工具为 Emscripten 7.0.5、Slang 2026.24.2、Python 3、Node 24、Sharp 0.35.6、FFmpeg 和 Apple Clang。测试用到 Dawn 的 webgpu 0.6.2。

```sh
python3 Web/tools/configure.py
make -f Web/Makefile -j 2
python3 Web/tools/shaders.py
python3 Web/tools/glsl.py
node Web/tools/assets.mjs
node Web/tools/album.mjs
python3 Web/tools/audio.py
```

如果更新几何体，重新烘焙与该 WebAssembly 场景匹配的接缝遮光。顶点数量和布局指纹不匹配时，渲染器会跳过旧的接缝数据。封面来自游戏第 860 个物理步的三维实景，现有构建已包含封面。

```sh
clang++ -std=c++20 -O3 -ffp-contract=fast -DNDEBUG -IGame -IMacPlayer -IAssets -Wl,-dead_strip Web/tools/occlusion.cpp -o .work/weblab/bake
node Web/test/scene.mjs
.work/weblab/bake
gzip -c -9 .work/weblab/shading.r8 > Web/dist/art/light.bin
```

## 检查与发布

```sh
node Web/test/compare.mjs
node Web/test/mouse.mjs
node Web/test/routes.mjs
node Web/test/sound.mjs
WEB_NULL=1 node Web/test/compile.mjs
WEB_NULL=1 node Web/test/render.mjs
python3 Web/tools/site.py --zip
python3 Web/test/release.py
node Web/tools/atlas.mjs
python3 Web/tools/pages.py
node Web/test/packs.mjs
```

当前使用的独立网页发布包是 `.work/weblab/transfer/play.zip`，入口 `index.html` 位于根目录。它含有完整的 18 个数据包、页面、加载器、声音程序及图鉴，由同一个站点提供。页面按 4 个基础场景包、11 个高清材质包和 3 个声音包分段加载。每段校验完整性。图鉴、单独资源的预览地址均不参与游戏运行。

更新时在 Cloudflare Pages 的 `yikoulaojie` 项目中上传 `play.zip`。先选择 Preview，检查通过后在 Production 上传同一份文件。固定的正式域名可以让浏览器沿用已有进度。不要上传工作区、源代码目录、本机存档、编译器或者测试文件。

若大文件上传在当前网络超时，可以把 `.work/weblab/transfer` 中对应变化的 `street*.zip`、`detail*.zip` 和 `sound*.zip` 单独在同一项目的 Preview 下暂存。要在每批完整上传后执行 Save and deploy，后续上传才会复用这些内容。也可用 `python3 Web/tools/pages.py --combine detail01 detail02` 合并两批。最后仍需上传完整的 `play.zip`。单独资源包不能作为游戏首页。


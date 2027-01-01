# 辽宁乡村版的美术、地形与录音来源

## 院落、年集和冰面

[冬日动作声](./foley/yard.mp3) 是用 Sound 生成的原创非音乐音效，经剪辑、增益调整和循环接缝处理，按[片段索引](./foley/yard.json)读取 72 段。游戏根据触地点、木料滚动速度、锅里温度、听者朝向和实际遮挡调整播放。吹雪机分开播放启动、涡轮、风道、雪粒和停机声。秧歌台上的两面鼓、敲边、扇面和木板各有独立的声音。音效文件不含角色台词。

角色嘴部动作沿用桂枝姐、赵叔和于婶现有的 34 句对白。[分析脚本](../../scripts/phrasing.mjs)读取本地音频，输出每秒 30 个张口和圆唇幅度样本，存为[动作数据](../phrases.json)。没有新建或保存音色。

以下两张静态环境贴图采用内置图像生成模式，从文字生成。项目把远景用于三维天空球，把带透明通道的松枝铺在多层树枝网格上。人物、车辆、工具、房屋、动物、鱼竿、火焰与游戏动画都在三维场景中实时构建。

## 老院暮色

[old-courtyard.webp](./old-courtyard.webp) 是本游戏的 1920 × 1080 场景截图。用 [取景脚本](../../scripts/cover.mjs) 在晴天的老牛圈村隐藏界面和手中工具，截取老院、灯笼和大黄，作为离线加载图。

## 山林远景

[linhai.png](./linhai.png) 使用不透明背景。最终地图设定改为辽宁后沿用了原有东北冬季林海素材。它是美术远景，不能用于识别具体山峰或推断实景位置。

完整提示词

> Use case: photorealistic-natural. Asset type: an original, immersive, true-to-life cylindrical panorama for the far horizon of a realistic 3D game in northeastern China. Extra wide 3:1 landscape image, high resolution. A real candid winter landscape photograph in the wooded rural hills of Jilin, China in January at late afternoon in the warm glowing light just after a snowfall. A perfectly level and flat horizon line, horizon at 65 percent down the image. The top two thirds is a large pale cyan to cold clear blue sky with dramatic thin broken stratocumulus lit luminous peach on the underside, a warm golden glow on the left, no visible sun orb. In the low distance, a long continuous unbroken ridge of low rolling tree-covered hills in cool blue atmospheric perspective streaked in fresh white snow, a few patches of wood smoke in a shallow far valley between the hills. Along the entire horizon is a very distant dense winter forest of tall thin bare silver birch trees, larches and dark snowy pine trees, thickly covered in soft rime, with beautifully intricate branches frosted and delicately rim-lit. A lower foreground strip of empty featureless flat bright white snowfield. Forest 200 metres away across snow field. Geographic photography, precise real detail. Evenly detailed all the way to the left and right edges, seamless wrap-around, no borders or typography. No close trees, no buildings, no roads, no people, no vehicles, no fences, no high mountains, no icebergs. Sky must occupy two thirds of frame.

## 挂雪的松枝

[spruce.png](./spruce.png) 使用透明背景。

完整提示词

> Use case: photorealistic-natural. Asset type: single cutout albedo texture for a true three-dimensional snowy fir in a winter forest game. A real photographic full length single flat branch of a Siberian spruce fir tree carrying some heavy patches of fresh soft white snow on its top, viewed directly from above at right angles. The one horizontal single branch points RIGHT. Its thicker brown cut stem starts near the center of the LEFT edge, its tapered growing tip points to the center of the RIGHT edge, with densely packed smaller tapered sprays fanning out above and below in the middle, a broad irregular triangular silhouette. Patchy snow covers 48 percent of the branch, dark muted blue-green spiky needles and twig tips still clearly visible between the snow patches. Precise sharp detail right to every twig. Even neutral soft daylight, no shadows outside the branch. About 5 percent clear margin around all edges, landscape 3:2 aspect. Isolate on transparent background. No other objects, no words, no ground.

## 基础材质

经 [Poly Haven CC0 许可](https://polyhaven.com/license) 提供的材质包括 [red_brick](https://polyhaven.com/a/red_brick)、[weathered_planks](https://polyhaven.com/a/weathered_planks)、[rough_plaster_03](https://polyhaven.com/a/rough_plaster_03)、[bark_willow](https://polyhaven.com/a/bark_willow)、[wood_table_001](https://polyhaven.com/a/wood_table_001)、[grass_path_3](https://polyhaven.com/a/grass_path_3)、[snow_02](https://polyhaven.com/a/snow_02)、[asphalt_02](https://polyhaven.com/a/asphalt_02)、[rusty_metal_02](https://polyhaven.com/a/rusty_metal_02)。雪、柏油与金属法线由本项目不同版本共用，原文件在 [polar/assets](../../polar/assets/) 中。

## 辽东山地高程

[huanren.json](./huanren.json) 保存 256 × 256 个高程样本，来自 [AWS 开放数据上的 Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) 中的 [12/3472/1531 Terrarium 瓦片](https://s3.amazonaws.com/elevation-tiles-prod/terrarium/12/3472/1531.png)。计算高程采用 [Tilezen 的格式说明](https://github.com/tilezen/joerd/blob/master/docs/formats.md)，来源标注参照 [Tilezen 的署名说明](https://github.com/tilezen/joerd/blob/master/docs/attribution.md)。

Terrain Tiles by Mapzen via AWS. Global GMTED2010 and SRTM terrain data courtesy of the U.S. Geological Survey.

原始数据用红、绿、蓝三通道编码高程，换算为米的公式为 `R × 256 + G + B / 256 − 32768`。本次瓦片范围约为东经 125.15625° 至 125.24414°、北纬 41.24477° 至 41.31082°。原样本最低 421 米、最高 1,236 米。存入游戏时以 400 米为基准，每级 4 米，压缩到每个样本一个字节。逐点核验 65,536 个样本，量化误差最大 2 米。这个数字只描述编码损失，游戏内还有地形缩放和人工整坡。游戏用双线性插值、平面旋转、缩放与自制地形混合。海岸、村道、村名、院落和任务地点均为游戏设计。包内保留地形数据，不请求在线地图服务。

从原始 Terrarium PNG 重建数值样本，在项目根目录执行以下两行。FFmpeg 只解码数值通道，避免转色或有损压缩。

```sh
ffmpeg -v error -i 1531.png -frames:v 1 -pix_fmt rgb24 -f rawvideo test-results/huanren.rgb
node scripts/highlands.mjs test-results/huanren.rgb
```

## 桂枝姐和电镐

[guizhi.mp3](./foley/guizhi.mp3) 收录根据本作台词直接合成的八句中文对白，使用东北口语表达。桂枝姐是年集的原创人物，未指定真人声线，也没有新建或保存可复用的音色。台词、起止时间、逐句音量以及位置衰减见 [yard-sound.js](../yard-sound.js)。关掉声音仍可看字幕。

[breaker.mp3](./foley/breaker.mp3) 为本作从文字生成的电镐运转、停机、木纹开裂和金属碰撞音效。电镐会随负载改变转速，在对白期间降低音量。两份音频都随网页及离线包一起交付，播放不依赖在线语音服务。

## 动作和环境录音

以下十一项来自 Freesound，来源页列明 [Creative Commons 0](https://creativecommons.org/publicdomain/zero/1.0/)。实际游戏用短切片、音量包络、变速、声像和合成声混合。倒树采用声音设计素材。清雪动作参考视频没有作为游戏音轨使用。

| 创作者和原音 | 游戏中的使用 |
| --- | --- |
| [JesterWhoo · Chopping a tree trunk with an Axe](https://freesound.org/people/JesterWhoo/sounds/706978/) | 斧刃切入树干 |
| [Islabonita · Splitting / chopping logs in a shed](https://freesound.org/people/Islabonita/sounds/220951/) | 斧头落下的厚重尾音 |
| [xkeril · Footsteps on snow](https://freesound.org/people/xkeril/sounds/611277/) | 脚踩松雪、雪团落地 |
| [crowcountingman · Snow Shoveling](https://freesound.org/people/crowcountingman/sounds/615841/) | 铲刃入雪、持续刮雪与抛雪 |
| [XiiiSamples · Shoveling snow](https://freesound.org/people/XiiiSamples/sounds/382270/) | 裸露地面刮擦 |
| [Kinoton · Big Tree Fall in Forest](https://freesound.org/people/Kinoton/sounds/494071/) | 木纤维断裂、树冠砸落 |
| [RyanKingArt · Fireplace Fire Crackling](https://freesound.org/people/RyanKingArt/sounds/717579/) | 近火时的噼啪声，做过循环接缝处理 |
| [snds_good · Breaking ice on frozen pond](https://freesound.org/people/snds_good/sounds/554856/) | 斧头凿出第一道冰裂 |
| [ReflektWave · Steps on ice](https://freesound.org/people/ReflektWave/sounds/843071/) | 河冰碎开、零碎冰片落下 |
| [Kreastricon62 · Smashing a Wooden Container](https://freesound.org/people/Kreastricon62/sounds/241601/) | 干木沿纹路撕开、箱板断裂 |
| [Bertsz · Wood Crate Destory 3](https://freesound.org/people/Bertsz/sounds/500900/) | 箱板散架、落地 |

游戏将 48 段切片打包，共 29.082 秒。游戏直接加载 [winter.pcm](./winter.pcm) 和 [foley.json](./foley.json)。不必另外获取任何原音。需要重制时，把上述来源的 MP3 预览按编号命名，例如 `706978.mp3`。在项目根目录执行 `node scripts/foley.mjs 录音所在目录`，再执行 `npm run dongbei`。脚本使用 FFmpeg 过滤过低和过高的频段，切出多个力度和音色片段，处理首尾后合并为 24 kHz、单声道、16 位小端有符号整型采样。立体声声像在游戏运行时生成。

## 收音机

[村口的风](./radio.mp3) 是为老院收音机写的 6/8 拍短曲，共 32 小节，约 69 秒。旋律、拨弦、笛声、低音和泛音都由 [home-song.mjs](../../scripts/home-song.mjs) 生成。在项目根目录执行 `npm run music:liaoning` 可用 FFmpeg 重制，随后执行 `npm run dongbei` 重新打包。音乐默认关闭，旧物册找到六件后可以选择播放。

## 辽宁全境的破拆声

[震荡冲击](./foley/boom.wav)、[砖石垮落](./foley/rubble.wav)、[木梁折断](./foley/timber.wav)、[厚冰碎裂](./foley/ice.wav) 是本游戏通过 Sound 插件生成的四段非音乐音效。原始录音保存在 `assets/foley`。打包时[音效整理脚本](../../scripts/pack-county-foley.mjs)裁掉开头的空白，给尾声做短淡出，并保留 24 kHz 的双声道采样。每次触发会根据玩家与破口的方位、距离和脱落材料调整音量、方位、音高和高频衰减。实机短片用游戏原有的音频事件，不加配乐。

## 回村过大年

[陆家的老照片](./year/1988.jpg) 是根据文字生成的虚构家庭合影，日期属于故事设定。游戏把照片放在饼干铁盒、正房相框和纪念册中。今年的合照由游戏在玩家按快门时截取三维画面，确认后随进度保存在当前浏览器中，也可以随存档导出。

[赵叔](./year/zhao.mp3) 和 [于婶](./year/yu.mp3) 的对白按原创东北话台词生成，共 26 句。角色为虚构人物。对白只使用文本描述，没有创建或保存可复用音色。[回家、旧照片和秧歌](./year/home.mp3) 是为游戏生成的器乐段落。[赶集和过年](./year/fair.mp3) 包含市集环境声、鞭炮、套圈和手艺音效。[分段表](../newyear/lines.js) 与 [游戏混音](../newyear/radio.js) 负责对白字幕、场景淡入淡出和节拍同步。

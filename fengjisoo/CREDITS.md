# 一口老街 · 材质与声音

下列原始材质来自 [Poly Haven](https://polyhaven.com/license)，以 CC0 发布，游戏中用着色器调整了光照、颜色、磨损和尺度。

|编号|原稿|作者|
|---|---|---|
|00|[Old Wooden Floor 03](https://polyhaven.com/a/old_wooden_floor_03)|Jenelle van Heerden, Charlotte Baglioni|
|01|[Wood Table Worn](https://polyhaven.com/a/wood_table_worn)|Dimitrios Savva, Rico Cilliers|
|02|[Green Rough Planks](https://polyhaven.com/a/green_rough_planks)|Rob Tuytel|
|03|[Cracked Concrete 02](https://polyhaven.com/a/cracked_concrete_02)|Charlotte Baglioni|
|04|[Rough Plaster Broken](https://polyhaven.com/a/rough_plaster_broken)|Rob Tuytel|
|05|[Blue Metal Plate](https://polyhaven.com/a/blue_metal_plate)|Rob Tuytel|
|06|[Jolcham Oak Bark 01](https://polyhaven.com/a/jolcham_oak_bark_01)|Charlotte Baglioni|
|07|[Grey Roof Tiles 02](https://polyhaven.com/a/grey_roof_tiles_02)|Rob Tuytel|
|08|[Worn Asphalt](https://polyhaven.com/a/worn_asphalt)|Amal Kumar|
|09|[Worn Brick Wall](https://polyhaven.com/a/worn_brick_wall)|Amal Kumar|
|10|[Wood Peeling Paint Weathered](https://polyhaven.com/a/wood_peeling_paint_weathered)|Rob Tuytel, Dimitrios Savva|
|11|[Asphalt 02](https://polyhaven.com/a/asphalt_02)|Rob Tuytel|

[远处的江面、山岭和桥](Tools/Art/River.png) 与[树冠叶簇](Tools/Art/Canopy.png)由内置 imagegen 绘制。[提示词](Tools/Art/Prompts.md)。相关道路、建筑、店铺内的物体、车辆和植物用本项目代码建模。

环境和物件音响由 Sound 生成。音频经过剪辑、循环衔接和分层处理。江面声、水花、钟声、汽笛、铃铛、破碎及吸入声与原创器乐配乐也由 Sound 生成。游戏内按 N 可单独关闭配乐。

云鲸巡游新增的高空风声和外海器乐配乐均由 Sound 生成。远山、游乐港、金环、天宫与云鲸由项目内网格和动画代码制作。

发条天井的发条声、积木、弹簧、铜锣、玩具汽笛及陶器、木料、金属和果肉的碰撞声由 Sound 生成。方向和力度由实际接触点、材质、连锁碰撞次数控制。

山坡橘园、江桥夜渡和修理铺新增的 17 段声音由 Sound 生成，包括果园与夜江环境声、闸门、水车、落果、灯鲤、烟花、收音机机壳内的底噪、风扇、抽屉、弹珠和布网撕裂声等。剪辑与循环参数在 [season_audio.py](Tools/season_audio.py)。[混音器](Game/Mixer.hpp) 根据所在空间、声源方位、布网破口和移动速度实时混音。试玩视频沿用游戏配乐与音效。

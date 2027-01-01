"""Copy the selected CC0 texture sets unchanged. Numbering matches Game/Mesh.hpp."""
from pathlib import Path
from shutil import copyfile
import json
root=Path(__file__).resolve().parents[1]
catalog = json.loads((root/'Tools/Data/Surfaces.json').read_text())
surfaces='old_wooden_floor_03 wood_table_worn green_rough_planks cracked_concrete_02 rough_plaster_broken blue_metal_plate jolcham_oak_bark_01 grey_roof_tiles_02 worn_asphalt worn_brick_wall wood_peeling_paint_weathered asphalt_02'.split()
lines=['# 一口老街 · 材质与声音','','下列原始材质来自 [Poly Haven](https://polyhaven.com/license)，以 CC0 发布，游戏中用着色器调整了光照、颜色、磨损和尺度。','','|编号|原稿|作者|','|---|---|---|']
for i,name in enumerate(surfaces):
    item=catalog[name]
    for ch,alias in zip(['Diffuse','nor_gl','arm'],['C','N','R']):
        src=root/'.work/materials'/f'{name}_{ch}_{2 if i<3 else 1}k.jpg'
        copyfile(src,root/'Assets/Textures'/f'{i:02d}{alias}.jpg')
    lines.append(f'|{i:02}|[{item["name"]}](https://polyhaven.com/a/{name})|{", ".join(item["authors"])}|')
lines.extend(['','[远处的江面、山岭和桥](Tools/Art/River.png) 由内置 imagegen 绘制。[提示词](Tools/Art/Prompts.md)。相关道路、建筑、店铺内的物体、车辆和植物用本项目代码建模。','','环境和物件音响由 Sound 生成。音频经过剪辑、循环衔接和分层处理。无配乐。'])
(root/'CREDITS.md').write_text('\n'.join(lines)+'\n')

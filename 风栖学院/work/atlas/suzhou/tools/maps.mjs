import fs from 'node:fs'
import {execFileSync} from 'node:child_process'
// Texture order also defines the layers of the WebGL material arrays.
const fields=['worn_rock_natural_01','worn_mossy_plasterwall','weathered_brown_planks','wood_table_worn','bark_willow','concrete_moss','seaworn_stone_tiles','granite_wall','mossy_stone_wall','bamboo_wall_02','denim_fabric','white_plaster_rough_01','rough_wood','lichen_rock','ceramic_roof_01','rock_face_03']
const source=(field,type)=>field==='ceramic_roof_01'?'../raw/ceramic_roof_01.jpg':
  (field==='rock_face_03'?'../assets/':'raw/')+field+'_'+type+'.jpg'
const imports=[],layers=[],bumps=[]
for(const [i,f] of fields.entries()){
 for(const normal of [false,true]){
    const key=(normal?'h':'c')+i, size=normal?512:1024
    const file='assets/'+key+'.webp'
    if(f==='ceramic_roof_01'&&normal){bumps.push('null');continue}
    execFileSync('cwebp',['-quiet','-mt','-resize',''+size,''+size,'-q',normal?'86':'89',source(f,normal?'nor_gl':'diff'),'-o',file])
    imports.push(`import ${key} from '../${file}'`)
    ;(normal?bumps:layers).push(key)
 }
}
fs.writeFileSync('src/layers.js',imports.join('\n')+`\nexport const layers=[${layers}],bumps=[${bumps}]\n`)
fs.writeFileSync('assets/sources.txt',fields.map(f=>'https://polyhaven.com/a/'+f).join('\n')+'\n')


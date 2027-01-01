from pathlib import Path
p=Path('world.js');s=Path('../world.js').read_text()
s="""import * as T from 'three'
import {mergeGeometries} from 'three/addons/utils/BufferGeometryUtils.js'
import {noiseMap,landmass,mountains,ground} from './terrain.js'
import {forest,crags} from './forest.js'
import {vault} from './sky.js'
import {maps,weather} from './materials.js'
export {ground} from './terrain.js'
const {PI,sin,cos}=Math
"""+s[s.index('function viaduct'):s.index('function crags')]
s=s.replace('[95,-224,7,43],[-130,100,6,31]','[90,-252,7,43],[-117,170,6,31]').replace('new T.MeshStandardMaterial({color})','weather(new T.MeshStandardMaterial({color}),.46)')
s+="""
export function world(scene,box,cyl){
 const shade=forest(scene)
 const {shore,span}=landmass(scene,shade);mountains(scene);crags(scene);viaduct(scene,box,cyl)
 return vault(scene,noiseMap(),shore,span)
}
"""
p.write_text(s)
p=Path('main.js')
s=Path('../main.js').read_text()
s=s.replace('const $=x=>',"""import {preload} from './materials.js'
import {illuminate} from './atmosphere.js'
import {makeLens} from './lens.js'

async function boot(){
await preload()
const $=x=>""").replace('antialias:true','antialias:false').replace('59,1,.12,3400','59,1,.24,4260')
s=s[:s.index('scene.fog=')]+"""const lighting=illuminate(scene,renderer)
camera.layers.enable(1)
const lens=makeLens(renderer,scene,camera)
let quality=1
"""+s[s.index('let pixel='):]
s=s.replace('renderer.setSize(innerWidth,innerHeight,false)','renderer.setSize(innerWidth,innerHeight,false);lens.resize(quality)')
s=s.replace('renderer.render(scene,camera)','lens.draw(boost)')
s=s.replace('const rider=makeRider()','water.reflect(quality)\nconst rider=makeRider()')
s=s.replace("window.flying={step", """window.flying={scene,camera,renderer,lens,water,lighting,
    weather(i){lighting.change(i);water.reflect(quality);tick(.016)},
    quality(level){quality=level;size();water.reflect(level)},
    view(x,y,z,tx,ty,tz,fov=58){camera.position.set(x,y,z);camera.lookAt(tx,ty,tz);camera.fov=fov;camera.updateProjectionMatrix();camera.updateMatrixWorld();rider.root.visible=false;trail.reset();lens.draw(0);rider.root.visible=true},
    step""")
s=s.replace("requestAnimationFrame(frame)\nif(TESTING)","if(!TESTING || location.hash==='#live')requestAnimationFrame(frame)\nif(TESTING)")
s+="""
}
boot().catch(error=>{
 console.error(error.stack||error)
 document.getElementById('splash').textContent='加载未完成。请使用支持 WebGL 2 的 Chrome 或 Safari 并开启硬件加速。'
})
"""
p.write_text(s)

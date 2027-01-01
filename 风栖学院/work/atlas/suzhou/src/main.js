import * as T from 'three'
import {launch} from './interface.js'
import {mixRiver,audioFrame} from './audio.js'
import {ContactMesh} from '../../contact-mesh.js'
import {Draw,R,V,PI,min,max,round} from './mesh.js'
import {sightLines} from './visibility.js'
import {textures} from './textures.js'
import {surfaces} from './surface.js'
import {sunlight,atmosphere} from './light.js'
import {river} from './channel.js'
import {film} from './film.js'
import {archBridge} from './bridge.js'
import {watersEdge,sprig} from './leaves.js'
import {Flight,Rig,controls,duration} from './flying.js'
import {swallows} from './swallows.js'
import {spindrift} from './spindrift.js'
import {pilot} from './pilot.js'
import {boats} from './skiffs.js'
import {lattice} from './dwellings.js'
import {fromGarden,byways,templeCourt} from './parks.js'
import {garden} from './garden.js'
import {treeSource,gardens,outskirts} from './scenery.js'
import {eastMarket} from './market.js'
import {town} from './town.js'
import {residents} from './citizens.js'
import {street} from './houses.js'
import {signs} from './objects.js'
import {mainBanks,landings} from './quays.js'
const $=id=>document.getElementById(id)
async function run(){
 const renderer=new T.WebGLRenderer({canvas:$('game'),antialias:false,alpha:false,powerPreference:'high-performance',preserveDrawingBuffer:TEST})
 const scene=new T.Scene(),camera=new T.PerspectiveCamera(53,innerWidth/innerHeight,.065,1610)
 const low=matchMedia('(pointer:coarse)').matches
 const hdr=renderer.extensions.has('EXT_color_buffer_float')
 const gl=renderer.getContext()
 const counts=gl.getInternalformatParameter(gl.RENDERBUFFER,hdr?gl.RGBA16F:gl.RGBA8,gl.SAMPLES)
 const aa=counts?.includes(4)?4:counts?.includes(2)?2:0
 renderer.info.autoReset=false
 const treemap=treeSource()
 const lights=sunlight(renderer,scene,low)
 const u={...await textures(low),...lights.uniforms,clock:{value:0},isMirror:{value:0},puddleVP:{value:null},puddleMap:{value:null},lettering:{value:signs()},lattice:{value:lattice()}}
 const mat=surfaces(u),air=new ContactMesh(),b=new Draw(scene,mat,air)
 air.occluders=[]
 atmosphere(scene,u)
 const canal=river(renderer,scene,u,hdr),post=film(renderer,scene,camera,hdr)
 mainBanks(b);landings(b,sprig)
 archBridge(b,3,sprig)
 street(b)
 watersEdge(b)
 const trees=town(b)
 garden(b,trees);fromGarden(b,trees)
 eastMarket(b,trees);byways(b,trees);templeCourt(b,trees)
 outskirts(b,trees)
 const canopy=gardens(b,trees,u,await treemap)
 b.flush('岸线')
 const fleet=boats(b,canal),birds=swallows(scene)
 const rider=pilot(scene,mat),sparkle=spindrift(scene,rider)
 const people=residents(b,fleet)
 air.finalize()
 const select=sightLines(scene,air.occluders)
 const flight=new Flight(air),rig=new Rig(camera,flight,rider),input=controls()
 let q=low?0:hdr?2:1
 function resize(detail=q){
   q=detail
   const W=innerWidth,H=innerHeight,k=min([1,1.35,2][q],devicePixelRatio,[1280,1664,1920][q]/max(W,H))
   const w=round(W*k),h=round(H*k)
   camera.aspect=W/H;camera.updateProjectionMatrix()
   renderer.setSize(w,h,false)
   post.size(w,h,[0,0,aa][q],[.69,1,1][q])
   const r=[.468,.589,.711][q]
   canal.size(round(w*r),round(h*r))
 }
 resize();addEventListener('resize',()=>{resize();draw(time)})
 function draw(t){
   camera.updateMatrixWorld(true);u.clock.value=t;birds(t);people.update(t,camera.position)
   renderer.info.reset()
   lights.draw(camera,canopy)
   canal.reflect(camera,q===2?75:q===1?34:22,select,q)
   select(camera,false,q)
   post.draw()
 }
 function view(x=.238,y=2.313,z=22.9,tx=0,ty=-.416,tz=0,fov=53,t=0){
    camera.position.set(x,y,z);camera.lookAt(tx,ty,tz);camera.fov=fov;camera.updateProjectionMatrix();fleet.update(t);people.move(t);draw(t)
 }
 let time=0
 function tick(dt=0,render=true,snap=false){
    time+=dt;fleet.update(time);people.move(time)
    flight.step(dt,input)
    rig.update(time,dt,input,snap)
    sparkle(time,flight.speed,snap)
    canal.ripple(flight.p,time,flight.speed)
    if(render)draw(time)
 }
 function jump(t,style=0){
    if(t<0)flight.reset();else flight.guide(t)
    rig.view=style;time=max(0,t);canal.reset()
    tick(0,true,true)
 }
 jump(-1)
 $('loading').remove()
 if(TEST){document.body.classList.add('testing');window.sz={mixRiver,audioFrame,renderer,scene,camera,lights,air,view,draw,post,canal,u,resize,rider,fleet,people,input,flight,rig,jump,tick,duration}}
 else launch({renderer,flight,rig,input,tick,jump,resize,quality:()=>q})
}
run().catch(e=>{console.error(e.stack||e);$('loading').textContent='画面载入失败，请启用硬件加速后刷新。'})


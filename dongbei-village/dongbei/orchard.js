import * as T from 'three'
import {TAU} from '../snow/road.js'
import {random,clamp} from '../snow/ice.js'
import {basket} from './winter.js'

// A full crate is divided between the willow basket and the household.
// Show the load on the last bounce. It stays here when the player returns.
export function orchard(scene,c,m,g,tex){
  const a=g.tables[1],rng=random(130712)
  const root=c.kit(scene,a.x,a.top,a.z,-a.yaw).root
  const k=c.kit(root,basket.x,0,basket.z)
  c.recordParts(true)
  const site=k.site('果筐架',{extra:true,basket:a,shift:a.shift,boxes:[a.basket],floor:a.top-1.072})
  const high=.04
  for(const s of [-1,1]){
    k.box(.255*s,-.77,0,.071,1.125,.51,c.m.timber)
    k.box(0,-.45,s*.21,.63,.088,.067,c.m.oak)
  }
  for(let i=-2;i<=2;i++)k.box(i*.134,-.308,0,.127,.076,.632,c.m.oak,0,0,0,.006)
  const wicker=c.std({color:0x785436,side:T.DoubleSide,roughness:.95,normalMap:tex.wear,normalScale:new T.Vector2(.24,.44)})
  k.add(new T.CylinderGeometry(.302,.214,.28,36,1,true),wicker,0,-.124,0)
  k.cyl(0,-.165,0,.238,.159,0x4b2a16,0,0,0,36,.269)
  for(let j=0;j<74;j++){
    const u=rng()*TAU,d=.209*Math.sqrt(rng()),x=Math.sin(u)*d,z=Math.cos(u)*d
    k.box(x,-.082+rng()*.009,z,.11,.004,.006,rng()>.5?0xab7f43:0x6d481c,0,rng()*TAU,.027)
  }
  for(const s of [-1,1]){
    k.pipe([[s*.279,.021,-.096],[s*.34,.118,-.064],[s*.357,.151,0],[s*.34,.118,.064],[s*.279,.021,.096]],.015,0x95613b,14)
  }
  for(let j=0;j<29;j++){
    const t=j*TAU/29
    k.beam([.215*Math.cos(t),-.271,.215*Math.sin(t)],[.307*Math.cos(t),high,.307*Math.sin(t)],.011,0xab8054,6)
  }
  for(let i=0;i<15;i++){
    const d=.214+i*.0066,y=-.255+i*.02
    const path=Array.from({length:67},(_,j)=>{
      const u=j*TAU/66,r=d+.006*Math.cos(u*14.5+i*Math.PI)
      return [r*Math.cos(u),y+.003*Math.sin(u*5+i*.3),r*Math.sin(u)]
    })
    k.pipe(path,i===14?.017:.0116,i%3===0?0xb17a48:0x946339,79)
  }
  k.finish()
  c.recordParts(false)
  const skin=[0xb0180a,0xd1380f,0xa8110a,0xdc4712].map(color=>{
    const mat=c.std({color,roughness:.36,normalMap:tex.wear,normalScale:new T.Vector2(.065,.083)})
    mat.onBeforeCompile=s=>{
      s.uniforms.fruit={value:tex.height}
      s.fragmentShader='uniform sampler2D fruit; varying vec2 fruitSkin;\n'+s.fragmentShader.replace('#include <color_fragment>',`
        #include <color_fragment>
        float dots=texture2D(fruit,fruitSkin*4.11).r;
        float red=texture2D(fruit,fruitSkin*vec2(2.32,.38)).r;
        diffuseColor.rgb.r*=.784+.498*red;
        diffuseColor.rgb.g+=.065*smoothstep(.51,.77,red)+.126*smoothstep(.734,.81,dots);
        diffuseColor.rgb+=vec3(.289,.34,.419)*smoothstep(.667,.953,.57*dots+.71*fruitSkin.y);
      `)
      s.vertexShader='varying vec2 fruitSkin;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nfruitSkin=uv;')
    }
    return mat
  })
  const fruit=[]
  for(let i=0;i<15;i++){
    const body=c.kit(root),r=.06+rng()*.012
    const mesh=new T.SphereGeometry(r,18,14)
    const p=mesh.attributes.position
    for(let j=0;j<p.count;j++){
      const x=p.getX(j),y=p.getY(j)/r,z=p.getZ(j)
      const w=1+.076*y+.067*(1-y*y)+.019*Math.cos(5*Math.atan2(z,x))
      p.setXYZ(j,x*w,(y-.291*y**13)*r*.99,z*w)
    }
    mesh.computeVertexNormals()
    body.add(mesh,skin[i%4],0,0,0)
    body.beam([0,r*.687,0],[.012,r*1.107,0],.0041,0x432c1a,6,.0028)
    if(i%3===0)body.ball(.026,r*.95,0,.024,.004,.011,0x687530,9,.29)
    const layer=Math.floor(i/6),angle=i*TAU/(layer===2?3:6)+.52*layer
    const radius=layer===2?.091:.16+layer*.034
    const end=new T.Vector3(basket.x+Math.sin(angle)*radius,
      -.026+.093*layer+.008*rng(),basket.z+Math.cos(angle)*radius)
    body.root.rotation.set(rng()*.52,rng()*TAU,rng()*.41)
    const item=body.finish()
    item.userData.apple=i
    fruit.push({item,end,when:-1,begin:new T.Vector3()})
  }
  let collected=g.winter.done[1]
  function event(e){
    if(e.type!=='split'||e.kind!=='crate'||e.id!==1||!e.final||!e.paid)return
    const n=g.winter.done[1]
    for(let j=0;j<3;j++){
      const f=fruit[n*3-3+j]
      f.when=g.time+j*.048
      f.begin.set(e.p.shift+(j-1)*.164,.236-.041*j,.027-j*.078)
    }
  }
  function update(){
    root.visible=Math.hypot(a.x-g.viewer.x,a.z-g.viewer.z)<26
    const n=g.winter.done[1]
    if(n<collected)for(const f of fruit)f.when=-1
    collected=n
    if(!root.visible)return
    for(const [i,f] of fruit.entries()){
      const o=f.item
      o.visible=i<3*n&&!site.tipped
      if(!o.visible)continue
      if(f.when<0){o.position.copy(f.end);continue}
      const s=clamp((g.time-f.when)/.648)
      o.position.lerpVectors(f.begin,f.end,s)
      o.position.y+=(.487+.061*(i%3))*4*s*(1-s)
      o.rotation.z=.24+s*TAU
      if(s===1)f.when=-1
    }
  }
  return {event,update}
}

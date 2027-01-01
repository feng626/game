import * as T from 'three'
import {random,clamp} from '../../snow/ice.js'
import {volume,noise3D,charcoal} from '../fire.js'
import {workHand} from './workhands.js'
import {quiltedSleeve} from './pastry.js'
import {steaming} from '../simmering.js'

import {draft} from './hand-motion.js'

const {PI,sin,cos}=Math

export function bellows(c,parent,h,table){
  const {m}=c,rng=random(44219),k=c.kit(parent),x=.148
  const iron=c.std({color:0x2f302d,roughness:.521,metalness:.71,
    normalMap:c.tex.wear,normalScale:new T.Vector2(.26,.22)})
  const brass=c.std({color:0xc58e41,roughness:.396,metalness:.721})
  const ash=c.std({map:c.tex.wood,color:0xe8b789,normalMap:c.tex.woodN,normalScale:new T.Vector2(.3,.3)})
  const soot=c.std({color:0x261d17,roughness:.96,normalMap:c.tex.barkN,normalScale:new T.Vector2(.46,.5)})
  const brick=m.brick.clone()
  const heat={value:0}
  brick.onBeforeCompile=s=>{
    s.uniforms.heat=heat
    s.vertexShader='varying vec3 hob;\n'+s.vertexShader.replace('#include <begin_vertex>',
      '#include <begin_vertex>\nhob=position;')
    s.fragmentShader='varying vec3 hob;uniform float heat;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      float d=length((hob-vec3(.148,.156,.091))*vec3(.786,1.371,1.56));
      float ash=1.-smoothstep(.082,.281,d);
      diffuseColor.rgb*=.971-.791*ash;
      totalEmissiveRadiance+=vec3(1.006,.173,.019)*ash*ash*heat;
    `)
  }
  k.box(x,.083,-.107,.562,.041,.436,m.darkbrick,0,0,0,.009)
  k.box(x,.176,-.192,.544,.16,.246,soot)
  for(let j=0;j<3;j++)for(const d of [-1,1]){
    k.box(x+d*.211,.129+j*.061,-.079,.126,.059,.351,brick,0,0,0,.004)
  }
  k.box(x,.297,-.104,.574,.055,.424,brick,0,0,0,.007)
  k.box(x,.319,-.106,.585,.022,.435,m.darkbrick,0,0,0,.004)
  k.box(x,.117,.065,.276,.019,.129,soot)
  k.box(x,.26,.089,.348,.019,.039,iron,0,0,0,.004)
  k.cyl(x,.337,-.116,.231,.022,iron,0,0,0,55,.221)
  // Soot blackened cast iron with an open rolled rim, forged ears and a
  // plank lid. The lid's raised grip and pins also follow the steam pulse.
  const rail=[[.138,.322],[.175,.332],[.209,.351],[.247,.389],[.273,.431],
    [.28,.445],[.292,.449],[.292,.455],[.283,.46],[.27,.456],[.256,.437]]
  k.add(new T.LatheGeometry(rail.map(p=>new T.Vector2(...p)),58),iron,x,0,-.116)
  for(const s of [-1,1]){
    k.pipe([[x+s*.264,.427,-.183],[x+s*.315,.451,-.162],[x+s*.311,.453,-.058],
      [x+s*.264,.424,-.048]],.013,iron,25)
  }
  const cover=c.kit(k.root,x,.454,-.116,-.156)
  cover.cyl(0,0,0,.267,.018,m.oak,0,0,0,61)
  for(let i=-6;i<=6;i++){
    const a=.04*i,r=Math.sqrt(.264**2-a*a)
    cover.box(a,.013,0,.039,.021,2*r,ash,0,0,0,.0037)
  }
  for(const d of [-1,1])cover.box(0,.029,.116*d,.376,.021,.037,m.timber,0,0,0,.004)
  cover.box(0,.057,0,.044,.042,.29,m.oak,0,0,0,.009)
  for(const d of [-1,1])cover.cyl(0,.079,.115*d,.006,.003,brass,0,0,0,14)
  cover.finish()
  const lidSteam=c.kit(k.root,x,.457,-.018)
  lidSteam.root.scale.setScalar(.66)
  const vapor=steaming(lidSteam.root,c.tex)
  const embers=c.kit(k.root,x,0,.065)
  const coal=charcoal(c,embers,rng,.136,.081,41,.129)
  for(let i=0;i<5;i++){
    const u=(i-2)*.045,l=.088+.032*rng()
    const tilt=.021+.141*rng()
    embers.beam([u*.35,.133,-.098],[u,.143,l],.0152+rng()*.003,soot,9,.015)
    embers.cyl(u,.142,l,.0146,.014,ash,PI/2,tilt,0,11)
  }
  embers.finish()
  const flame=volume(noise3D())
  embers.root.add(flame)
  flame.name='bellows flame'
  const box=c.kit(k.root,-.31,.168,-.108)
  box.box(0,0,0,.251,.191,.361,m.timber,0,0,0,.006)
  for(const d of [-1,1]){
    box.box(0,0,d*.171,.265,.201,.027,iron,0,0,0,.004)
    box.box(0,.002,d*.188,.249,.18,.019,ash,0,0,0,.002)
    for(const b of [-1,1])for(const a of [-1,1])
      box.cyl(a*.102,b*.067,d*.197,.009,.006,iron,PI/2,0,0,16)
    box.box(.111*d,0,0,.018,.2,.373,iron)
  }
  box.cyl(0,0,.205,.038,.026,iron,PI/2,0,0,24)
  box.cyl(0,0,.221,.024,.012,brass,PI/2,0,0,21)
  box.pipe([[.138,0,.075],[.231,-.024,.049],[.269,-.027,.119],[.324,-.027,.145],
    [.371,-.027,.135],[.385,-.027,.071]],.0214,iron,39)
  const handle=c.kit(box.root)
  handle.root.name='bellows piston'
  handle.cyl(0,0,-.224,.013,.441,m.timber,PI/2)
  handle.cyl(0,0,0,.025,.216,m.oak,0,0,PI/2,26)
  for(const j of [-1,1])handle.cyl(j*.099,0,0,.026,.015,brass,0,0,PI/2,22)
  const palm=workHand(c,handle.root,-1,true)
  palm.r.position.set(-.036,.034,.114)
  const arm=quiltedSleeve(box.root,.091,c)
  const a=new T.Vector3(),elbow=new T.Vector3(-.294,.037,.965)
  handle.finish();box.finish()
  const root=k.finish()
  let prior=0,last=-1,thrust=0,out=false
  const reset=()=>{last=-1;prior=thrust=0;out=false}
  return {root,reset,update(t,progress,strokes,cam){
    const offset=.264+.197*sin(progress*PI)
    const dt=last<0?.016:clamp(t-last,.001,.107),speed=last<0?0:(offset-prior)/dt
    thrust=draft(thrust,speed,dt)
    if(last>=0){
      if(!out&&offset>.296&&speed>.061){
        out=true;h.effect('pullAir',{x:table.x-.31,z:table.z-.061+offset,gain:.817})
      }else if(out&&offset<.454&&speed<-.049){
        out=false;h.effect('pushAir',{x:table.x-.31,z:table.z-.061+offset,gain:.93})
      }
    }
    handle.root.position.z=offset
    prior=offset;last=t
    a.set(-.036,.033,offset+.17)
    arm(a,elbow)
    const f=.903+.071*sin(12.21*t)+.06*cos(22.013*t)
    const burn=clamp(.189+.104*strokes+.54*thrust)
    heat.value=burn*f
    coal(t,burn)
    flame.scale.set(.221+.114*burn,(.085+.193*burn)*f,.206)
    flame.position.set(.015*thrust,.12+.5*flame.scale.y,-.014)
    flame.worldToLocal(flame.material.uniforms.eye.value.copy(cam.position))
    flame.material.uniforms.t.value=t*1.186
    cover.root.position.y=.454+burn*.0013*sin(t*29)
    vapor(t,.294+.646*burn)
  }}
}

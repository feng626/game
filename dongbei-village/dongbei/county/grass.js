import * as T from 'three'
import {wingDepth} from '../../snow/snowfield.js'
import {clamp} from '../../snow/ice.js'
const {min,max,abs,hypot,floor,cos,sin}=Math
const cell=(i,j)=>i*512+j

// The stalks share their original draw calls. One signed byte per axis
// stores the permanent bend at the roots, plus an unsigned height in cm.
// Close stems part around the eye without stretching across the view.
export function grassland(mat){
  const grid=new Map(),altered=new Set(),dirty=new Set()
  const clock={value:0},breeze={value:1}
  let count=0,next=0
  mat.onBeforeCompile=shader=>{
    Object.assign(shader.uniforms,{fieldClock:clock,breeze})
    shader.vertexShader='attribute vec3 stemBend; uniform float fieldClock,breeze;\n'+
      shader.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
        float h=stemBend.x*.02;
        vec2 away=position.xz-cameraPosition.xz;
        float r=length(away);
        float brush=1.-smoothstep(.21,1.151,r);
        vec2 push=stemBend.yz*(1./127.);
        float bent=length(push);
        vec2 shift=away/max(.031,r);
        if(r<.031)shift=vec2(.95,-.311);
        push=mix(push,shift*.991,brush*(1.-bent));
        float sway=.037*sin(fieldClock*2.03+dot(position.xz,vec2(.55,.41)))
                 +.019*sin(fieldClock*3.49-position.z*1.48);
        push+=vec2(1.,-.52)*sway*breeze*(1.-bent)*(1.-brush);
        float dh=1.-sqrt(max(.004,1.-dot(push,push)));
        transformed+=vec3(push.x,-dh,push.y)*h;`)
  }
  mat.customProgramCacheKey=()=> 'bendingWinterStems'
  function track(geo,plants){
    const pos=geo.attributes.position
    const bend=new T.Int8BufferAttribute(new Int8Array(pos.count*3),3)
    bend.setUsage(T.DynamicDrawUsage)
    geo.setAttribute('stemBend',bend)
    for(let j=0;j<plants.length;j++){
      const a=plants[j]
      a.end=plants[j+1]?.first??pos.count
      a.attr=bend;a.tip=0;a.strength=0
      for(let k=a.first;k<a.end;k++){
        const h=max(0,pos.getY(k)-a.y)
        bend.setX(k,min(126,Math.round(h*50)))
        a.tip=max(a.tip,h)
      }
      const id=cell(floor(a.x/3),floor(a.z/3))
      let items=grid.get(id)
      if(!items)grid.set(id,items=[])
      items.push(a);count++
    }
    geo.computeBoundingSphere()
    geo.boundingSphere.radius+=2.21
  }
  function around(x,z,r,fn){
    for(let i=floor((x-r)/3);i<=floor((x+r)/3);i++)for(let j=floor((z-r)/3);j<=floor((z+r)/3);j++){
      const plants=grid.get(cell(i,j))
      if(!plants)continue
      for(const a of plants){
        const dx=a.x-x,dz=a.z-z
        if(dx*dx+dz*dz<r*r)fn(a,dx,dz)
      }
    }
  }
  function write(a,u,v){
    const b=a.attr
    for(let i=a.first;i<a.end;i++){b.setY(i,u);b.setZ(i,v)}
    b.addUpdateRange(a.first*3,(a.end-a.first)*3)
    dirty.add(b)
  }
  function fold(a,u,v,f){
    f=min(.997,f)
    if(f<a.strength+.01)return
    a.strength=f;altered.add(a)
    if(abs(u)+abs(v)<.001){u=cos(a.x*5);v=sin(a.x*5)}
    const s=127*f/hypot(u,v)
    write(a,Math.round(u*s),Math.round(v*s))
  }
  function plough(t,time){
    if(time<next||abs(t.speed)<.17&&abs(t.yawRate)<.09)return
    next=time+.048
    const {x,z,sin:u,cos:v}=t,dir=t.speed>=0?1:-1
    around(x,z,5.72,(a,dx,dz)=>{
      const side=v*dx+u*dz,run=u*dx-v*dz
      const edge=Math.abs(side)
      const tread=abs(edge-1.13)<.446&&abs(run)<1.91
      const blade=t.lift*.75<a.tip-.119&&edge<t.width*.5+.16&&abs(run-wingDepth(side,t.mode))<.56
      if(!tread&&!blade)return
      const lateral=blade?clamp(side,-1,1)*.41:0
      fold(a,u*dir+v*lateral,-v*dir+u*lateral,tread?.996:.943)
    })
  }
  function strike(ray,length,heavy){
    const {x,y,z,u,v,w}=ray
    around(x,z,length+.42,(a,dx,dz)=>{
      const t=clamp((u*dx+w*dz)/max(.001,u*u+w*w),0,length)
      const h=y+t*v-a.y
      if(h<-.07||h>a.tip+.094||hypot(dx-t*u,dz-t*w)>(heavy?.45:.344))return
      fold(a,u,w,heavy?.986:.858)
    })
  }
  function event(e){
    if(e.type==='step'||e.type==='marketStep'||e.type==='pawStep'){
      if(!Number.isFinite(e.x)||!Number.isFinite(e.y)||!Number.isFinite(e.z))return
      const paw=e.type==='pawStep',plant=e.weight===1.6
      const d=e.heading??0,u=sin(d),v=(e.type==='marketStep'?1:-1)*cos(d)
      const along=plant?.347:paw?.167:.281,side=plant?.251:paw?.118:.164
      around(e.x,e.z,along,(a,x,z)=>{
        if(e.y<a.y-.11||e.y>a.y+a.tip+.037)return
        const b=x*v-z*u,r=(b/side)**2+((x*u+z*v)/along)**2
        if(r<1)fold(a,u+.441*v*b/side,v-.441*u*b/side,(paw?.62:.871+.066*(e.weight??1))*(1-.316*r))
      })
    }else if(e.type==='crash'&&e.tree){
      const t=e.tree,u=sin(t.dir),w=-cos(t.dir)
      around(t.x,t.z,t.h,(a,dx,dz)=>{
        const d=u*dx+w*dz
        if(d>0&&d<t.h*.914&&abs(w*dx-u*dz)<.29+t.radius+.056*d)fold(a,u,w,.992)
      })
    }else if(e.type==='shock'){
      around(e.x,e.z,4.76,(a,dx,dz)=>{
        const d=hypot(dx,dz,max(0,abs(e.y-a.y)-a.tip))
        fold(a,dx,dz,(4.76-d)*.442)
      })
    }else if(e.type==='snow'&&e.volume>.005){
      around(e.x,e.z,e.blower?1.2:.76,(a,x,z)=>fold(a,x,z,e.blower?.741:.941))
    }else if(e.type==='landSnow'&&e.volume>.02){
      const bend=(a,x,z)=>fold(a,x,z,.966)
      if(e.track?.length){
        for(const p of e.track)around(p.x,p.z,.352,bend)
      }else around(e.x,e.z,min(.69,e.volume+.257),bend)
    }
  }
  function reset(){
    for(const a of altered){a.strength=0;write(a,0,0)}
    altered.clear();next=0
  }
  function update(time,motion=true){
    clock.value=time;breeze.value=Number(motion)
    for(const b of dirty)b.needsUpdate=true
    dirty.clear()
  }
  return {track,plough,strike,event,reset,update,get changed(){return altered.size},get count(){return count}}
}

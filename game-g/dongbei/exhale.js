import * as T from 'three'
import {clamp} from '../snow/ice.js'

// A puff is emitted from the animated mouth and then stays in world space.
// Turning the head or walking past the player must not drag the mist along.
export function breathClouds(scene,tex,g){
  const max=36,geo=new T.PlaneGeometry(1,1)
  const phase=new T.InstancedBufferAttribute(new Float32Array(3*max),3)
  geo.setAttribute('phase',phase)
  const mat=new T.ShaderMaterial({transparent:true,depthWrite:false,
    uniforms:{grain:{value:tex.height}},
    vertexShader:`
      attribute vec3 phase;
      varying vec3 clock;
      varying vec2 st;
      void main(){
        clock=phase;st=uv;
        vec4 c=viewMatrix*instanceMatrix*vec4(0.,0.,0.,1.);
        float width=.066+.31*clock.x;
        c.xy+=position.xy*vec2(width,width*.86);
        gl_Position=projectionMatrix*c;
      }`,
    fragmentShader:`
      varying vec3 clock;
      varying vec2 st;
      uniform sampler2D grain;
      void main(){
        float edge=1.-smoothstep(.03,.45,length(st-.5));
        if(edge<=.001) discard;
        vec2 p=st*.45+vec2(.245*clock.x+clock.y,-.32*clock.x);
        float swirl=texture2D(grain,p*.673).r;
        float a=texture2D(grain,p*.982+swirl*.217).r;
        float strength=clock.z*edge*smoothstep(.28,.773,swirl*.33+a*.67);
        gl_FragColor=vec4(.85,.909,.955,strength);
        #include <tonemapping_fragment>
        #include <colorspace_fragment>
      }`})
  const group=new T.InstancedMesh(geo,mat,max)
  group.frustumCulled=false;group.visible=false;group.renderOrder=5
  group.userData.visualOnly=true;group.name='呼气'
  scene.add(group)
  const clouds=Array.from({length:max},()=>({time:-10,p:new T.Vector3(),v:new T.Vector3()}))
  const frame=new T.Matrix4(),position=new T.Vector3()
  let cursor=0
  const next=new WeakMap()
  return function update(t,camera,indoors,low){
    if(indoors){
      if(group.visible)for(const w of clouds)w.time=-10
      group.visible=false
      return
    }
    const crowd=g.marketCrowd
    for(let i=0;i<g.residents.length+(crowd?.length||0);i++){
      const actor=g.residents[i]??crowd[i-g.residents.length]
      if(!actor.visible||!actor.performanceRig)continue
      const rig=actor.performanceRig,d=actor.position.distanceTo(camera.position)
      if(d>(low?6.6:11)||t<(next.get(actor)||0))continue
      const seed=actor.role||0,talk=rig.voice||0
      if(talk<.154&&Math.cos((1.521+seed*.074)*t+seed*2.44)<.45)continue
      next.set(actor,t+.185+.047*Math.cos(t*7.346))
      const w=clouds[cursor++%max]
      w.time=t;w.seed=seed+.174*cursor;w.loud=.965+.477*talk
      const head=rig.head
      head.localToWorld(w.p.set(0,-.047,.121))
      w.v.set(0,-.158,1).transformDirection(head.matrixWorld)
      w.v.multiplyScalar(.312+.11*talk)
    }
    let count=0
    for(const w of clouds){
      const a=(t-w.time)/.984
      if(a<0||a>=1)continue
      position.copy(w.p).addScaledVector(w.v,a*(1.48-.75*a))
      position.y+=.162*a*a
      position.x-=.083*a*a+.024*a*Math.sin(w.seed*5.71)
      const d=position.distanceTo(camera.position)
      const opacity=.203*w.loud*Math.sin(Math.PI*Math.sqrt(a))*clamp((d-.21)*2.14)*clamp((11-d)*.25)
      if(opacity<.007)continue
      frame.makeTranslation(position.x,position.y,position.z)
      group.setMatrixAt(count,frame);phase.setXYZ(count,a,w.seed,opacity);count++
    }
    group.count=count;group.visible=count>0
    if(count){phase.needsUpdate=true;group.instanceMatrix.needsUpdate=true}
  }
}

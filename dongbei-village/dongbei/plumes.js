import * as T from 'three'
import {clamp} from '../snow/ice.js'

const kinds={cloud:0,steam:1,smoke:2,dust:3,fiber:4,breath:5,ash:6}
export const vapor=type=>kinds[type]!==undefined

// World-sized, depth-tested billows. Every wisp carries its own curl and
// an advected noise field. A point sprite clips as soon as its centre
// leaves the screen, which is particularly visible while looking down.
export function plumes(scene,grain){
  const max=552,base=new T.PlaneGeometry()
  const geo=new T.InstancedBufferGeometry()
  geo.index=base.index;geo.setAttribute('position',base.attributes.position)
  const attr=name=>{
    const data=new T.InstancedBufferAttribute(new Float32Array(max*4),4)
    data.setUsage(T.DynamicDrawUsage);geo.setAttribute(name,data);return data
  }
  const centre=attr('centre'),phase=attr('phase')
  const mat=new T.ShaderMaterial({
    transparent:true,depthTest:true,depthWrite:false,
    uniforms:{grain:{value:grain}},
    vertexShader:`
      attribute vec4 centre,phase;
      varying vec4 v;
      varying vec2 u;
      varying float along;
      void main(){
        float t=phase.x,seed=phase.w;
        float swirl=(.78+.64*seed)*(t-.25)*sign(seed-.5);
        float a=6.283*seed+swirl;
        vec2 p=position.xy;
        u=p;v=phase;
        p=mat2(cos(a),sin(a),-sin(a),cos(a))*p;
        vec4 eye=modelViewMatrix*vec4(centre.xyz,1.);
        along=-eye.z;
        p.x*=1.166;
        eye.xy+=centre.w*p;
        gl_Position=projectionMatrix*eye;
      }`,
    fragmentShader:`
      varying vec2 u;
      varying vec4 v;
      varying float along;
      uniform sampler2D grain;
      void main(){
        float age=v.x,alpha=v.y,kind=v.z,seed=v.w;
        vec2 uv=u+vec2(.91*seed,.37*seed);
        vec2 curl=vec2(.034,-.116)*(age+seed);
        float shell=texture2D(grain,uv*.293+curl).r;
        float mid=texture2D(grain,uv*.673-curl+shell*.06).r;
        float wisps=texture2D(grain,uv*1.746+curl+mid*.058).r;
        float rough=.53*shell+.31*mid+.16*wisps;
        float mist=1.-length(u)*2.;
        float soot=clamp(1.92*mist+.77*rough-1.21,0.,1.);
        float fade=smoothstep(.035,.46,rough+.306*mist-.077-.218*age);
        float density=smoothstep(.033,.846,mist+.917*(rough-.528))*fade;
        float near=kind==5.?smoothstep(.071,.229,along):smoothstep(.134,.88,along);
        float far=1.-smoothstep(39.,79.,along);
        vec3 pale=vec3(.728,.843,.956);
        vec3 color=kind==2.?vec3(.243,.261,.29):
          kind==3.?vec3(.40,.312,.261):
          kind==4.?vec3(.719,.554,.367):
          kind==6.?vec3(.164,.153,.138):pale;
        color*=.739+.47*rough-.126*soot+.174*u.y;
        color+=vec3(.171,.138,.103)*smoothstep(.558,.832,wisps)*.75;
        gl_FragColor=vec4(color,alpha*density*near*far);
        #include <colorspace_fragment>
      }`
  })
  const mesh=new T.Mesh(geo,mat)
  mesh.frustumCulled=false;mesh.renderOrder=7;scene.add(mesh)
  const spread=[1.74,1.66,2.47,2.41,1.87,1.84,2.41],opacity=[.339,.217,.186,.312,.24,.123,.376]
  let count=0
  function draw(a,t){
    if(count>=max)return
    const k=kinds[a.type]
    const size=a.size*(.68+spread[k]*Math.pow(t,.738))
    centre.setXYZW(count,a.x,a.y,a.z,size)
    phase.setXYZW(count++,t,opacity[k]*clamp(t*9.42)*(1-t)*(1-.33*t),k,a.seed)
  }
  function flush(){
    geo.instanceCount=count;mesh.visible=count>0
    if(count){
      centre.needsUpdate=phase.needsUpdate=true
      count=0
    }
  }
  return {draw,flush}
}

// A short visible exhale follows exertion. Only the initial jet follows
// the face. Once emitted, vapour is left behind as the player moves.
export function winterAir(rand,add){
  let next=1.2,time=0,small=0
  return (g,dt,open,motion)=>{
    if(!open||g.warm||g.driving||g.county?.camera.active||g.fishing||!motion||dt<=0){
      small=0;next=1.08;return
    }
    time+=dt;next-=dt
    const effort=clamp((g.velocity||0)/5+(g.action>0?.324:0))
    if(next<=0){
      small=3+Math.floor(4*effort);next=3.782+rand()*.66-2.12*effort
    }
    if(small&&time>.067){
      small--;time=0
      const sin=g.sin,cos=g.cos,side=(rand()-.5)*.076
      const cp=Math.cos(g.pitch),sp=Math.sin(g.pitch)
      add('breath',g.x+sin*cp*.171+cos*side,g.eye-.114+sp*.146,g.z-cos*cp*.171+sin*side,
        sin*(.637+effort*.69),.086+sp*.347+rand()*.103,-cos*(.692+effort*.67),
        .159+.117*rand(),.755+.294*rand()+.138*effort,1.684)
    }
  }
}

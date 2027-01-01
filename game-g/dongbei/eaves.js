import * as T from 'three'
import {random,clamp} from '../snow/ice.js'
import {farmsteads} from './liaoning.js'
const V=(...args)=>new T.Vector3(...args)

const positions=[-5.163,-3.876,-2.58,-.708,.688,2.52,3.863,5.19]
const perSide=positions.length
export const perRoof=perSide*2
export const maxBunches=perRoof*(1+farmsteads.length)
export function validEaves(rows){
  return Array.isArray(rows)&&rows.length<=maxBunches&&new Set(rows).size===rows.length&&rows.every(i=>Number.isInteger(i)&&i>=0&&i<maxBunches)
}
const axis=V(0,1,0),temp=V(),mat=new T.Matrix4(),scale=V(),quat=new T.Quaternion()

function icicle(){
  // Local +Y is the frozen lip, -Y is the tip. Use the same triangles for
  // rendering and picking so a swing between two icicles travels through.
  const geo=new T.CylinderGeometry(1,.041,1,9,13)
  const p=geo.attributes.position
  for(let i=0;i<p.count;i++){
    const x=p.getX(i),z=p.getZ(i),t=.5-p.getY(i)
    const w=(.88+.133*Math.cos(t*1.72))*(1+.052*Math.sin(35*t+4*x)+.049*Math.sin(4.66*z-3*x))
    p.setXYZ(i,w*x+.108*Math.sin(t*7.94),-t,w*z+.074*Math.cos(t*9.6))
  }
  geo.computeVertexNormals();geo.computeBoundingSphere()
  return geo
}
function glass(tex){
  const m=new T.MeshStandardMaterial({color:0xcfdfeb,metalness:.36,roughness:.149,envMapIntensity:1.19,
    normalMap:tex.wear,normalScale:new T.Vector2(.056,.039)})
  m.onBeforeCompile=s=>{
    s.uniforms.specks={value:tex.height}
    s.vertexShader='varying vec3 ice;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nice = position;')
    s.fragmentShader='varying vec3 ice;uniform sampler2D specks;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        float dust=texture2D(specks,vec2(ice.x*.85+ice.z*.55,ice.y*1.52)).r;
        float stria=texture2D(specks,ice.xz*1.088+ice.y*.059).g;
        float lace=smoothstep(.366,.72,.52*dust+.48*stria+.033*cos(ice.y*76.1+ice.z*4.));
        diffuseColor.rgb*=mix(vec3(.379,.554,.743),vec3(.965,1.,1.),lace);
        diffuseColor.rgb+=vec3(.069,.09,.088)*pow(abs(ice.y),3.);`)
      .replace('#include <opaque_fragment>',`
        float rim=1.-abs(dot(normal,normalize(vViewPosition)));
        outgoingLight+=vec3(.583,.721,.926)*pow(rim,2.)*(.5+lace*.69)*max(.013,dot(outgoingLight,vec3(.26,.52,.22)));
        #include <opaque_fragment>`)
  }
  return m
}
export function roofIce(scene,homes,g,tex){
  const geom=icicle(),material=glass(tex),shapes=[],clusters=[]
  for(const [id,h] of homes.entries()){
    const r=random(9337+id*429)
    const angle=h.rotation.y,sin=Math.sin(angle),cos=Math.cos(angle)
    const place=(dx,y,dz)=>V(h.position.x+dx*cos+dz*sin,h.position.y+y,h.position.z+dz*cos-dx*sin)
    for(const side of [1,-1])for(const [j,centre] of positions.entries()){
      const offset=centre+(id?(.5-r())*.211:0)
      const z=side*(4.195+r()*.057)
      const o={id:clusters.length,house:id,side,root:h,centre:place(offset,3.91,z),parts:[],dx:sin*side,dz:cos*side}
      clusters.push(o)
      const span=.768+r()*.269
      const count=id?6:11
      for(let k=0;k<count;k++){
        const w=k?Math.ceil(k/2)*(k%2?1:-1):0
        const x=offset+w*(id?.102:.084)+(k?(r()-.5)*.022:0)
        const radius=k?.023+r()*.041:.079+r()*.021
        const length=span*(k?.165+(.417+.317/(1+Math.abs(w)))*r():1)
        const tip=place(x,3.92+r()*.023,z+r()*.074-.023)
        quat.setFromEuler(new T.Euler(.059*(r()-.5),r()*3,.116*(r()-.5)))
        const matrix=mat.compose(tip,quat,scale.set(radius,length,radius)).clone()
        o.parts.push({c:o,index:shapes.length,matrix,tip,length,radius,rotation:quat.clone()})
        shapes.push(o.parts.at(-1))
      }
    }
  }
  // A whole roof used to reach the GPU even when it was behind the
  // camera. Keep full precision at the lip of the eaves and when aiming.
  const frustum=new T.Frustum(),clip=new T.Matrix4(),box=new T.Box3()
  geom.computeBoundingBox()
  for(const o of clusters){
    o.bounds=new T.Box3()
    for(const shard of o.parts)o.bounds.union(box.copy(geom.boundingBox).applyMatrix4(shard.matrix))
    o.bounds.expandByScalar(.012)
  }
  const stand=new T.InstancedMesh(geom,material,shapes.length)
  stand.name='Farmhouse icicles'
  stand.castShadow=false;stand.receiveShadow=true;stand.frustumCulled=false
  stand.instanceMatrix.setUsage(T.DynamicDrawUsage)
  const flying=new T.InstancedMesh(geom,material,166)
  flying.frustumCulled=false;flying.receiveShadow=true;flying.count=0
  flying.instanceMatrix.setUsage(T.DynamicDrawUsage)
  scene.add(stand,flying)
  const pilot=new T.Mesh(geom,material),ray=new T.Raycaster(),hits=[],normal=new T.Matrix3()
  const pieces=[],rng=random(21994),shown=[]
  let lastSize=-1
  const detached=new Set()
  const missing=id=>g.eaveHits.has(id)||detached.has(id)
  function unseat(b,simulate=true){
    for(const q of clusters){
      if(q.root!==b.zone.root||missing(q.id))continue
      const p=q.centre,x=p.x-q.dx*.16,z=p.z-q.dz*.16
      if(b.intersects(x-.23,p.y-.28,z-.23,x+.23,p.y+.29,z+.23))continue
      const i=b.lookup(x,p.y,z)
      if(!i)continue
      let damaged=false
      for(let a=-3;a<=3;a++)for(let v=-3;v<=3;v++)for(let j=-3;j<=3;j++){
        const t=b.lookup(x+.1*a,p.y+.1*j,z+.1*v)
        if(b.initial[t]&&!b.data[t])damaged=true
      }
      if(!damaged)continue
      if(simulate)release(q,{},.023+rng()*.107,true)
      detached.add(q.id);lastSize=-1
    }
  }
  function resetDebris(){
    detached.clear();lastSize=-1;pieces.length=0
  }
  function cast(r,limit){
    if(r.v<.128||g.inHouse||g.driving||g.fishing)return
    ray.ray.origin.set(r.x,r.y,r.z);ray.ray.direction.set(r.u,r.v,r.w)
    ray.far=limit
    let p
    for(const bunch of clusters){
      if(missing(bunch.id)||Math.abs(r.x-bunch.centre.x)>limit+.69||Math.abs(r.z-bunch.centre.z)>limit+.69)continue
      for(const shard of bunch.parts){
        pilot.matrixWorld.copy(shard.matrix)
        hits.length=0;pilot.raycast(ray,hits)
        for(const hit of hits){
          if(hit.distance>=ray.far)continue
          const {x,y,z}=hit.point
          const n=hit.face.normal.clone().applyNormalMatrix(normal.getNormalMatrix(shard.matrix))
          ray.far=hit.distance
          p={kind:'icicle',x,y,z,d:hit.distance,n:n.toArray(),id:bunch.id,shard:shard.index}
        }
      }
    }
    return p
  }
  function release(bunch,p,delay,loose=false){
    if(!loose)g.eaveHits.add(bunch.id)
    for(const part of bunch.parts){
      const struck=part.index===p.shard
      const lag=delay+(struck?0:.018+rng()*.089)
      const dir=Math.abs(bunch.dx)<.1?1:-1
      const segment=(start,end,primary)=>{
        const centre=V(0,-(start+end)/2,0).applyMatrix4(part.matrix)
        const v=V((rng()-.5)*1.67+bunch.dx*.67,rng()*.559-.321,(rng()-.5)*1.33+bunch.dz*.754)
        if(struck)v.addScaledVector(temp.set(g.sin,.26,-g.cos),p.heavy?1.36:.717)
        const spin=V((rng()-.5)*8.7+3.19*bunch.dz,dir*(rng()-.5)*3.09,(rng()-.5)*8.5-3.55*bunch.dx)
        pieces.push({part,centre,spin,v,rotation:part.rotation.clone(),length:part.length*(end-start),
          radius:part.radius*(1-start*.91),age:-lag,hit:primary,whole:start===0&&end===1})
      }
      if(struck){
        const f=clamp((part.tip.y-p.y)/part.length,.13,.88)
        segment(f,1,true);segment(0,f,false)
      }else segment(0,1,part===bunch.parts[0])
    }
    if(pieces.length>166)pieces.splice(0,pieces.length-166)
  }
  function cleared(){let n=0;for(let j=0;j<perSide;j++)if(g.eaveHits.has(j))n++;return n}
  function strike(p){
    const cluster=clusters[p.id]
    if(!cluster||missing(cluster.id))return
    g.auto=false;g.releaseAxe=true
    const n=g.eaveHits.size,before=cleared()
    release(cluster,p,0)
    if(p.heavy){
      // A heavier hit jars loose the neighbouring frozen seams on this
      // fascia. The break travels outwards, never through a roof corner.
      for(const j of [cluster.id-1,cluster.id+1]){
        if((j/perSide|0)!==(p.id/perSide|0)||j<0||missing(j))continue
        const other=clusters[j]
        if(!other||other.centre.distanceTo(cluster.centre)>1.52)continue
        release(other,p,.094+.022*rng())
      }
    }
    const ice=Math.floor(g.eaveHits.size/3)-Math.floor(n/3)
    g.winter.cores+=ice
    const home=before<perSide&&cleared()===perSide
    if(home)g.wallet+=18
    g.fire('tapSurface',{...p,kind:'frost',final:true,icicle:true})
    g.tip((home?'门前清干净了 · 工钱 +18 元':'冰溜子落下 '+(g.eaveHits.size-n)+' 挂')+
      (ice?' · 冰芯 +1':''))
    g.fire('save')
  }
  let cursor=0
  function linedUp(){
    return g.practice==='eaves'&&g.tool===1&&!g.driving&&!g.fishing&&!g.sled&&
      g.pitch>.128&&g.z>=3.95&&g.z<8.89&&Math.abs(g.x-14)<7.1
  }
  function next(){
    let group
    for(let i=0;i<perSide;i++){
      cursor=(cursor+1)%perSide
      if(!missing(cursor)){group=clusters[cursor];break}
    }
    if(!group)return
    const part=group.parts[0]
    const centre=temp.set(0,-.489,0).applyMatrix4(part.matrix)
    g.to({x:centre.x,z:centre.z+1.413,yaw:0,pitch:.804})
    g.yaw=Math.atan2(centre.x-g.x,g.z-centre.z)
    g.pitch=Math.atan2(centre.y-g.eye,Math.hypot(centre.x-g.x,centre.z-g.z))
    g.tool=1;g.swapped=0
  }
  function prompt(){
    if(linedUp()&&cleared()<perSide)return {id:'icicle',label:'对准下一挂'}
  }
  function goal(){
    if(!linedUp())return
    const n=cleared()
    return {name:n===perSide?'屋檐下敞亮了':'敲落冰溜子',detail:'门前 '+n+' / '+perSide+' 挂　冰芯 '+g.winter.cores,
      key:n===perSide?'Y 去劈柴　U 做爬犁　P 换场景':'左键敲一挂　R 震落相邻的冰　E 下一挂',progress:n/perSide}
  }
  const angles=new T.Euler()
  let lastDay=g.day
  function update(dt,view){
    if(g.day!==lastDay){lastDay=g.day;lastSize=-1;pieces.length=0}
    let changed=g.eaveHits.size!==lastSize
    for(const [i,h] of homes.entries()){
      const visible=h.visible&&Math.hypot(h.position.x-g.viewer.x,h.position.z-g.viewer.z)<48
      shown[i]=visible
    }
    if(view)frustum.setFromProjectionMatrix(clip.multiplyMatrices(view.projectionMatrix,view.matrixWorldInverse))
    for(const o of clusters){
      const inside=shown[o.house]&&(!view||frustum.intersectsBox(o.bounds))
      if(o.inFrame!==inside){o.inFrame=inside;changed=true}
    }
    if(changed){
      lastSize=g.eaveHits.size
      stand.count=0
      for(const o of clusters)if(o.inFrame&&!missing(o.id)){
        for(const t of o.parts)stand.setMatrixAt(stand.count++,t.matrix)
      }
      if(stand.count){
        stand.instanceMatrix.clearUpdateRanges()
        stand.instanceMatrix.addUpdateRange(0,stand.count*16)
        stand.instanceMatrix.needsUpdate=true
      }
    }
    flying.count=0
    for(let j=pieces.length-1;j>=0;j--){
      const f=pieces[j]
      f.age+=dt
      if(f.age<0){
        if(f.whole){flying.setMatrixAt(flying.count++,f.part.matrix);continue}
      }
      const step=clamp(f.age,0,dt)
      f.centre.addScaledVector(f.v,step)
      f.centre.y-=4.905*step*step;f.v.y-=9.81*step
      quat.setFromEuler(angles.set(f.spin.x*step,f.spin.y*step,f.spin.z*step))
      f.rotation.premultiply(quat).normalize()
      const q=temp.copy(axis).applyQuaternion(f.rotation).multiplyScalar(f.length*.5)
      const {x,y,z}=f.centre
      const floor=g.snow.height(x,z)
      if(y-Math.abs(q.y)<floor||f.age>1.67){
        if(f.hit&&f.age<1.67)g.fire('iceFall',{x,y:floor+.037,z,pan:clamp((x-g.x)*g.cos*.36+(z-g.z)*g.sin*.36,-.87,.87)})
        pieces.splice(j,1)
        continue
      }
      const model=mat.compose(q.add(f.centre),f.rotation,scale.set(f.radius,f.length,f.radius))
      flying.setMatrixAt(flying.count++,model)
    }
    if(flying.count)flying.instanceMatrix.needsUpdate=true
  }
  return {cast,strike,update,next,prompt,goal,clusters,stand,flying,resetDebris,unseat}
}

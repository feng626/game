import * as T from 'three'
import {debrisGeometry} from './hexi/debris.js'
import {K} from './hexi/grid.js'
import {clamp} from '../snow/ice.js'

const Y=new T.Vector3(0,1,0)
const dimensions={shard:[.682,1.69,.09],frazil:[.731,1.475,.63],grit:[.716,1.18,.69],dirt:[1,1.259,.87],wood:[.328,2.817,.216],rock:[.81,1.22,.767]}
const ground={shard:.337,frazil:.217,grit:.349,dirt:.193,wood:.269,rock:.24}
// A flake follows the grain down its length, then tears into a fork.
// Two separate lips keep a thin edge visible during a tumble.
function shaving(){
  const rim=[[-.92,-.68],[-.07,-.983],[.73,-.91],[.86,.36],[.55,1.11],
    [.26,.64],[.145,.853],[-.012,.324],[-.586,1.04],[-.754,.33]]
  const p=[],c=[]
  const put=(v,t)=>{
    const [x,y]=v
    const curl=.334*y*y+.21*x*y-.16*x*x
    const shade=(t>0?.85+.24*x:.742-.085*y)*(.943-.15*Math.sin(x*15+y*.573))
    p.push(x,y,curl+t*(.332-.228*y))
    c.push(shade*1.14,shade*1.046,shade*.926)
  }
  for(let i=0;i<rim.length;i++){
    const a=rim[i],b=rim[(i+1)%rim.length],o=[-.08,-.498]
    put(o,1);put(a,1);put(b,1)
    put(o,-1);put(b,-1);put(a,-1)
    put(a,1);put(a,-1);put(b,1)
    put(b,1);put(a,-1);put(b,-1)
  }
  const g=new T.BufferGeometry()
  g.setAttribute('position',new T.Float32BufferAttribute(p,3))
  g.setAttribute('color',new T.Float32BufferAttribute(c,3))
  g.computeVertexNormals()
  return g
}
export function chips(scene){
  const wood=new T.MeshStandardMaterial({roughness:.841,flatShading:true})
  const ice=new T.MeshStandardMaterial({roughness:.191,metalness:.183,envMapIntensity:1.39,flatShading:true})
  const glass=new T.MeshStandardMaterial({roughness:.102,metalness:.341,transparent:true,opacity:.644,envMapIntensity:2.064,flatShading:true})
  const hot=new T.MeshBasicMaterial({transparent:true,blending:T.AdditiveBlending,depthWrite:false})
  const o=new T.Object3D(),color=new T.Color(),axis=new T.Vector3()
  const pools={}
  function batch(name,id,mat,capacity){
    let geo
    if(name==='wood')geo=shaving()
    else if(id){
      const size=new T.Vector3(.32,.45,.23)
      geo=debrisGeometry({id,i:31,j:5,l:3,w:2,d:1},size,true).geo
      geo.scale(2/size.x,2/size.y,2/size.z)
    }else geo=new T.OctahedronGeometry(1)
    const mesh=new T.InstancedMesh(geo,mat,capacity)
    mesh.frustumCulled=false;mesh.receiveShadow=true
    mesh.setColorAt(0,color)
    mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
    mesh.visible=false;scene.add(mesh)
    pools[name]={mesh,count:0,capacity}
  }
  batch('shard',K.glass,glass,142)
  batch('frazil',K.ice,ice,163)
  batch('grit',K.black,wood,121)
  batch('rock',K.rock,wood,196)
  batch('dirt',K.brick,wood,276)
  batch('wood',K.post,new T.MeshStandardMaterial({roughness:.813,flatShading:true,vertexColors:true}),423)
  batch('spark',0,hot,210)

  // Decorative chips sleep on the actual snow surface. Full-sized pieces
  // remain Rapier bodies, including all the structural and carried parts.
  function tick(g,a,t,dt){
    const {type,seed}=a,b=pools[type]
    if(!b)return false
    if(b.count>=b.capacity)return true
    const spark=type==='spark',glass=type==='shard',blue=type==='frazil',wood=type==='wood'
    const end=clamp((1-t)*7)
    let radius=a.size*end
    if(spark){
      const speed=axis.set(a.vx,a.vy,a.vz).length()
      const stylus=clamp(.6+speed*.163,.69,1.4)
      radius*=.52*stylus
      o.quaternion.setFromUnitVectors(Y,axis.normalize())
      o.scale.set(radius*.389,radius+speed*.01012*end,radius*.389)
      color.setRGB(5.3,1.242+.86*(1-t),.142+.48*(1-t)).multiplyScalar((1-t*t)*(.58+.42*seed))
    }else{
      const sizes=dimensions[type]
      const h=g.snow.height(a.x,a.z)+sizes[2]*radius*.52
      const inSnow=h>g.snow.height(a.x,a.z,0)+.086
      if(a.rest){
        if(a.y>h+.029)a.rest=false
        else a.y=h
      }
      if(a.vy<=0&&h>=a.y){
        a.y=h
        const speed=-a.vy,bounce=ground[type]*(inSnow?.26:1)*(.846+.39*seed)
        if(!a.rest&&speed*bounce>.249&&a.bounces<2){
          const tangent=inSnow?.16:glass?.761:.527
          a.vy=speed*bounce;a.vx*=tangent;a.vz*=tangent
          a.bounces++
        }else{
          a.rest=true;a.vx=a.vy=a.vz=0
        }
      }
      const distance=Math.hypot(a.x-g.viewer.x,a.y-g.eye,a.z-g.viewer.z)
      radius*=clamp((distance-.132)/.367)
      const spin=(a.total-a.life)*(5.38+7.65*seed)
      if(a.rest)o.rotation.set(Math.PI*.5,0,seed*19.337,'YXZ')
      else o.rotation.set(spin,13*seed+spin*.54,1.24+spin*1.641)
      const thin=wood?.38+.685*seed:1
      const long=wood?1.18-.537*seed:1
      o.scale.set(radius*sizes[0]*(.782+.382*seed)*thin,radius*sizes[1]*long,radius*sizes[2])
      color.setHex(glass?0xc9eeff:blue?0x9fd3eb:wood?0xd39851:type==='grit'?0x80746a:type==='rock'?0x716a64:0xa86341)
      color.multiplyScalar(.49+seed*1.036)
      if(blue||glass)color.multiplyScalar(1+.55*Math.pow(Math.cos(spin),12)*(a.rest?0:1))
    }
    o.position.set(a.x,a.y,a.z);o.updateMatrix()
    b.mesh.setColorAt(b.count,color)
    b.mesh.setMatrixAt(b.count++,o.matrix)
    return true
  }
  function flush(){
    for(const b of Object.values(pools)){
      const {mesh,count}=b
      mesh.visible=count>0
      if(count){mesh.count=count;mesh.instanceColor.needsUpdate=mesh.instanceMatrix.needsUpdate=true}
      b.count=0
    }
  }
  return {tick,flush,meshes:Object.values(pools).map(q=>q.mesh)}
}

import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {shown} from './joinery.js'
const V=(...a)=>new T.Vector3(...a)

// Small contact shadows remain legible under the eaves even when the low
// winter sun is behind the house. They follow the snow or the stone slab.
export function contactShade(g,scene,book,space){
  const plane=new T.PlaneGeometry(1,1).rotateX(-Math.PI/2)
  const shade=new T.ShaderMaterial({transparent:true,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-1,
    vertexShader:`varying vec2 localPos; varying float weight;
      void main(){
        localPos=uv*2.-1.;
        weight=instanceColor.x;
        gl_Position=projectionMatrix*modelViewMatrix*instanceMatrix*vec4(position,1.);
      }`,
    fragmentShader:`varying vec2 localPos; varying float weight;
      void main(){
        float r2=dot(localPos,localPos);
        float blur=max(0.,1.-r2);
        gl_FragColor=vec4(.011,.017,.027,weight*blur*blur);
      }`})
  const mesh=new T.InstancedMesh(plane,shade,320)
  mesh.frustumCulled=false;mesh.renderOrder=1
  mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
  mesh.setColorAt(0,new T.Color(0,0,0))
  mesh.instanceColor.setUsage(T.DynamicDrawUsage)
  mesh.name='Soft contacts'
  scene.add(mesh)
  const up=V(0,1,0),normal=V(),scale=V(),pos=V(),size=V(),col=new T.Color()
  const q=new T.Quaternion(),yaw=new T.Quaternion(),matrix=new T.Matrix4()
  const box=new T.Box3(),temp=new T.Box3()
  const height=(x,z)=>Math.max(g.ground(x,z),g.snow.height(x,z))
  const fixed=[]
  for(const p of book.authored){
    if(p.slot==='trim'||p.slot==='cover'||p.desc.shape==='paper'||p.tag.mode!=='free')continue
    if(!['leg','vessel','billet','case','pellet'].includes(p.slot)&&!p.tag.shadow)continue
    fixed.push(p)
  }
  let count=0
  function contact(x,z,support,w,d,angle=0,strength=.41){
    if(count>=mesh.instanceMatrix.count)return
    const flat=typeof support==='number'
    const h=flat?support:height(x,z)
    const a=clamp(.32*Math.min(w,d),.035,.115)
    if(flat)q.identity()
    else{
      normal.set(height(x-a,z)-height(x+a,z),a*2,height(x,z-a)-height(x,z+a)).normalize()
      q.setFromUnitVectors(up,normal)
    }
    if(angle)q.multiply(yaw.setFromAxisAngle(up,angle))
    pos.set(x,h+(flat?.002:.0053),z)
    scale.set(w,1,d)
    mesh.setMatrixAt(count,matrix.compose(pos,q,scale))
    mesh.setColorAt(count++,col.setRGB(strength,0,0))
  }
  return ()=>{
    count=0
    const v=g.viewer
    if(g.marketCrowd)for(const b of g.marketCrowd)if(b.visible){
      const {x,z}=b.position
      contact(x,z,null,1.25,1.04,b.rotation.y,.416)
    }
    for(const p of fixed){
      if(p.removed||Math.abs(p.gridX-v.x)>12||Math.abs(p.gridZ-v.z)>12||!shown(p.mesh))continue
      if(!p.shadow){
        const {middle,size,rot}=book.shape(p)
        const foot=V(0,-size.y*.5,0).applyQuaternion(rot).add(middle)
        const w=size.x,d=size.z
        p.shadow={x:foot.x,z:foot.z,y:foot.y,w,d}
        if(p.slot==='billet'){
          const axis=V(0,1,0).applyQuaternion(rot)
          Object.assign(p.shadow,{x:middle.x,z:middle.z,y:middle.y-size.x/2,w:size.y,d:size.x,angle:-Math.atan2(axis.z,axis.x)})
        }
      }
      const s=p.shadow
      if(p.tag.shadow==null&&s.y>height(s.x,s.z)+.099)continue
      contact(s.x,s.z,p.tag.shadow,s.w*1.43+.107,s.d*1.43+.107,s.angle)
    }
    for(const o of space.running){
      if(o.fixed||o===space.held||o.radius<.057||Math.abs(o.root.position.x-v.x)>12||Math.abs(o.root.position.z-v.z)>12)continue
      box.makeEmpty()
      for(const p of o.nodes)if(p.co)box.union(temp.copy(p.geo.boundingBox).applyMatrix4(p.mesh.matrixWorld))
      box.getSize(size);box.getCenter(pos)
      const h=height(pos.x,pos.z)
      const strength=.414*clamp(1-(box.min.y-h)/(.128+Math.min(.26,size.y*.316)))
      if(strength<.025)continue
      const w=Math.min(size.x+.164,1.82),d=Math.min(size.z+.164,1.82)
      contact(pos.x,pos.z,undefined,w*1.29,d*1.29,0,strength)
    }
    mesh.count=count
    mesh.visible=count>0
    if(count){
      mesh.instanceMatrix.clearUpdateRanges();mesh.instanceMatrix.addUpdateRange(0,count*16)
      mesh.instanceColor.clearUpdateRanges();mesh.instanceColor.addUpdateRange(0,count*3)
      mesh.instanceMatrix.needsUpdate=mesh.instanceColor.needsUpdate=true
    }
  }
}

import {radiusAt,stemShape,lowerHeight,fallPose,taproot} from './sapwood.js'
import * as T from 'three'
import {mask as prepareNeedles} from './brushwood.js'
import {rememberCrown} from './windthrow.js'
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js'
import {V} from './environment.js'
import {random,clamp,noise} from '../snow/ice.js'
import {TAU} from '../snow/road.js'
const up=V(0,1,0)
// Below one pixel a thin branch alternates between black specks and gaps.
// Spread its silhouette over a narrow strip in the main view, weighting
// bark by coverage. The unmodified cylinders still cast the actual shadows.
function twigs(tex,screen){
  const material=new T.MeshStandardMaterial({vertexColors:true,roughness:.883})
  material.onBeforeCompile=s=>{
    s.uniforms.viewportHeight=screen
    s.uniforms.winterGrain={value:tex.height}
    s.vertexShader='uniform float viewportHeight;attribute float widthMetres;varying vec3 barkView;varying vec3 knot;\n'+s.vertexShader
      .replace('#include <project_vertex>',`#include <project_vertex>
        float metre=max(.0001,-2.*mvPosition.z/(viewportHeight*projectionMatrix[1][1]));
        float widthPx=widthMetres/metre;
        float broaden=max(0.,.683*metre-widthMetres);
        vec3 N=normalize(transformedNormal);
        mvPosition.xyz+=N*min(.066,broaden);
        gl_Position=projectionMatrix*mvPosition;
        float tip=smoothstep(.012,.72,widthPx);
        vec3 base=inverseTransformDirection(-mvPosition.xyz,viewMatrix);
        barkView=vec3(tip,inverseTransformDirection(N,viewMatrix).y,-base.y);
        knot=position;
      `)
    s.fragmentShader='uniform sampler2D winterGrain;varying vec3 barkView;varying vec3 knot;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`#include <color_fragment>
        vec2 q=vec2(knot.x-.48*knot.z,knot.y+.61*knot.z);
        float h=texture2D(winterGrain,q*.517).r;
        float snow=smoothstep(.456,.97,barkView.y+.832*(h-.46));
        diffuseColor.rgb=mix(diffuseColor.rgb*(.63+.68*h),vec3(.628,.713,.792),snow*.853);
      `)
      .replace('#include <opaque_fragment>',`
        vec3 air=mix(vec3(.181,.231,.304),vec3(.324,.529,.761),smoothstep(-.06,.145,barkView.z));
        outgoingLight=mix(air,outgoingLight,.114+.886*barkView.x);
        #include <opaque_fragment>`)
  }
  return material
}
function tree(c,leafMat,wood,rng,kind,far,middle=null,limbs=null){
  const group=new T.Group(),k=c.kit(group),leaves=[]
  // Share the near birch's exact fork positions and snowy branch tops.
  // Only the terminal sprays disappear in the intermediate silhouette.
  const boughs=middle&&c.kit(middle)
  const height=9.3
  const bark=kind?c.m.birch:c.m.bark
  // The ends are buried in the trunk or terminate in a twig.
  function twig(a,b,r,mat,n,end,tip=false){
    if(limbs&&mat!==0xffffff&&r>=.027)limbs.push({a,b,r,end})
    const axis=V().subVectors(b,a)
    const mesh=new T.CylinderGeometry(end,r,axis.length()+.012,n,1,true)
    const p=mesh.attributes.position,rad=new Float32Array(p.count)
    for(let j=0;j<p.count;j++)rad[j]=p.getY(j)>0?end:r
    mesh.setAttribute('widthMetres',new T.BufferAttribute(rad,1))
    k.add(mesh,mat,(a.x+b.x)*.5,(a.y+b.y)*.5,(a.z+b.z)*.5,new T.Quaternion().setFromUnitVectors(up,axis.normalize()))
    if(boughs&&!tip)boughs.use(mesh,mat)
  }
  const trunk=(a,b,r0,r1,n)=>{
    if(limbs&&a.y>0)limbs.push({a,b,r:r0,end:r1})
    const lower=!far&&kind&&a.y===0
    if((far||lower)&&a.y===0)a=V(0,-taproot,0)
    if(!far&&!kind&&a.y===0){
      a=V(0,lowerHeight,0);r0=radiusAt(kind,lowerHeight)
    }
    const dir=V().subVectors(b,a)
    const mid=V().addVectors(a,b).multiplyScalar(.5)
    const g=new T.CylinderGeometry(r1,r0,dir.length()+.018,n)
    const uv=g.attributes.uv
    for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*.83,uv.getY(i)*dir.length()*.52)
    // At close range a separate mesh supplies the scar and the stump.
    const layer=lower?boughs:k
    layer.add(g,bark,mid.x,mid.y,mid.z,new T.Quaternion().setFromUnitVectors(up,dir.normalize()))
    if(boughs&&!lower)boughs.use(g,bark)
  }
  if(!kind){
    trunk(V(0,0,0),V(0,height,0),.245,.018,far?7:13)
    const levels=far?8:13
    for(let l=0;l<levels;l++){
      const h=3.941+(l/levels)*5.057
      const len=2.58*Math.pow(1-l/levels,.79)+.29
      const n=far?4:8
      for(let j=0;j<n;j++){
        const a=j*TAU/n+l*2.4+rng()*.39
        const X=Math.sin(a),Z=Math.cos(a),u=len*(.82+rng()*.27)
        const y=h+rng()*.53,dip=l<3?-.31:.045+rng()*.31
        if(!far)twig(V(0,y,0),V(X*u*.78,y+dip-.127,Z*u*.78),.042,0x443626,4,.009)
        const g=new T.PlaneGeometry(1,1,far?1:3,far?2:3)
        const p=g.attributes.position
        for(let i=0;i<p.count;i++){
          const t=p.getX(i)+.5,v=p.getY(i),d=u*t,side=u*v*.73
          const Y=Math.max(3.41,y+t*dip+.081*t*t-.43*v*v*u-.21*Math.sin(t*Math.PI)+v*.18)
          p.setXYZ(i,X*d+Z*side,Y,Z*d-X*side)
        }
        g.computeVertexNormals();leaves.push(g)
        // A second, sloping spray fills the profile at eye level.
        if(!far&&j%2===0){
          const spray=g.clone(),pos=spray.attributes.position
          for(let z=0;z<pos.count;z++)pos.setY(z,Math.max(3.286,pos.getY(z)+(.58-spray.attributes.uv.getY(z))*u*.511))
          spray.computeVertexNormals();leaves.push(spray)
        }
      }
    }
    const m=new T.Mesh(mergeGeometries(leaves),leafMat)
    m.receiveShadow=true;m.castShadow=!far
    group.add(m)
  }else{
    const branch=(origin,axis,r,len,depth)=>{
      const end=origin.clone().addScaledVector(axis,len)
      if(r>.09)trunk(origin,end,r,r*.71,far?6:10)
      else twig(origin,end,r,0x413938,r>.029?4:3,r*.53,depth===0)
      if(depth<=0)return
      if(Math.abs(axis.y)<.82&&r>.025){
        twig(V(origin.x,origin.y+.83*r,origin.z),V(end.x,end.y+.8*r,end.z),r*.72,0xffffff,4,r*.29)
      }
      const n=depth>=3?4:3
      for(let j=0;j<n;j++){
        const point=origin.clone().lerp(end,(j+1)/n)
        const yaw=.7*j+rng()*TAU
        const offset=V(Math.cos(yaw)*.79,.116+rng()*.38,Math.sin(yaw)*.79)
        const heading=axis.clone().multiplyScalar(j===n-1?1.91:.71).add(offset).normalize()
        branch(point,heading,r*(j===n-1?.699:.457),len*(.64+rng()*.21),depth-1)
      }
    }
    branch(V(),V(0,1,0),.217,lowerHeight,far?3:5)
  }
  for(const kit of boughs?[k,boughs]:[k]){
    for(const m of kit.finish(!far).children)if(m.geometry.hasAttribute('widthMetres'))m.material=wood
  }
  return group
}
export function forest(scene,c,tex,g,endGrain,canvas){
  const screen={value:canvas.height},wood=twigs(tex,screen)
  const rng=random(555)
  const leaves=new T.MeshStandardMaterial({map:tex.fir,alphaTest:.48,side:T.DoubleSide,roughness:.81,color:0xe6f5f2,alphaToCoverage:true})
  if(leaves.map?.image&&typeof document!=='undefined')prepareNeedles(leaves)
  const models=[]
  for(let i=0;i<4;i++){
    const middle=i%2?new T.Group():null
    const limbs=[],near=tree(c,leaves,wood,rng,i%2,false,middle,limbs)
    models.push([near,tree(c,leaves,wood,rng,i%2,true),middle,limbs])
  }
  const nodes=[]
  const rind=[c.m.bark,c.m.birch].map(m=>{
    const mat=m.clone()
    mat.onBeforeCompile=m.onBeforeCompile
    mat.vertexColors=true
    return mat
  })
  const cutWood=c.std({map:tex.oak,color:0xffdc9f,emissive:0x311906,emissiveIntensity:.18,vertexColors:true,roughness:.775})
  // Pale torn fibres for the notch. The horizontal face of the stump
  // shares the actual growth-ring material of the log and chopping block.
  cutWood.onBeforeCompile=shader=>{
    shader.fragmentShader=shader.fragmentShader.replace('#include <map_fragment>',`
      #include <map_fragment>
      float grain = dot(diffuseColor.rgb,vec3(.28,.58,.14));
      diffuseColor.rgb = vec3(.92,.587,.288)*(.345+grain*.92);`)
  }
  const frustum=new T.Frustum(),vp=new T.Matrix4()
  const batches=[]
  function instances(model,id,shadows){
    const size=g.trees.reduce((n,t)=>n+Number(t.kind+2*(t.id%2)===id),0)
    const meshes=[]
    model.traverse(o=>{
      if(!o.isMesh)return
      const batch=new T.InstancedMesh(o.geometry,o.material,size)
      batch.instanceMatrix.setUsage(T.DynamicDrawUsage)
      batch.frustumCulled=false;batch.receiveShadow=true
      batch.matrixAutoUpdate=false;batch.count=0
      batch.castShadow=shadows
      meshes.push(batch);batches.push(batch);scene.add(batch)
    })
    return meshes
  }
  const distant=models.map(([,far],id)=>instances(far,id,false))
  const intermediate=models.map(([,,middle],id)=>middle&&instances(middle,id,true))
  for(const t of g.trees){
    const id=t.kind+2*(t.id%2)
    const root=new T.Group(),base=t.baseY
    root.position.set(t.x,base,t.z);root.rotation.y=rng()*TAU;root.scale.setScalar(t.h/9.3)
    rememberCrown(t,root.rotation.y,models[id][3],t.kind?null:leaves,models[id][0])
    const near=models[id][0].clone(),crown=new T.Group()
    const stem=new T.Mesh(stemShape(t),[rind[t.kind],cutWood,endGrain])
    // The visible scar and collision triangles share the same world azimuth.
    // Shake the boughs, leaving the bitten part of the trunk stationary.
    const cut=stem.clone()
    stem.userData.trunk=t.id;cut.userData.stump=t.id
    cut.rotation.y=stem.rotation.y=-root.rotation.y
    stem.receiveShadow=stem.castShadow=cut.receiveShadow=cut.castShadow=true
    crown.add(near,stem);root.add(cut,crown);scene.add(root)
    root.updateMatrix();root.matrixAutoUpdate=false
    const sphere=new T.Sphere(V(t.x,base+t.h*.5,t.z),t.h*.63)
    const axis=V(),rot=root.rotation.y
    cut.visible=false
    nodes.push({t,root,near:crown,leaves:near,cut,axis,rot,sphere,stem,batch:distant[id],middle:intermediate[id]})
  }
  return (player,low,view,full,wide=false)=>{
    screen.value=canvas.height
    frustum.setFromProjectionMatrix(vp.multiplyMatrices(view.projectionMatrix,view.matrixWorldInverse))
    for(const m of batches)m.count=0
    for(const {root,t,near,leaves,cut,axis,rot,stem,sphere,batch,middle} of nodes){
      const d=(t.x-player.x)**2+(t.z-player.z)**2
      if(g.driving&&d<650){
        const eye=view.position,dx=eye.x-player.x,dz=eye.z-player.z
        const fx=t.x-player.x,fz=t.z-player.z
        const u=clamp((dx*fx+dz*fz)/Math.max(.01,dx*dx+dz*dz))
        const underCrown=(fx-u*dx)**2+(fz-u*dz)**2<(t.h*.367+.78)**2
        if(underCrown&&u>.14&&eye.y<root.position.y+t.h*1.62){
          root.visible=false
          continue
        }
      }
      // The crane can be over thirty metres from the player. Select fine
      // twigs by their distance to the lens, keeping every falling tree.
      const lensDistance=wide?sphere.center.distanceToSquared(view.position):d
      const high=(wide?lensDistance<480:
        d<(low?484:full?1860:1024))||t.fall>0&&t.fall<1.8
      root.visible=high||t.down&&d<3600
      if(!root.visible){
        if(!t.down&&d<(low?7400:14200)&&frustum.intersectsSphere(sphere)){
          const level=wide&&middle&&lensDistance<2756?middle:batch
          for(const m of level)m.setMatrixAt(m.count++,root.matrix)
        }
        continue
      }
      near.visible=high&&t.fall<1.11
      // Uncut trees pushed over together share the first few upright
      // frames. Prepare their split profiles before a gap is visible,
      // keeping the intact stem while the angle is still below 0.2°.
      const opening=t.down&&!t.hp&&t.fall<.014+.019*(t.id%7)
      cut.visible=t.down&&!opening&&!t.cleared
      if(opening){
        near.rotation.set(0,0,0);near.position.set(0,0,0)
        leaves.rotation.x=0
        stem.geometry=stemShape(t)
      }else if(t.down){
        const a=t.dir+rot
        axis.set(Math.cos(a),0,Math.sin(a))
        const {height,angle,drop}=fallPose(t)
        near.quaternion.setFromAxisAngle(axis,-angle)
        near.position.set(-Math.sin(a)*Math.sin(angle)*height,height*(1-Math.cos(angle))-drop,Math.cos(a)*Math.sin(angle)*height)
        if(cut.visible)cut.geometry=stemShape(t,'stump')
        if(near.visible)stem.geometry=stemShape(t,'crown')
      }else if(high){
        near.position.set(0,0,0);near.rotation.set(0,0,0)
        leaves.rotation.x=t.shake*.029*Math.sin(t.shake*39)
        stem.geometry=stemShape(t)
      }
    }
    for(const m of batches){
      m.visible=!!m.count
      if(!m.count)continue
      m.instanceMatrix.clearUpdateRanges()
      m.instanceMatrix.addUpdateRange(0,m.count*16)
      m.instanceMatrix.needsUpdate=true
    }
  }
}

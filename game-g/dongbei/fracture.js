import * as T from 'three'
const V=(x,y,z)=>new T.Vector3(x,y,z)
import {TAU} from '../snow/road.js'
import {clamp,random} from '../snow/ice.js'
import {place} from './winter.js'
import {largeSlabs,looseOffcut,openWedge} from './bench-debris.js'

import {circle,woodFracture} from './stock-shape.js'
import {fractureIce,iceMesh} from './ice-stock.js'
export {circle,clip,square,splitWood,crackIce} from './stock-shape.js'

export function splitMaterials(c,tex){
  const grain=c.std({color:0xf4ca84,normalMap:tex.woodN,normalScale:new T.Vector2(.12,.13)})
  grain.onBeforeCompile=s=>{
    s.uniforms.grain={value:tex.oak}
    s.vertexShader='varying vec2 cut;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncut=uv;')
    s.fragmentShader='uniform sampler2D grain; varying vec2 cut;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      float relief=0.;
      // The adjacent UV tile represents a lengthwise fracture. Follow
      // fibres along the stem, with pale torn strands catching the light.
      if(cut.x>1.5){
        vec2 q=cut-vec2(2.,0.);
        // Growth bends around an old side branch. A small resin-dark
        // knot and the pale strands either side line up on both halves.
        vec2 branch=(q-vec2(.667,.432))*vec2(1.12,.661);
        float radius=length(branch);
        float angle=atan(branch.y,branch.x+.00001);
        float twist=exp(-94.*dot(branch,branch));
        float knot=radius*(1.+.051*cos(4.*angle)+.089*sin(2.*angle));
        float u=q.x+.0054*sin(13.*q.y+7.*q.x)+.00085*cos(21.*q.y-16.*q.x);
        u-=.049*twist*tanh(34.*branch.x);
        u+=.0061*twist*sin(angle*2.);
        float under=texture2D(grain,vec2(u*.726+.078,q.y*.321)).r;
        float flecks=texture2D(grain,vec2(u*1.69,q.y*.74+u*.11)).r;
        float latewood=.5+.5*cos(91.*u+3.61*sin(14.51*u)+3.39*under-1.16*q.y);
        float shoulder=.5+.5*cos(202.*u+5.4*q.y+3.8*sin(u*11.)+8.1*under);
        float threads=.5+.5*cos(627.*u+.711*sin(q.y*26.)+under*9.+1.83*flecks);
        float thin=1.-smoothstep(.0014,.009,fwidth(q.x));
        float broad=1.-smoothstep(.005,.025,fwidth(q.x));
        float tear=thin*smoothstep(.843,.993,threads)*smoothstep(.097,.487,q.y+flecks);
        float cutLine=pow(shoulder,5.)*broad;
        float fleck=texture2D(grain,vec2(u*2.7,q.y*.147)).r;
        float split=clamp(.55+2.92*fleck-2.13*under,.01,1.);
        float groove=pow(latewood,6.)*(.45+.55*broad)+.57*split*cutLine;
        float root=.58*threads+.42*shoulder;
        float gloss=.64+.62*under+.41*flecks+.64*fleck;
        diffuseColor.rgb*=mix(vec3(1.08,1.07,.951),vec3(.648,.49,.328),.68*groove)*gloss;
        diffuseColor.rgb*=1.-.274*cutLine-.21*thin*(1.-root);
        diffuseColor.rgb+=vec3(.362,.22,.095)*tear;
        float curl=1.-smoothstep(.032,.065,knot);
        float ring=.5+.5*sin(506.*knot+.63*sin(angle*3.)+.32*fleck);
        float heartwood=1.-smoothstep(.006,.041,knot);
        diffuseColor.rgb*=mix(vec3(1.),vec3(.859,.624,.554)*(.86+.27*ring-.423*heartwood),curl);
        relief=.00071*latewood+.00075*cutLine+.000499*tear+.00053*thin*root-.00074*curl*ring;
      }else{
      vec2 p=cut-vec2(.492,.553);
      float a=atan(p.y,p.x+.00001);
      float r=length(p);
      float fleck=texture2D(grain,cut*.775).r;
      float fibre=texture2D(grain,cut*vec2(6.6,2.9)).r;
      float wobble=sin(a*3.)*.016+sin(a*8.)*.009+sin(a*12.+.3)*.004;
      float bands=r*(1.+wobble)+.0177*fleck+.0025*sin(r*63.)+.0011*fibre;
      float visibility=1.-smoothstep(.003,.015,fwidth(bands));
      float rings=pow(.5+.5*sin(264.*bands+1.7*sin(47.*bands)),5.)*visibility;
      float rays=(.043*sin(197.*a)+.029*sin(361.*a))*visibility;
      float skin=smoothstep(.439,.51,length(cut-.5)+.011*sin(17.*a)+.041*fibre);
      float check=abs(p.x-.335*p.y+.005*(fibre-.3)+.011*sin(p.y*44.));
      float split=abs(p.y+.647*p.x+.012*(fleck-.36)+.008*sin(21.*p.x));
      float width=max(.0016,fwidth(r)*.43);
      float crack=(1.-smoothstep(.002,.004+width,check))*smoothstep(.043,.46,-p.y);
      crack+=.91*(1.-smoothstep(.001,.003+width,split))*smoothstep(.262,.381,p.x);
      vec3 heart=mix(vec3(.831,.555,.417),vec3(1.16,1.062,.942),smoothstep(.08,.37,r+fleck*.106));
      diffuseColor.rgb*=heart*(.678+.697*fleck+.427*fibre+.117*r-rays-.354*rings);
      diffuseColor.rgb*=1.-.624*skin;
      diffuseColor.rgb*=1.-.326*(1.-smoothstep(.01,.063,r))-.78*crack*visibility;
      relief=.00042*rings-.00066*crack*visibility+.00079*fibre;
      }
    `).replace('#include <normal_fragment_maps>',`
      #include <normal_fragment_maps>
      // Millimetre-scale relief bends highlights along the fibres.
      // Both matching faces keep the same points on the structural cut.
      vec3 dxWood=-dFdx(vViewPosition),dyWood=-dFdy(vViewPosition);
      vec3 txWood=cross(dyWood,normal),tyWood=cross(normal,dxWood);
      float detWood=dot(dxWood,txWood);
      vec3 rake=txWood*dFdx(relief)+tyWood*dFdy(relief);
      normal=normalize(normal-sign(detWood)*rake/max(abs(detWood),1.e-8));
    `)
  }
  const ice=c.std({color:0x86cbea,roughness:.154,metalness:.12,envMapIntensity:1.18,
    normalMap:tex.normal,normalScale:new T.Vector2(.079,.125)})
  ice.onBeforeCompile=s=>{
    s.uniforms.frost={value:tex.height}
    s.uniforms.reflectedPines={value:tex.env}
    s.vertexShader='varying vec3 iceP;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\niceP=position;')
    s.fragmentShader='uniform sampler2D frost,reflectedPines; varying vec3 iceP;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      // Entrained air forms vertical strings below a thin granular rind.
      vec2 sCoord=iceP.xz+iceP.y*vec2(.32,.74);
      vec2 pIce=vec2(iceP.x+.867*iceP.z, iceP.y-.391*iceP.z+.064*iceP.x);
      float snowDust=texture2D(frost,pIce*9.51).r;
      float bubble=texture2D(frost,pIce*vec2(15.17,2.713)).r;
      float layer=texture2D(frost,sCoord*4.328).r;
      vec2 lines=vec2(iceP.x+.533*iceP.z,iceP.y-.371*iceP.z);
      float fiber=texture2D(frost,lines*vec2(5.63,.942)).r;
      float seep=texture2D(frost,pIce*vec2(11.142,.292)).r;
      float rim=smoothstep(.409,.482,iceP.y+.019*(bubble-.5));
      float air=smoothstep(.581,.884,bubble*.49+fiber*.38+snowDust*.39);
      float frostRing=smoothstep(.518,.811,seep*.33+layer*.214+snowDust*.335+rim*.471);
      float y=iceP.y+.0157*fiber+.0031*layer+.0012*seep;
      float sediment=sin(y*357.)*.074+.079*sin(y*101.);
      vec3 clearIce=vec3(.027,.151,.224)*(.674+layer*.58+sediment);
      vec3 dense=vec3(.36,.642,.71)*(.836+.42*layer+sediment);
      diffuseColor.rgb=mix(clearIce,dense,.573*air+frostRing*.411+.167*seep+.092*fiber);
      diffuseColor.rgb+=vec3(.536,.569,.581)*frostRing*smoothstep(.432,.767,.62*snowDust+.38*bubble);
      diffuseColor.rgb+=vec3(.337,.353,.412)*(smoothstep(.772,.831,snowDust*.683+.426*bubble));
    `).replace('#include <opaque_fragment>',`
      vec3 refl=inverseTransformDirection(reflect(-normalize(vViewPosition),normal),viewMatrix);
      vec2 uvR=equirectUv(refl);
      vec3 pine=textureLod(reflectedPines,uvR+.013*(bubble-.5),1.8+2.*layer).rgb;
      float gl=1.-max(0.,dot(normal,normalize(vViewPosition)));
      float sky=smoothstep(-.47,.412,refl.y);
      vec2 inside=pIce+vec2(.059,-.034)*refl.xy;
      float trail=texture2D(frost,inside*vec2(13.174,2.937)).r;
      float glaze=.36+.5*gl;
      outgoingLight+=pine*vec3(.064,.108,.149)*glaze*(.66+.65*sky);
      outgoingLight+=vec3(.059,.105,.122)*(.241+.61*trail+.459*gl);
      #include <opaque_fragment>
    `)
  }
  const shiver=ice.clone()
  shiver.color.setHex(0xc0e6f9);shiver.flatShading=true;shiver.roughness=.236
  // A fresh cleave shows fine white striations across a darker core.
  // Each side uses the same UV projection. Only the grazing reflection
  // changes with the player and the rotation of the falling block.
  shiver.onBeforeCompile=s=>{
    s.uniforms.rime={value:tex.height}
    s.uniforms.forestSky={value:tex.env}
    s.fragmentShader='uniform sampler2D rime,forestSky;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 q=vNormalMapUv;
      float cloud=texture2D(rime,q*2.36).r;
      float flow=texture2D(rime,q*vec2(1.75,6.44)).r;
      float veil=texture2D(rime,q*vec2(12.2,2.71)).r;
      vec2 shear=q+.037*vec2(flow,cloud);
      float fine=texture2D(rime,shear*9.83).r;
      float fissure=fract(9.7*shear.x-15.2*shear.y+.063*fine+.34*sin(q.x*8.1));
      float aaf=clamp(.52*fwidth(9.7*shear.x-15.2*shear.y),.012,.43);
      float trace=1.-smoothstep(.012-aaf,.012+aaf,abs(fissure-.5));
      float frost=smoothstep(.481,.742,.38*cloud+.302*flow+.32*veil);
      float trapped=smoothstep(.55,.779,.673*fine+.33*veil);
      vec3 cold=mix(vec3(.024,.112,.16),vec3(.293,.526,.693),.43*flow+.37*cloud+.44*frost);
      diffuseColor.rgb=cold*(.749+.494*veil)+vec3(.397,.486,.497)*(trapped+.52*trace*flow);
    `).replace('#include <opaque_fragment>',`
      vec3 eyeDir=normalize(vViewPosition);
      vec3 mirror=inverseTransformDirection(reflect(-eyeDir,normal),viewMatrix);
      float grazing=1.-clamp(dot(eyeDir,normal),0.,1.);
      vec2 dir=equirectUv(mirror)+.025*(vec2(fine,flow)-.5);
      vec3 gloss=textureLod(forestSky,dir,2.2+1.76*veil).rgb;
      outgoingLight+=gloss*vec3(.127,.16,.174)*(.573+grazing*grazing);
      outgoingLight+=vec3(.047,.116,.127)*(.367+.673*flow+grazing*1.078);
      #include <opaque_fragment>
    `)
  }
  return {ice,shiver,grain,wood:c.std({color:0xffcc8e,map:tex.oak,normalMap:tex.woodN,roughness:.83}),
    bark:c.m.bark,birch:c.m.birch,iron:c.m.metal,plank:c.m.timber,
    crate:c.std({color:0xeac28a,map:tex.wood,normalMap:tex.woodN}),slit:c.std({color:0x37231b}),
    cleft:c.std({color:0x073b54,roughness:.256}),
    crack:c.std({color:0xebfcff,emissive:0x62869b,emissiveIntensity:.43})}
}


// Position in local workbench space; exposed faces get a different grain.
// Use smooth normals on the continuous bark only, never across a cut edge.
export function prism(poly,p,m){
  const pos=[],tex=[],normals=[]
  const wood=p.type===0,h=p.height,r=p.rx
  const cx=poly.reduce((a,v)=>a+v[0],0)/poly.length
  const cz=poly.reduce((a,v)=>a+v[1],0)/poly.length
  const cap=(x,y,z,s)=>{
    pos.push(x,y,z);tex.push(.5+.5*x/r,.5+.5*z/r)
    normals.push(0,s,0)
  }
  const edges=poly.map(([x,z],i)=>{
    const [u,v]=poly[(i+1)%poly.length],l=Math.hypot(x-u,z-v)
    return {x,z,u,v,l,outer:wood?l<.164*r:Math.abs(x-u)<.00001||Math.abs(z-v)<.00001}
  })
  const g=new T.BufferGeometry()
  for(const {x,z,u,v} of edges){
    cap(cx,h,cz,1);cap(u,h,v,1);cap(x,h,z,1)
    cap(cx,0,cz,-1);cap(x,0,z,-1);cap(u,0,v,-1)
  }
  g.addGroup(0,pos.length/3,0)
  for(const outer of [true,false]){
    const start=pos.length/3
    for(const {x,z,u,v,l,outer:isBark} of edges){
      if(l<.000001||isBark!==outer)continue
      const nx=(v-z)/l,nz=-(u-x)/l
      const a=Math.atan2(z,x)/TAU+.5
      const add=(X,Y,Z,along)=>{
        pos.push(X,Y,Z)
        if(outer&&wood){
          normals.push(X/r,0,Z/r)
          tex.push(a+along/(TAU*r),Y*.882)
        }else{
          normals.push(nx,0,nz)
          // Orient the adjoining tile by the chord, not by the winding of
          // this half. Matching points on the two faces share the same UV.
          if(wood){
            const sign=Math.abs(u-x)>Math.abs(v-z)?Math.sign(u-x):Math.sign(v-z)
            tex.push(2.5+sign*(along-l*.5)*1.387,Y*1.816+.083*(p.number%5))
          }else tex.push(1.21*along+.08,Y*.83)
        }
      }
      add(x,0,z,0);add(x,h,z,0);add(u,h,v,l)
      add(x,0,z,0);add(u,h,v,l);add(u,0,v,l)
    }
    g.addGroup(start,pos.length/3-start,outer?1:2)
  }
  g.setAttribute('position',new T.Float32BufferAttribute(pos,3))
  g.setAttribute('normal',new T.Float32BufferAttribute(normals,3))
  g.setAttribute('uv',new T.Float32BufferAttribute(tex,2))
  return new T.Mesh(g,wood?[m.grain,p.number%3===2?m.birch:m.bark,m.grain]:[m.ice,m.ice,m.shiver])
}
// Each fragment retains its own transform, centre of mass and lifetime.
// Matching boards share immutable vertices. In particular one box going
// out of view must not dispose the boards still bouncing from another.
const stockShapes=new WeakMap(),sharedStock=new WeakSet()
function casePieces(c,p,m){
  let shapes=stockShapes.get(m)
  if(!shapes)stockShapes.set(m,shapes=new Map())
  function part(key,x,y,z,build){
    let shape=shapes.get(key)
    if(!shape){
      const k=c.kit(new T.Group())
      build(k)
      shape=k.finish()
      shape.removeFromParent()
      shape.traverse(o=>{if(o.geometry)sharedStock.add(o.geometry)})
      shapes.set(key,shape)
    }
    const group=shape.clone()
    group.position.set(x,y,z)
    base.add(group)
    return group
  }
  const base=new T.Group(),h=p.height
  let face,lid
  const slat=(x,y,z,w,height,d,mat,ang=0,nails=false)=>{
    const side=nails?Math.sign(z):0
    const board=part([w,height,d,mat.id,side].join('/'),x,y,z,k=>{
      k.box(0,0,0,w,height,d,mat,0,0,0,.004)
      if(nails)for(const dir of [-1,1])
        k.cyl(dir*(w*.5-.044),0,side*d*.5,.0085,.006,m.iron,Math.PI*.5,0,0,7)
    })
    board.rotation.z=ang
    // Top boards are long enough to pick up. Retain the stencil and the
    // nail heads on the front plank whichever direction the axe comes from.
    if(y===h-.021)board.userData.lid=true
    if(board.userData.lid||y>.36&&height<.13)board.userData.plank=true
    if(y===h-.021&&Math.abs(z)<.001)lid=board
    if(z>p.rz-.04&&y>.36&&height<.13)face=board
  }
  const w=p.rx*2,d=p.rz*2
  for(const s of [-1,1]){
    for(let i=0;i<4;i++){
      const y=.043+i*.104+.052
      slat(0,y,(p.rz-.024)*s,w-.013,.1,.038,i%3===0?m.plank:m.crate,.002*(i-2),true)
      slat((p.rx-.028)*s,y,0,.047,.101,d-.086,m.crate)
    }
    for(const j of [-1,1])slat(s*(p.rx-.082),.25,j*(p.rz-.072),.064,.471,.063,m.plank)
    slat(0,.251,p.rz*s,w*.862,.056,.018,m.crate,s*.523)
    for(let i=0;i<5;i++){
      slat(0,s>0?h-.021:.021,(i-2)*d*.2,w,.042,d*.2-.006,i===2?m.plank:m.crate)
    }
  }
  for(const s of [-1,1])part('strap/'+d,s*.28,.249,0,k=>{
    k.box(0,.249,0,.035,.008,d+.011,m.iron)
    for(const i of [-1,1]){
      k.box(0,0,i*(p.rz+.006),.035,.504,.008,m.iron)
      k.box(0,.159,i*(p.rz+.009),.039,.084,.009,0x847461)
    }
  })
  const label=c.kit(lid,-.067,.022,0)
  label.sign('辽 东  ·  山 货',0,0,0,.298,.091,'#963228','#c6a066',true)
  label.root.rotation.x=-Math.PI/2
  label.finish(false)
  const stencil=c.kit(face)
  stencil.sign(p.site===1?'辽西 · 冻苹果':p.site===7?'海 岛 · 供 应':p.site===9?'河 湾 · 冻 鱼':'东 北 · 年 货',-.087,0,.020,.307,.081,'#773728','#d6b781',true)
  stencil.finish()
  return base
}
export function stock(c,p,m){
  if(p.type===2)return casePieces(c,p,m)
  const block=new T.Group()
  block.add(prism(p.type===0?circle(p.rx):p.outline,p,m))
  const k=c.kit(block),ice=p.type===1,rng=random(108+p.number)
  const seam=p.weak||0
  for(const d of [-1,1]){
    const points=[]
    const length=ice?p.rz:Math.sqrt(p.rx*p.rx-seam*seam)
    const base=.016*rng()
    for(let j=0;j<6;j++){
      points.push([seam+base+(rng()-.5)*.023,p.height+.0018,d*length*(.013+(j/5)*.919)])
      if(j>1&&j<5&&rng()>.48){
        const [x,y,z]=points[j]
        k.beam([x,y,z],[x+.068*d,y,z+.021*d],.003,ice?m.crack:m.slit,5,.0005)
      }
    }
    k.pipe(points,.0037,ice?m.crack:m.slit,7)
    if(ice){
      // Hairline splits and trapped air on the face toward the worker.
      const side=seam+.017*d
      const path=[[side,p.height,p.rz+.0009],[side+.017*d,p.height-.042,p.rz+.0013],
        [side-.022*d,.354,p.rz+.0009],[side+.032*d,.263,p.rz+.0011],[side+.034*d,.222,p.rz+.0011]]
      for(let j=1;j<path.length;j++){
        k.beam(path[j-1],path[j],.0019/j,m.crack,4,.0015/j)
        const [x,y,z]=path[j]
        k.beam(path[j],[x+d*.047,y-.023,z],.0013,m.crack,4,.0003)
      }
      for(let i=0;i<45;i++){
        const x=(p.rx-.065)*rng()*d
        const y=.041+rng()*.387,r=.0007+.0034*rng()**3
        k.ball(x,y,p.rz,r,r*.57,r*.454,m.crack,6)
        if(i%4===0)k.ball(x,y+.012,p.rz,r*.421,r*.269,.00036,m.crack,5)
      }
      for(let i=0;i<7;i++){
        const z=(rng()-.5)*p.rz*1.8
        const x=p.rx*d
        k.pipe([[x,.063,z],[x,.16,z+.042],[x,.29,z-.011],[x,.38,z+.017]],.0014,m.crack,5)
      }
    }else{
      for(let i=0;i<14;i++){
        const a=rng()*TAU,r=p.rx*(.87+rng()*.083)
        k.beam([r*Math.cos(a),p.height-.001,r*Math.sin(a)],[p.rx*Math.cos(a),p.height+.009,p.rx*Math.sin(a)],.003,m.bark,5,.001)
      }
    }
  }
  k.finish(false)
  return block
}


function disposeParts(object){
  object.traverse(o=>{if(o.geometry&&!sharedStock.has(o.geometry))o.geometry.dispose()})
  object.removeFromParent()
}
// Small chips outside the rigid-body budget still land on the lowest
// vertex of their actual hull. Cache only the unique points for stepping.
function chipHull(chip,mid){
  const pts=[]
  for(const face of chip.faces)for(const p of face.pts){
    if(!pts.some(q=>q.distanceToSquared(p)<1e-12))pts.push(p)
  }
  const offset=pts.map(p=>p.clone().sub(mid))
  const radius=offset.reduce((sum,p)=>sum+p.lengthSq(),0)/offset.length
  return {offset,inverse:1/Math.max(.0009,.414*radius)}
}

export function fragments(scene,g,m){
  const list=[],rng=random(33839),bbox=new T.Box3()
  function launch(mesh,a,p,dx,dz,kind,n,force,heavy,solid=false,chip=null){
    // The origin is moved to the piece's mass centre before integration.
    const container=new T.Group()
    container.add(mesh);scene.add(container)
    bbox.setFromObject(mesh)
    const mid=chip?.centre||bbox.getCenter(V())
    const size=bbox.getSize(V()).multiplyScalar(.5)
    mesh.position.sub(mid)
    const start=V(...place(a,p,mid.toArray()))
    container.position.copy(start)
    container.rotation.y=-a.yaw
    let vel,spin
    if(chip){
      vel=chip.velocity.applyQuaternion(container.quaternion)
      spin=chip.spin.applyQuaternion(container.quaternion)
    }else{
      const speed=(heavy?1.33:1)*force
      const vx=(a.cos*dx-a.sin*dz)*speed,vz=(a.sin*dx+a.cos*dz)*speed
      const vy=(.61+rng()*1.41)*(heavy?1.27:1)
      spin=V(5.4*vz,.51+rng()*2.53,-5.4*vx)
      vel=V(vx,vy,vz)
      if(kind==='crate'&&mesh.userData.lid){
        // A lid shears sideways under a downward blow. Redirect part
        // of the rebound into sliding, losing the rest to pulled nails.
        // Keep the plank solid and pickable throughout the next cut.
        const lateral=Math.hypot(vx,vz)
        const slide=Math.hypot(lateral,vy*.67)/Math.max(.04,lateral)
        vel.set(vx*slide,vy*.46,vz*slide)
      }
    }
    if(solid){
      const pair=kind==='round'
      const body=looseOffcut(g.physics.space,container,kind,p,pair?null:vel,pair?null:spin)
      if(body){
        disposeParts(container)
        return body
      }
    }
    // Smaller shards tumble more quickly than the pair of heavy wood halves.
    if(kind==='round')spin.multiplyScalar(.452)
    container.traverse(o=>{o.receiveShadow=o.castShadow=!!o.isMesh})
    const hull=chip?chipHull(chip,mid):null
    list.push({mesh:container,kind,n,vel,spin,size,hull,base:a,start,age:0,settled:false,
      life:(kind==='round'?2.44:chip?1.92:1.322)+rng()*.48,hit:false})
  }
  function split(e,block){
    const a=g.tables[e.id],p=e.p
    const force=e.heavy?1.25:1
    // Keep a complete pair together even at the last slot. A very busy
    // collapse still gets ballistic chips without creating another island.
    const load=g.physics?.space.running.size??Infinity
    const live=Math.hypot(g.x-p.x,g.z-p.z)<8&&load<(e.kind==='round'?70:34)
    if(e.kind==='crate'){
      if(!block)return
      block.removeFromParent()
      for(const [j,piece] of [...block.children].entries()){
        const l=piece.position
        const x=(l.x-.371*e.localHit[0])/p.rx,z=(l.z-.33*e.localHit[2])/p.rz
        launch(piece,a,p,x+.4*(rng()-.5),z+.64*(rng()-.6),'crate',j,1.36+rng(),e.heavy,live&&piece.userData.plank)
      }
      return
    }
    const angle=e.yaw-a.yaw
    const sx=Math.cos(angle),sz=Math.sin(angle)
    if(e.kind==='round'){
      const cut=woodFracture(p,e.localHit,sx,sz)
      const pair=cut.parts.map((poly,j)=>{
        const side=j?1:-1
        return launch(prism(poly,p,m),a,p,cut.sx*side,cut.sz*side-.14,e.kind,j,(1.41+rng()*.51)*force,e.heavy,live)
      })
      if(live)openWedge(pair[0],pair[1],e,a.yaw+Math.atan2(cut.sz,cut.sx))
      return
    }
    const chunks=fractureIce(p,e.localHit,sx,sz,e.heavy)
    const collide=live?largeSlabs(chunks):null
    for(const o of chunks)
      launch(iceMesh(o,m),a,p,0,0,e.kind,o.id,1,e.heavy,collide?.has(o),o)
  }
  const axis=V(),spin=new T.Quaternion(),arm=V()
  function settleChip(b,o,q,dt){
    let height=-Infinity,vertex
    for(const p of b.hull.offset){
      const borne=-axis.dot(p)
      if(borne>height){height=borne;vertex=p}
    }
    arm.copy(vertex).applyQuaternion(o.quaternion)
    const a=b.base,x=q.x+arm.x,z=q.z+arm.z
    const onBlock=!a.lost&&q.y>a.top-.02&&Math.hypot(x-a.x,z-a.z)<.456
    const floor=onBlock?a.top:g.snow.height(x,z)-.017
    if(q.y-height>floor)return
    q.y=floor+height
    const v=b.vel,w=b.spin
    const vy=v.y+w.z*arm.x-w.x*arm.z
    const inv=b.hull.inverse
    if(vy<0){
      const bounce=onBlock?.34:.13
      const j=-(1+bounce)*vy/(1+inv*(arm.x*arm.x+arm.z*arm.z))
      v.y+=j
      w.x-=inv*j*arm.z
      w.z+=inv*j*arm.x
      if(!b.hit&&b.n<2&&vy<-.52&&Math.hypot(g.x-x,g.z-z)<5.5){
        const pan=clamp((x-g.x)*g.cos+(z-g.z)*g.sin,-.76,.76)
        g.fire('landPiece',{pan,kind:b.kind,x,y:floor,z})
      }
      b.hit=true
    }
    const damp=Math.exp(-dt*(onBlock?1.91:9.53))
    v.x*=damp;v.z*=damp;w.multiplyScalar(damp)
    if(!onBlock&&v.lengthSq()<.011&&w.lengthSq()<.18)b.settled=true
  }
  function advance(dt){
    for(let i=list.length-1;i>=0;i--){
      const b=list[i],o=b.mesh,q=o.position
      b.age+=dt
      if(b.age>b.life||Math.abs(g.viewer.x-q.x)+Math.abs(g.viewer.z-q.z)>39||i<list.length-138){
        disposeParts(o);list.splice(i,1);continue
      }
      if(!b.settled){
        const steps=Math.ceil(dt/.011)
        for(let j=0;j<steps;j++){
          const t=dt/steps
          b.vel.y-=9.81*t
          q.addScaledVector(b.vel,t)
          axis.copy(b.spin).normalize()
          o.quaternion.premultiply(spin.setFromAxisAngle(axis,b.spin.length()*t))
          axis.set(0,1,0).applyQuaternion(spin.copy(o.quaternion).invert())
          if(b.hull){
            settleChip(b,o,q,t)
            if(b.settled)break
            continue
          }
          const s=b.size
          const bottom=b.kind==='crate'?Math.abs(axis.x)*s.x+Math.abs(axis.z)*s.z+Math.abs(axis.y)*s.y:
            Math.hypot(axis.x*s.x,axis.z*s.z)+Math.abs(axis.y)*s.y
          const floor=g.snow.height(q.x,q.z)+bottom-.025
          if(b.vel.y<0&&q.y<=floor){
            q.y=floor
            if(!b.hit&&b.n<2&&Math.hypot(g.x-q.x,g.z-q.z)<5.5){
              const pan=clamp((q.x-g.x)*g.cos+(q.z-g.z)*g.sin,-.76,.76)
              g.fire('landPiece',{pan,kind:b.kind,x:q.x,y:floor-bottom,z:q.z})
            }
            if(b.hit&&Math.abs(b.vel.y)<.89)b.settled=true
            b.hit=true
            b.vel.y*=-.215;b.vel.x*=.56;b.vel.z*=.56;b.spin.multiplyScalar(.42)
            if(b.settled)break
          }
        }
      }
      if(b.age>b.life-.37){
        const k=clamp((b.life-b.age)/.37)
        o.scale.setScalar(.14+.86*k*k*(3-2*k))
        q.y-=dt*.436
      }
    }
  }
  return {split,advance,dispose:disposeParts}
}

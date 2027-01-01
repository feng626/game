import * as T from 'three'
import {debrisGeometry} from './debris.js'
import {fray,facet,shred} from './fray.js'
import {paintGate} from '../patina.js'
import {glaze,iceGrain} from '../hoarfrost.js'
import {K,media,scale,hash} from './grid.js'

// Faces of intact bricks share continuous, metre-scaled UVs. A cut
// exposes the clay/heartwood rather than a second painted facade.
export function palette(c){
  const {m}=c
  const tint=(base,col,roughness)=>{
    const a=base.clone()
    a.vertexColors=true
    if(base===m.brick||base===m.darkbrick||base===m.signal)a.onBeforeCompile=base.onBeforeCompile
    if(col)a.color.setHex(col)
    if(roughness)a.roughness=roughness
    return a
  }
  const glass=c.std({color:0x96c7ce,transparent:true,opacity:.41,metalness:.18,
    roughness:.16,envMapIntensity:1.45,normalMap:m.metal.normalMap,normalScale:new T.Vector2(.044,.044),
    depthWrite:false,vertexColors:true,side:T.FrontSide})
  const clay=tint(m.plaster,0xbc7045),fresh=tint(m.oak,0xf7c887)
  const fired=tint(m.plaster,0x413739)
  const ice=glaze(tint(m.ice,0x91c5d6,.29),c.tex.height,c.tex.bark)
  ice.metalness=.047;ice.envMapIntensity=.872
  ice.normalMap=c.tex.normal;ice.normalScale=new T.Vector2(.097,.161)
  return [fresh,tint(m.brick),tint(m.darkbrick),
    tint(m.timber,0xa58367),tint(m.teal,0x297e74),tint(m.timber,0xab8971),
    tint(m.timber,0x956f4c),tint(m.tile,0x434c53),
    tint(m.snow),glass,tint(m.timber,0xe04026),tint(m.oak,0xb4986e),
    tint(m.darkbrick,0x746f67),tint(m.timber,0xc7a681),ice,tint(m.bark),clay,fresh,fired,
    tint(m.plaster),tint(m.plaster,0x777873),tint(m.metal,0x757e86),tint(m.sheet),
    tint(m.timber,0xab723c),tint(m.signal),paintGate(tint(m.gate),c.tex),tint(m.oak,0x936242),
    tint(m.timber,0x665649),tint(m.snow),tint(m.plaster,0xabaea6)]
}
function uv(out,id,d,x,y,z,b){
  if(id===K.ice)return iceGrain(out,b.x+x,b.y+y,b.z+z)
  if(id===K.paint&&b.doors?.length){
    let row=b.doors[0],dist=Infinity
    for(const r of b.doors){
      const l=(b.x+x-r.p.x)**2+(b.y+y-r.p.y)**2+(b.z+z-r.p.z)**2
      if(l<dist){dist=l;row=r}
    }
    const {p,u,v,s}=row,X=x+b.x-p.x,Y=y+b.y-p.y,Z=z+b.z-p.z
    return out.push((X*u.x+Y*u.y+Z*u.z)/s.x,(X*v.x+Y*v.y+Z*v.z)/s.y)
  }
  if(b.uvOrigin&&(id===K.brick||id===K.base||id===K.plaster)){
    const e=b.uvOrigin
    const i=e[0]*x+e[4]*y+e[8]*z+e[12],j=e[1]*x+e[5]*y+e[9]*z+e[13],k=e[2]*x+e[6]*y+e[10]*z+e[14]
    const t=id===K.plaster?.5:.353
    return out.push(t*(Math.abs(e[d*4])>.64?k:i),t*(Math.abs(e[d*4+1])>.64?k:j))
  }
  let u=d===0?-z:x,v=d===1?-z:y
  if([K.board,K.red,K.lath,K.bark,K.post].includes(id)&&d!==1){const t=v;v=u;u=t}
  const factor=id===K.brick||id===K.base||id===K.black?.365:id===K.snow?.271:.487
  out.push(u*factor,v*factor)
}
export function surface(b,ids=b.drawIds??b.ids,edgeData=null){
  const pos=[],normal=[],uvs=[],rgb=[],index=[]
  const faces=Array.from({length:media.length},()=>[])
  const a=b.data,init=b.initial
  const rim=edgeData??(b.zone?fray(b,ids):null),cells=[],wound=[]
  const mask=b.temporary
  const todo=[]
  for(let d=0;d<3;d++){
    const u=(d+1)%3,v=(d+2)%3,du=b.strides[u],dv=b.strides[v]
    for(const sign of [-1,1]){
      const step=b.strides[d]*sign
      todo.length=0
      for(let i=0;i<ids.length;i++){
        const k=ids[i],id=a[k],other=a[k+step]
        if(!id||b.exposed&&!b.exposed[k]||other&&!(other===K.glass&&id!==K.glass))continue
        let skin=id
        if(b.char[k]>112&&media[id].fuel)skin=18
        else if(init[k+step]&&init[k+step]!==K.snow&&init[k+step]!==K.glass){
          if(media[id].kind==='brick')skin=16
          if(media[id].fuel)skin=17
        }
        mask[k]=rim?.single.has(k)?skin|64:skin;todo.push(k)
      }
      for(let i=0;i<todo.length;i++){
        const k=todo[i],id=mask[k]&63
        if(!id)continue
        let w=1,h=1
        const small=!!(mask[k]&64)
        const size=small?1:id===K.snow?9:id===K.glass?18:22
        while(w<size&&mask[k+w*du]===id)w++
        level:while(h<size){
          for(let r=0;r<w;r++)if(mask[k+r*du+h*dv]!==id)break level
          h++
        }
        for(let r=0;r<w;r++)for(let j=0;j<h;j++)mask[k+r*du+j*dv]=0
        const start=b.coords(k)
        if(sign>0)start[d]++
        const n=[0,0,0];n[d]=sign
        const p=pos.length/3,out=faces[id]
        if(rim)cells.push(w===1&&h===1?k:0)
        if(sign>0)out.push(p,p+1,p+2,p,p+2,p+3)
        else out.push(p,p+2,p+1,p,p+3,p+2)
        for(let j=0;j<4;j++){
          const U=j===1||j===2,V=j>=2
          const xyz=start.slice()
          if(U)xyz[u]+=w
          if(V)xyz[v]+=h
          const cell=k+(U?(w-1)*du:0)+(V?(h-1)*dv:0)
          const corner=cell+step
          const da=U?du:-du,db=V?dv:-dv
          const occ=(a[corner+da]?1:0)+(a[corner+db]?1:0)+(a[corner+da+db]?1:0)
          const surfaceY=xyz[1]
          let light=(1-.109*occ)*(.756+.244*Math.min(1,surfaceY/7))
          let facing=n
          if(id===K.snow){
            // Keep the snow on its collision face even at grazing angles.
            // Give the cap soft ripples via the analytic slope, not by
            // moving its silhouette away from the cells we actually hit.
            const a=xyz[0]*.493+xyz[2]*.351,b=xyz[0]*.981-xyz[2]
            light=(1-.091*occ)*(1+.017*(Math.sin(a)+.623*Math.sin(b)))
            if(d===1&&sign>0){
              const nx=-.156*(.493*Math.cos(a)+.611*Math.cos(b))
              const nz=-.156*(.351*Math.cos(a)-.623*Math.cos(b))
              const s=1/Math.sqrt(1+nx*nx+nz*nz)
              facing=[nx*s,s,nz*s]
            }
          }
          const offset=small&&rim.corners.get(b.idx(...xyz))
          if(offset){
            xyz[0]+=offset[0];xyz[1]+=offset[1];xyz[2]+=offset[2]
            light*=.81+.336*hash(cell+51)
          }
          const x=xyz[0]*scale,y=xyz[1]*scale,z=xyz[2]*scale
          if(b.char[cell])light*=1-.73*b.char[cell]/255
          if(id===16||id===17)light*=.804+.296*hash(cell)
          pos.push(x,y,z);normal.push(...facing);uv(uvs,id,d,x,y,z,b)
          rgb.push(light,light,light)
          if(rim)wound.push(offset?.811+.189*hash(cell):0)
        }
        if(small){
          facet(pos,normal,p,sign,id===16||id===17?.938:.69)
          if(id===17||id===K.paint||id===K.red||id===K.timber||id===K.board)
            shred(b,rim,start,u,v,p,sign,{pos,normal,uvs,rgb,cells,index:out,wound},k,id)
        }
      }
    }
  }
  const geo=new T.BufferGeometry()
  for(let i=0;i<faces.length;i++)if(faces[i].length){
    geo.addGroup(index.length,faces[i].length,i)
    for(const j of faces[i])index.push(j)
  }
  geo.setAttribute('position',new T.Float32BufferAttribute(pos,3))
  geo.setAttribute('normal',new T.Float32BufferAttribute(normal,3))
  geo.setAttribute('uv',new T.Float32BufferAttribute(uvs,2))
  geo.setAttribute('color',new T.Float32BufferAttribute(rgb,3))
  geo.setIndex(index)
  if(rim){
    geo.userData.cells=Uint32Array.from(cells);geo.computeBoundingBox()
    geo.setAttribute('wound',new T.Float32BufferAttribute(wound,1))
  }
  geo.computeBoundingSphere()
  return geo
}
export function fragment(b,q,mats,chip=false){
  const {id,i,j,l,w,h,d}=q
  const size=new T.Vector3(w*.1,h*.1,d*.1)
  const centre=new T.Vector3(b.x+(i+w*.5)*.1,b.y+(j+h*.5)*.1,b.z+(l+d*.5)*.1)
  const kind=media[id].kind
  const {geo,hull}=debrisGeometry(q,size,chip)
  const {position:p,normal:n}=geo.attributes
  const texture=[],colors=[]
  for(let k=0;k<p.count;k++){
    const x=p.getX(k)+centre.x-b.x,y=p.getY(k)+centre.y-b.y,z=p.getZ(k)+centre.z-b.z
    const axis=Math.abs(n.getX(k))>.5?0:Math.abs(n.getY(k))>.5?1:2
    uv(texture,id,axis,x,y,z,b)
    let shade=.81+.19*hash(7*i+j+l*13)
    const facet=Math.abs(n.getX(k))+Math.abs(n.getY(k))+Math.abs(n.getZ(k))-1
    if(kind==='ice')shade*=.87+.53*facet
    if(kind==='brick')shade*=.91+.433*facet
    if(kind==='wood'&&Math.abs(n.getComponent(k,w>=h&&w>=d?0:h>=d?1:2))>.57)shade*=1.59
    colors.push(shade,shade,shade)
  }
  geo.setAttribute('uv',new T.Float32BufferAttribute(texture,2))
  geo.setAttribute('color',new T.Float32BufferAttribute(colors,3))
  if(id===K.paint)geo.setAttribute('wound',new T.BufferAttribute(new Float32Array(p.count),1))
  geo.clearGroups();geo.addGroup(0,p.count,0)
  const axis=w>=h&&w>=d?new T.Vector3(1,0,0):h>=d?new T.Vector3(0,1,0):new T.Vector3(0,0,1)
  const surface=chip&&(id===K.brick||id===K.black||id===K.base)?16:chip&&kind==='wood'?17:id
  return {mat:mats[surface],kind,centre,axis,rot:new T.Quaternion(),size,sides:size.toArray().sort((a,b)=>b-a),
    geo,shape:hull?'other':'box',depth:0,slot:'offcut',tag:{name:media[id].label,mode:'fallen',material:kind,from:b.name}}
}

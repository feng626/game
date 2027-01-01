import * as T from 'three'
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js'
import {RoundedBoxGeometry} from 'three/examples/jsm/geometries/RoundedBoxGeometry.js'
import {endGrain,signalPaint,frostedFruit} from './materials.js'
import {paintGate,silkPaper,paintedSign} from './patina.js'
import {V} from './environment.js'
import {noise,clamp} from '../snow/ice.js'

const up=V(0,1,0)
export const colors={red:0xa71e0d,cream:0xffdfab,orange:0xe86b15,rust:0x903d21,iron:0x303940,black:0x141c20,white:0xfffafa,amber:0xe6a331,grey:0x596570,blue:0x20707c}
export function craft(tex){
  // Keep a compact map from rendered triangle ranges back to the parts
  // before batching. Only scenery takes part, never hands or characters.
  const parts=new WeakMap(),zones=[],extras=[],additions=[],owners=new WeakMap()
  let reading=false
  const std=(opt={})=>new T.MeshStandardMaterial({roughness:.85,metalness:0,...opt})
  const norm=n=>new T.Vector2(n,n)
  const color=std({vertexColors:true,normalMap:tex.wear,normalScale:norm(.067)})
  const m={
    brick:std({map:tex.brick,normalMap:tex.brickN,normalScale:norm(.91),color:0xf9d4b9}),
    darkbrick:std({map:tex.brick,normalMap:tex.brickN,normalScale:norm(1.04),color:0x998a78}),
    plaster:std({map:tex.stucco,color:0xd0c8b4}),
    timber:std({map:tex.wood,normalMap:tex.woodN,normalScale:norm(.44),color:0x927661}),
    teal:std({map:tex.wood,normalMap:tex.woodN,normalScale:norm(.52),color:0x276a65}),
    oak:std({map:tex.oak,normalMap:tex.woodN,normalScale:norm(.25),color:0xc7936c}),
    floor:std({map:tex.wood,normalMap:tex.woodN,normalScale:norm(.35),color:0x8a6c54}),
    bark:std({map:tex.bark,normalMap:tex.barkN,normalScale:norm(.79),color:0xd1b89d}),
    birch:std({map:tex.bark,normalMap:tex.barkN,normalScale:norm(.36),roughness:.83}),
    snow:std({map:tex.base,normalMap:tex.normal,normalScale:norm(.32),roughness:.88,color:0xedf6ff}),
    glass:std({color:0xffd497,emissive:0xff862b,emissiveIntensity:.42,roughness:.35,metalness:.24}),
    lantern:std({color:0xdf220a,emissive:0xff2601,emissiveIntensity:.26,roughness:.62}),
    lamp:std({color:0xe1ddc9,emissive:0xffbb4a,emissiveIntensity:.137,roughness:.32}),
    sheet:std({color:0x506576,metalness:.37,normalMap:tex.wear,normalScale:norm(.25)}),
    metal:std({color:0x839097,metalness:.65,roughness:.49,normalMap:tex.wear,normalScale:norm(.18)}),
    ice:std({color:0xb6d0dd,metalness:.325,roughness:.154,envMapIntensity:1.263}),
    tile:std({color:0x445058,normalMap:tex.wear,normalScale:norm(.23)}),
  }
  m.roundwood=endGrain(std,tex)
  m.signal=signalPaint(std,tex)
  m.apple=frostedFruit(std,tex)
  m.gate=paintGate(m.teal.clone(),tex)
  m.birch.onBeforeCompile=s=>{
    s.vertexShader='varying vec3 stem;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nstem=position;')
    s.fragmentShader='varying vec3 stem;\n'+s.fragmentShader.replace('#include <map_fragment>',`
      vec3 original=texture2D(map,vMapUv).rgb;
      float grain=dot(original,vec3(.39,.53,.08));
      float scars=texture2D(map,vMapUv.yx*vec2(3.61,.61)+vec2(stem.y*.021,0.)).g;
      float ash=smoothstep(.008,.087,scars*.61+.39*grain);
      float flake=smoothstep(.013,.074,grain*.81+scars*.19);
      float pale=clamp(.19+.63*ash+.21*flake+.19*grain,.08,1.);
      float paper=smoothstep(.34,1.38,stem.y+.96*(scars-.16));
      float dark=smoothstep(.004,.055,scars)*smoothstep(.002,.044,grain);
      diffuseColor.rgb=mix(original*vec3(1.,.91,.82),vec3(.89,.871,.799)*pale,
        mix(.11,.97,paper)*mix(.1,1.,dark));
    `)
  }
  silkPaper(m.lantern,tex)
  m.gilt=std({color:0xae7737,metalness:.596,roughness:.52,normalMap:tex.wear,normalScale:norm(.198)})
  m.cord=std({color:0xa5190f,roughness:.843,normalMap:tex.wear,normalScale:norm(.38)})
  m.glass.onBeforeCompile=s=>{
    s.uniforms.iceDust={value:tex.height}
    s.uniforms.glint={value:tex.env}
    s.vertexShader='varying vec2 tUV;\n'+s.vertexShader.replace('#include <begin_vertex>', '#include <begin_vertex>\ntUV=uv;')
    s.fragmentShader='uniform sampler2D iceDust,glint; varying vec2 tUV;\n'+s.fragmentShader.replace('#include <opaque_fragment>',`
      // Clear patches in the centre reflect the winter sky. Rime clusters
      // on the inside of each sash, especially at its bottom corners.
      vec2 q=tUV;
      float pane=fract(q.x*4.);
      float side=min(pane,1.-pane);
      float above=min(abs(q.y-.642),abs(q.y-.19));
      float edge=min(side*.74,min(q.y,min(1.-q.y,above))*1.53);
      float coarse=texture2D(iceDust,vec2(q.x*4.218,q.y*1.79)).r;
      float micro=texture2D(iceDust,q*vec2(13.147,7.238)).r;
      float f=.57*coarse+.43*micro;
      vec3 ray=inverseTransformDirection(reflect(-normalize(vViewPosition),normal),viewMatrix);
      vec2 uv=equirectUv(ray);
      uv.xy+=.0021*vec2(micro-.5,coarse-.5)+vec2(.0016*cos(5.42*floor(q.x*4.)),.001);
      vec3 image=textureLod(glint,uv,1.+1.13*f).rgb;
      float frost=smoothstep(.476,.768,f+.028+.125*(1.-q.y)-edge*2.29);
      float film=smoothstep(.21,.68,f+.4-q.y*.535-edge*4.51);
      float reveal=smoothstep(.36,.487,abs(q.x-.5)+.062*sin(q.y*4.)+.047*ray.x);
      float folds=.68+.151*cos(156.*q.x+2.*q.y)+.126*cos(97.*q.x+q.y);
      vec3 house=mix(vec3(.021,.03,.04),vec3(.143,.039,.016)*folds,reveal);
      float incidence=1.-abs(dot(normal,normalize(vViewPosition)));
      vec3 reflection=image*vec3(.315,.43,.489)+vec3(.012,.022,.026);
      vec3 lit=house+reflection*(.67+.74*incidence);
      vec3 rime=vec3(.456,.541,.607);
      outgoingLight=mix(lit,rime,frost*.693+film*.238)*(1.-.24*smoothstep(.85,1.,q.y));
      #include <opaque_fragment>`)
  }
  for(const material of [m.brick,m.darkbrick,m.plaster]){
    material.onBeforeCompile=s=>{
      s.uniforms.dirt={value:tex.height}
      s.vertexShader='varying vec3 faceXYZ;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nfaceXYZ=position;')
      s.fragmentShader='uniform sampler2D dirt; varying vec3 faceXYZ;\n'+s.fragmentShader.replace('#include <map_fragment>',`#include <map_fragment>
        vec2 uv=vec2(faceXYZ.x+faceXYZ.z,faceXYZ.y);
        float mottled=texture2D(dirt,uv*.183).r;
        float streak=texture2D(dirt,uv*vec2(.97,.103)).r;
        float splash=smoothstep(.59,.81,.74*mottled+.26*streak);
        float wet=1.-smoothstep(.066,1.31,faceXYZ.y+.443*(mottled-.49));
        float roof=smoothstep(2.95,3.78,faceXYZ.y+streak*.215)*(1.-smoothstep(3.75,4.63,faceXYZ.y));
        diffuseColor.rgb*=.794+.37*mottled+.151*(streak-.477);
        diffuseColor.rgb*=1.-.462*wet-.391*roof;
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.537,.493,.425),splash*(.12+.197*wet));
      `)
    }
  }
  const decals=new Map()
  function art(text,fg,bg,w,h,border=false,font='sans-serif'){
    const id=[text,fg,bg,w,h,border,font].join()
    if(decals.has(id))return decals.get(id)
    const c=document.createElement('canvas'),ctx=c.getContext('2d')
    c.width=Math.max(128,Math.round(896*Math.min(1,w/h)))
    c.height=Math.max(128,Math.round(896*Math.min(1,h/w)))
    if(bg){ctx.fillStyle=bg;ctx.fillRect(0,0,c.width,c.height)}
    if(border){
      ctx.strokeStyle=fg;ctx.lineWidth=Math.min(c.width,c.height)*.023
      const b=ctx.lineWidth*2;ctx.strokeRect(b,b,c.width-2*b,c.height-2*b)
    }
    ctx.textBaseline='middle';ctx.textAlign='center';ctx.fillStyle=fg
    const vert=h>w*1.62
    if(vert){
      const space=(c.height*.87)/text.length
      ctx.font='800 '+Math.min(c.width*.78,space*.95)+'px '+font
      for(let i=0;i<text.length;i++)ctx.fillText(text[i],c.width*.5,c.height*.07+space*(i+.5))
    }else{
      ctx.font='800 '+Math.min(c.height*.748,c.width*.867/(text.length*.95))+'px '+font
      ctx.fillText(text,c.width*.5,c.height*.546,c.width*.898)
    }
    const map=new T.CanvasTexture(c)
    map.colorSpace=T.SRGBColorSpace;map.anisotropy=4
    const mat=std({map,transparent:!bg,alphaTest:.25,polygonOffset:true,polygonOffsetFactor:-1})
    if(bg&&w>.205&&h>.156)paintedSign(mat,tex,w,h,border&&w>.42&&h>.241)
    decals.set(id,mat);return mat
  }
  function kit(parent,x=0,y=0,z=0,yaw=0,indexed=false){
    let form,slot,substance,joint
    function mark(tag,section='',material,connection){
      form=tag;slot=section;substance=material;joint=connection
    }
    const root=new T.Group();root.position.set(x,y,z);root.rotation.y=yaw;parent.add(root)
    // A render batch may hold pieces from many independent structures.
    // Keep provenance on the ranges, not on the material or the draw call.
    let zone=owners.get(parent)
    owners.set(root,zone)
    function site(name,opt={}){
      if(name&&typeof name==='object')zone=name
      else if(name&&opt.addition)additions.push(zone={name,root,boxes:[],...opt})
      else if(name&&opt.extra)extras.push(zone={name,root,boxes:[],...opt})
      else if(name)zones.push(zone={id:zones.length,name,root,boxes:[],...opt})
      else zone=name
      owners.set(root,zone)
      return zone
    }
    const chunks=new Map()
    function use(g,mat,desc){
      // Destructible meshes have contiguous triangle ranges for each
      // material. Costumes have no removable faces and keep the original
      // shared vertices, UV seams and skin attributes on their joints.
      if(indexed&&!g.index){
        const n=g.attributes.position.count
        const ix=n>65535?new Uint32Array(n):new Uint16Array(n)
        for(let i=0;i<n;i++)ix[i]=i
        g.setIndex(new T.BufferAttribute(ix,1))
      }else if(!indexed&&g.index)g=g.toNonIndexed()
      if(desc)g.userData.buildPart=desc
      const pos=g.attributes.position
      if(!mat?.isMaterial){
        const a=new Float32Array(pos.count*3),c=new T.Color(mat)
        for(let i=0;i<pos.count;i++){a[3*i]=c.r;a[i*3+1]=c.g;a[i*3+2]=c.b}
        g.setAttribute('color',new T.BufferAttribute(a,3));mat=color
      }
      if(!chunks.has(mat))chunks.set(mat,[])
      chunks.get(mat).push(g)
    }
    function add(g,c,x,y,z,ax=0,ay=0,az=0,info){
      let desc
      if(reading){
        const a=g.parameters
        // Non-primitive sheets, arches and carved ice must use their
        // actual vertices. A PlaneGeometry can be a 25 m cliff here.
        if(!info&&zone&&(!a||g.type!=='CylinderGeometry'||a.heightSegments>1||a.openEnded||a.thetaLength<6.27)){
          g.computeBoundingBox()
          const off=g.boundingBox.getCenter(V()),size=g.boundingBox.getSize(V())
          info=['surface',size.x,size.y,size.z,off]
        }
        if(!info&&a){
          if(g.isBoxGeometry||a.width&&a.height&&a.depth)info=['box',a.width,a.height,a.depth]
          else if(a.radiusTop!==undefined){
            const r=Math.max(a.radiusTop,a.radiusBottom)
            info=['rod',2*r,a.height,2*r]
          }else if(g.type==='PlaneGeometry')info=['paper',a.width,a.height,.004]
        }
        if(info||form){
          const q=ax?.isQuaternion?ax.clone():new T.Quaternion().setFromEuler(new T.Euler(ax,ay,az,'YZX'))
          let offset=info?.[4]?.applyQuaternion(q)
          if(!info){
            g.computeBoundingBox()
            offset=g.boundingBox.getCenter(V()).applyQuaternion(q)
            const w=g.boundingBox.getSize(V())
            info=['other',w.x,w.y,w.z]
          }
          const [shape,w,h,d]=info
          desc={shape,zone,sheet:g.userData.sheet,ratio:shape==='rod'&&a?.radiusBottom?a.radiusTop/a.radiusBottom:1,w,h,d,x:x+(offset?.x||0),y:y+(offset?.y||0),z:z+(offset?.z||0),q,form,slot,substance,joint,tint:typeof c==='number'?c:undefined}
        }
      }
      if(ax?.isQuaternion)g.applyQuaternion(ax)
      else {if(ax)g.rotateX(ax);if(az)g.rotateZ(az);if(ay)g.rotateY(ay)}
      g.translate(x,y,z)
      use(g,c,desc)
    }
    function box(x,y,z,w,h,d,c,ax=0,ay=0,az=0,r=0){
      let geo
      if(c===m.teal&&h>1.76&&w>.913){
        c=m.gate
        const boards=[]
        for(let j=0;j<12;j++){
          const plank=new RoundedBoxGeometry(w/12-.0017,h,d,1,Math.min(.008,d*.18))
          plank.translate(((j+.5)/12-.5)*w,0,0)
          boards.push(plank)
        }
        // The join is rebated. A straight sight line between the two
        // leaves should hit the stop behind them, not pass into the room.
        boards.push(new T.BoxGeometry(w-.006,h-.006,d-.011).toNonIndexed())
        geo=mergeGeometries(boards)
        const {uv,position:p}=geo.attributes
        for(let i=0;i<p.count;i++)uv.setXY(i,p.getX(i)/w,p.getY(i)/h)
      }else geo=r?new RoundedBoxGeometry(w,h,d,1,r):new T.BoxGeometry(w,h,d)
      if(c?.isMaterial&&c.map&&c!==m.gate){
        const p=geo.attributes.position,n=geo.attributes.normal,uv=geo.attributes.uv
        const k=c===m.brick||c===m.darkbrick?.353:c===m.snow?.372:.5
        for(let i=0;i<p.count;i++){
          const X=x+p.getX(i),Y=y+p.getY(i),Z=z+p.getZ(i)
          const a=Math.abs(n.getX(i)),b=Math.abs(n.getY(i)),v=b>.64?Z:Y
          const u=a>.64?Z:X
          if((c===m.teal||c===m.oak||c===m.timber)&&h>w&&h>d)uv.setXY(i,v*k,u*k)
          else uv.setXY(i,u*k,v*k)
        }
      }
      add(geo,c,x,y,z,ax,ay,az,['box',w,h,d])
    }
    const pane=(x,y,z,w,h,c,u0,u1,v0,v1)=>{
      const geo=new T.BoxGeometry(w,h,.013)
      const {uv}=geo.attributes
      for(let i=0;i<uv.count;i++)
        uv.setXY(i,u0+(u1-u0)*uv.getX(i),v0+(v1-v0)*uv.getY(i))
      add(geo,c,x,y,z,0,0,0,['box',w,h,.013])
    }
    const cyl=(x,y,z,r,h,c,ax=0,ay=0,az=0,n=14,rt=r)=>add(new T.CylinderGeometry(rt,r,h,n),c,x,y,z,ax,ay,az)
    const ball=(x,y,z,w,h,d,c,n=10,rz=0)=>add(new T.SphereGeometry(1,n,Math.max(5,Math.floor(n*.7))).scale(w,h,d),c,x,y,z,0,0,rz,['round',w*2,h*2,d*2])
    const beam=(a,b,r,c,n=7,rt=r)=>{
      const axis=V(...b).sub(V(...a))
      add(new T.CylinderGeometry(rt,r,axis.length(),n),c,(a[0]+b[0])/2,(a[1]+b[1])/2,(a[2]+b[2])/2,new T.Quaternion().setFromUnitVectors(up,axis.normalize()))
    }
    const pipe=(points,r,c,n=14)=>add(new T.TubeGeometry(new T.CatmullRomCurve3(points.map(p=>V(...p))),n,r,6),c,0,0,0)
    function sign(text,x,y,z,w,h,fg='#f9c556',bg='#bf1909',border=false,ry=0,rz=0){
      const face=art(text,fg,bg,w,h,border,'STKaiti, Kaiti SC, serif')
      add(new T.PlaneGeometry(w,h),face,x,y,z,0,ry,rz,['paper',w,h,.004])
      return face
    }
    function finish(cast=true){
      for(const [mat,pieces] of chunks){
        const mesh=new T.Mesh(pieces.length===1?pieces[0]:mergeGeometries(pieces),mat)
        if(reading){
          const rows=[]
          let start=0
          for(const geo of pieces){
            const count=geo.attributes.position.count
            const desc=geo.userData.buildPart
            if(desc){
              rows.push({start,count,desc})
              delete geo.userData.buildPart
            }
            start+=count
          }
          if(rows.length)parts.set(mesh.geometry,rows)
        }
        mesh.castShadow=cast;mesh.receiveShadow=true;root.add(mesh)
      }
      chunks.clear();return root
    }
    return {root,add,use,box,pane,cyl,beam,ball,pipe,sign,finish,mark,site}
  }
  const costume=(parent,x,y,z,yaw)=>kit(parent,x,y,z,yaw,true)
  return {kit,costume,m,tex,art,std,parts,zones,extras,additions,season:[],recordParts(flag){reading=flag}}
}

import * as T from 'three'
import {TAU} from '../snow/road.js'
import {clamp} from '../snow/ice.js'
const V=(...p)=>new T.Vector3(...p)
const mix=(a,b,t)=>a+(b-a)*t
const smooth=x=>{const t=clamp(x);return t*t*(3-2*t)}

// Each row is a cross-section of the fish, ordered from the root of the
// caudal fin to the mouth. Separate dorsal and ventral profiles give the
// carp its deeper shoulders, narrow caudal peduncle and a low-set mouth.
const sections=[
  [-.326,.043,-.036,.018],[-.29,.055,-.043,.029],[-.237,.078,-.062,.047],
  [-.146,.117,-.093,.068],[-.024,.153,-.119,.087],[.095,.171,-.124,.089],
  [.183,.157,-.118,.084],[.233,.136,-.113,.077],[.292,.109,-.099,.071],
  [.353,.081,-.082,.059],[.417,.039,-.068,.04],[.461,.008,-.046,.018],[.467,-.011,-.025,.006]
]
function bodyGeometry(index){
  const count=36,p=[],uv=[],idx=[]
  const height=[1.127,.913,.837][index]
  for(let i=0;i<sections.length;i++){
    const [x,top,bottom,r]=sections[i]
    for(let j=0;j<=count;j++){
      const a=j*TAU/count,h=Math.cos(a)
      const y=((top+bottom)+(top-bottom)*h)*height*.5
      p.push(x,y,r*Math.sin(a)*(1-.134*h))
      uv.push(x+.5,h*.5+.5)
      if(!i||!j)continue
      const d=i*(count+1)+j,b=d-count-1
      idx.push(b-1,b,d,d,d-1,b-1)
    }
  }
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(p,3))
  geo.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
  geo.setIndex(idx);geo.computeVertexNormals()
  return geo
}
function skin(c,type,braised=false){
  const m=c.std({roughness:.24,metalness:.29,envMapIntensity:1.19,side:T.DoubleSide})
  m.onBeforeCompile=s=>{
    s.uniforms.braised={value:braised?1:0}
    s.uniforms.backTone={value:new T.Color([0x424d44,0x4d4725,0x2d4657][type])}
    s.uniforms.scaleTone={value:new T.Color([0xb8b192,0xc69048,0xaab8c0][type])}
    s.vertexShader='varying vec2 pattern;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\npattern=uv;')
    s.fragmentShader='uniform float braised; uniform vec3 backTone,scaleTone; varying vec2 pattern;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      vec2 scaleUV=vec2(pattern.x*27.,pattern.y*11.);
      float row=floor(scaleUV.y);
      scaleUV.x+=.5*mod(row,2.);
      vec2 scaleP=fract(scaleUV)-vec2(.482,.5);
      float grain=fract(sin(dot(floor(scaleUV),vec2(83.17,151.5)))*7311.37);
      float edge=smoothstep(.311,.472,length(scaleP*vec2(.856,1.09)));
      float stripe=smoothstep(.407,.459,pattern.y)*(1.-smoothstep(.47,.55,pattern.y));
      float brow=pattern.x-.774-.106*pow(abs(pattern.y-.47),1.16);
      float skull=smoothstep(-.083,.011,brow);
      float gill=1.-smoothstep(.002,.012,abs(brow-.01));
      float scaleTint=.796+.27*grain-.23*edge+.336*smoothstep(.233,.401,-scaleP.y);
      vec3 base=mix(vec3(.807,.73,.597),scaleTone,smoothstep(.031,.414,pattern.y));
      base=mix(base,backTone,smoothstep(.51,.991,pattern.y));
      base*=mix(scaleTint,1.-.26*pattern.y,skull);
      base*=1.-.476*gill-.134*stripe*(1.-skull);
      if(braised>.5){
        vec2 p=pattern;
        float streak=abs(fract((p.x+.087*p.y)*10.7)-.5);
        float slit=(1.-smoothstep(.022,.073,streak))*smoothstep(.21,.25,p.x)*(1.-smoothstep(.61,.74,p.x))*
          smoothstep(.182,.31,p.y)*(1.-smoothstep(.79,.93,p.y));
        vec3 soy=mix(vec3(.612,.182,.029),vec3(.134,.026,.008),smoothstep(.2,.9,p.y)*.77+grain*.177);
        base=mix(soy*(.767+.169*scaleTint+.121*grain-.33*gill),vec3(.933,.582,.224),slit);
      }
      diffuseColor.rgb=base;
    `)
  }
  return m
}
function carp(c,index,braised=false){
  const root=new T.Group(),detail=c.kit(root)
  const body=new T.Mesh(bodyGeometry(index),skin(c,index,braised))
  root.add(body)
  const tint=braised?0x833416:[0x796348,0xa05d27,0x6d737c][index]
  const fins=c.std({color:tint,roughness:.48,side:T.DoubleSide,vertexColors:true})
  const v=[],colors=[]
  const vertex=(p,w)=>{v.push(...p);colors.push(w,w,w)}
  const fin=(a,b,edge,step=14)=>{
    const start=V(...a),end=V(...b)
    const line=new T.CatmullRomCurve3(edge.map(p=>V(...p)))
    for(let j=0;j<step;j++){
      const from=j/step,to=(j+1)/step
      const p=start.clone().lerp(end,from).toArray(),q=start.clone().lerp(end,to).toArray()
      const r=line.getPoint(from).toArray(),s=line.getPoint(to).toArray()
      vertex(p,.46);vertex(q,.56);vertex(r,1.45);vertex(q,.75);vertex(s,.89);vertex(r,1.34)
    }
  }
  fin([-.31,-.03,0],[-.31,.035,0],[[-.47,-.109,0],[-.521,-.105,.002],[-.442,-.017,-.007],[-.446,.022,.009],[-.522,.133,0],[-.477,.119,0]],27)
  const k=[1.127,.913,.837][index]
  fin([-.19,.079*k,0],[.137,.152*k,0],[[-.224,.139*k,0],[-.113,.154*k,.003],[.069,.254*k,0],[.123,.19*k,0]],21)
  fin([-.211,-.063*k,0],[-.122,-.084*k,0],[[-.276,-.147*k,0],[-.208,-.133*k,0],[-.141,-.096*k,0]],9)
  const iris=c.std({color:0xc69e57,metalness:.33,roughness:.12}),eye=c.std({color:0x090e0f,roughness:.071,metalness:.24})
  for(const s of [-1,1]){
    fin([.179,-.04,.081*s],[.23,-.018,.076*s],[[.006,-.103,.147*s],[.049,-.123,.151*s],[.122,-.071,.13*s],[.2,-.032,.112*s]],13)
    fin([.006,-.089*k,.043*s],[.085,-.093*k,.043*s],[[-.094,-.175,.058*s],[-.06,-.173,.067*s],[.05,-.113,.064*s]],9)
    detail.ball(.354,.024,.056*s,.028,.027,.009,tint,16)
    detail.ball(.355,.024,.061*s,.023,.021,.009,iris,18)
    detail.ball(.357,.025,.068*s,.0137,.014,.0065,eye,18)
    detail.ball(.362,.032,.074*s,.0048,.0048,.002,0xf5f5e8,9)
    detail.pipe([[.295,.057*k,.058*s],[.267,.009,.077*s],[.267,-.037,.074*s],[.3,-.083*k,.042*s]],.0034,0x534734,13)
    if(index===1)detail.pipe([[.457,-.024,.022*s],[.42,-.058,.042*s],[.385,-.095,.046*s]],.0027,0xaa7846)
  }
  detail.ball(.46,-.014,0,.018,.009,.029,0xbd8b64,16)
  detail.ball(.459,-.03,0,.017,.008,.026,0xab7659,16)
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(v,3))
  geo.setAttribute('color',new T.Float32BufferAttribute(colors,3))
  geo.computeVertexNormals()
  const fan=new T.Mesh(geo,fins)
  detail.finish(false);root.add(fan)
  root.visible=false
  root.userData.carp=index
  root.traverse(o=>{o.userData.visualOnly=true})
  const bend=[body,fan].map(o=>[o.geometry.attributes.position,o.geometry.attributes.position.array.slice()])
  function wriggle(t){
    for(const [pos,source] of bend){
      for(let j=0;j<pos.count;j++){
        const x=source[j*3],d=clamp((.19-x)/.718),u=d*d
        const a=.54*u*Math.sin(29.1*t+4.9*d)
        pos.setXYZ(j,x+.18*(1-Math.cos(a)),source[3*j+1]+.039*u*Math.sin(t*19.49+2*d),source[3*j+2]+.29*Math.sin(a))
      }
      pos.needsUpdate=true
    }
  }
  return {root,wriggle}
}

// Use a still copy of the lake carp, including its barbels, gills and
// scales. Bake each mesh into the host basket's material batch. The live
// catch can then flex its own vertex arrays without disturbing the stall.
const fishCounter=new WeakMap(),kitchen=new WeakMap()
export function stillCarp(k,c,x,y,z,size,roll=-1.41,turn=0,braised=false){
  const stock=braised?kitchen:fishCounter
  if(!stock.has(c))stock.set(c,carp(c,1,braised).root)
  const pose=new T.Quaternion().setFromEuler(new T.Euler(roll,turn,0,'YXZ'))
  stock.get(c).traverse(o=>{
    if(!o.isMesh)return
    const geo=o.geometry.clone().scale(size,size,size)
    k.add(geo,o.material,x,y,z,pose,0,0,['other',size,.19*size,.32*size])
  })
}

export function landing(parent,c){
  const live=[0,1,2].map(i=>carp(c,i))
  for(const item of live)parent.add(item.root)
  const mouth=V()
  // The taut line lifts the fish head first, pauses just above the hole
  // and swings sideways over the pail. No instant jump through the ice.
  return (f,p,bx,bz,level,side,along)=>{
    const chosen=f?.phase==='caught'&&f.t<2.194?live[f.fish]:null
    for(const item of live)item.root.visible=item===chosen
    if(!chosen)return
    const {root}=chosen,s=f.t
    const rise=smooth(s/.502),move=smooth((s-1.216)/.836),drop=smooth((s-1.91)/.28)
    const len=(f.cm||30)*.01
    const x=p.x-.119*side-.271*along,z=p.z-.119*along+.271*side
    root.scale.setScalar(len)
    const y=level-.51*len+(.603+.5*len)*rise+.081*Math.sin(s*6.78)*rise-.292*drop
    root.position.set(mix(mix(p.x,x,rise),bx,move),y,mix(mix(p.z,z,rise),bz,move))
    root.rotation.set(.063*Math.sin(13*s),-f.yaw+.231*Math.sin(s*9.32),1.386-.364*Math.sin(s*5.62)+.127*Math.cos(24*s),'YXZ')
    chosen.wriggle(s)
    root.updateMatrixWorld()
    return mouth.set(.46,-.014,0).applyMatrix4(root.matrixWorld)
  }
}

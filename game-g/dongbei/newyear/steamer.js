import * as T from 'three'
import {random} from '../../snow/ice.js'
import {porcelain,dumpling} from './props.js'
import {marketProduce} from './produce.js'

const {PI,sin,cos,sqrt}=Math
export const basket={x:.368,z:-.123,y:.062}

// Split cabbage ribs, chopped pork and scallions. They share a single
// material with the body of the mince, even on the close-up wrapper.
const dressing=new T.MeshStandardMaterial({vertexColors:true,roughness:.38,envMapIntensity:.81})
export function stuffing(k,x,y,z,r,h,seed){
  const rand=random(seed)
  const colors=[0xa2583c,0x893820,0xad5033,0xb17451,0xd69b6f,0xf1d19c,0xe1a780,0x929036,0xe7ce89,0x6c7727]
  const tint=new T.Color()
  function chunk(mesh,base,u,v,w,a,b){
    const vtx=mesh.attributes.position
    const col=new T.Float32BufferAttribute(new Float32Array(vtx.count*3),3)
    for(let j=0;j<vtx.count;j++){
      const px=vtx.getX(j),py=vtx.getY(j),pz=vtx.getZ(j)
      const n=sin(px*421+py*342+pz*167)+cos(pz*426-py*275)
      const amp=1+.098*n
      vtx.setXYZ(j,px*amp,py*amp,pz*amp)
      tint.setHex(base).multiplyScalar(.841+.131*n+.08*sin(px*188+py*462))
      col.setXYZ(j,tint.r,tint.g,tint.b)
    }
    mesh.setAttribute('color',col);mesh.computeVertexNormals()
    k.add(mesh,dressing,x+u,y+v,z+w,a,b)
  }
  const core=new T.SphereGeometry(1,33,24).scale(r,h*.726,r*.69)
  chunk(core,0xa65936,0,.34*h,0,0,0)
  for(let j=0;j<156;j++){
    const f=2.4*j,a=r*sqrt((j+.36)/156),s=r*(.078+.109*rand())
    const u=a*sin(f),w=a*cos(f)*.682
    const b=h*(.417+.68*sqrt(Math.max(0,1-(a/r)**2)))+.47*s*rand()
    const index=Math.floor(rand()*colors.length)
    const piece=index>6&&j%3===0?new T.TorusGeometry(s*.564,s*.214,5,9):
      new T.IcosahedronGeometry(s,index<5?1:0).scale(.81,.553,index>6?1.672:1.084)
    chunk(piece,colors[index],u,b,w,1.42*rand(),f)
  }
}

// A softly woven bamboo band, with bundled reeds running around the outer
// lip. The raised lid and the open well are physically separate meshes.
export function steamer(c,parent){
  const {m}=c
  const stand=c.kit(parent)
  const matt=c.std({normalMap:c.tex.woodN,normalScale:new T.Vector2(.25,.24),roughness:.791})
  matt.onBeforeCompile=s=>{
    s.uniforms.pulp={value:c.tex.height}
    s.vertexShader='varying vec3 cane;\n'+s.vertexShader.replace('#include <begin_vertex>',
      '#include <begin_vertex>\ncane=position;')
    s.fragmentShader='varying vec3 cane;uniform sampler2D pulp;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 st=vNormalMapUv*vec2(4.451,.167);
      float f=texture2D(pulp,st).r;
      float fray=texture2D(pulp,vec2(st.x*.39,st.y*8.)).r;
      float n=texture2D(pulp,cane.xz*5.+vec2(.3,.61)*cane.y).r;
      float vein=.5+.5*sin(st.y*475.+fray*4.21+.2*cos(st.x*9.));
      vec3 bamboo=mix(vec3(.294,.136,.04),vec3(.919,.605,.265),.43*f+.49*fray+.1*vein);
      diffuseColor.rgb=bamboo*(.719+.26*n+.123*vein)*(.731+.268*smoothstep(.0,.072,cane.y));
    `)
  }
  const roll=stand
  roll.cyl(.013,.094,-.262,.025,.292,m.timber,0,0,PI/2,27)
  roll.cyl(.013,.096,-.262,.033,.231,matt,0,0,PI/2,36)
  for(const d of [-1,1]){
    roll.cyl(.013+.143*d,.095,-.262,.018,.071,m.oak,0,0,PI/2,22)
    roll.cyl(.013+.166*d,.095,-.262,.021,.015,0x6b3522,0,0,PI/2,21)
  }
  porcelain(stand,-.402,.063,-.228,.122,.768)
  stuffing(stand,-.403,.121,-.228,.089,.082,552)
  const dust=random(5524)
  for(let i=0;i<99;i++){
    const d=i*1.612,a=sqrt(dust())*.339,r=.00099+dust()**3*.005
    stand.ball(-.121+sin(d)*a,.063,.061+.842*a*cos(d),r,.00146,r*.788,0xefdfbd,6)
  }
  stand.finish()
  const bowl=c.kit(parent,basket.x,basket.y,basket.z)
  const lathe=(k,list,mat)=>k.add(new T.LatheGeometry(list.map(p=>new T.Vector2(...p)),60),mat,0,0,0)
  const ties=(k,y,h)=>{
    for(let j=0;j<8;j++){
      const a=PI*.25*j
      for(const d of [-1,1])k.box(.189*sin(a+.029*d),y,.189*cos(a+.029*d),.004,h,.004,0x8d5928,0,a,0,.001)
    }
  }
  lathe(bowl,[[.163,0],[.184,.001],[.186,.008],[.186,.135],[.184,.141],[.174,.141],
    [.172,.13],[.171,.014],[.163,0]],matt)
  bowl.cyl(0,.093,0,.174,.012,0x613919,0,0,0,45)
  for(let j=-7;j<=7;j++)bowl.box(j*.022,.108,0,.019,.014,2*sqrt(.169**2-(j*.022)**2),
    j%2?matt:0xc8995d,0,0,0,.002)
  for(const y of [.014,.029,.116,.129]){
    bowl.add(new T.TorusGeometry(.186,.0031,6,54),0x774320,0,y,0,PI/2)
    bowl.add(new T.TorusGeometry(.186,.0025,6,54),0xcf9650,0,y+.004,0,PI/2)
  }
  ties(bowl,.073,.123)
  bowl.finish()
  const lid=c.kit(bowl.root)
  lathe(lid,[[.181,-.009],[.191,-.007],[.192,.04],[.184,.047],[.17,.046],[.168,.016],[.181,-.009]],matt)
  for(const y of [.003,.037])lid.add(new T.TorusGeometry(.191,.002,5,54),0x8d5727,0,y,0,PI/2)
  ties(lid,.021,.045)
  lid.cyl(0,.015,0,.185,.013,0x58381e,0,0,0,47)
  for(let i=-7;i<=7;i++){
    const len=sqrt(.175**2-(i*.023)**2)
    for(let side=0;side<2;side++){
      const g=new T.PlaneGeometry(.022,len*2,2,45),p=g.attributes.position
      for(let j=0;j<p.count;j++){
        const u=p.getX(j)+i*.023,v=p.getY(j)
        const h=.038-.24*(u*u+v*v)+.0043*cos(v*PI/.023+i*PI+side*PI)
        p.setXYZ(j,u,h,v)
      }
      g.computeVertexNormals()
      lid.add(g,side?matt:0xd3ae6f,0,0,0,0,side*PI/2)
    }
  }
  for(let i=-2;i<=2;i++)lid.pipe([[-.052,.033,i*.006],[-.041,.079,i*.006],
    [.042,.079,i*.006],[.052,.033,i*.006]],.0043,i%2?matt:0x956633,19)
  lid.finish()
  const rolls=[],rows=[],produce=marketProduce(c)
  for(let j=0;j<4;j++){
    const a=j*PI*.5
    const r=c.kit(bowl.root)
    produce.single(r,1,0,0,0,.061,.22+.393*j)
    const w=c.kit(bowl.root)
    dumpling(w,0,0,0,a+PI+.074*cos(j),.882+.04*sin(j))
    for(const q of [r,w]){
      q.root.name=(q===r?'bun ':'dumpling ')+j
    }
    rolls.push(r.finish());rows.push(w.finish())
  }
  return {lid,rows,rolls,produce}
}

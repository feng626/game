import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {quiltedSleeve} from './pastry.js'
import {skinDetail} from '../complexion.js'

const {PI,cos,sin,exp,sqrt}=Math
const bell=(v,centre,r)=>exp(-(((v-centre)/r)**2))
const skin=0xcd9274,nail=0xe0aaa1
const shade=new T.Color(),rose=new T.Color(0xa44e3e)
const materials=new WeakMap()

function finishSkin(c){
  if(materials.has(c))return materials.get(c)
  const mat=c.std({vertexColors:true,roughness:.586,envMapIntensity:.61,
    normalMap:c.tex.wear,normalScale:new T.Vector2(.091,.078)})
  mat.onBeforeCompile=s=>{
    // The colour and fine lines travel with the skin from the extended
    // hand through the pinch. The wood grain and clothing use other maps.
    s.uniforms.pores={value:skinDetail()}
    s.vertexShader='varying vec4 resting;\n'+s.vertexShader.replace('#include <begin_vertex>',`
      #include <begin_vertex>
      resting=vec4(position,0.);
      #ifdef USE_MORPHTARGETS
        resting.w=1.;
      #endif
    `)
    s.fragmentShader='uniform sampler2D pores;varying vec4 resting;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 uvSkin=(resting.xz+resting.y*vec2(-.34,.57))*4.63;
      vec4 d=texture2D(pores,uvSkin);
      float flush=d.b-.49,grain=d.r-.5;
      vec4 fine=texture2D(pores,uvSkin*1.87);
      float speck=max(0.,d.a-.23)*.211;
      float age=texture2D(pores,uvSkin*.69).b-.514;
      diffuseColor.rgb*=vec3(.989,.984,.983)+vec3(.059,.146,.163)*flush+
        vec3(.12,.157,.127)*age+.193*grain+.137*(fine.r-.5)-speck;
      if(resting.w>.5){
        vec2 st=vNormalMapUv;
        float u=abs(st.x-.5)*6.283185;
        float h=1.-pow(clamp(st.y,0.,1.),1.29);
        float top=1.-smoothstep(.45,1.467,u+.31*flush);
        float fold=h+.012*flush+.028*(1.-cos(u*1.07))+.002*grain+.003*sin(11.*u+age*9.);
        float foot=clamp(fwidth(h)*.54,.003,.042);
        float r=min(abs(fold-.456),min(abs(fold-.432),abs(fold-.701)));
        float crease=1.-smoothstep(.001,.006+foot,r);
        float nailBed=length(vec2((h-.872)/.104,u/.753));
        float edge=1.-smoothstep(.016,.18+min(.24,fwidth(nailBed)*.27),abs(nailBed-1.));
        float nail=1.-smoothstep(.812,1.08,nailBed);
        diffuseColor.rgb*=1.-.216*edge-.148*crease*top*(1.-smoothstep(.012,.044,foot));
        float tip=smoothstep(.911,.939,h+.008*u);
        diffuseColor.rgb+=nail*vec3(.133,.099,.08)*(.44+tip);
      }
      totalEmissiveRadiance+=vec3(.026,.007,.003);
    `)
  }
  materials.set(c,mat)
  return mat
}

function tinted(g){
  const a=new T.Float32BufferAttribute(new Float32Array(g.attributes.position.count*3),3)
  g.setAttribute('color',a)
  return a
}

// A tapered wrist, the arch of the metacarpals and four tendons on the
// back of the hand. Dorsal is +Y, fingers extend along -Z.
function palm(c,k,d){
  const geo=new T.SphereGeometry(1,39,33),p=geo.attributes.position,col=tinted(geo)
  for(let i=0;i<p.count;i++){
    const u=p.getY(i),x=p.getX(i),b=p.getZ(i)
    const f=.5+.5*u,w=sqrt(Math.max(.0001,1-u*u))
    const side=d*x/w,top=b/w
    const ridge=cos(13*side+.307+u*.53)+.17*sin(u*23+side*8)
    const tendon=bell(u,.22,.48)*Math.max(0,top)*ridge
    const joint=bell(u,.62,.146)*top
    const thick=.029+.005*bell(side,-.64,.43)*bell(u,-.22,.46)
    const width=.056+.026*f+.025*bell(u,-.71,.21)
    const h=b*thick+.0038*tendon+.004*joint-.004*side*side
    p.setXYZ(i,x*width,h,.031-.159*f)
    shade.setHex(skin).lerp(rose,.085+.282*joint+.049*ridge)
    shade.multiplyScalar(.84+.147*top+.106*tendon-.144*bell(u,.69,.087)-.202*bell(u,-.657,.12))
    col.setXYZ(i,shade.r,shade.g,shade.b)
  }
  geo.computeVertexNormals()
  k.add(geo,finishSkin(c),0,0,0)
  const band=c.std({color:0x704832,roughness:.95,normalMap:c.tex.barkN,normalScale:new T.Vector2(.41,.31)})
  for(const [y,r,b,h] of [[.03,.058,.047,.062],[.008,.059,.048,.012],[.061,.063,.052,.017]]){
    k.add(new T.CylinderGeometry(r,r*.971,h,39).scale(1,1,b/r),band,0,.001,y,PI*.5)
  }
  for(let j=-14;j<=14;j++){
    const a=PI*j/29
    k.beam([.057*sin(a),.0481*cos(a),.013],[.055*sin(a),.047*cos(a),.052],.00141,0x966747,6)
  }
}

// Profiles are continuous across the joints. Each digit bends between
// two measured poses. The nail and its bed belong to the distal segment.
function digit(c,k,open,shut,r,up,channel){
  const n=22,nr=31
  function shape(points){
    const g=new T.PlaneGeometry(1,1,n,nr),p=g.attributes.position,col=tinted(g)
    const curve=new T.CatmullRomCurve3(points.map(v=>new T.Vector3(...v)))
    const outer=new T.Vector3(...up),side=new T.Vector3(),at=new T.Vector3(),normal=new T.Vector3()
    const v=new T.Vector3(),dt=new T.Vector3()
    const nailColor=new T.Color(nail)
    for(let i=0;i<=nr;i++){
      const u=i/nr,t=1-(1-u)**1.29
      curve.getPoint(t,at);curve.getTangent(t,dt)
      side.crossVectors(outer,dt).normalize()
      normal.crossVectors(dt,side)
      outer.copy(normal)
      const pad=bell(t,.847,.115),pip=bell(t,.455,.101),dip=bell(t,.683,.067)
      const crease=bell(t,.459,.022)+.62*bell(t,.704,.016)+.483*bell(t,.436,.019)
      const cap=sqrt(1-clamp(1-t/.15)**2)*sqrt(1-clamp((t-.86)/.14)**2)
      const thick=r*(1.171-.37*t+.099*pad+.071*pip+.053*dip-.033*crease)*cap
      for(let j=0;j<=n;j++){
        const a=(j/n-.5)*2*PI,m=i*(n+1)+j
        const back=cos(a),across=sin(a)
        const bed=clamp((1-((t-.874)/.108)**2-(a/.791)**2)*6)
        const white=bed*clamp((t-.918)*31)
        v.copy(at).addScaledVector(normal,thick*back*(.942+.043*pad)+.00121*bed)
          .addScaledVector(side,thick*across)
        p.setXYZ(m,v.x,v.y,v.z)
        shade.setHex(skin).lerp(rose,.127+.246*pip+.187*dip+.106*pad)
        shade.multiplyScalar(.85+.187*back-.077*crease-.15*bell(t,.13,.181)+.061*pad)
        shade.lerp(nailColor,bed).multiplyScalar(1+white*.226)
        col.setXYZ(m,shade.r,shade.g,shade.b)
      }
    }
    g.computeVertexNormals()
    return {g,tip:curve.getPoint(.877)}
  }
  const a=shape(open),b=shape(shut)
  const geo=a.g
  geo.morphAttributes.position=[b.g.attributes.position]
  geo.morphAttributes.normal=[b.g.attributes.normal]
  const mesh=new T.Mesh(geo,finishSkin(c))
  mesh.castShadow=mesh.receiveShadow=true
  k.root.add(mesh)
  const tip=a.tip.clone()
  mesh.userData.tip=tip;mesh.name=channel
  return v=>{
    mesh.morphTargetInfluences[0]=v
    return tip.lerpVectors(a.tip,b.tip,v)
  }
}
export function workHand(c,parent,d,grasp=false){
  const k=c.kit(parent),r=k.root
  palm(c,k,d)
  const digits=[]
  for(let j=0;j<4;j++){
    const x=d*(j-1.515)*.0268
    const z=[-.091,-.096,-.093,-.08][j],l=[.1,.109,.101,.083][j]
    // The last three fingers support the lower serving chopstick.
    // The index and thumb pinch the upper one independently.
    const support=grasp==='serving'&&j>0
    const points=support?[
      [x*.81,0,z+.023],[x,.002,z-.029],[x-.009,-.029,z-.052],
      [x-.018,-.062,z-.048],[x-.034,-.071,z-.019]
    ]:grasp===true?[
      [x*.78,0,z+.026],[x,.003,-.119],[x,-.022,-.151],[x,-.061,-.147],[x,-.071,-.108]
    ]:[
      [x*.81,0,z+.023],[x,.003,z-.012],[1.075*x,-.002,z-.414*l],
      [1.127*x,-.015,z-.756*l],[1.19*x,-.034,z-l]
    ]
    const flex=grasp===true||support?points:[
      [x*.81,0,z+.023],[x,.003,z-.012],[x,-.008,z-.456*l],
      [x*1.035,-.041,z-.691*l],[x*.946,-.084+(j===3?.011:0),z-.631*l]
    ]
    digits.push(digit(c,k,points,flex,.01476-.00069*j,[0,1,-.14],'finger'+j))
  }
  const a=[[-.026*d,-.003,-.02],[-.063*d,-.013,-.045],[-.082*d,-.032,-.082],[-.101*d,-.045,-.115],[-.108*d,-.063,-.143]]
  const b=grasp===true?[a[0],a[1],[-.069*d,-.039,-.078],[-.056*d,-.044,-.117],[-.041*d,-.026,-.144]]:
    [a[0],a[1],[-.077*d,-.045,-.086],[-.07*d,-.064,-.117],[-.059*d,-.076,-.151]]
  const thumb=digit(c,k,a,b,.02043,[-d,.41,-.04],'thumb')
  k.finish()
  const t0=new T.Vector3(),t1=new T.Vector3(),mid=new T.Vector3()
  function bend(f){
    t0.copy(thumb(f))
    for(let j=0;j<4;j++){
      const tip=digits[j](clamp(f*(1-.067*j)+.043*j))
      if(!j)t1.copy(tip)
    }
    return mid.lerpVectors(t0,t1,.5)
  }
  bend(grasp?1:0)
  return {r,bend,t0,t1}
}

export function tableHand(c,parent,d){
  const hand=workHand(c,parent,d),{r}=hand
  const arm=quiltedSleeve(parent,.093,c)
  const wrist=new T.Vector3(),elbow=new T.Vector3(),pinch=new T.Vector3()
  r.name=d<0?'left hand':'right hand'
  return (point,curl,turn,rise,roll,reach=.675)=>{
    r.visible=!!point
    if(!point){arm();return}
    r.rotation.set(rise,turn*d,roll*d,'YXZ')
    pinch.copy(hand.bend(curl)).applyQuaternion(r.quaternion)
    r.position.copy(point).sub(pinch)
    wrist.set(0,0,.076).applyQuaternion(r.quaternion).add(r.position)
    elbow.set(-.08+d*reach,.082,.857)
    arm(wrist,elbow)
  }
}

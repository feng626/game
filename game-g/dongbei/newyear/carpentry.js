import * as T from 'three'
import {clamp,random} from '../../snow/ice.js'
import {workHand} from './workhands.js'
import {quiltedSleeve} from './pastry.js'

import {pegMotion,xs,z,start,flush,duration,contact} from './hand-motion.js'

const {PI,sin,cos}=Math

export function workbench(c){
  const mat=c.std({normalMap:c.tex.woodN,normalScale:new T.Vector2(.18,.18),roughness:.846})
  const kind={value:0},size={value:1},left={value:new T.Vector3()},right={value:new T.Vector3()}
  mat.onBeforeCompile=s=>{
    Object.assign(s.uniforms,{mode:kind,bun:size,lPalm:left,rPalm:right,
      flour:{value:c.tex.height},grain:{value:c.tex.oak}})
    s.vertexShader='varying vec3 work;\n'+s.vertexShader.replace('#include <begin_vertex>',
      '#include <begin_vertex>\nwork=position;')
    s.fragmentShader='varying vec3 work;uniform vec3 lPalm,rPalm;uniform float mode,bun;uniform sampler2D flour,grain;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 b=work.xz;
        vec2 uv=vec2(b.x*1.83,b.y*.59)+vec2(.173,.42);
        vec3 board=texture2D(grain,uv).rgb;
        float q=texture2D(flour,b*1.91).r;
        float fine=texture2D(flour,b*6.574).r;
        float mark=texture2D(flour,b*vec2(3.561,1.384)).r;
        float ring=sin((b.y+.005*q)*581.+11.2*mark);
        vec3 tint=mix(vec3(.237,.104,.046),vec3(.57,.347,.179),.663*q+.213*mark+.064*ring);
        vec3 surface=tint*(.541+.37*mark+.374*fine)+.246*board;
        float ao=1.;
        if(mode>1.5){
          ao*=.47+.53*smoothstep(.183,.225,length(b-vec2(.368,-.123)));
          ao*=.43+.57*smoothstep(.056,.133,length(b-vec2(-.402,-.228)));
          vec2 d=b-vec2(-.087,.064);
          float a=length(d*vec2(1.,1.182));
          float powder=smoothstep(.477,.744,.417*q+.244*mark+.351*fine+.167-.68*abs(a-.167));
          float dab=smoothstep(.14,.211,a)*(1.-smoothstep(.348,.474,a));
          float drag=texture2D(flour,vec2(3.*d.x+.264*mark,.6*d.y)).r;
          vec3 dust=vec3(.91,.788,.582);
          surface=mix(surface,dust,powder*(.23+.564*dab)*(.41+.588*drag));
          ao*=.36+.64*smoothstep(.078*bun,.168*bun,a);
          float p=length((b-lPalm.xz)*vec2(.9,1.21)),q2=length((b-rPalm.xz)*vec2(.9,1.21));
          ao*=1.-.484*max(1.-smoothstep(.04,.127+lPalm.y*.41,p),1.-smoothstep(.04,.127+rPalm.y*.41,q2));
        }else if(mode>.5){
          vec2 d=abs(b-vec2(-.098,.058))-vec2(.384,.095);
          vec2 e=abs(b-vec2(.235,.011))-vec2(.073,.281);
          ao*=.341+.659*smoothstep(-.002,.044,min(max(d.x,d.y),max(e.x,e.y)));
        }
        diffuseColor.rgb=surface*ao*(.888+.197*mark);
      `)
  }
  return {mat,pose(mode,a,b,scale){
    kind.value=mode
    if(!a)return
    left.value.copy(a);right.value.copy(b);size.value=scale
  }}
}

function tool(c,parent){
  const k=c.kit(parent),{m}=c
  const steel=c.std({color:0x55534d,metalness:.727,roughness:.445,
    normalMap:c.tex.wear,normalScale:new T.Vector2(.221,.235)})
  const ash=c.std({map:c.tex.wood,color:0xdeb488,normalMap:c.tex.woodN,
    normalScale:new T.Vector2(.249,.249)})
  const brass=c.std({color:0xbd7e3e,metalness:.698,roughness:.378})
  const profile=[[0,0],[.036,0],[.04,.003],[.04,.012],[.036,.014],[.032,.022],[.024,.041],[.024,.058],[.035,.068]]
  k.add(new T.LatheGeometry(profile.map(p=>new T.Vector2(...p)),35),steel,0,0,0)
  k.cyl(0,.005,0,.0402,.007,m.metal,0,0,0,36)
  k.box(0,.102,0,.081,.086,.096,steel,0,0,0,.009)
  k.box(0,.151,0,.076,.024,.067,steel,0,0,0,.004)
  k.box(0,.166,0,.078,.009,.063,m.metal,0,0,0,.003)
  k.cyl(0,.104,.242,.021,.612,ash,PI/2,0,0,21,.026)
  for(const s of [-1,1]){
    k.cyl(s*.041,.099,0,.01,.004,brass,0,0,PI/2,16)
    k.cyl(s*.044,.099,0,.004,.003,m.metal,0,0,PI/2,12)
  }
  k.cyl(0,.104,.071,.027,.039,brass,PI*.5,0,0,23)
  for(let i=0;i<20;i++)
    k.cyl(0,.104,.274+.0132*i,.0269,.013,0x613322,PI*.5+.014*sin(i),0,0,23,.0254)
  for(const b of [.26,.538])
    k.cyl(0,.104,b,.0286,.014,brass,PI*.5,0,0,23)
  k.cyl(0,.104,.549,.027,.015,ash,PI*.5,0,0,23)
  const hand=workHand(c,k.root,1,true)
  hand.r.rotation.y=PI/2
  hand.r.position.set(.113,.139,.394)
  k.root.name='join mallet'
  return k.finish()
}

export function carpentry(c,parent,h,table){
  const {m}=c,k=c.kit(parent),rnd=random(6483)
  const rail=c.std({map:c.tex.wood,color:0xd6a074,normalMap:c.tex.woodN,normalScale:new T.Vector2(.32,.34)})
  k.box(-.12,.139,.058,.775,.153,.192,rail,0,0,0,.006)
  k.box(.235,.139,.008,.151,.152,.608,m.oak,0,0,0,.008)
  k.box(.319,.141,.055,.041,.067,.087,rail,0,0,0,.004)
  for(const v of [-.036,.154])k.box(.034,.132,v,.473,.031,.009,0x542715)
  for(const v of [-.182,-.016,.151,.277])k.box(.235,.215,v,.138,.002,.0016,0x38291d)
  // A mortise, pencil scribe lines and curled plane shavings.
  k.box(-.374,.214,.055,.143,.004,.067,0x412d19,0,0,0,.002)
  k.box(-.374,.216,.061,.122,.004,.047,0x27180e)
  for(const x of xs){
    k.box(x,.216,.061,.073,.001,.0022,0x5d3824)
    k.box(x,.216,.057,.0017,.001,.135,0x5f3c29)
    k.cyl(x,.216,z,.021,.001,0x2d1c0e,0,0,0,29)
    k.cyl(x,.217,z,.016,.001,0x140d0b,0,0,0,22)
  }
  for(let i=0;i<25;i++){
    const geo=new T.PlaneGeometry(.019,1,1,25),p=geo.attributes.position
    const scale=.011+.014*rnd()
    for(let j=0;j<p.count;j++){
      const t=(j>>1)/25,r=scale*(1-.773*t),a=t*9.63
      p.setXYZ(j,p.getX(j),r*cos(a)+scale*.797,r*sin(a)+t*.025)
    }
    geo.computeVertexNormals()
    k.add(geo,i%2?0xe3b075:0xca8744,-.304+.221*sin(i*1.89),.063,.269+rnd()*.109,.135,rnd()*PI,.014)
  }
  const nails=xs.map((x,i)=>{
    const q=c.kit(k.root,x,start,z)
    q.cyl(0,-.078,0,.012,.142,m.metal,0,0,0,16)
    q.cyl(0,-.006,0,.022,.01,0x4c3021,0,0,0,25)
    q.cyl(0,-.003,0,.021,.006,m.gilt,0,0,0,29,.017)
    q.cyl(0,.0001,0,.008,.0002,0xbb8044,0,0,0,22)
    q.root.name='peg '+i
    return q.finish()
  })
  const mallet=tool(c,k.root)
  const sleeve=quiltedSleeve(k.root,.091,c)
  const wrist=new T.Vector3(),elbow=new T.Vector3(.76,.15,.944)
  const flecks=new T.InstancedMesh(new T.TetrahedronGeometry(1),c.std({color:0xf0bb6d}),26)
  const chips=Array.from({length:26},()=>{
    const a=rnd()*2*PI,v=.25+rnd()*1.083
    return {x:cos(a)*v,z:sin(a)*v,y:.155+.797*rnd(),r:.0011+.0026*rnd()}
  })
  flecks.frustumCulled=false
  k.root.add(flecks)
  const tmp=new T.Object3D()
  k.finish()
  let struck=0
  function begin(n){struck=n}
  function update(t,n,left,perfect,motion){
    const mark=pegMotion(left,n)
    for(let j=0;j<nails.length;j++)
      nails[j].position.y=j===mark.i?mark.nail:j<n?flush:start
    const age=duration-left-contact
    if(n>struck&&age>=0){
      struck=n
      const pos={x:table.x+xs[n-1],z:table.z+z,rate:.944+.041*n}
      h.effect('tapPeg',{...pos,index:n-1,gain:perfect?1.163:.946})
    }
    const breathe=motion?.007*sin(t*3.47)*mark.lift:0
    mallet.position.set(mark.x+.037*mark.lift,mark.face+breathe,mark.z+.073*mark.lift)
    mallet.rotation.set(.392*mark.lift,.453+.023*mark.i,-.101*mark.lift,'YXZ')
    wrist.set(.191,.139,.393).applyQuaternion(mallet.quaternion).add(mallet.position)
    sleeve(wrist,elbow)
    flecks.visible=age>=0&&left>0&&motion
    if(flecks.visible){
      for(let j=0;j<chips.length;j++){
        const v=chips[j],r=v.r*clamp(left*31)
        const lift=v.y*age-4.905*age*age
        const y=Math.max(.22,.224+lift)
        tmp.position.set(xs[mark.i]+v.x*age,y,z+v.z*age)
        tmp.rotation.set(3*j,t*17+j,t*23-j)
        tmp.scale.set(r*1.913,r*.911,r)
        tmp.updateMatrix();flecks.setMatrixAt(j,tmp.matrix)
      }
      flecks.instanceMatrix.needsUpdate=true
    }
    return motion&&age>0?.0057*Math.exp(-age*23)*sin(age*94):0
  }
  return {root:k.root,begin,update}
}

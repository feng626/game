import * as T from 'three'
import {random} from '../snow/ice.js'
import {TAU} from '../snow/road.js'

import {expression,crown} from './features.js'
import {toque,workCap} from './winter-cap.js'

import {furBand} from './sheepskin.js'

export function quilt(c,tex,col,knitted=false){
  const mat=c.std({color:col,normalMap:tex.wear,roughness:.927,normalScale:new T.Vector2(.214,.214)})
  mat.onBeforeCompile=s=>{
    s.uniforms.weave={value:tex.height};s.uniforms.loom={value:Number(knitted)}
    const vary='varying vec3 coats;varying vec2 weft;\n'
    s.vertexShader=vary+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncoats=position;weft=uv;')
    s.fragmentShader=vary+'uniform sampler2D weave;uniform float loom;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 xy=coats.xy+coats.zy*vec2(.37,.091);
        // The wool follows the actual wrapped cloth, including the free end.
        if(loom>1.5)xy=weft;
        float thread=texture2D(weave,xy*9.62).r;
        float worn=texture2D(weave,xy*2.137).r;
        float course=xy.y*187.+.21*sin(17.3*xy.x+5.56*xy.y)+thread*.097;
        float rib=xy.x*189.+.132*thread;
        float threadHeight=1.-smoothstep(.0012,.004,max(fwidth(xy.x),fwidth(xy.y)));
        float loop=abs(fract(rib)-.5);
        float yarn=abs(fract(course+.94*loop)-.5);
        float wool=threadHeight*(.214*smoothstep(.19,.469,loop)+.31*smoothstep(.169,.483,yarn)-.135);
        float ribs=abs(fract((xy.y+.019*xy.x+.012*cos(xy.x*13.1))*8.97)-.5);
        float dip=smoothstep(.024,.11,ribs);
        float puckered=.54+.46*dip+.09*smoothstep(.29,.46,ribs);
        float stitch=1.-smoothstep(.001,.013+fwidth(ribs)*.46,abs(ribs-.053));
        puckered+=.184*stitch*step(.44,fract(xy.x*179.64))*threadHeight;
        float stain=smoothstep(.846,.969,thread*.39+worn*.71);
        float fibre=threadHeight*(.066*sin(xy.x*1210.)+.043*cos(xy.y*1821.));
        diffuseColor.rgb*=.564+.456*thread+.299*worn+fibre;
        diffuseColor.rgb*=mix(puckered,1.031-wool,min(loom,1.));
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.472,.403,.342),stain*.066);
        float stripe=smoothstep(.006,.047,abs(fract((xy.y+.04*xy.x)*11.352)-.5));
        if(loom>1.5){
          float line=abs(fract(xy.y*10.4+.011*worn)-.5);
          stripe=smoothstep(.017,.041+fwidth(xy.y)*5.,min(line,.008+abs(line-.066)));
          diffuseColor.rgb*=.58+.46*smoothstep(.0,.74,abs(normalize(vNormal).z));
        }
        diffuseColor.rgb+=vec3(.275,.186,.132)*min(loom,1.)*(1.-stripe)*.618;
      `)
  }
  return mat
}
// Locks laid along the scalp. A fan of narrow strands follows each broad mass
// of hair and tapers near the temple instead of ending in an open tube.
function hairline(head,d,rand,tucked=false){
  const points=tucked?[[.009,.074,.086],[.04,.064,.083],[.065,.048,.071],[.076,.024,.053],[.086,.005,.035],[.085,-.014,.027]]:
    [[-.003,.08,.103],[.029,.08,.1],[.061,.067,.089],[.082,.044,.064],[.088,.008,.041],[.084,-.011,.03]]
  const path=points.map(([x,y,z])=>new T.Vector3(d*x,y,z))
  const curve=new T.CatmullRomCurve3(path)
  const geo=new T.TubeGeometry(curve,24,1,12,false),p=geo.attributes.position
  for(let i=0;i<p.count;i++){
    const a=Math.floor(i/13)/24,r=(.001+.009*(1-a)+.008*Math.pow(Math.sin(Math.PI*a),.72))*(tucked?.661:1)
    const w=curve.getPointAt(a)
    p.setXYZ(i,w.x+(p.getX(i)-w.x)*r,w.y+(p.getY(i)-w.y)*r,w.z+(p.getZ(i)-w.z)*r)
  }
  geo.computeVertexNormals();head.add(geo,0x211411,0,0,0)
  for(let i=0;i<18;i++){
    const off=(rand()-.5)*.019
    const lock=points.map(([x,y,z],j)=>[(x+.43*off+.003*rand())*d,y+off+.003*rand(),z+.007+.007*Math.sin(j*.7)-.24*off])
    lock[5][1]-=.019*rand()
    head.pipe(lock,.00031+.00045*rand(),i%4?0x241b19:0x4b3831,11)
  }
}
function ear(k,d,who,metal){
  const light=who===2?0xd7946d:who===4?0xd38b64:0xb16e4f
  const warm=who===2||who===4?0xb9654a:0x884635
  const path=a=>a.map(([x,y,z])=>[x*d*.001,y*.001,z*.001])
  k.ball(.087*d,-.004,.01,.014,.029,.019,light,17)
  k.ball(.099*d,.001,.011,.0036,.0176,.0124,warm,14)
  k.ball(.101*d,-.005,.014,.0026,.009,.0071,0x6d352c,13)
  k.pipe(path([[93,-24,9],[98,-14,1],[100,1,-5],[99,15,-3],[96,21,7],[94,18,19],[97,9,24],[99,5,18]]),.00365,light,18)
  k.pipe(path([[99,-13,10],[102,-4,4],[102,6,7],[101,12,15]]),.00291,light,11)
  k.pipe(path([[101,6,7],[99,13,4],[99,16,2]]),.00198,light,8)
  k.ball(.099*d,-.007,.021,.0054,.0074,.005,light,12)
  k.ball(.09*d,-.025,.015,.007,.009,.0082,light,12)
  if(who===2||who===4){
    k.ball(.095*d,-.029,.018,.0044,.0046,.0044,metal,12)
    k.ball(.096*d,-.029,.0185,.004,.0041,.004,0xf4bc4e,12)
  }
}
export function face(c,head,torso,who,tex,hat,scarf,wool){
  const animate=expression(c,head.root,who,tex)
  const rand=random(77+who)
  const metal=c.std({color:0x59453b,metalness:.68,roughness:.397})
  const lens=c.std({color:0xb9e1f0,transparent:true,opacity:.093,depthWrite:false,roughness:.23,metalness:.289})
  const cook=who===4,glasses=who===0||who===2
  const neck=new T.CylinderGeometry(1,1,1,36,16,true)
  const v=neck.attributes.position
  const skin=new T.Color(cook?0xc98e69:0xae7754)
  const shade=new T.Float32BufferAttribute(new Float32Array(v.count*3),3)
  for(let i=0;i<v.count;i++){
    const x=v.getX(i),y=v.getY(i),z=v.getZ(i),a=Math.abs(x)
    const r=.056+[.007,-.001,.001,.004,-.002,-.003][who]+.035*y*y
    // The two neck muscles taper into the clavicles. Shadow below the
    // chin and the contact line at the collar keep the neck off the light.
    const tendon=z>0?Math.exp(-((a-.535-.797*y)**2)*32):0
    const f=(.361+.096*z-.341*y*y)*(.884+.085*Math.cos(x*8-y*2.72)+.17*tendon)
    v.setXYZ(i,x*(r+.004*tendon),.19*y,z*(r+.006*tendon)+.037*y)
    shade.setXYZ(i,skin.r*f,skin.g*f,skin.b*f)
  }
  neck.setAttribute('color',shade);neck.computeVertexNormals()
  torso.add(neck,c.std({vertexColors:true}),0,.693,.014)
  const outer=c.costume(head.root),hair=c.costume(head.root)
  const wrap=c.costume(torso.root),collar=c.costume(torso.root)
  if(cook){
    crown(c,hair.root,who)
    hair.ball(.01,.054,-.111,.061,.065,.068,0x281b17,27)
    hair.pipe([[-.043,.061,-.097],[-.026,.104,-.103],[0,.115,-.123],[.048,.071,-.15]],.007,hat)
    outer.ball(0,.049,-.021,.094,.099,.108,0x241715,28)
    outer.ball(0,.058,-.117,.065,.065,.073,0x241715,20)
    outer.ball(0,.097,-.022,.105,.068,.133,hat,36)
    for(const d of [-1,1]){
      hairline(outer,d,rand)
      outer.pipe([[0,.108,.105],[d*.055,.096,.097],[d*.094,.067,.068],[d*.097,.018,.002],[d*.067,-.027,-.081]],.017,hat,24)
      for(const i of [-1,1])
        outer.pipe([[0,.108+i*.005,.122],[d*.055,.096+i*.005,.114],[d*.098,.067+i*.005,.084],[d*.114,.018,.011],[d*.071,-.029,-.077]],.00112,i>0?0xf5b65a:0x85130f,24)
      ear(head,d,who,metal)
    }
    outer.ball(.088,.088,-.096,.031,.024,.035,hat)
    outer.ball(.113,.086,-.113,.018,.043,.031,hat,15,-.747)
    outer.ball(.092,.046,-.133,.028,.057,.018,hat,13,-.298)
  }else{
    crown(c,hair.root,who)
    if(who===2){
      hair.ball(.018,.042,-.115,.069,.071,.054,0x2b221f,24)
      hair.pipe([[-.038,.081,-.133],[.002,.061,-.158],[.042,.012,-.152]],.006,0x86180d)
    }
    for(const d of [-1,1]){
      ear(hair,d,who,metal)
    }
    outer.ball(0,.046,-.034,.091,.098,.102,0x241715,28)
    if(who<3){
      if(who===1)workCap(c,outer,tex,hat)
      else toque(c,outer,tex,who)
      for(const d of [-1,1]){
        ear(outer,d,who,metal)
        if(who===2)hairline(outer,d,rand,true)
        else outer.ball(d*.082,.034,.043,.011,.043,.018,who===0?0x423831:0x221c19,17,-.053*d)
      }
    }else{
      outer.ball(0,.114,-.014,.115,.075,.133,hat,26)
      outer.cyl(0,.101,-.014,.105,.061,hat,.018,0,0,36,.109)
      furBand(outer,wool,who,0,.098,.097,.113,.041,.035,-.039)
      for(const d of [-1,1]){
        outer.ball(d*.101,.02,-.015,.026,.097,.082,hat,20)
        furBand(outer,wool,who+1,.095*d,.002,.048,.018,.073,.031,.114*d)
        outer.pipe([[.099*d,.076,.078],[.109*d,.009,.072],[.105*d,-.038,.067]],.003,hat)
        outer.cyl(d*.102,-.031,.072,.0063,.005,metal,Math.PI/2,0,0,12)
        for(let j=0;j<25;j++){
          const a=rand()*1.16+.217,f=rand()*.947
          const w=.0022*rand()+.001,r=.114*Math.cos(f)
          outer.ball(d*Math.sin(a)*r,.113+.074*Math.sin(f),Math.cos(a)*r-.012,w,.51*w,w,0xe8dcca,5)
        }
      }
    }
  }
  if(glasses){
    for(const d of [-1,1]){
      const x=.034*d,pts=[]
      for(let i=0;i<=36;i++){
        const a=TAU*i/36
        pts.push([x+.0276*Math.cos(a),.014+.0203*Math.sin(a),.134-.006*d*Math.cos(a)])
      }
      head.pipe(pts,.00136,metal,36)
      head.ball(x,.014,.134,.0275,.0199,.0022,lens,22)
      head.pipe([[.061*d,.023,.129],[.081*d,.022,.114],[.096*d,.014,.03]],.00146,metal,11)
    }
    head.pipe([[-.009,.023,.137],[0,.028,.144],[.009,.023,.137]],.00138,metal)
  }
  // Three overlapping turns supported by the coat. The outer edge dips
  // over the front of the collar, and the courses follow the circumference.
  const {sin,cos,pow,abs,sign}=Math
  const round=v=>sign(v)*pow(abs(v),.73)
  for(let i=0;i<3;i++){
    const g=new T.TorusGeometry(1,1,18,64)
    const {position:p,uv}=g.attributes
    for(let j=0;j<p.count;j++){
      const a=uv.getX(j)*TAU,b=uv.getY(j)*TAU
      const phase=who*.913+.82*i
      const soft=.0043*sin(5*a+phase)+.0017*sin(11*a+.7*b)+.0014*sin(27*a+phase)*cos(b)
      const edge=.037*round(cos(b))
      const r=.105+i*.021+edge+soft
      const hang=.011*cos(a-.22*i)+.008*sin(2*a+phase)+.005*sin(4*a+1.1*i)
      const slope=[-.013,.022,-.017][i]+.002*cos(phase)
      const x=r*sin(a)
      const y=.677-.034*i+.034*round(sin(b))-hang+slope*sin(a)+.0025*sin(7*a-b)
      const z=.026+(.903+.052*i)*r*cos(a)+.0053*sin(a*3+phase)
      p.setXYZ(j,x,y,z)
      uv.setXY(j,a*(.132+i*.018),b*.034+.088*i)
    }
    g.computeVertexNormals()
    wrap.add(g,scarf,0,0,0)
  }
  if(!cook){
    // The loose end drapes over the chest. One edge is turned inwards.
    const flag=new T.CylinderGeometry(1,1,1,32,25,false),{position:p,uv}=flag.attributes
    const at=(u,v,w=1)=>{
      const hem=.248+.017*cos(3*u+.37)+.006*u
      const tilt=.055+.071*v-.011*sin(v*4.32)
      const x=tilt+.059*u
      const y=.632+v*(hem-.632)+.014*u
      const z=.212-.026*u-.056*v-.04*Math.exp(-v*18)+.0041*sin(v*8.2+u*6.7)+.009*cos(u*4.42)+.014*w
      return [x,y,z]
    }
    for(let j=0;j<p.count;j++){
      const u=round(p.getX(j)),v=.5-p.getY(j)
      p.setXYZ(j,...at(u,v,round(p.getZ(j))))
      uv.setXY(j,u*.062,.376*v+.104)
    }
    flag.computeVertexNormals();wrap.add(flag,scarf,0,0,0)
    for(let j=0;j<17;j++){
      const [x,y,z]=at(j/8-1,1,.1),w=.031+rand()*.042
      const a=.015*rand()-.007
      wrap.pipe([[x,y+.008,z],[x+a,y-w*.364,z+.005],[x+a*1.36+.003,y-w,z+.007]],.00256,scarf,5)
    }
  }
  const knit=quilt(c,tex,[0x252b36,0x3b3527,0x782124,0x773428,0x9d2116,0x594634][who],true)
  collar.cyl(0,.633,.004,.112,.091,knit,0,0,0,29,.079)
  for(let n=0;n<3;n++){
    const v=new T.TorusGeometry(.077+n*.011,.018+n*.001,10,39)
    v.scale(1.043,1,.971)
    collar.add(v,knit,0,.672-.018*n,.011,Math.PI/2-.079)
  }
  for(const k of [wrap,outer,hair,collar])k.finish()
  hair.root.visible=collar.root.visible=false
  head.root.outfit=warm=>{
    outer.root.visible=wrap.root.visible=!warm
    hair.root.visible=collar.root.visible=warm
  }
  return animate
}

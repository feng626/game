import * as T from 'three'
import {clamp,noise,random} from '../snow/ice.js'

const {PI,sin,cos,pow}=Math
const TAU=2*PI

// The folded ribbing bends down over the ears. Keep yarn coordinates
// in the same space around the brim, crown and underside of the cuff.
export function toque(c,k,tex,who){
  const rose=who===2
  const ink=rose?0x8b2130:0x20324a
  const fabric=c.std({color:ink,roughness:.933,normalMap:tex.wear,normalScale:new T.Vector2(.31,.31)})
  fabric.onBeforeCompile=s=>{
    s.uniforms.rose={value:Number(rose)}
    s.vertexShader='varying vec2 woolPosition;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nwoolPosition=uv;')
    s.fragmentShader='varying vec2 woolPosition;uniform float rose;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 q=woolPosition;
      float y=q.y;
      float crease=cos(6.283185*(q.x*62.+.028*sin(134.*y)));
      float loop=abs(fract(q.x*124.)-.5);
      float stitch=abs(fract(191.*y+loop*.88)-.5);
      float nearThread=1.-smoothstep(.41,1.29,fwidth(q.x)*124.);
      float fibre=mix(1.,1.14-.394*smoothstep(.19,.49,stitch)-.146*loop,nearThread);
      float aa=clamp(fwidth(y),.0002,.008);
      float narrow=min(abs(y-.012),abs(y-.047));
      float line=1.-smoothstep(.00184-aa*.5,.00184+aa*.5,narrow);
      float stripe=1.-smoothstep(.004-aa*.5,.004+aa*.5,abs(y-.022));
      vec3 base=diffuseColor.rgb;
      vec3 cream=vec3(.691,.501,.332);
      if(rose>.5){
        // A band of interlocking diamonds knitted into the turn-up.
        float a=abs(fract(q.x*16.)-.5);
        float b=abs((y-.0295)/.038);
        float diamond=abs(a+b-.402);
        float inlay=(1.-smoothstep(.047,.097+aa*10.,diamond))*(1.-smoothstep(.32,.51,b));
        inlay+=1.-smoothstep(.105,.19,a+b);
        base=mix(base,cream,clamp(.754*inlay+.869*line,0.,1.));
      }else{
        base=mix(base,vec3(.546,.621,.648),line*.717);
        base=mix(base,vec3(.812,.432,.097),stripe*.912);
      }
      float rim=1.-smoothstep(.052,.068,abs(y));
      float rib=1.-smoothstep(.413,1.,fwidth(q.x)*62.);
      float seam=1.-smoothstep(.058,.092,abs(y));
      diffuseColor.rgb=base*fibre*(.824+.142*rim+(.147+.116*seam)*crease*rib);
    `)
  }
  const radial=124
  const crown=[
    [1,.003,.002],[.992,.013,.002],[.971,.028,.001],[.956,.037,.002],
    [.942,.049,.005],[.932,.062,.004],[.916,.078,.003],[.861,.104,.005],
    [.768,.127,.005],[.598,.151,.007],[.423,.164,.005],[.28,.171,.002],[.151,.178,.002],[.001,.183,0]]
  const rim=[
    [.895,.011,0],[.937,.001,.001],[.979,-.001,.0015],[1.004,.002,.002],
    [1.012,.006,.002],[1.015,.014,.002],[1.012,.028,.002],[1.006,.045,.002],
    [.997,.051,.002],[.989,.056,.0015],[.973,.059,.001],[.945,.058,0],[.93,.055,0]]
  function shape(rows,fold){
    const geo=new T.CylinderGeometry(1,1,1,radial,rows.length-1,true)
    const {position:p,uv}=geo.attributes
    for(let n=0;n<p.count;n++){
      const [r,h,d]=rows[rows.length-1-Math.floor(n/(radial+1))]
      const u=uv.getX(n),a=u*TAU,front=cos(a),side=sin(a)
      const y0=-.021+.085*pow(clamp((front+.065)*.943),1.15)+.009*side
      const tuck=r*pow(.5+.5*cos(6*a+.7+1.94*r),5)
      const shade=fold?-.0011*cos(a*62):-.009*tuck
      const wrinkle=sin(5*a+1.81*r)+.5*sin(12*a-r*3.19)+.37*cos(21*a+h*6)
      const grace=(1-r)*.001
      const x=side*(r*.109+shade+d*.788*wrinkle)-.009*(1-r)
      const z=front*(r*.125+shade+d*.737*wrinkle)-.004-(rose?.014:.037)*(1-r)
      let y=h+y0*(fold?1:clamp((.181-h)/.136))+grace
      if(!fold)y-=.009*tuck-.0016*sin(a*5)
      if(rose&&!fold)y+=.023*(1-r)
      p.setXYZ(n,x,y,z)
      uv.setXY(n,u,fold?h:h+.071)
    }
    geo.computeVertexNormals();k.add(geo,fabric,0,0,0)
  }
  shape(crown,false);shape(rim,true)
  if(rose){
    const rand=random(226),y=.197
    k.ball(-.008,y,-.021,.042,.043,.046,ink,18)
    for(let n=0;n<105;n++){
      const a=rand()*TAU,b=rand()*PI,x=.04*cos(a)*sin(b),z=.044*sin(a)*sin(b)
      const m=n%6?0x962336:0xc4715c
      k.ball(x-.008,y+.04*cos(b),z-.021,.0047,.006+rand()*.006,.005,m,6,.7*sin(a))
    }
  }else{
    // Stitched reinforcement over the join.
    k.box(-.057,.081,.106,.043,.029,.005,0x864524,.061,-.542,-.058,.003)
    for(let i=-3;i<=3;i++)for(const sign of [-1,1]){
      k.box(-.058+i*.0045,.081+sign*.01,.109+i*.00278,.0031,.00094,.0017,0xc8915f,0,-.542,-.042)
    }
  }
}

// Six-panel winter worker's cap with a short curved bill. The ear cover
// is folded against the crown; the join continues behind the head.
export function workCap(c,k,tex,hat){
  const edge=0x211f1a,thread=0x655440
  const material=c.std({color:0x473e2f,roughness:.913,normalMap:tex.wear,normalScale:new T.Vector2(.67,.71)})
  const rows=[[.091,.039],[.101,.048],[.106,.068],[.108,.094],[.104,.114],
    [.087,.138],[.067,.15],[.031,.159],[.001,.161]]
  const dome=new T.CylinderGeometry(1,1,1,72,rows.length-1,true),p=dome.attributes.position
  for(let n=0;n<p.count;n++){
    const [r,h]=rows[rows.length-1-Math.floor(n/73)]
    const a=dome.attributes.uv.getX(n)*TAU,x=sin(a),z=cos(a)
    const rib=(.0049*pow(.5+.5*cos(6*a),6)+noise(x*4,h*27,z*4)*.0034)*(r/.1)
    p.setXYZ(n,x*(r-rib),h+.023*(z-.34)*clamp(r/.098)-rib*.21,
      z*(1.241*r-rib)-.009-.019*(1-r/.107))
  }
  dome.computeVertexNormals();k.add(dome,material,0,0,0)
  k.ball(0,.163,-.028,.012,.007,.011,edge)
  for(let i=0;i<6;i++){
    const a=i*PI/3,x=sin(a),z=cos(a)
    const seam=rows.slice(1,-1).map(([r,h])=>[x*(r-.002),h+.023*(z-.34)*clamp(r/.098),
      z*(1.241*r-.002)-.009-.019*(1-r/.107)])
    k.pipe(seam,.00118,0x352b21,19)
  }
  const rim=new T.PlaneGeometry(1,1,33,9),q=rim.attributes.position
  const point=(x,u)=>[x*(.082+.011*u),.073-.021*x*x-.027*u+.012*u*u,
    .034+.073*(1-x*x*.46)+(.011+.058*(1-x*x))*u]
  for(let j=0;j<q.count;j++)q.setXYZ(j,...point(q.getX(j)*2,.5-q.getY(j)))
  rim.computeVertexNormals()
  material.side=T.DoubleSide
  k.add(rim,material,0,0,0)
  k.pipe(Array.from({length:24},(_,n)=>point(2*n/23-1,1)),.0024,edge,24)
  k.pipe(Array.from({length:24},(_,n)=>point(2*n/23-1,.93)),.00087,thread,23)
  for(const d of [-1,1]){
    k.ball(d*.091,.028,-.022,.019,.054,.072,hat,17,.093*d)
    k.pipe([[d*.091,.058,.042],[d*.109,.039,.005],[d*.097,.041,-.069],[d*.031,.047,-.123]],.0092,material,16)
    k.ball(.102*d,.05,.027,.005,.009,.009,thread)
    k.ball(.082*d,.015,.041,.009,.032,.014,0x231b17,15,-.147*d)
  }
}

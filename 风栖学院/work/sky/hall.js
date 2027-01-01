import * as T from 'three'
import {random,lightState,maps,paint,materialTexture} from './materials.js'
const {sin,cos,PI,abs,min,max}=Math
const tau=2*PI
// This sanctuary has its own illuminated glass, ribbed vault and two balconies.
// Nothing in the central nine-metre flight corridor is decorative collision.
function glassPanel(g){
  const rand=random(939)
  g.fillStyle='#171821';g.fillRect(0,0,512,1024)
  const colors=['#6bdce6','#364065','#356da2','#c46440','#b99458','#217088','#618fb3','#442e4f','#bd7849']
  function panel(x,y,w,h){
    g.beginPath();g.moveTo(x-w,y);g.lineTo(x-w,y-h+1.6*w)
    g.quadraticCurveTo(x-w,y-h+.75*w,x,y-h)
    g.quadraticCurveTo(x+w,y-h+.75*w,x+w,y-h+1.6*w)
    g.lineTo(x+w,y);g.closePath()
  }
  for(let j=0;j<3;j++){
    const x=108+j*148,top=j===1?24:107
    panel(x,982,69,982-top)
    g.lineWidth=8;g.strokeStyle='#5e5444';g.stroke()
    g.save();g.clip()
    for(let k=0;k<38;k++)for(let i=-4;i<=4;i++){
      const X=x+i*21+(k%2)*10.5,Y=11+27*k
      g.fillStyle=colors[~~(rand()*colors.length)]
      g.beginPath();g.moveTo(X,Y-25);g.lineTo(X+9,Y);g.lineTo(X,Y+25);g.lineTo(X-9,Y);g.fill()
    }
    g.lineWidth=6;g.strokeStyle='#191f29'
    for(let y=80;y<990;y+=155){g.beginPath();g.moveTo(x-74,y);g.lineTo(x+74,y);g.stroke()}
    for(let y of [320,640,883]){
      g.save();g.translate(x,y)
      for(let r of [62,48,17]){
        g.beginPath();g.arc(0,0,r,0,tau)
        g.fillStyle=r===48?'#216582':'#df9d50';g.fill();g.stroke()
      }
      for(let i=0;i<8;i++){
        g.rotate(PI*.25);g.fillStyle='#ffdf87';g.beginPath();g.moveTo(0,46);g.lineTo(9,9);g.lineTo(-9,9);g.fill()
      }
      g.restore()
    }
    g.restore()
  }
}
function carpet(g){
 g.fillStyle='#891927';g.fillRect(0,0,512,512)
 for(let x of [0,13,53,62,448,456,496,508]){
   g.fillStyle='#edc074';g.fillRect(x,0,3,512)
 }
 for(let i=0;i<32;i++){
   for(let x of [34,476]){
     g.beginPath();g.arc(x,16*i,6,0,tau);g.fill()
   }
 }
 g.translate(256,256)
 for(let r of [138,130,89,77]){
   g.strokeStyle='#dda14a';g.lineWidth=3;g.beginPath();g.arc(0,0,r,0,tau);g.stroke()
 }
 for(let i=0;i<12;i++){
   g.rotate(tau/12);g.beginPath();g.moveTo(-10,25);g.lineTo(0,i%2?115:150);g.lineTo(10,25);g.fill()
 }
}
function motes(scene,candles){
 const points=new T.BufferGeometry(),p=[],c=[],rand=random(423)
 for(let [x,y,z,size] of candles){p.push(x,y,z);c.push(size,rand()*6,.92)}
 for(let j=0;j<275;j++){p.push(22*rand()-11,19+rand()*28,rand()*78-39);c.push(.115+.23*rand(),rand()*6,.45)}
 points.setAttribute('position',new T.Float32BufferAttribute(p,3));points.setAttribute('glint',new T.Float32BufferAttribute(c,3))
 const dust=new T.Points(points,new T.ShaderMaterial({
  uniforms:{t:lightState.t,px:{value:900}},transparent:true,depthWrite:false,blending:T.AdditiveBlending,
  vertexShader:`
   uniform float px,t;attribute vec3 glint;varying float brightness,lf;
   void main(){
     vec3 p=position;float a=glint.y+t;
     if(glint.z<.5){p+=vec3(.51*sin(a),.74*sin(a*.79),.39*cos(a*.7));}
     vec4 q=modelViewMatrix*vec4(p,1.);
     gl_Position=projectionMatrix*q;
     float size=px*glint.x*projectionMatrix[1][1]/max(1.,-q.z);
     gl_PointSize=clamp(size,1.,245.);
     brightness=glint.z*(.83+.14*cos(a*2.)+.05*cos(a*8.))*min(1.,size);
     lf=glint.z;
   }`,
  fragmentShader:`
   varying float brightness,lf;
   void main(){
    vec2 q=gl_PointCoord-.5;float r=dot(q,q);
    float b=.19*exp(-29.*r)+.48*exp(-325.*r)+1.4*exp(-1500.*r);
    gl_FragColor=vec4(vec3(1.4,.54,.092)*b*brightness,1.);
   }`
 }))
 const size=new T.Vector2();dust.onBeforeRender=r=>dust.material.uniforms.px.value=r.getDrawingBufferSize(size).y
 dust.renderOrder=9;scene.add(dust)
}
export function buildHall(scene,H) {
 const {quad,box,ring,foot,pennant,tower,roof,stone,facade,slit,tile,light,trim,metal,clock,cloth,floor,beige,ivory,white,gold,dark,addCylinder,addBox,surface,rand}=H
 const glass=surface(glassPanel,{side:T.DoubleSide},512,1024)
 glass.mat.emissiveMap=glass.mat.map;glass.mat.emissive.setHex(0xf5e9db)
 const runner=surface(carpet)
 const depth=40,inner=13.7,arch=10.9,base=35
 const wood=0x442b20,bronze=0x93623a,slate=0x263548
 const embers=[]
 const archPoint=(u,r,z)=>[r*sin(u*PI/2),base+r*(1.075*cos(PI*u/2)+.37*(1-abs(sin(u*PI/2)))),z]
 for(let i=0;i<32;i++){
   const a=i/16-1,b=(i+1)/16-1
   const p=(u,z,r=inner)=>archPoint(u,r,z)
   quad(stone,0x5a524b,p(a,-depth),p(b,-depth),p(b,depth),p(a,depth))
   const ya=p(a,0)[1],yb=p(b,0)[1]
   addBox(p(a,0)[0],p(b,0)[0],min(ya,yb),69,-depth,depth)
   for(const sign of [-1,1]){
     const u=sign===1?a:b,v=sign===1?b:a
     const z=sign*(depth+.08)
     const l=p(u,z,arch),r=p(v,z,arch)
     const x0=l[0],x1=r[0]
     quad(stone,white,l,r,[x1,68,z],[x0,68,z])
     const back=sign*(depth-3)
     quad(stone,0x80715e,r,l,p(u,back,arch),p(v,back,arch))
     quad(stone,0x785e53,p(v,back,arch),p(u,back,arch),[x0,67,back],[x1,67,back])
     addBox(min(x0,x1),max(x0,x1),min(l[1],r[1]),69,min(z,back),max(z,back))
     for(const [rad,w,o,cl] of [[10.36,.53,.6,0x806d56],[10.89,.46,.81,ivory],[11.35,.21,.6,gold],[11.56,1.02,.27,i%2?ivory:beige],[12.58,.31,.69,0x927a5d],[12.89,.46,.73,ivory]]){
       quad(cl===gold?metal:trim,cl,p(u,z+o*sign,rad),p(v,z+o*sign,rad),p(v,z+o*sign,rad+w),p(u,z+o*sign,rad+w))
     }
   }
   for(let z=-36;z<=36;z+=9){
     for(const s of [-1,1]){
       const A=s===1?a:b,B=s===1?b:a
       quad(trim,0x806135,p(A,z+.45*s,13.1),p(B,z+.45*s,13.1),p(B,z+.45*s,13.88),p(A,z+.45*s,13.88))
     }
     quad(trim,bronze,p(a,z-.46,13.1),p(b,z-.46,13.1),p(b,z+.46,13.1),p(a,z+.46,13.1))
   }
 }
 box(0,0,28.4,80,55.13,12.89,white,stone,true)
 box(0,0,44.7,80.67,67.46,1.19,ivory)
 box(0,0,46.3,81,68.64,.54,dark)
 roof(0,0,45.7,80.6,69.1,19.2)
 foot(0,0,39,49,16.154)
 quad(runner,white,[-5.5,16.22,42],[5.5,16.22,42],[5.5,16.22,-42],[-5.5,16.22,-42],1,7)
 for(const s of [-1,1]){
   box(s*18.02,0,8.72,80,15,40.2,0xe5dccb,stone,true)
   box(s*18.02,0,8.72,80,55.16,12.8,white,facade,true)
   const z=s*40.46
   box(0,z,28,.5,67.36,.74,ivory)
   quad(clock,white,[-s*5.48,55.73,z],[s*5.48,55.73,z],[s*5.48,66.69,z],[-s*5.48,66.69,z])
   for(let k=0;k<64;k++){
     const a=tau*k/64,b=tau*(k+1)/64
     const pt=(r,t,o)=>[s*r*cos(t),61.21+r*sin(t),z+s*o]
     quad(trim,k%2?beige:ivory,pt(5.41,a,.04),pt(5.82,a,.08),pt(5.82,b,.08),pt(5.41,b,.04))
     quad(metal,gold,pt(5.82,a,.09),pt(5.99,a,.09),pt(5.99,b,.09),pt(5.82,b,.09))
   }
   const Z=s*40.41
   for(let j=-3;j<=3;j++){
     const x=j*3.63,h=83.95-abs(j)*2.7
     quad(facade,white,[x-s*1.815,69.9,Z],[x+s*1.815,69.9,Z],[x+s*1.815,h,Z],[x-s*1.815,h,Z])
     box(x-1.8,Z,.34,.62,69.5,h-68.96,beige)
   }
   pennant(0,s*39.65,88.8,7.08)
   for(const side of [-1,1]){
     const x=side*12.35
     box(x,s*38.47,2.93,3.21,15,52.99,white,stone,true)
     box(side*11.11,s*40.1,1.72,1.72,15,20,beige)
     box(side*11.15,s*40.1,2.07,1.96,34.56,.89,ivory)
     for(let k=0;k<3;k++){
       const d=side*(10.56+k*.92)
       ring(d,z,.44,.39,16,18.72,9,trim,k%2?beige:ivory)
       ring(d,z,.61,.54,16,2.31,9,trim,beige)
     }
     const t=side*11.52
     quad(cloth,white,[t-s*1.85,49,Z+s*.46],[t+s*1.85,49,Z+s*.46],[t+s*1.85,66,Z+s*.46],[t-s*1.85,66,Z+s*.46])
     box(t,Z+s*.47,4.47,.43,65.99,.44,gold,metal)
     ring(t,z,.34,.09,46.29,1.56,6,metal,gold)
   }
   // Long clerestory wall and matching interior tracery.
   for(let k=0;k<8;k++){
     const d=-31.5+k*9
     const plane=(x,y,Y,m,color,side=s)=>{
       quad(m,color,[x,y,d+side*3.64],[x,y,d-side*3.64],[x,Y,d-side*3.64],[x,Y,d+side*3.64])
     }
     plane(s*22.405,25,53.45,glass,0xc0ad93)
     plane(s*13.59,24.42,35.28,glass,0x695340,-s)
     const u=s*22.5
     box(u,d-4.5,2.4,1.24,15,47.1,beige)
     box(u,d-4.5,3.11,1.9,15,11.38,ivory)
     box(u,d-4.5,2.79,1.47,60,.75,ivory)
     ring(u,d-4.5,1.2,.04,62,7.6,6,tile,0x416081)
     const x=s*13.15
     box(x,d-4.5,1.3,1.22,15,21.2,0x675242)
     for(let j=-1;j<=1;j++)ring(x-s*.59,d-4.5+j*.51,.33,.28,16,19.36,9,trim,0x766044)
     box(x-s*.42,d-4.5,1.95,2,34.24,1.15,bronze)
     // Benches, folios, runners and grouped candles.
     box(s*8.33,d,2.27,8.05,17.22,.26,wood)
     box(s*8.33,d,1.19,8.07,17.49,.05,0x763422)
     for(const l of [-1,1]){
       box(s*(8.33+l*1.66),d,.61,7.34,16.78,.22,wood)
       box(s*8.33,d+l*3.39,1.83,.38,16,1.36,wood)
       for(let m=0;m<4;m++){
         const t=d-2.8+1.83*m
         ring(s*(8.33+l*.69),t,.257,.26,17.52,.08,8,metal,0xc7a568,true)
       }
     }
     for(let j=-1;j<=1;j++){
       const z=d+j*2.88
       const x=s*8.33,Y=18.42+rand()*.63
       ring(x,z,.14,.082,17.5,Y-17.5,6,trim,ivory)
       ring(x,z,.128,.01,Y,.54,6,light,0xffefcc)
       embers.push([x,Y+.21,z,1.79])
     }
     // Brass hanging chandeliers outside the flight corridor.
     const a=s*10.35,Y=28+(k%2)*3.65
     ring(a,d,.047,.045,Y,18,5,metal,bronze)
     ring(a,d,1.4,1.44,Y,.33,12,metal,gold)
     for(let j=0;j<8;j++){
       const x=a+sin(j*tau/8)*1.4,z=d+cos(j*tau/8)*1.4
       ring(x,z,.13,.1,Y+.3,.87,5,trim,ivory)
       ring(x,z,.121,.015,Y+1.16,.42,5,light,0xffffbf)
       embers.push([x,Y+1.38,z,1.29])
     }
     embers.push([a,Y+1,d,4.6])
   }
   box(s*12.91,0,1.5,76,16.2,6.1,wood,trim,true)
   box(s*12.22,0,1.35,75,22,.61,bronze)
   for(let i=0;i<67;i++)ring(s*11.99,i*1.1-36.3,.114,.084,22.6,1.85,5,trim,bronze)
   box(s*12,0,.44,74,24.48,.3,bronze)
   for(let i=0;i<8;i++){
     const z=i*9-31.5
     const f=(x,y,Z)=>[s*x,y,z+s*Z]
     const a=f(21.45,70,1.5),b=f(21.45,70,-1.5),c=f(21.45,73.5,-1.5),d=f(21.45,73.5,1.5),e=f(21.45,75.44,0)
     quad(facade,white,a,b,c,d);quad(trim,ivory,d,c,e,e)
     const v=f(14,75.44,0),l=f(14,73.5,-1.5),r=f(14,73.5,1.5)
     quad(tile,0x365163,d,e,v,r);quad(tile,0x365163,e,c,l,v)
     quad(trim,beige,f(14,70,1.5),a,d,r);quad(trim,beige,b,f(14,70,-1.5),l,c)
   }
 }
 motes(scene,embers)
 return t=>{
   glass.mat.emissiveIntensity=.35+.5*lightState.night.value+.25*lightState.dusk.value
   clock.mat.emissiveIntensity=.66+.55*lightState.night.value
   light.mat.emissiveIntensity=1.93+.21*sin(t*6.12)+.19*cos(t*4.71)
 }
}


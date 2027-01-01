import * as T from 'three'
import {lightState} from './materials.js'
const {PI,cos,sin,abs,max}=Math
const tau=PI*2
// Set apart from the central cathedral are the observatory, west library,
// the northern portcullis and two open cloisters with a wide flying lane.
export function districts(scene,H){
 const {quad,box,ring,foot,pennant,tower,roof,wing,stone,facade,slit,tile,light,trim,metal,clock,cloth,floor,beige,ivory,white,gold,dark,addCylinder,addBox,surface,rand}=H
 const lead=0x375674,turquoise=0x38878b
 function gallery(x,z,w,d,lower,height,color=white,material=facade){
   box(x,z,w,d,lower,height,color,material,true)
   for(const [y,h,b,c] of [[lower,.65,.8,beige],[lower+height-.95,.66,1.36,ivory],[lower+height-.3,.5,1.59,dark]]){
     box(x,z,w+b,d+b,y,h,c)
   }
 }
 function pyramid(x,z,w,d,y,h,color){
   const f=(i,w,d,Y)=>[x+[-1,1,1,-1][i%4]*w/2,Y,z+[1,1,-1,-1][i%4]*d/2]
   for(let k=0;k<4;k++){
     const r=k%2?d:w
     const pt=(j,t)=>f(k+j,(w+.52)*(1-t),(d+.52)*(1-t),y+h*t)
     for(const [a,b] of [[0,.16],[.16,.45],[.45,.72],[.72,1]]){
       quad(tile,color,pt(0,a),pt(1,a),pt(1,b),pt(0,b),r*(1-a*.84)/7,h*(b-a)/7)
       if(a!==0){
         const r0=f(k,(w+.97)*(1-a),(d+1.14)*(1-a),y+h*a-.14)
         const r1=f(k+1,(w+.97)*(1-a),(d+1.14)*(1-a),y+h*a-.14)
         quad(trim,0x516e76,r0,r1,pt(1,a+.009),pt(0,a+.009))
       }
     }
   }
   // Dormers are cut along all four roof slopes. Their side walls extend
   // back into the tiles so oblique fly-bys show a real recess under the cap.
   for(let side=0;side<4;side++){
     const X=[1,0,-1,0][side],Z=[0,-1,0,1][side]
     const axis=side%2?d:w,depth=side%2?w:d
     for(const tier of [0,1]){
       const y0=y+1.15+h*.32*tier
       const roofDist=(depth+.52)*.5*(1.-(y0-y)/h)
       const W=tier?1.07:1.42,H=tier?3.14:4.21
       for(let j=tier?0:-1;j<=Number(tier===0);j++){
         const A=j*axis*.163
         const P=(u,v,r=0)=>[x+X*(A+u)-Z*(roofDist+.51-r),y0+v,z+Z*(A+u)+X*(roofDist+.51-r)]
         quad(facade,white,P(-W,0),P(W,0),P(W,H),P(-W,H))
         quad(trim,beige,P(-W-.2,-.29,-.19),P(W+.2,-.29,-.19),P(W+.2,.03,-.19),P(-W-.2,.03,-.19))
         quad(stone,white,P(-W,H),P(W,H),P(0,H+W*1.19),P(0,H+W*1.19))
         for(const s of [-1,1]){
           const k=s>0?0:5.1,l=5.1-k
           quad(stone,white,P(W*s,0,k),P(W*s,0,l),P(W*s,H,l),P(W*s,H,k))
           quad(tile,color,P((W+.22)*s,H,k-.41),P((W+.22)*s,H,l-.41),P(0,H+W*1.41,l-.41),P(0,H+W*1.41,k-.41))
           const a=P((W+.24)*s,H,-.42),b=P(0,H+W*1.41,-.42),c=P(0,H+W*1.41+.17,-.42),d0=P((W+.24)*s,H+.17,-.42)
           quad(trim,ivory,...(s>0?[b,a,d0,c]:[a,b,c,d0]))
         }
       }
     }
   }
   for(let j=0;j<6;j++)addBox(x-w*.5*(1-j/6),x+w*.5*(1-j/6),y+j*h/6,y+(j+1)*h/6,z-d*.5*(1-j/6),z+d*.5*(1-j/6))
   ring(x,z,.81,.09,y+h-1.1,3.15,8,metal,gold)
 }
 function standard(x,z,w,bottom,top,s=1){
   quad(cloth,white,[x-w*s/2,bottom,z],[x+w*s/2,bottom,z],[x+w*s/2,top,z],[x-w*s/2,top,z])
   box(x,z,w+.56,.4,top,.35,gold,metal)
   box(x,z,w+.2,.25,bottom,.24,beige)
 }
 function keep(x,z,w,d,h,tip,accent){
   foot(x,z,w*.93,d*.96)
   gallery(x,z,w,d,15,h-15,0xeee6d5)
   box(x,z,w+.8,d+1,15,9,0xcac1a8,stone)
   box(x,z,w+1.7,d+1.7,23.8,.8,ivory)
   const y=15+(h-15)*.36
   box(x,z,w+1.3,d+1.3,y-1,1,ivory)
   gallery(x,z,w-3,d-3,h,13)
   pyramid(x,z,w-1,d-1,h+13,tip,accent)
   pennant(x,z,h+tip+13,8.1)
   for(const sx of [-1,1]){
     for(const sz of [-1,1]){
       const xx=x+sx*(w/2-1.36),zz=z+sz*(d/2-1.34)
       const Y=h+10+rand()*9
       tower(xx,zz,4.18,Y,16+rand()*7,sz>0&&sx===1)
       for(let a of [1,2]){
         const X=x+sx*(w*.5-a*3.6),Z=z+sz*(d*.5-a*3.6)
         box(X,z+sz*d/2,1.3,1.85,15,h-16,beige)
         box(x+sx*w/2,Z,1.86,1.3,15,h-16,beige)
       }
     }
     standard(x,z+sx*(.5*d+.55),w*.2,h-19,h-1.5,sx)
   }
 }
 // Open masonry at ground level. The underside and both springings are solid.
 function arcade(x,z,count,width,depth,top,base,attic=0){
   const outer=base+width*.46
   for(let j=0;j<count;j++){
     const X=x+width*((j+.5)-count*.5)
     for(let side of [-1,1]){
       const Z=z+side*depth/2
       for(let k=0;k<18;k++){
         const a=PI*(k/18-.5),b=PI*((k+1)/18-.5)
         const p=(a,s,r=width*.45,off=0)=>[X+sin(a)*r,base+cos(a)*r,z+s*(depth*.5+off)]
         const A=side===1?a:b,B=side===1?b:a
         const l=p(A,side),r=p(B,side)
         quad(stone,white,l,r,[r[0],top,Z],[l[0],top,Z])
         quad(trim,k%2?ivory:beige,p(A,side,width*.45,.09),p(B,side,width*.45,.09),p(B,side,width*.45+.24,.09),p(A,side,width*.45+.24,.09))
         if(side>0){
           quad(stone,0xb7a387,p(a,-1),p(b,-1),p(b,1),p(a,1))
           if(width>14)addBox(l[0],r[0],Math.min(l[1],r[1]),top,z-depth/2,Z)
         }
       }
     }
     if(width<14)addBox(X-width*.49,X+width*.49,outer-.74,top,z-depth/2,z+depth/2)
   }
   for(let j=0;j<=count;j++){
     const X=x+width*(j-count*.5)
     box(X,z,width*.133,depth+.34,15,top-15,0xd3c9b7,stone,true)
     box(X,z,width*.133+.44,depth+.61,15,3.55,beige)
     box(X,z,width*.133+.57,depth+.8,base-.76,.68,ivory)
   }
   box(x,z,width*count+.62,depth+.98,top-.22,.91,ivory)
   if(attic>0){
     gallery(x,z,width*count,depth+.1,top+.69,attic,white,facade)
     for(const sign of [-1,1]){
       quad(tile,lead,[x-sign*width*count*.5,top+attic+.79,z+sign*(depth*.5+.76)],[x+sign*width*count*.5,top+attic+.79,z+sign*(depth*.5+.76)],
        [x+sign*width*count*.5,top+attic+5.16,z],[x-sign*width*count*.5,top+attic+5.16,z],width*count/6,1)
     }
     box(x,z,width*count,.62,top+attic+5.15,.49,beige)
     addBox(x-width*count/2,x+width*count/2,top+attic,top+attic+4.96,z-depth*.45,z+depth*.45)
   }
 }
 // The north gate frames the nave on the far side.
 arcade(0,-100,1,27,10,49,34,8.5)
 for(const sign of [-1,1]){
   const x=sign*16.85
   tower(x,-100,5.36,58,16,true)
   gallery(x*2,-100,24,10,15,29)
   for(const s of [-1,1]){
     standard(sign*10.48,-100+s*5.51,3.3,40.8,48.45,s)
     standard(sign*24.4,-100+s*5.55,4.37,26,42.4,s)
   }
   arcade(sign*49,-86,5,8.3,5.17,28.5,23,5.7)
   tower(sign*64,-102,6.66,48,19,false)
   box(sign*79,-100,63,4,15,12,white,stone,true)
   box(sign*79,-100,63,5,26.43,.72,ivory)
   for(let i=0;i<27;i++)box(sign*(49+2.27*i),-101.81,1.17,1.03,27.03,1.26)
   tower(sign*102,-100,5.9,41,16,true)
   box(sign*102,-86,4,26,15,13,white,stone,true)
   for(let j=0;j<11;j++)box(sign*103.85,-75-2.3*j,1.18,1.29,28,1.19)
   // Covered walks between the library and entrance court.
   arcade(sign*47,87,5,8.4,6.2,30.86,25.1,6.85)
   tower(sign*26,87,4.15,43,14,true)
   for(let x of [37,58]){
     for(const z of [92,-91]){box(sign*x,z,1.91,1.86,16,.82,ivory);ring(sign*x,z,.86,.08,16.7,2.74,12,trim,0x28573c)}
   }
   box(sign*49,98,79,8,15.953,.22,0xffdbc1,floor)
 }
 keep(79,92,33,31,68,24,turquoise)
 keep(-81,-76,32,32,74,32,lead)
 wing(-73,96,22,33,57,18)
 tower(-86,108,6.84,63,19,true)
 tower(-61,109,6.35,54,16)
 tower(45,110,4.75,39,16,true)
 tower(-43,108,4.65,34,10)
 for(const side of [-1,1]){
   const x=side*43
   box(x,110,33,4.03,15,8.61,white,stone,true)
   box(x,110,33,4.97,23.56,.61,ivory)
   for(let j=0;j<14;j++)box(side*(27.5+j*2.48),111.67,1.13,1.56,24.12,1.18)
   tower(side*25,111,3.72,34,12)
 }
 // A stone terrace and steps down to the seaplane landing on the southern quay.
 box(0,118.5,49.5,9.52,15.7,.48,0xe2d4b8,stone)
 for(const x of [-23,-16,16,23]){
   box(x,122,1.64,1.57,15.68,2.14,beige)
   ring(x,122,.94,.14,17.74,1.86,8,trim,ivory)
 }
 for(let j=0;j<15;j++){
   const z=123.28+j*1.56
   box(0,z,18,1.65,-2,18.14-j*.95,0xaba193,stone)
   box(0,z-.07,18.5,1.64,16.13-j*.95,.22,0xbaa98b)
 }
 for(const s of [-1,1]){
  for(let k=0;k<6;k++){
    box(s*8.83,123.8+3.82*k,.95,.97,4.64,13.06-k*2.25,beige)
  }
 }
 // A ringed brass astrolabe suspended above a stepped basin.
 const group=new T.Group(),brass=new T.MeshStandardMaterial({color:0xffce66,metalness:.46,roughness:.3,emissive:0xbd7017,emissiveIntensity:.72})
 for(let i=0;i<3;i++){
   const orbit=new T.Mesh(new T.TorusGeometry(3+i*.666,.089,8,64),brass)
   orbit.rotation.set(.48*i,.62*i,.5+i);group.add(orbit)
 }
 const core=new T.Mesh(new T.OctahedronGeometry(1.65),new T.MeshStandardMaterial({emissive:0xffb12f,emissiveIntensity:1.93,color:0xffcc64,flatShading:true}))
 group.add(core);group.children.forEach(x=>x.userData.decorative=true);scene.add(group)
 const x=-26,z=-63
 for(let k=0;k<4;k++)ring(x,z,6-k*.77,6-k*.77,16+k*.49,.49,24,trim,k%2?ivory:beige,true)
 ring(x,z,3.9,1.69,17.94,3.39,16,stone,white,true)
 ring(x,z,1.82,2.45,21.29,.55,16,metal,gold,true)
 addCylinder(x,z,4.25,16,30)
 return t=>{
   group.position.set(x,26.66+.22*sin(t),z)
   group.rotation.set(.44*sin(t*.4),t*.41,.86);core.rotation.set(t*.4,0,0)
   brass.emissiveIntensity=.51+.22*sin(.91*t)
 }
}

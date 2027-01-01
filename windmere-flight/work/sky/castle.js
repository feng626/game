import * as THREE from 'three';
import {stonework,patina} from './masonry.js'
import {maps,lightState,weather} from './materials.js'
import {buildHall} from './hall.js'
import {lanterns} from './lanterns.js'
import {pavilions} from './pavilion.js'
import {harbour} from './harbour.js'
import {districts} from './district.js'


// All buildings share a handful of indexed meshes. UVs are measured in stone courses.
export function buildCastle(scene, addBox, addCylinder) {
  const tau = Math.PI*2;
  let seed = 638;
  const rand = () => (seed = (Math.imul(1664525,seed)+1013904223)>>>0)/4294967296;
  const batches = [];
  function surface(draw, options={}, w=512,h=w) {
    let map=null;
    if(draw) {
      const c=document.createElement('canvas');c.width=w;c.height=h;
      draw(c.getContext('2d'));
      map=new THREE.CanvasTexture(c);
      map.wrapS=map.wrapT=THREE.RepeatWrapping;
      map.colorSpace=THREE.SRGBColorSpace;
      map.anisotropy=4;
    }
    const b={mat:new THREE.MeshStandardMaterial({map, vertexColors:true,roughness:.9,...options}),p:[],col:[],uv:[],idx:[],panels:[]};
    batches.push(b);return b;
  }

  const stone=surface(),tile=surface(),slit=surface(),facade=surface()
  stone.mat=stonework('wall');slit.mat=stonework('slit');facade.mat=stonework('facade')
  tile.mat=patina()
  const trim=surface(null),metal=surface(null,{roughness:.31,metalness:.32,emissive:0x2f1d05});
  weather(trim.mat,.56);const floor=surface(null,{map:maps.pebble})
  const light=surface(null,{emissive:0xffaf37,emissiveIntensity:1.96});
  const shade=surface(g=>{
    const grad=g.createRadialGradient(64,64,8,64,64,64);
    grad.addColorStop(0,'#1e1722e4');grad.addColorStop(.45,'#1e17226a');grad.addColorStop(1,'#1e172200');
    g.fillStyle=grad;g.fillRect(0,0,128,128);
  },{transparent:true,depthWrite:false},128);
  const clock=surface(g=>{
    g.translate(256,256);
    function disk(r,c){g.fillStyle=c;g.beginPath();g.arc(0,0,r,0,tau);g.fill()}
    for(const [r,c] of [[255,'#796651'],[246,'#ffe2a5'],[228,'#835f39'],[220,'#193048'],[185,'#efc373'],[180,'#275673'],[128,'#edc078'],[122,'#13273c']])disk(r,c);
    g.fillStyle='#ffd578';
    for(let i=0;i<60;i++){g.rotate(tau/60);g.fillRect(i%5?-2:-5,-215,i%5?4:10,i%5?13:27)}
    for(let i=0;i<12;i++){
      g.rotate(tau/12);
      g.beginPath();g.moveTo(0,178);g.lineTo(26,65);g.lineTo(0,45);g.lineTo(-26,65);g.closePath();
      g.fillStyle=i%3?'#d49943':'#ffe290';g.fill();
      g.beginPath();g.moveTo(0,178);g.lineTo(0,45);g.lineTo(-26,65);g.closePath();g.fillStyle='#a96227';g.fill();
    }
    disk(69,'#dba245');disk(56,'#ffc763');disk(40,'#fff6b3');
  },{alphaTest:.5,emissive:0x523409});
  const cloth=surface(g=>{
    for(let x=0;x<256;x++){g.fillStyle='hsl(347,67%,'+(33+Math.sin(x/16)*5)+'%)';g.fillRect(x,0,1,512);}
    g.fillStyle='#ffc36c';for(const x of [10,236])g.fillRect(x,0,9,512);
    g.translate(128,190);
    for(let i=0;i<8;i++){g.rotate(tau/8);g.beginPath();g.moveTo(-22,0);g.lineTo(0,i%2?55:96);g.lineTo(22,0);g.fill();}
    g.fillStyle='#7b2133';g.beginPath();g.arc(0,0,24,0,tau);g.fill();
    g.fillStyle='#ffc36c';g.fillRect(-110,238,220,8);g.fillRect(-110,256,220,19);
  },{side:THREE.DoubleSide},256,512);

  const ivory=0xd7cbac,beige=0xad9d82,gold=0xffc65b,dark=0x263848,white=0xffffff;
  const C=new THREE.Color();
  function quad(m,col,a,b,c,d,u=1,v=1,U=0,V=0) {
    const i=m.p.length/3;
    m.p.push(...a,...b,...c,...d);m.idx.push(i,i+1,i+2,i,i+2,i+3);
    if(m===stone||m===slit||m===facade){
      const id=Math.abs(Math.sin(.225*a[0]+.081*a[2]+a[1]*.071)*57.158)%1
      m.panels.push(U,V,id,U+u,V,id,U+u,V+v,id,U,V+v,id)
      const len=Math.hypot(a[0]-b[0],a[2]-b[2],a[1]-b[1])/5.6
      const height=Math.hypot(a[0]-d[0],a[1]-d[1],a[2]-d[2])/5.6
      const startA=U||a[0]*.093+a[2]*.081
      const startB=a[1]/5.6
      const vc=Math.abs(d[1]-a[1])<.1?startB+height:d[1]/5.6
      m.uv.push(startA,startB,startA+len,startB,startA+len,vc,startA,vc)
    }else m.uv.push(U,V,U+u,V,U+u,V+v,U,V+v);
    C.set(col);
    for(const p of [a,b,c,d]){
      const k=m===light||m===shade||m===cloth||m===metal?1:1-.45*Math.exp(-Math.max(0,p[1]-16)*.145);
      m.col.push(C.r*k,C.g*k,C.b*k);
    }
  }
  function foot(x,z,w,d,y=16.043) {
    quad(shade,white,[x-w,y,z+d],[x+w,y,z+d],[x+w,y,z-d],[x-w,y,z-d]);
  }
  function box(x,z,w,d,y,h,col=ivory,m=trim,collide=false){
    let X=x+w/2,L=x-w/2,Z=z+d/2,B=z-d/2,T=y+h;
    const a=[L,y,Z],b=[X,y,Z],c=[X,y,B],e=[L,y,B];
    const A=[L,T,Z],D=[X,T,Z],F=[X,T,B],E=[L,T,B];
    function wall(l,r,rt,lt,len) {
      if(m===facade&&h>17){
        const level=y+h*.36;
        const a=[l[0],level,l[2]],b=[r[0],level,r[2]];
        quad(slit,0xefe6d8,l,r,b,a,Math.round(len/4.5),1);
        quad(m,col,a,b,rt,lt,Math.max(1,Math.round(len/3.65)),Math.max(1,Math.round(h*.64/7.3)));
      }else quad(m,col,l,r,rt,lt,m===facade?Math.max(1,Math.round(len/3.65)):len/10,m===facade?Math.max(1,Math.round(h/6.5)):h/10);
    }
    wall(a,b,D,A,w);wall(b,c,F,D,d);wall(c,e,E,F,w);wall(e,a,A,E,d);
    quad(m===facade?trim:m,col,A,D,F,E,w/10,d/10);
    if(collide)addBox(L,X,y,T,B,Z);
  }
  function ring(x,z,r,R,y,h,n,m,col=white,cover=false) {
    const pt=(i,r,y)=>[x+r*Math.sin(tau*(i-.5)/n),y,z+r*Math.cos(tau*(i-.5)/n)];
    for(let i=0;i<n;i++){
      const a=pt(i,r,y),b=pt(i+1,r,y),c=pt(i+1,R,y+h),d=pt(i,R,y+h);
      const window=m===facade||m===slit;
      const plain=m===slit&&(i%3===1||n<15&&i%2);
      quad(plain?stone:m,col,a,b,c,d,window&&!plain?1:tau*r/n/8,window&&!plain?Math.max(1,Math.round(h/7)):h/8);
      if(cover)quad(trim,beige,d,c,[x,y+h,z],[x,y+h,z]);
    }
  }
  const flags=[];
  function pennant(x,z,y,h){
    ring(x,z,.14,.1,y,h,7,metal,gold);
    flags.push([cloth.p.length,x+z,h]);
    for(let i=0;i<8;i++){
      const p=k=>[x+k*h*.16,y+h*.96+Math.sin(k*.68)*.11,z+Math.sin(k*.97)*.33];
      const q=k=>{const p0=p(k);p0[1]-=.39*h*(1-k/9);return p0};
      quad(cloth,white,q(i),q(i+1),p(i+1),p(i),.125,1,i*.125);
    }
  }
  function tower(x,z,r,eave,spire,flag=false,base=15){
    const n=Math.max(8,Math.ceil(r*1.18)*2);
    const band=(y,h,R,col,m=trim)=>ring(x,z,R,R,y,h,n,m,col);
    addCylinder(x,z,r,base,eave);
    band(base,Math.min(7,eave-base),r,0xd0bfaa,stone);
    band(base+6.5,.7,r+.32,beige);
    const H=eave-base-9;
    const parapet=base+7+Math.max(0,H-8.25);
    if(H>10){
      const h=parapet-base-7;
      band(base+7,h,r,0xf4eddf,slit);
      if(h>16){
        const y=base+7+h/Math.round(h/7)*Math.floor(Math.round(h/7)/2);
        band(y-.43,.26,r+.14,0x6c5747);
        band(y-.21,.46,r+.22,beige);
      }
      band(parapet-.89,.56,r+.24,0x806d58);
      ring(x,z,r+.27,r+.46,parapet-.36,.37,n,trim,ivory);
      band(parapet,.36,r+.47,beige);
      band(parapet,8.25,r,white,facade);
    }else band(base+7,H,r,white,facade);
    if(base===15){
      foot(x,z,r*1.9,r*1.9);
      ring(x,z,r+.93,r,base+.5,4.3,n,stone,0xc2ae95);
      band(base+4.6,.42,r+.28,ivory);
    }
    ring(x,z,r,r+.68,eave-2.1,1.1,n,trim,beige);
    band(eave-1,1,r+.74,ivory);
    if(spire===0) {
      ring(x,z,r+.74,r+.74,eave,.12,n,trim,ivory,true);
      for(let i=0;i<n;i++)box(x+r*Math.sin(i*tau/n),z+r*Math.cos(i*tau/n),1.18,1.18,eave,.98);
      return;
    }
    const cap=rand()>.74?0x3f94a2:rand()>.39?0x335a73:0x223947;
    band(eave,.43,r+1.1,dark);
    for(let i=0;i<n;i++){
      const a=(i-.5)*tau/n
      const x1=x+(r+.2)*Math.sin(a),z1=z+(r+.2)*Math.cos(a);
      box(x1,z1,.56,.56,eave-2.38,1.59,beige)
    }
    ring(x,z,r+1.13,r*.82,eave+.42,spire*.12,n,tile,cap);
    ring(x,z,r*.82,.1,eave+.4+spire*.12,spire*.88,n,tile,cap);
    band(eave+spire*.12+.38,.26,r*.84,0x75949d);
    for(const f of [.4,.68]){
      const R=r*.82*(1-f)+.1*f,Y=eave+.4+spire*(.12+.88*f);
      ring(x,z,R+.12,R-.015,Y,.23,n,trim,0x577785);
      band(Y-.12,.12,R+.11,0x243c50);
    }
    if(r>5.8)for(let i=0;i<n;i+=3){
      const a=(i+.5)*tau/n,xp=x+Math.sin(a)*r,zp=z+Math.cos(a)*r;
      ring(xp,zp,.35,.25,parapet-1,9,7,trim,ivory);
      ring(xp,zp,.56,.56,parapet-1.4,.56,7,trim,beige);
      ring(xp,zp,.55,.55,eave-3,.63,7,trim,beige);
    }
    ring(x,z,.54,.02,eave+spire-.95,2.4,8,metal,gold);
    if(flag)pennant(x,z,eave+spire+.8,r*.6+2);
    for(let j=0;j<4;j++)addCylinder(x,z,r*(1-j/4),eave+spire*j/4,eave+spire*(j+1)/4);
  }
  function roof(x,z,w,d,y,h){
    const l=x-w/2,r=x+w/2,a=z+d/2,b=z-d/2,Y=y+h;
    quad(tile,0x446577,[r,y,a],[r,y,b],[x,Y,b],[x,Y,a],d/8,h/7);
    quad(tile,0x446577,[l,y,b],[l,y,a],[x,Y,a],[x,Y,b],d/8,h/7);
    for(const s of [-1,1]){
      const Z=z+s*d/2;
      quad(stone,white,[x-s*w/2,y,Z],[x+s*w/2,y,Z],[x,Y,Z],[x,Y,Z],w/10,h/10);
      for(let j=0;j<2;j++){
        const X=x+(j?1:-1)*s*w/2;
        const A=j?[x,Y,Z]:[X,y,Z],B=j?[X,y,Z]:[x,Y,Z];
        quad(trim,ivory,A,B,[B[0],B[1]+.72,Z],[A[0],A[1]+.72,Z]);
        quad(trim,0x755e49,[A[0],A[1]-.32,Z+s*.045],[B[0],B[1]-.32,Z+s*.045],B,A);
        const count=Math.floor(w/4);
        for(let k=1;k<count;k++) {
          const f=k/count,xx=A[0]*(1-f)+B[0]*f,yy=A[1]*(1-f)+B[1]*f;
          box(xx,Z,.48,.61,yy+.44,.7,ivory);
          ring(xx,Z,.37,.03,yy+1.09,.89,5,metal,gold);
        }
      }
    }
    box(x,z,.68,d+.8,Y,.57,0xb4a379);
    for(let j=0;j<3;j++)addBox(x-w/2*(1-j/3),x+w/2*(1-j/3),y+h*j/3,y+h*(j+1)/3,b,a);
  }
  function wing(x,z,w,d,H,h) {
    foot(x,z,w*.94,d*.8);
    box(x,z,w,d,15,7,0xc7bba5,stone,true);
    box(x,z,w,d,22,H-22,white,facade,true);
    box(x,z,w+.9,d+.9,21,.98,beige);
    box(x,z,w+.57,d+.57,22+(H-22)*.36-.56,.37,0x937957);
    box(x,z,w+.94,d+.94,22+(H-22)*.36-.2,.49,ivory);
    box(x,z,w+.95,d+.95,H-.85,.85,ivory);
    box(x,z,w+1.6,d+1.6,H,.47,dark);
    roof(x,z,w+.7,d+.7,H+.45,h);
    for(const s of [-1,1]){
      const count=Math.round(d/7.2);
      for(let j=0;j<=count;j++){
        const Z=z+d*(j/count-.5);
        box(x+s*w/2,Z,1.6,1.21,15,H-16,0xd8c7aa);
        box(x+s*w/2,Z,2.4,1.73,15,7.3,beige);
        box(x+s*w/2,Z,2,1.65,H-2.7,.8);
        if(w>19&&j%2===1&&j<count){
          const X=x+s*(w/2+3.85),Y=H-13;
          box(X,Z,1.57,1.55,15,Y-15,0xd0bb98,stone);
          box(X,Z,2.02,2,15,7.4,beige);
          box(X,Z,1.93,1.88,Y-.47,.62,ivory);
          ring(X,Z,1.12,.08,Y,5.7,8,tile,0x426070);
          ring(X,Z,.19,.02,Y+5.6,1.6,6,metal,gold);
          const u=x+s*w/2;
          for(const f of [0,7]){
            const e=Y-f;
            const l=[u,e+4,Z-.51],r=[u,e+4,Z+.51],b=[X,e-.48,Z-.51],a=[X,e-.48,Z+.51];
            quad(trim,beige,b,l,[u,e+6,Z-.51],[X,e+1.28,Z-.51]);
            quad(trim,beige,r,a,[X,e+1.28,Z+.51],[u,e+6,Z+.51]);
            quad(trim,ivory,[X,e+1.28,Z+.51],[X,e+1.28,Z-.51],[u,e+6,Z-.51],[u,e+6,Z+.51]);
            quad(trim,beige,[u,e+6,Z-.51],[X,e+1.28,Z-.51],b,l);
            quad(trim,beige,[X,e+1.28,Z+.51],[u,e+6,Z+.51],r,a);
            quad(trim,ivory,[X,e+1.28,Z-.51],[X,e+1.28,Z+.51],[u,e+6,Z+.51],[u,e+6,Z-.51]);
          }
        }
        if(j===0||j===count)continue;
        const u=x+s*(w*.5-.35),v=x+s*(w*.5-5.9),Y=H+1.25;
        const a=[u,Y,Z+s*1.3],b=[u,Y,Z-s*1.3],c=[u,Y+2.9,b[2]],e=[u,Y+2.9,a[2]];
        const f=[u,Y+4.15,Z],l=[v,c[1],c[2]],r=[v,e[1],e[2]],p=[v,f[1],Z];
        quad(facade,white,a,b,c,e);
        quad(trim,ivory,e,c,f,f);
        quad(tile,0x446577,e,f,p,r,.27,.62);
        quad(tile,0x446577,f,c,l,p,.27,.62);
        quad(trim,beige,[v,a[1],a[2]],a,e,r);
        quad(trim,beige,b,[v,b[1],b[2]],l,c);
      }
      for(let j=-1;j<=1;j++)box(x+j*w*.31,z+s*(d*.5+.04),.8,1.45,15,H-16);
      if(w>19)for(const side of [-1,1]){
        const X=x+side*4.94,Z=z+s*(d/2+.4);
        quad(facade,white,[X-s*1.33,H+.69,Z],[X+s*1.33,H+.69,Z],[X+s*1.33,H+5.34,Z],[X-s*1.33,H+5.34,Z]);
      }
      quad(clock,white,[x-s*3,H+.7,z+s*(d/2+.39)],[x+s*3,H+.7,z+s*(d/2+.39)],[x+s*3,H+6.7,z+s*(d/2+.39)],[x-s*3,H+6.7,z+s*(d/2+.39)]);
    }
  }

  const helpers={quad,box,ring,foot,pennant,tower,roof,wing,stone,facade,slit,tile,light,trim,metal,clock,cloth,floor,beige,ivory,white,gold,dark,addCylinder,addBox,surface,rand}
  const animateHall=buildHall(scene,helpers)
  tower(0,0,5.7,99,28,true,77);
  for(const s of [-1,1]){
    tower(s*20,38,5.1,70,18,true);
    tower(s*20,-38,5.8,75,23);
    // Quadrangles and cloisters around the central observatory.
    wing(s*55,29,22.5,58,48,13);
    wing(s*64,-49,27,49,s===1?56:52,15);
    wing(s*85,2,17,81,39,10);
    box(s*37,0,29.5,29,15,33,white,facade,true);
    box(s*37,0,30,30,47,1.8,ivory);
    for(let j=0;j<11;j++)for(const v of [-1,1])box(s*(23+j*2.7),14.1*v,1.35,1.4,48.7,1.45);
    const H=s===1?93:83;
    tower(s*45,-36,12,H,42,true);
    for(let j=0;j<6;j++){
      const a=tau*j/6,X=s*(45+11.5*Math.sin(a)),Z=-36+11.5*Math.cos(a);
      tower(X,Z,2.75,H-5+(j%2)*5,12,j%3===0,H-28);
      ring(X,Z,.1,2.8,H-34,6,10,trim,beige);
    }
    tower(s*80,-44,7.5,s===1?70:59,22,true);
    tower(s*69,21,8,s===1?65:57,21,true);
    tower(s*45,57,5.1,51,16);
    tower(s*65,57,4.95,45,15);
    tower(s*93,43,5.2,43,14);
    tower(s*93,-22,5.5,52,17);
    for(const k of [-1,1]){
      const Z=k*76;
      tower(s*37,Z,5.1,37,14,true);
      tower(s*95,Z,7.12,43,19,true);
      box(s*66,Z,58,5.45,15,10,white,stone,true);
      box(s*66,Z,58.3,6.5,24.8,1.03,ivory);
      for(let j=0;j<5;j++){
        const X=s*(44+j*8.8),p=Z+k*2.81;
        box(X,p,1.54,1.27,15,9.53,0xc7b597,stone);
        box(X,p,2.04,1.9,15,3.55,beige);
        box(X,p,1.92,1.68,24,.77,ivory);
        foot(X,p,10,4.9);
        const q=X+s*4.4;
        if(j!==2)quad(slit,white,[q-k*1.74,17.65,p],[q+k*1.74,17.65,p],[q+k*1.74,24.5,p],[q-k*1.74,24.5,p]);
      }
      for(let j=0;j<24;j++)box(s*(37+j*2.45),Z+k*2.32,1.3,1.46,25.8,1.38);
      tower(s*68,Z,4.35,31,0);
    }
    box(s*96,0,4.5,152,15,10,white,stone,true);
    box(s*96,0,5.35,152,24,1.5,ivory);
    for(let j=0;j<62;j++)box(s*98,j*2.46-76,1.35,1.26,25.4,1.35);
    tower(s*32,-68,4.43,44,13);
    box(s*42,-68,21,10,15,23,white,facade,true);
    box(s*42,-68,21,10.6,38,1.05,ivory);
  }
  // Courtyard paving, topiaries and gold lamps.
  box(0,0,25,243,15.9,.21,0xffdcc2,floor);
  for(const s of [-1,1]){
    box(s*9.5,0,.27,242,16.11,.09,beige);
    box(s*10.9,0,.91,242,16.12,.15,ivory);
    for(const v of [-1,1]){
      box(s*29,v*53,35,7.5,15.91,.188,0xffdac1,floor);
      for(const Z of [37,67]){
        box(s*24,v*Z,20,16,15.9,.49,ivory);
        box(s*24,v*Z,19,15,16.38,.07,0x4e7436);
        for(let j=0;j<2;j++)for(let k=0;k<2;k++){
          const x=s*(15+j*18),z=v*(30.5+k*13);
          foot(x,z,3.8,3.8,16.51);
          ring(x,z,1.24,1.4,16.4,1.3,10,trim,beige,true);
          for(let u=0;u<5;u++)ring(x,z,1.35-.15*u,1.57-.23*u,17.49+.74*u,.92,10,trim,0x35542b,true);
          ring(x,z,.74,.02,21.67,1.24,10,trim,0x3b693a);
          addCylinder(x,z,1.5,16,21.2);
        }
      }
      for(const Z of [48,61,79,93,112]){
        const x=s*12.6,z=v*Z;
        box(x,z,1.7,1.7,15.9,1.4,beige);
        ring(x,z,.57,.32,17.3,4,8,trim,ivory);
        ring(x,z,.69,.4,21.3,1.3,7,light,0xffecbd);
        ring(x,z,.56,.03,22.55,1,7,metal,gold);
        addCylinder(x,z,.68,16,23);
      }
    }
  }
  const animateCourt=districts(scene,helpers)
  harbour(helpers)
  const sport=pavilions(scene,helpers)
  lanterns(scene,helpers)
  let clothPosition;
  for(const b of batches){
    const g=new THREE.BufferGeometry();
    g.setAttribute('position',new THREE.Float32BufferAttribute(b.p,3));
    g.setAttribute('uv',new THREE.Float32BufferAttribute(b.uv,2));
    g.setAttribute('color',new THREE.Float32BufferAttribute(b.col,3));
    if(b.panels.length)g.setAttribute('panels',new THREE.Float32BufferAttribute(b.panels,3));
    g.setIndex(b.idx);g.computeVertexNormals();
    if(b===cloth)clothPosition=g.attributes.position.setUsage(THREE.DynamicDrawUsage);
    const mesh=new THREE.Mesh(g,b.mat);
    mesh.castShadow=b!==light && b!==clock && b!==shade;
    mesh.receiveShadow=b!==light && b!==shade;
    scene.add(mesh);
  }
  return (t=0)=>{
    animateHall(t);animateCourt(t);sport(t);
    for(const [start,offset,h] of flags)for(let i=0;i<8;i++){
      for(let corner=0;corner<4;corner++){
        const f=(i+((corner===1||corner===2)?1:0))/8;
        const j=start+i*12+corner*3;
        clothPosition.array[j+2]=cloth.p[j+2]+f*h*.115*Math.sin(t*4-f*7+offset);
        clothPosition.array[j+1]=cloth.p[j+1]+f*h*.037*Math.sin(t*3.1-f*4+offset);
      }
    }
    clothPosition.needsUpdate=true;
  };
}

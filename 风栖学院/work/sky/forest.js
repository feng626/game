import * as T from 'three'
import {paint,materialTexture,random,lightState,maps} from './materials.js'
import {ground,n,smooth,castle,stadium} from './terrain.js'
const {cos,sin,PI,hypot,abs,min,max}=Math
const C=T.Color
// Draw a dense multiscale spruce silhouette. Each fan carries paired, drooping
// branchlets, darkened in the lower half and tipped with a few sunlit needles.
function spruce(){
 const rand=random(4427),g=paint(512,1024)
 g.lineCap='round';g.fillStyle='#251d14'
 g.beginPath();g.moveTo(247,1024);g.lineTo(254,9);g.lineTo(265,1024);g.fill()
 const line=(x,y,X,Y,w,c)=>{g.strokeStyle=c;g.lineWidth=w;g.beginPath();g.moveTo(x,y);g.lineTo(X,Y);g.stroke()}
 line(251,1024,256,265,4,'#745f45')
 const tint=(v)=>'rgb('+[.851*v,1.002*v,.81*v].map(x=>Math.round(x))+')'
 for(let j=0;j<32;j++){
   const u=j/32,b=804-783*u,size=(1-u)**.83*210+8
   for(let m=0;m<9;m++){
     const sign=m%2?1:-1,proj=.1+.9*rand(),len=size*proj*(.76+.27*rand())
     const h=b+rand()*17,down=size*(.51+.16*rand()),z=.47+.29*u+.44*rand()
     const fin=h+down*.47
     const x0=255+3*rand()
     const pt=f=>[x0+f*sign*len,h+down*(f*.82-f*f*.29)-.05*f*len+sin(f*4.6)*9]
     for(let i=0;i<18;i++){
       const t=i/18,[x,y]=pt(t),[X,Y]=pt(t+1/18)
       line(x,y,X,Y,2.7+5*(1-t),tint((39+t*44)*z))
       const tip=(.35+rand()*.69)*(1.1-.53*t)*min(53,size*.54)
       for(let k=0;k<3;k++){
         const xx=x+(tip*(.1+rand()*.52))*sign
         const yy=y+tip*(k===1?.11-rand()*.75:.9+rand()*.31)
         const c=z*(72+t*60+rand()*53)*(k===1?1.12:.73)
         line(x,y,xx,yy,2.34+rand()*2.5,tint(c))
         for(let q=0;q<4;q++){
           const f=.23+.75*rand()
           let x1=x+(xx-x)*f,y1=y+(yy-y)*f
           line(x1,y1,x1+sign*(2+rand()*9),y1+rand()*17-9,1.1+rand()*1.8,tint(c*(.62+.92*rand())))
         }
       }
     }
   }
 }
 line(256,47,255,3,3,tint(158))
 const tex=materialTexture(g);tex.anisotropy=2
 return tex
}
function canopy(){
 const g=paint(256),rand=random(919)
 g.translate(128,128)
 for(let i=0;i<24;i++){
  g.rotate(PI/12);const len=81+rand()*38
  for(let j=0;j<32;j++){
   const x=j/42*len,h=(1-x/len)*26+2
   g.strokeStyle='hsl(161,17%,'+(14+32*j/42+rand()*17)+'%)'
   g.lineWidth=2+rand()*2.4;g.beginPath();g.moveTo(x,0);g.lineTo(x+rand()*h,(rand()-.5)*h*1.6);g.stroke()
  }
 }
 return materialTexture(g)
}
function treeGeometry(close,flat=false) {
 const g=new T.BufferGeometry(),pos=[],uv=[],idx=[]
 function quad(p,q,s,t){
  const i=pos.length/3
  pos.push(...p,...q,...s,...t);uv.push(0,0,1,0,1,1,0,1)
  idx.push(i,i+1,i+2,i,i+2,i+3)
 }
 if(!flat){
   let count=close?3:2
   for(let i=0;i<count;i++){
     const a=i*PI/count,dx=.267*sin(a),dz=.267*cos(a)
     quad([-dx,-.038,-dz],[dx,-.038,dz],[dx,1,dz],[-dx,1,-dz])
   }
 }else{
   for(let i=0;i<4;i++){
     const r=.229-i*.042,h=.194+i*.175,dh=r*.45
     const m=pos.length/3
     pos.push(0,h+dh,0);uv.push(.5,.5)
     const rot=i*.83
     for(let k=0;k<=8;k++){
       const a=k*PI*.25
       pos.push(r*cos(a+rot),h-dh*.36,r*sin(a+rot));uv.push(.5+.5*cos(a),.5+.5*sin(a))
       if(k)idx.push(m,m+k,m+k+1)
     }
   }
 }
 g.setAttribute('position',new T.Float32BufferAttribute(pos,3));g.setAttribute('uv',new T.Float32BufferAttribute(uv,2));g.setIndex(idx)
 return g
}
function leaves(texture,canopy=false) {
 const mat=new T.MeshBasicMaterial({map:texture,alphaTest:canopy?.42:.326,side:T.DoubleSide})
 mat.alphaToCoverage=true
 mat.onBeforeCompile=s=>{
   Object.assign(s.uniforms,lightState)
   const vary='varying float pineSun;varying float pineHeight; uniform vec3 sun; uniform float night,dusk;\n'
   s.vertexShader=vary+s.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
    vec3 branch=vec3(instanceMatrix*vec4(position.x,0.,position.z,0.));
    pineSun=.84+.63*dot(sun,normalize(branch+vec3(.0,.0001,.0)));
    pineHeight=position.y;`)
   s.fragmentShader=vary+s.fragmentShader.replace('#include <color_fragment>',`#include <color_fragment>
    float fall=.75+pineHeight*.87;
    vec3 daylight=vec3(1.02,1.065,1.04)*fall*(1.08*pineSun+.16);
    daylight=mix(daylight,vec3(.67,.49,.47)*fall*(.7*pineSun+.5),dusk);
    daylight=mix(daylight,vec3(.086,.132,.22)*fall*(.8*pineSun+.37),night);
    diffuseColor.rgb*=daylight;
   `)
 }
 return mat
}
export function forest(scene,air){
 const rand=random(2588),base=leaves(spruce()),crown=leaves(canopy(),true)
 const close=treeGeometry(true),distant=treeGeometry(false),top=treeGeometry(true,true)
 const groups=new Map(),shadeSize=512,shade=new Float32Array(shadeSize**2)
 const filled=new Set()
 for(let k=0;k<91500;k++){
   const local=k<9600
   const x=local?rand()*925-480:rand()*2200-1180,z=local?rand()*609-327:rand()*2200-1100
   const h=ground(x,z),da=castle(x,z),db=stadium(x,z)
   if(h<2.3||da<2||db<3.2||h>153||abs(z-36)<10&&x>102&&x<410)continue
   if(abs(x+315)<19&&z>-293&&z<220||abs(x)<18&&abs(z)<225)continue
   if(hypot(x-390,z-35)<34||abs(z-36)<10&&x>284&&x<382||hypot(x+501,z-318)<12||hypot(x-653,z+370)<17||hypot(x-90,z+252)<13||hypot(x+117,z-170)<17)continue
   if((x< -123&&x> -292&&abs(z+43+sin(.039*x)*12)<6.4))continue
   let density=n(x,z,87)*.57+n(x,z,28)*.33+n(x,z,235)*.57
   if(density<-.21&&rand()<.84||n(x,z,26)<-.42||abs(ground(x+3,z)-h)>4.75)continue
   const id=Math.floor(x/4.1)*1024+Math.floor(z/4.1)
   if(filled.has(id))continue
   filled.add(id)
   const size=(6+rand()*11)*(1+n(x,z,31)*.42)*(.94+.29*max(-.5,density))
   let adj=1
   if(da<32||db<12)adj=.63+.34*rand()
   const val=(.96+rand()*.67)
   const color=new C([0x98b67d,0x7fa27d,0x7f9990,0x688777,0xbabe7c,0x9cbc95,0x6c936c][~~(rand()*7)]).multiplyScalar(val)
   const nearby=hypot(x+70,z)<466
   if(nearby)air.trunk(x,z,h,.25,size*adj*.66)
   const tile=~~((x+1180)/320)+8*~~((z+1100)/320)+(nearby?128:0)
   if(!groups.has(tile))groups.set(tile,[])
   groups.get(tile).push({x,z,h,size:size*adj,angle:rand()*PI,color,wide:.81+.56*rand()})
   const a=(x+80)/4.5+256,b=z/4.5+256
   for(let j=Math.max(0,Math.floor(b)-1);j<=Math.min(511,Math.floor(b)+2);j++)
   for(let i=Math.max(0,Math.floor(a)-1);i<=Math.min(511,Math.floor(a)+2);i++){
    const r2=(i-a)**2+(j-b)**2
    shade[j*512+i]+=.65*Math.exp(-r2*137/(size*size))
   }
 }
 const mat=new T.Matrix4()
 for(const [key,plants] of groups){
    const near=key>=128
    let mesh=new T.InstancedMesh(near?close:distant,base,plants.length)
    const cap=near?new T.InstancedMesh(top,crown,plants.length):null
    for(let k=0;k<plants.length;k++){
      const {x,z,h,size,angle,color,wide}=plants[k]
      mat.makeRotationY(angle);mat.scale(new T.Vector3(wide*size,size,wide*size));mat.setPosition(x,h-.46,z)
      mesh.setMatrixAt(k,mat);mesh.setColorAt(k,color)
      if(cap){cap.setMatrixAt(k,mat);cap.setColorAt(k,color)}
    }
    mesh.castShadow=near;mesh.renderOrder=3;scene.add(mesh)
    if(cap){cap.renderOrder=3;cap.layers.set(1);scene.add(cap)}
 }
 return (x,z)=>{
   const i=Math.round((x+80)/4.5+256),j=Math.round(z/4.5+256)
   return .37+.63*Math.exp(-1.6*(shade[i+j*512]||0))
 }
}
export function crags(scene,air) {
 const rand=random(1124)
 // Break the regular silhouette and retain broken planes on each crag.
 const detail=new T.IcosahedronGeometry(1,1),edge=detail.attributes.position
 for(let k=0;k<edge.count;k++){
   const x=edge.getX(k),y=edge.getY(k),z=edge.getZ(k)
   const m=.91+.17*Math.sin(x*7.34+y*3.48-z*6.32)+.066*Math.cos(y*7.89+x*3.19)
   edge.setXYZ(k,x*m+.17*y*y,Math.sign(y)*Math.pow(Math.abs(y),.79)*m,z*(m+.076))
 }
 detail.computeVertexNormals()
 const mat=new T.MeshStandardMaterial({roughness:.96,flatShading:true})
 mat.onBeforeCompile=s=>{
   Object.assign(s.uniforms,{rock:{value:maps.rock},moss:{value:maps.mountain}})
   const v='varying vec3 rp;\n'
   s.vertexShader=v+s.vertexShader.replace('#include <project_vertex>','#include <project_vertex>\nrp=(instanceMatrix*vec4(position,1.)).xyz;')
   s.fragmentShader=v+'uniform sampler2D rock,moss;\n'+s.fragmentShader.replace('#include <color_fragment>',`#include <color_fragment>
    vec2 u=vec2(dot(rp,vec3(.09,.0,.071)),dot(rp,vec3(-.045,.12,.031)));
    float rough=texture2D(rock,u).g*5.03;
    vec3 lichen=texture2D(moss,rp.xz*.065).xyz;
    vec3 normalR=normalize(cross(dFdx(rp),dFdy(rp)));
    float seam=texture2D(rock,vec2(rp.z*.091-rp.x*.1,rp.y*.22)).r;
    float shelves=.81+.19*smoothstep(.07,.21,seam);
    float haze=.68+.32*smoothstep(0.,2.+rough,rp.y);
    diffuseColor.rgb*=clamp(.12+rough*1.19+seam*.39,.22,2.35);
    vec3 green=lichen*vec3(.81,.99,.57)*.76;
    diffuseColor.rgb=mix(diffuseColor.rgb,green,smoothstep(.35,1.,normalR.y+seam-.16)*.74);
    diffuseColor.rgb*=shelves*haze;`)
 }
 const rock=new T.InstancedMesh(detail,mat,2420)
 const a=new T.Object3D(),c=new C()
 let count=0
 for(let i=0;i<25500&&count<2420;i++){
   let x=rand()*1220-653,z=rand()*1018-504
   if(i%2===0){x=rand()*404-202;z=rand()*405-202}
   if(castle(x,z)<4||stadium(x,z)<5||abs(x)<13&&abs(z)<210)continue
   const h=ground(x,z)
   if(h< -6||h>12||n(x,z,24)<-.47)continue
   const big=castle(x,z)<32&&(x>20||z>100)
   let s=(1+rand()*3.7)*(big?1.32:.79)
   a.position.set(x,h-s*.475,z);a.rotation.set(.12+rand()*.46,rand()*PI,.48-rand()*.78);a.scale.set(s*.93,s*(.64+rand()*(big?1.36:.83)),s*1.11)
   a.updateMatrix()
   rock.setMatrixAt(count,a.matrix);rock.setColorAt(count,c.setHex(i%3?0x665e53:0x656a6d).multiplyScalar(.46+rand()*.82))
   count++
 }
 const p=detail.attributes.position,A=new T.Vector3(),B=new T.Vector3(),D=new T.Vector3(),m=new T.Matrix4()
 for(let i=0;i<count;i++){
   rock.getMatrixAt(i,m)
   for(let j=0;j<p.count;j+=3){
     A.fromBufferAttribute(p,j).applyMatrix4(m);B.fromBufferAttribute(p,j+1).applyMatrix4(m);D.fromBufferAttribute(p,j+2).applyMatrix4(m)
     air.add(A,B,D)
   }
 }
 rock.count=count;rock.castShadow=rock.receiveShadow=true;rock.renderOrder=2;scene.add(rock)
}


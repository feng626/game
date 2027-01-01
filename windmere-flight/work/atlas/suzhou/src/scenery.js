import * as T from 'three'
import {Draw,add,mix,cross,unit,R,PI,TAU,rand,choose,abs,min,max,sin,cos,shade,floor,round,smooth} from './mesh.js'
import {lightGLSL} from './light.js'
import foliage from '../../assets/foliage.webp'
import {laneHouse} from './dwellings.js'
import {swept} from './roof.js'
const treeV=`varying vec2 U;
varying vec3 P,tint;
varying float H;
uniform float clock;
void main(){
   U=uv;H=position.y;
   vec3 branch=mat3(instanceMatrix)*(position-vec3(0.,.698,0.));
   P=(instanceMatrix*vec4(position,1.)).xyz;
   tint=instanceColor*(.886+.061*dot(normalize(branch),vec3(-1.,2.,1.)));
   float gust=sin(clock*1.16+P.x*.198+P.z*.322);
   P.x+=H*H*(.096*gust+.042*sin(clock*3.+P.x*.15));
   gl_Position=projectionMatrix*viewMatrix*vec4(P,1.);
}`
const treeF=`uniform sampler2D canopy;
varying vec2 U;
varying vec3 P,tint;
varying float H;
void main(){
 vec4 q=texture2D(canopy,U);
 if(q.a<.293)discard;
 #ifdef DEPTH_ONLY
 gl_FragColor=vec4(0.);
 #else
 vec3 pix=pow(q.rgb,vec3(2.));
 float lum=dot(pix,vec3(.24,.58,.18));
 vec3 c=mix(pix,vec3(lum),.651)*mix(vec3(.73,.616,.58),tint,smoothstep(.11,.34,H));
 float lit=sunlight(P+sun*.331,sun);
 c*=mix(vec3(.631,.778,.817),vec3(1.657,1.457,1.114),lit)*(.59+.581*H);
 gl_FragColor=vec4(fog(c,P,normalize(cameraPosition-P)),1.);
 #endif
}`
function forestGeo(idx){
 const verts=[],uvs=[],indices=[]
 function panel(a,b,c,d,i){
   const u=i*.25+.0007,v=1.-idx*.25-.0007,k=.2486,s=verts.length/3
   verts.push(...a,...b,...c,...d);uvs.push(u,v-k,u+k,v-k,u+k,v,u,v)
   indices.push(s,s+1,s+2,s+2,s+3,s)
 }
 const radius=[.634,.483,.493][idx]
 for(let i=0;i<3;i++){
    const a=i*PI/3,x=cos(a)*radius,z=sin(a)*radius
    panel([-x,0,-z],[x,0,z],[x,1,z],[-x,1,-z],i)
 }
 const h=idx===0?.68:.718
 const w=radius*.744
 panel([-w,h-.043,w],[w,h-.052,w],[w,h+.153,-w],[-w,h+.113,-w],3)
 const g=new T.BufferGeometry()
 g.setIndex(indices)
 g.setAttribute('position',new T.Float32BufferAttribute(verts,3))
 g.setAttribute('uv',new T.Float32BufferAttribute(uvs,2))
 return g
}
export async function treeSource(){
 const im=new Image();im.src=foliage;await im.decode()
 const map=new T.Texture(im);map.needsUpdate=true;map.anisotropy=2
 return map
}
export function gardens(b,trees,u,map){
 const r=rand(82881),geo=[0,1,2].map(forestGeo),dummy=new T.Object3D()
 const mat=new T.ShaderMaterial({uniforms:{...u,canopy:{value:map}},side:T.DoubleSide,vertexShader:treeV,fragmentShader:lightGLSL+treeF})
 const depth=new T.ShaderMaterial({defines:{DEPTH_ONLY:1},uniforms:{clock:u.clock,canopy:{value:map}},side:T.DoubleSide,vertexShader:treeV,fragmentShader:treeF,colorWrite:false})
 const list=[[],[],[]],urban=[[],[],[]]
 // Several overlapping crowns provide a natural gap-filled silhouette, as seen from water level.
 for(let [x,z,h] of [[-6.05,-9.238,10.9],[6.16,-22.963,6.18],[7.1,-16.791,6.41],[-7.92,-28+2.98,13.21],[5.56,-40.2,6.97],[-13.62,1.8,11.167],[-18.944,8.446,10.441],[-18.7,-4.1,17.19],[-18.74,-20.74,13.7],[13.76,-.172,10.981],[16.294,1.6,14.38],[15.32,-1.9,14.135],[14.102,-10.02,11.87],[-19.49,17,12.37],[-5.95,-84.295,11.278]]){
   trees.push([x,.948,z,h])
 }
 for(const [x,y,z,h] of trees){
   const j=floor(r()*2.999)
   if(abs(x)<83&&abs(z)<168){
     if(abs(x)<5.42&&abs(z)<128)continue
     if(urban.some(lst=>lst.some(([a,_,v])=>(x-a)**2+(z-v)**2<6.91)))continue
     urban[j].push([x,y,z,(x>4.21&&x<8.62&&z < -10&&z> -38)?min(h,6.42):h])
     if(b.air)b.hull(x,y-.27,z,.028*h,h*.389,.028*h)
     continue
   }
   list[j].push([x,y,z,h])
   if(h>6.9&&abs(x)<89&&abs(z)<163){
     const co=0x584432
     b.pipe([[x,y-.224,z,.024*h],[x+.068,y+1.36,z+.049,.018*h],[x-.073,y+2.24,z+.023,.015*h],[x-.075,y+.62*h,z-.22,.006*h]],co,R.bark,8)
     for(let i=0;i<5;i++){
        const a=i*2.4,H=y+2.276+r()*1.46
        b.pipe([[x,H,z,.079],[x+cos(a)*.688,H+.58,z+sin(a)*.688,.046],[x+cos(a)*h*.18,y+h*.584,z+sin(a)*h*.18,.017]],co,R.bark,5)
     }
   }
 }
 b.flush('梧桐树干')
 const tone=new T.Color()
 for(let j=0;j<3;j++){
    const mesh=new T.InstancedMesh(geo[j],mat,list[j].length)
    mesh.layers.enable(3);mesh.renderOrder=2
    for(let [index,[x,y,z,h]] of list[j].entries()){
       const w=(.77+r()*.424)*h
       dummy.position.set(x,y-h*.029,z);dummy.rotation.y=TAU*r();dummy.scale.set(w,h,w)
       dummy.updateMatrix()
       mesh.setMatrixAt(index,dummy.matrix)
       const c=r()
       if(c<.037&&abs(z)>26)tone.setRGB(4.325,2.217,2.87)
       else if(c<.231)tone.setRGB(1.042,1.561,.783)
       else if(c<.644)tone.setRGB(1.841,1.951,.853)
       else tone.setRGB(1.413,1.719,1.014)
       mesh.setColorAt(index,tone.multiplyScalar(.78+r()*.56))
    }
    b.root.add(mesh)
 }
 gardenTrees(b,urban)
 return depth
}
export function outskirts(b,trees){
 const r=rand(8827)
 // Large parcels in the distance use low-poly silhouettes. Roofs without a
 // visible street frontage share the same tile and plaster as the close houses.
 function fill(x,z,X,Z,level){
   const n=max(1,round((X-x)/(level<0?15:12))),m=max(1,round((Z-z)/(level<0?14:13)))
   const dx=(X-x)/n,dz=(Z-z)/m
   b.lot=true
   for(let j=0;j<m;j++)for(let i=0;i<n;i++){
     const u=x+(i+.5)*dx,v=z+(j+.5)*dz
     const h=3.825+r()*3.761
     if(r()<.192){
       const k=1+floor(r()*5)
       for(let q=0;q<k;q++)trees.push([u+(r()-.5)*dx*.84,.85,v+(r()-.5)*dz*.88,5.896+r()*9.21])
       continue
     }
     const a=(r()<.5?1:-1)*(j%3===2?PI/2:0)+(r()<.5?PI:0)
     const w=min(dx-1.37,dz-1.02),d=w*(.71+r()*.226)
     if(level<0){
       b.at(u,.91,v,a,()=>{
         const k=w/2,H=h+1.94
         b.box(0,0,0,w,h,d,0xe9e1d4,R.wall,false,15)
         for(let s of [-1,1]){
           const D=(d/2+.581)*s
           b.face([-k,h,D],[k,h,D],[k,H,0],[-k,H,0],0x414240,R.tile)
           b.tri([k*s,h,d/2],[k*s,h,-d/2],[k*s,H,0],0xe2ded2,R.wall)
         }
       })
     }else b.at(u+sin(a)*d/2,.925,v+cos(a)*d/2,a,()=>laneHouse(b,w,d,h,round(r()*1000),level))
     if(r()<.616)trees.push([u-.412*dx,.929,v+.4*dz,5.852+r()*5.9])
     if(b.count>68327)b.flush('远巷')
   }
   b.lot=false;b.flush('里坊')
 }
 for(let [a,c] of [[-120,-36.9],[-25,38.4],[49.61,123.8]]){
    fill(-172,a,-82.47,c,0);fill(81.24,a,172,c,0)
    fill(-230,a,-173,c,-1);fill(173,a,229,c,-1)
 }
 fill(-171,-164,-86.2,-132.61,0)
 fill(88,-164,171,-132.61,0)
 fill(-171,-223,171,-165,0)
 fill(-171,140,171,218,0)
 for(let [x,z,X,Z] of [[-342,-250,-243,253],[243,-251,342,253],[-230,-264,230,-224],[-231,219,230,262],[-231,-222,-173,-131],[173,-222,230,-131],[-231,139,-173,219],[173,139,230,219]])fill(x,z,X,Z,-1)
 for(let j=0;j<300;j++){
    const a=r()*TAU,d=183+r()*58,x=cos(a)*d,z=sin(a)*d
    if(abs(abs(z)-128)<11||abs(z+31.1)<6||abs(z-44.1)<6||abs(x)>230)continue
    trees.push([x,.79,z,6.91+7.91*r()])
 }
 for(let [x,z] of [[-42,-153],[128,-59],[-154,91],[86,155],[-64,154]]){
    b.at(x,0,z,0,()=>{
       const h=10+5*r()
       b.box(0,.867,0,11,h,11,0xe9e4d6,R.wall,true)
       for(let i=0;i<3;i++)swept(b,16-1.5*i,0,h+i*2.782,3.556,1.14,false)
    })
 }
 b.flush('飞檐')
 // Beyond the water, pale forested ridges rim the town.
 for(let band=0;band<3;band++){
    const base=361+band*97
    const q=(t,v)=>{
      const x=t*TAU,h=33+26*band+14*sin(6*x+band*2)+11*sin(11*x+band)+4.9*cos(21*x+band)+3.51*sin(35*x+band)+1.871*sin(70*x)+cos(159*x+band*.9)*.847+.748*sin(377*x)
      const d=base+v*96+26*cos(28*x+band)*(.32+v*.68)+6*sin(53*x+band+v*3)
      return [d*sin(x),-11+v*h,d*cos(x)]
    }
    for(let j=0;j<1184;j++)for(let i=0;i<4;i++){
      b.face(q(j/1184,i/4),q((j+1)/1184,i/4),q((j+1)/1184,(i+1)/4),q(j/1184,(i+1)/4),[0x415e44,0x526a55,0x728572][band],R.ridge)
    }
 }
 b.flush('城外青山')
}


function canopyModel(kind,mat,lite=false){
 const r=rand(932*kind+147),shape=new Draw(new T.Group(),mat)
 const bark=0x58422c, l=kind===1?.75:kind===2?1.14:1
 const leafset=[0x607838,0x9c9c49,0x788947,0x3e622d,0x6c752c]
 const path=[[0,-.36,0,.24],[.09,.331,.05,.194],[.013,1.731,.029,.161],[-.021,2.45,.055,.148],[.196,3.15,-.14,.133],[.14,4.28,.121,.094],[.118,5.34,.072,.113],[-.178,6.225,.134,.054]]
 shape.pipe(path,bark,R.bark,9)
 for(let i=0;i<14;i++){
   const a=i*2.39+r()*.1
   const h=4.18+i*.299+r()*.521,R0=l*(2.76-i*.149+r()*.89)
   const p=path[3+Math.floor(i*.277)].slice(0,3)
   const e=[R0*cos(a),h,R0*sin(a)],m=mix(p,e,.544)
   m[1]-=r()*.41
   shape.pipe([[...p,.083],[...m,.061],[...e,.016]],bark,R.bark,5)
   for(let j=0;j<6;j++){
     const k=a+2.4*j
     const o=mix(m,e,.371+r()*.852)
     const t=add(o,[cos(k)*(r()+.42)*l,.421+.57*r(),sin(k)*l*(r()+.42)])
     shape.rod(o,t,.024,0x544328,R.post,4,.005)
     const hue=choose(r,leafset)
     for(let f=0;f<7;f++){
       const az=f*2.4+j,dd=.31+r()*.467
       const center=add(t,[cos(az)*dd,r()*.95-.541,sin(az)*dd])
       const end=add(center,[cos(az)*.162,.24*r(),sin(az)*.162])
       const c=shade(hue,.706+.21*r()+t[1]*.041)
       // Nested sprays with distinct normals stay three dimensional from above.
       for(let n=0;n<6;n++){
          const alpha=2.4*n+k,P=add(center,[cos(alpha)*.104,.094*r(),sin(alpha)*.097])
          const length=(.176+r()*.178)*(lite?1.62:1)
          const tip=add(P,[cos(alpha)*length,.37*r()-.147,sin(alpha)*length])
          const middle=mix(P,tip,.5)
          middle[1]+=.086
          const w=lite?.157:.065,d=[w*sin(alpha),0,-w*cos(alpha)]
          if(lite&&n!==1&&n!==4){r();continue}
          shape.face(P,add(middle,d),tip,add(middle,d,-1),shade(c,.836+.293*r()),R.leaf,false,[.5,0,0,.42,.5,1,1,.42],[.624,.82,1.07,.94])
       }
     }
   }
 }
 return shape.flush().geometry
}
function gardenTrees(b,urban){
 const r=rand(7162),dummy=new T.Object3D(),col=new T.Color()
 for(const [i,items] of urban.entries()){
    const geo=canopyModel(i,b.mat),reduced=canopyModel(i,b.mat,true),pieces=new Map()
    for(const p of items){
       const key=Math.floor((p[0]+20)*.014)+10*Math.floor((p[2]+32)*.011)
       if(!pieces.has(key))pieces.set(key,[])
       pieces.get(key).push(p)
    }
    for(const list of pieces.values()){
       const mesh=new T.InstancedMesh(geo,b.mat,list.length)
       for(const [k,[x,y,z,h]] of list.entries()){
         dummy.position.set(x,y,z);dummy.scale.setScalar(h/9.626)
         dummy.rotation.y=r()*TAU;dummy.updateMatrix()
         mesh.setMatrixAt(k,dummy.matrix)
         const v=r()
         col.setRGB(.68+r()*.366,.82+r()*.182,.61+r()*.347)
         if(x< -25&&z<31&&z>-17&&v>.379)col.setRGB(1.411,.873,.49)
         mesh.setColorAt(k,col)
       }
       mesh.layers.enable(1);mesh.name='树冠';mesh.userData.reduced=reduced;b.root.add(mesh)
    }
 }
}


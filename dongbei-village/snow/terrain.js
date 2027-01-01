import * as T from 'three'
import {CELL,TILE} from './snowfield.js'
import {clamp} from './ice.js'
import {V} from './environment.js'

function roadMaterial(tex,carPose){
  const mat=new T.MeshStandardMaterial({roughness:.85,envMapIntensity:.55})
  mat.onBeforeCompile=s=>{
    Object.assign(s.uniforms,{
      snowCol:{value:tex.base}, snowN:{value:tex.normal}, powder:{value:tex.height},
      asphalt:{value:tex.road}, asphaltN:{value:tex.tar}, cab:{value:carPose}
    })
    s.vertexShader=`
      attribute vec4 lane;
      attribute float ao;
      varying vec4 vl;
      varying vec3 land;
      varying float cavity;
    `+s.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
      vl=lane;land=position;cavity=ao;`)
    s.fragmentShader=`
      varying vec4 vl;
      varying vec3 land;
      varying float cavity;
      uniform vec4 cab;
      uniform sampler2D snowCol,snowN,powder,asphalt,asphaltN;
      float belt(float a,float w){
        float f=max(.007,fwidth(a)*.68);
        return 1.-smoothstep(w-f,w+f,abs(a));
      }
    `+s.fragmentShader.replace('#include <map_fragment>',`
      vec2 p=land.xz;
      vec2 uv=p*.36+land.yy*vec2(.063,.12);
      vec2 suv=p*.185+p.yx*vec2(.096,-.096);
      float f=texture2D(powder,uv*1.47).r;
      float drift=texture2D(powder,suv*.35).r;
      vec3 c=texture2D(snowCol,uv).rgb;
      float grain=texture2D(powder,suv*6.2).r;
      float track=smoothstep(.17,.87,vl.w);
      float x=vl.x,s=vl.y;
      float d=abs(x);
      float road=1.-smoothstep(3.31,3.45,d);
      float exposed=1.-smoothstep(.029,.12,vl.z+.019*(grain-.51));
      // Compacted grains, blade chatter and intermittent ribbons of slush.
      vec2 scrapeUv=vec2(x*1.62,s*.113);
      float streak=texture2D(powder,scrapeUv+f*.03).r;
      float slush=smoothstep(.57,.75,.65*streak+.24*grain+.11*f);
      float rub=smoothstep(.44,.79,streak);
      vec3 tarmac=texture2D(asphalt,p*.285).rgb*.79+vec3(.022,.035,.057);
      float dash=1.-smoothstep(2.65,2.73,mod(s+.6,5.8));
      float mark=belt(x,.071)*dash;
      float edge=belt(d-3.1,.065);
      vec3 paint=mix(vec3(1.,.56,.053),vec3(.79,.85,.85),edge);
      tarmac=mix(tarmac,paint,(mark+edge)*smoothstep(.14,.55,f*.35+grain*.65)*.87);
      tarmac=mix(vec3(.22,.28,.32)*(.44+f),tarmac,road);
      tarmac=mix(tarmac,vec3(.44,.57,.69),(.036+rub*.21+slush*.31)*(1.-track*.71));
      float bars=1.-smoothstep(.14,.23,abs(fract((s+x*.042)*4.61)-.5));
      tarmac*=1.-track*(.234+.104*bars);
      vec3 powderColor=mix(c*vec3(.87,.95,1.04),vec3(.76,.83,.92),.36);
      powderColor*=.85+drift*.25+(grain-.51)*.14;
      powderColor*=1.-track*(.22+.105*bars);
      vec2 rel=p-cab.xy;
      vec2 local=vec2(dot(rel,cab.wz),dot(rel,vec2(cab.z,-cab.w)));
      float contact=1.-smoothstep(.55,1.12,length(local/vec2(2.32,3.56)));
      float blade=1.-smoothstep(.0,.8,abs(local.y-3.52));
      blade*=1.-smoothstep(2.,2.83,abs(local.x));
      diffuseColor.rgb=mix(powderColor,tarmac,exposed)*cavity*(1.-.49*contact-.23*blade);
    `).replace('#include <roughnessmap_fragment>',`#include <roughnessmap_fragment>
      roughnessFactor=mix(.79+.19*grain,.41+.21*f+.12*slush-.067*track,exposed);
    `).replace('#include <normal_fragment_maps>',`#include <normal_fragment_maps>
      vec3 sn=texture2D(snowN,uv).xyz*2.-1.;
      vec3 an=texture2D(asphaltN,p*.285).xyz*2.-1.;
      vec3 grainN=mix(sn*.37,an*.33,exposed);
      vec3 N=normalize(normal+mat3(viewMatrix)*vec3(grainN.x,0.,grainN.y));
      normal=N;
    `)
  }
  return mat
}

// Conforming perimeter fans let neighbouring chunks use different LODs
// without opening cracks down the sides of freshly cut snowbanks.
function buildIndex(step){
  const pitch=TILE+1,idx=[]
  for(let j=0;j<TILE;j+=step)for(let i=0;i<TILE;i+=step){
    const k=i+j*pitch,a=k,b=k+pitch*step,c=b+step,d=a+step
    if(step===1||i>0&&j>0&&i+step<TILE&&j+step<TILE){
      idx.push(a,b,d,b,c,d)
      continue
    }
    const center=a+(step>>1)*(pitch+1)
    const edge=(from,to,inside)=>{
      const n=inside?1:step,offset=(to-from)/n
      for(let q=0;q<n;q++)idx.push(center,from+offset*q,from+offset*(q+1))
    }
    edge(a,b,i>0);edge(b,c,j+step<TILE);edge(c,d,i+step<TILE);edge(d,a,j>0)
  }
  return new T.Uint16BufferAttribute(idx,1)
}
const indexes=[1,2,4,8].map(buildIndex)
export function terrain(scene,tex,field){
  const carPose=new T.Vector4()
  const material=roadMaterial(tex,carPose)
  const tiles=[]
  const count=(TILE+1)**2
  const {nx,nz,x0,z0,rows,cols}=field
  for(let j=0;j<rows;j++)for(let i=0;i<cols;i++){
    const g=new T.BufferGeometry()
    for(const [name,size] of [['position',3],['normal',3],['lane',4],['ao',1]]){
      g.setAttribute(name,new T.BufferAttribute(new Float32Array(count*size),size).setUsage(T.DynamicDrawUsage))
    }
    const x=x0+(i+.5)*TILE*CELL,z=z0+(j+.5)*TILE*CELL
    g.boundingSphere=new T.Sphere(V(x,2.6,z),8.6)
    g.setIndex(indexes[1])
    const m=new T.Mesh(g,material)
    m.receiveShadow=true
    scene.add(m)
    tiles.push({i:i*TILE,j:j*TILE,m,g,x,z})
  }
  function refresh({g,i,j}){
    const {position,normal,lane,ao}=g.attributes
    const {base,depth,side,arc,tread}=field
    const at=k=>base[k]+depth[k]
    let id=0
    for(let z=j;z<=j+TILE;z++)for(let x=i;x<=i+TILE;x++){
      const k=z*nx+x,h=at(k)
      const l=at(k-(x?1:0)),r=at(k+(x<nx-1?1:0)),n=at(k-(z?nx:0)),s=at(k+(z<nz-1?nx:0))
      const dx=l-r,dz=n-s,inv=1/Math.sqrt(dx*dx+dz*dz+4*CELL*CELL)
      position.setXYZ(id,x0+x*CELL,h,z0+z*CELL)
      normal.setXYZ(id,dx*inv,2*CELL*inv,dz*inv)
      lane.setXYZW(id,side[k],arc[k],depth[k],tread[k]/255)
      const dip=Math.max(0,(l+r+n+s)*.25-h)
      ao.setX(id,clamp(1-dip*.98,.54,1))
      id++
    }
    for(const attr of [position,normal,lane,ao])attr.needsUpdate=true
  }
  tiles.forEach(refresh)
  function update(car,low){
    if(car.snow!==field){
      field=car.snow
      tiles.forEach(refresh)
    }
    carPose.set(car.x,car.z,car.sin,car.cos)
    for(const k of field.dirty)if(tiles[k])refresh(tiles[k])
    field.dirty.clear()
    for(const {m,g,x,z} of tiles){
      const d=(car.x-x)**2+(car.z-z)**2
      const k=d<400?0:d<(low?1060:2180)?1:d<4850?2:3
      g.setIndex(indexes[k])
      m.visible=d<(low?11500:21500)
      m.castShadow=d<625
    }
  }
  return {update}
}

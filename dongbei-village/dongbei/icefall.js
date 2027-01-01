import * as T from 'three'
import {glaze} from './hoarfrost.js'
import {random,noise} from '../snow/ice.js'
const {sin,cos,PI,abs}=Math
// A connected concave rock face, accreted ice curtains, spears and snow
// aprons. The geometry follows the creek head, with the spill low in its centre.
export function iceFall(k,m,c,_,g){
  const rng=random(876)
  const ice=c.std({color:0x91b8c2,roughness:.233,metalness:.026,normalMap:m.snow.normalMap,normalScale:new T.Vector2(.089,.236)})
  const opaque=c.std({color:0xe2f5f2,roughness:.364,normalMap:m.snow.normalMap,normalScale:new T.Vector2(.132,.172)})
  const stone=c.std({map:m.plaster.map,normalMap:m.bark.normalMap,normalScale:new T.Vector2(.7,.61),color:0x726b5e})
  const height=x=>8.16+1.73*sin(x*.54+.7)+.63*cos(x*1.66)+.31*cos(3*x)+.12*abs(x)
  // Ice and rock share the same local coordinates all the way down to
  // the apron. Moving the outcrop cannot stretch an old fracture mask.
  const f=g.survey||g.snow,level=f.foundation(69.5,-181.348,0)-1.7
  const foot=x=>f.foundation(69.5+x,-178.892,.57)-level
  const base=x=>foot(x)-.72
  for(const material of [ice,opaque]){
    material.userData.surface='frost'
    glaze(material,c.tex.height,c.tex.bark,true)
  }
  function sheet(x1,x2,start,end,f,mat,slices,tiers){
    const mesh=new T.PlaneGeometry(1,1,slices,tiers)
    const p=mesh.attributes.position,uv=mesh.attributes.uv
    for(let i=0;i<p.count;i++){
      const a=uv.getX(i),b=uv.getY(i)
      const x=x1+(x2-x1)*a
      const y=start(x)*(1-b)+end(x)*b
      const [dx,dz]=f(x,y,b)
      p.setXYZ(i,x+dx,y,dz)
      uv.setXY(i,.591*x+.051*y,.322*y)
    }
    // Keep the normals shared across tile seams. Each tile owns a range
    // in one draw call, so one hole needn't rebuild the entire cliff.
    mesh.computeVertexNormals()
    const source=mesh.toNonIndexed().attributes
    for(let y=0;y<tiers;y+=7)for(let x=0;x<slices;x+=9){
      const w=Math.min(9,slices-x),h=Math.min(7,tiers-y)
      const patch=new T.BufferGeometry()
      patch.userData.sheet=true
      for(const [key,attr] of Object.entries(source)){
        const n=attr.itemSize,count=6*n*w
        const data=new Float32Array(count*h)
        for(let j=0;j<h;j++){
          const a=((y+j)*slices+x)*6*n
          data.set(attr.array.subarray(a,a+count),j*count)
        }
        patch.setAttribute(key,new T.BufferAttribute(data,n))
      }
      k.add(patch,mat,0,0,0)
    }
  }
  const rough=(x,y)=>.59*noise(x*.72,y*.486,8)+.23*noise(x*1.9,y*1.341,1)
  const rock=(x,y,b)=>-.64-.36*b+.012*x*x+.407*sin(3.24*y+x*.31)+.689*rough(x,y)
  sheet(-12.31,12.22,()=>-7,x=>height(x)+.88,
    (x,y,b)=>[.275*noise(x*1.41,y,14),rock(x,y,b)],stone,98,59)
  // A few exposed ledges project through the thin ice at the margins.
  for(let i=-7;i<=7;i++){
    const x=i*1.514,h=height(x),z=.01*x*x-1.778
    const geo=new T.DodecahedronGeometry(1,1).scale(1.84,h*.82+.567,1.57)
    k.add(geo,stone,x,h*.18,z,.059,rng(),.074)
    k.ball(x,h+.32,z,1.591,.619,2.011,m.snow,13)
  }
  function column(x,top,z,len,width,tip,strand,mat){
    const sides=width>.17?12:7,rings=width>.14?12:6
    const mesh=new T.CylinderGeometry(1,1,1,sides,rings,true)
    const p=mesh.attributes.position,uv=mesh.attributes.uv,a0=rng()*PI,b0=rng()*PI
    for(let i=0;i<p.count;i++){
      const u=1-uv.getY(i),a=uv.getX(i)*PI*2
      const profile=strand?(1-.47*u)*(1-.094*cos(u*9.7+a0)):1-.36*sin(u*PI)
      const r=width*(profile*(1-u**(strand?3:9))+tip*u**(strand?3:9))
      const y=-len*u+.054*width*sin(3*a+u)
      const bulge=.069*cos(5*a+y*.114+a0)+.04*cos(a*7-y*1.91)+.077*sin(y*9.1+b0)
      const roll=width*(.128*sin(.93*y+a0)+.094*sin(2.03*y+b0))
      const fx=p.getX(i)*r*(.93+bulge)+roll,fz=p.getZ(i)*r*(1+bulge)+width*(.147*cos(1.83*y+b0)+.25*(1-u))
      p.setXYZ(i,fx,y,fz+(strand?0:1.086*u*u))
      uv.setXY(i,(x+width*a)*.63,(top+y)*.279)
    }
    mesh.computeVertexNormals()
    k.add(mesh,mat,x,top,z)
  }
  function crust(x,y,z,w,h,d){
    const geo=new T.SphereGeometry(1,15,9),p=geo.attributes.position
    for(let i=0;i<p.count;i++){
      const u=p.getX(i),v=p.getY(i),t=p.getZ(i)
      const r=1+.256*noise(u*1.62+x,v*1.1+y,t*1.15)
      p.setXYZ(i,u*w*r,v*h*r+.11*noise(u+x,y,4*t),t*d*r)
    }
    geo.computeVertexNormals()
    k.add(geo,m.snow,x,y,z)
  }
  for(const [left,right,reach] of [[-10,-7.71,.43],[-7.4,-4.32,.73],[-4.21,3.771,1],[4.02,7.04,.66],[8.6,10.13,.43]]){
    const toe=x=>height(x)-(height(x)-base(x))*(reach+.088*sin(x*3.7)+.062*cos(x*12.14))-.52
    const head=x=>height(x)+.067
    sheet(left,right,toe,head,(x,y,b)=>{
      const u=x+.035*sin(1.98*y+x)
      const drip=.011*x*x+.178*cos(u*13.2)+.117*sin(5.32*u)+.068*cos(27.3*u)
      return [.028*sin(2.38*y+5*x),.732+drip+.329*rough(x,y)+1.22*(1-b)**2]
    },ice,Math.ceil((right-left)*14),57)
    for(let x=left;x<right;x+=.158+rng()*.336){
      const width=.121+rng()*.471
      const top=head(x),end=Math.min(top-.2,toe(x))
      const z=.418+.008*x*x+rng()*.593
      const len=top-end
      if(len<.35)continue
      column(x,top,z,len,width,reach===1?.81:.112,reach<1,iColor())
      k.ball(x,top,z-.215,.42+width,.211+width*.69,.648+width,m.snow,8)
      for(let j=0;j<5;j++){
        const r=.022+rng()**2*.131
        const lip=rng()>.69
        const y=lip?end+.51:top-.151
        column(x+(rng()-.5)*.466,y,z+(lip?.005:width*.686),lip?.49+1.53*rng():len*(.29+rng()*.81),r,.026,true,iColor())
      }
      if(reach===1){
        const rise=1.478+.831*sin(x*1.21)+.343*rng()
        k.ball(x,foot(x)-.023,1.98,.822,rise,.773,iColor(),11)
        crust(x,foot(x)+rise*.721,1.84,.826,.49,.691)
        k.ball(x,foot(x)+.083,2.51,.783,.424+rng()*.329,.458,iColor(),8)
        if(rng()>.51)crust(x,foot(x)+.311,2.48,.57,.241,.493)
      }
    }
  }
  // Interrupted flow freezes over shelves and spreads across the scree.
  for(const [x,w,y] of [[-4.32,3.75,2.74],[3.41,2.12,4.38],[-1.26,1.96,.553],[6.24,3.18,3.39],[-6.44,3.18,.12]]){
    k.add(new T.DodecahedronGeometry(1,1).scale(w,.761,1.54),stone,x,y,.341,.11,.04,.017)
    for(let i=-5;i<=5;i++){
      const u=x+i*w*.178,h=y+.23+.29*rng()-.154*(i/5)**2
      const r=.223+.491*rng()
      crust(u,h+.046,1.248,.526+r,.238+.411*r,.973)
      for(let j=0;j<4;j++)column(u+j*.097,h+.004,1.889+r*.18,.33+rng()**2*1.81,rng()*.117+.062,.044,true,iColor())
    }
  }
  function iColor(){return rng()>.501?ice:opaque}
}

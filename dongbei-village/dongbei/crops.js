import * as T from 'three'
import {random} from '../snow/ice.js'

export function growHouse(scene,c,g){
  const rng=random(874),{m}=c,k=c.kit(scene,32,0,9)
  const plastic=k.site('东院暖棚',{floor:.544})
  const cane=c.kit(k.root,0,.69,0),film=c.std({color:0xc6e5f2,transparent:true,opacity:.335,side:T.DoubleSide,depthWrite:false,roughness:.42})
  cane.site(false)
  film.userData.surface='film'
  const edge=0x67837c
  for(let i=-4;i<=4;i++){
    const pts=[]
    for(let j=0;j<=12;j++){
      const a=j*Math.PI/12
      pts.push([i*1.265,.57+Math.sin(a)*3.62,Math.cos(a)*3.6])
    }
    k.pipe(pts,.052,0x788b89,23)
    k.pipe(pts.slice(2,-2).map(([x,y,z])=>[x,y+.05,z]),.036,m.snow,17)
  }
  for(const z of [-3.42,-2.42,0,2.42,3.42]){
    const y=.57+Math.sqrt(3.6**2-z*z)
    k.beam([-5.12,y,z],[5.12,y,z],.042,edge)
  }
  k.add(new T.CylinderGeometry(3.608,3.608,10.22,36,1,true,0,Math.PI),film,0,.57,0,0,0,Math.PI/2)
  k.box(0,.305,0,10.24,.39,7.16,m.timber)
  // Packed earth and boards between the two growing beds.
  for(let i=-10;i<=10;i++)k.box(i*.48,.513,0,.454,.063,1.78,m.oak)
  for(const d of [-1,1]){
    k.box(0,.449,d*3.544,10.23,.475,.117,m.teal)
    k.box(0,.495,d*1.965,9.9,.382,2.08,0x3a2a1e)
    for(const z of [d*.965,d*3])k.box(0,.572,z,9.912,.348,.118,m.oak)
    for(const x of [-4.896,4.896])k.box(x,.572,d*1.973,.129,.36,2.1,m.timber)
    const xe=d*5.115
    for(let j=-6;j<=6;j++){
      const z=j*.572,y=Math.sqrt(3.57**2-z*z)
      if(d===-1&&Math.abs(z)<1)continue
      k.cyl(xe,.57+y/2,z,.032,y,edge)
      k.box(xe,.57+y/2,z,.021,y,.571,film)
    }
    plastic.boxes.push(g.box(32,9+d*2.38,10.35,2.67,4))
    for(let i=-5;i<=5;i++)for(let j=0;j<2;j++){
      const x=i*.842+rng()*.109,z=d*(1.49+j*.861)+rng()*.246
      const h=1.277+rng()*.763
      // Bind all fourteen leaf faces and the ear to one dry stalk.
      const stalk={mode:'stalk',name:'苞米秆',density:251}
      cane.mark(stalk,'stem','wood')
      cane.cyl(x,h*.5,z,.023,h,0x7c952e,0,0,0,6,.012)
      cane.mark(stalk,'trim','cloth')
      for(let n=0;n<7;n++){
        const a=n*2.51+z*63
        const dx=Math.sin(a),dz=Math.cos(a),l=(.5+rng()*.24)*(n>4?.72:1)
        const base=h*(.13+.119*n)
        const strip=new T.PlaneGeometry(1,1,2,6),attr=strip.attributes.position
        for(let v=0;v<attr.count;v++){
          const f=attr.getY(v)+.5
          const s=attr.getX(v)*.19*Math.sqrt(Math.sin(Math.PI*f))
          attr.setXYZ(v,x+dx*l*f+dz*s,base+(n>4?.52:.36)*Math.sin(f*2.51)-Math.abs(s)*.42,z+dz*l*f-dx*s)
        }
        strip.computeVertexNormals()
        cane.add(strip,n%2?0x72942d:0x476628,0,0,0)
        const rev=strip.clone(),idx=rev.index.array
        for(let n=0;n<idx.length;n+=3){const temp=idx[n];idx[n]=idx[n+1];idx[n+1]=temp}
        rev.computeVertexNormals()
        cane.add(rev,0x668035,0,0,0)
      }
      const y=h*.57
      cane.mark(stalk,'ear','fruit')
      cane.cyl(x,y+.04,z-d*.064,.054,.267,0x81932e,d*-.37,0,0,7,.074)
      cane.cyl(x,y+.174,z-d*.124,.052,.201,rng()<.55?0xf6b424:0xfacc5d,d*-.37,0,0,8,.028)
      cane.mark(stalk,'trim','wood')
      for(const u of [-1,0,1])cane.beam([x,h-.03,z],[x+.127*u,h+.157,z+.04],.011,0xc4ac63,4,.004)
      cane.mark()
    }
  }
  const crop=cane.finish()
  for(const d of [-1,1])k.box(-5.157,1.793,d*.989,.132,2.576,.161,m.teal)
  k.box(-5.157,3,0,.152,.178,2.107,m.teal)
  k.box(-5.16,3.456,0,.165,.762,2.627,m.teal)
  k.sign('东 院 暖 棚',-5.264,3.461,0,2.38,.583,'#ffedaa','#174539',true,-Math.PI/2)
  for(let i=1;i<=3;i++)k.box(-5.11-i*.291,.44-i*.11,0,.315,.181,1.86,m.timber)
  plastic.boxes.push(g.box(37.12,9,.14,7.12,4))
  k.finish()
  return {root:k.root,update(){crop.scale.y=.199+.801*Math.sqrt(g.harvest)}}
}

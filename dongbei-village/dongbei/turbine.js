import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {damp,TAU} from '../snow/road.js'

const {PI,sin,cos}=Math
const black=0x14181b,grip=0x22282a,iron=0x394245,orange=0xd34e0f,amber=0xea9a16,steel=0x87867b
const front=PI/2

function panel(c,parent){
  const k=c.kit(parent,-.061,.085,.178)
  k.root.rotation.set(-.573,-.661,-.119,'YXZ')
  k.box(0,0,-.004,.119,.066,.041,black,0,0,0,.011)
  k.box(0,0,.012,.112,.059,.014,0x53544e,0,0,0,.005)
  k.box(0,0,.017,.109,.056,.008,grip,0,0,0,.004)
  k.box(-.009,.005,.022,.071,.024,.004,0x071113,0,0,0,.002)
  for(const d of [-1,1]){
    for(const j of [-1,1]){
      const x=.048*d,y=.022*j
      k.cyl(x,y,.021,.0033,.002,steel,front,0,0,8)
      k.box(x,y,.0222,.004,.00087,.00041,black,0,0,.87*d)
    }
  }
  // Five glass windows sit on the metal plate. Only the segments backed
  // by the current battery charge light up. The last window warns at 20%.
  const leds=c.kit(k.root)
  const glow=new T.MeshBasicMaterial({color:0xb6e899,toneMapped:false})
  for(let i=0;i<5;i++){
    const x=-.034+i*.0126
    k.box(x,.005,.024,.00936,.0134,.0019,0x272f24,0,0,-.057,.001)
    leds.add(new T.PlaneGeometry(.00927,.0134),glow,x,.005,.0251,0,0,-.057)
  }
  const bar=leds.finish(false).children[0]
  bar.name='电量'
  k.sign('辽东  ·  B36',-.01,-.016,.0221,.061,.011,'#e8dcb6','#272d2e')
  k.box(.037,.001,.022,.017,.033,.006,0x101617,0,0,0,.002)
  const slider=c.kit(k.root,.037,.001,.026)
  slider.box(0,0,0,.013,.014,.009,orange,0,0,0,.003)
  for(let i=-1;i<=1;i++)slider.box(0,.003*i,.004,.011,.001,.002,amber)
  const switcher=slider.finish(false)
  k.finish(false)
  let last=-1
  return (power,side)=>{
    const n=Math.ceil(clamp(power,0,100)/20)
    if(n!==last){
      last=n
      bar.geometry.setDrawRange(0,n*6)
      glow.color.setHex(n<=1?0xff7752:n===2?0xffbd46:0xa6ea87)
    }
    switcher.position.y=.001+.0084*side
  }
}

function intake(c,k,gear){
  const ring=(radius,bore,z,mat)=>k.add(new T.TorusGeometry(radius,bore,9,54),mat,0,0,z)
  const barrel=(r,l,z,mat,n=48,rt=r)=>k.cyl(0,0,z,r,l,mat,front,0,0,n,rt)
  barrel(.096,.041,.237,iron,56,.098)
  barrel(.091,.002,.259,0x070b0e,56)
  const rotor=c.kit(k.root,0,0,.262)
  for(let j=0;j<9;j++){
    const a=j*TAU/9
    const blade=new T.PlaneGeometry(.028,.066,5,7),p=blade.attributes.position
    for(let i=0;i<p.count;i++){
      const x=p.getX(i),y=p.getY(i)
      p.setXYZ(i,x-y*.366+3.84*y*y,y+.049,.342*x+.016*x*y)
    }
    blade.computeVertexNormals()
    rotor.add(blade,j%3?0x434948:0x535855,0,0,0,0,0,a)
  }
  const fan=rotor.finish(false)
  for(const r of [.089,.081,.073,.065,.057,.049,.041,.033])ring(r,.00147,.274,grip)
  for(let i=0;i<28;i++){
    const a=i*TAU/28
    k.box(.061*sin(a),.061*cos(a),.277,.003,.072,.004,iron,0,0,-a)
  }
  ring(.094,.0054,.273,black)
  ring(.096,.0032,.27,gear.steel)
  ring(.092,.002,.279,iron)
  barrel(.031,.021,.276,iron)
  barrel(.022,.004,.288,black)
  barrel(.0155,.007,.291,gear.steel,6)
  barrel(.0068,.002,.295,grip,6)
  for(let i=0;i<8;i++){
    const a=i*TAU/8+.254
    const x=.093*sin(a),y=.093*cos(a)
    k.cyl(x,y,.278,.0068,.007,black,front,0,0,12)
    k.cyl(x,y,.282,.0048,.003,gear.steel,front,0,0,8)
    k.cyl(x,y,.283,.0024,.002,0x262522,front,0,0,6)
  }
  return fan
}

export function turbine(c,k,gear){
  const barrel=(r,l,z,mat,n=48,rt=r)=>k.cyl(0,0,z,r,l,mat,front,0,0,n,rt)
  const ring=(r,b,z,m)=>k.add(new T.TorusGeometry(r,b,8,46),m,0,0,z)
  barrel(.059,.481,-.209,gear.pad,56,.064)
  barrel(.068,.051,-.437,iron)
  barrel(.0682,.008,-.421,amber)
  barrel(.069,.012,-.402,gear.steel)
  for(let i=0;i<15;i++){
    const z=-.385+i*.015
    barrel(.063,.013,z,black)
    ring(.064,.00445,z,i%4?grip:iron)
  }
  barrel(.072,.055,-.139,gear.red)
  for(const z of [-.16,-.117]){
    barrel(.074,.014,z,gear.steel)
    ring(.074,.00163,z+.006,black)
    for(let j=0;j<15;j++){
      const a=j*TAU/15
      k.box(.074*sin(a),.074*cos(a),z,.009,.0015,.003,black,0,0,-a)
    }
  }
  // Ring, mechanical stop and a pair of deflectors on the rotating cowl.
  const swivel=c.kit(k.root,0,0,-.47)
  swivel.cyl(0,0,0,.071,.045,black,front,0,0,46,.069)
  swivel.cyl(0,0,.019,.072,.009,gear.steel,front,0,0,46)
  swivel.cyl(0,0,-.017,.071,.009,orange,front,0,0,46)
  swivel.box(0,.072,0,.011,.011,.038,amber,0,0,0,.002)
  for(const d of [-1,1]){
    swivel.box(.063*d,.005,-.021,.019,.046,.046,grip,0,0,0,.004)
    swivel.cyl(.065*d,.006,.002,.006,.003,steel,front,0,0,8)
  }
  const deflector=swivel.finish(false)
  deflector.name='出风转环'
  barrel(.074,.111,-.057,gear.red,54,.083)
  barrel(.095,.039,-.004,gear.pad,54,.083)
  barrel(.099,.164,.098,gear.red,56,.093)
  barrel(.101,.014,.185,gear.steel,56)
  barrel(.103,.023,.201,gear.pad,56)
  barrel(.104,.006,.208,amber)
  barrel(.101,.012,.218,grip)
  barrel(.098,.009,.223,gear.steel)
  for(const z of [.031,.049,.154,.172])ring(.094+z*.025,.003,z,gear.red)
  for(let j=0;j<14;j++){
    const a=j*.217-1.763
    k.box(.0976*sin(a),.0976*cos(a),.103,.011,.006,.087,black,0,0,-a,.002)
    k.box(.0993*sin(a+.095),.0993*cos(a+.095),.104,.005,.006,.09,gear.red,0,0,-a-.095,.0019)
    if(j%3===0)k.cyl(.098*sin(a),.098*cos(a),.154,.0043,.007,gear.steel,0,0,-a,6)
  }
  k.box(0,.09,.042,.059,.043,.193,gear.pad,0,0,0,.011)
  k.box(0,.112,.038,.046,.012,.182,gear.steel,0,0,0,.004)
  k.box(0,.119,.039,.039,.008,.176,black,0,0,0,.003)
  for(let j=0;j<14;j++)k.box(0,.125,-.039+.012*j,.037,.004,.007,iron,0,0,0,.001)
  for(let i=-1;i<=1;i++)k.box(i*.007,.126,-.057,.003,.006,.019,amber)
  const read=panel(c,k.root),fan=intake(c,k,gear)
  fan.name='风轮'
  k.pipe([[-.043,.044,-.212],[-.069,.05,-.089],[-.096,-.014,.033],[-.095,-.013,.174]],.0068,amber)
  k.pipe([[-.059,-.023,-.12],[-.103,-.028,-.012],[-.156,-.108,.06],[-.21,-.193,.142]],.0132,black)
  for(let i=0;i<3;i++)k.box(-.072,.05,-.119+.008*i,.012,.021,.004,gear.steel,0,0,.577,.001)
  k.box(.006,-.104,-.104,.042,.154,.055,black,0,0,0,.013)
  for(let j=0;j<6;j++)k.box(.006,-.141+.012*j,-.104,.046,.008,.058,grip,0,0,0,.004)
  let rpm=0,side=0
  return (g,dt,motion)=>{
    side=damp(side,-g.throwSide,18.27,dt)
    rpm=damp(rpm,g.cut,g.cut>rpm?17.7:5.33,dt)
    read(g.power,side)
    // Angular motion is capped to avoid strobing the spokes at low fps.
    fan.rotation.z=(fan.rotation.z+Math.min(.228,dt*13.71)*rpm)%TAU
    deflector.rotation.z=-.912*side
    const load=g.contact>0?rpm:0
    k.root.rotation.z=-side*.028+(motion?.004*sin(g.time*31.9)*load:0)
    k.root.rotation.x=.041+.026*rpm+.015*load
  }
}

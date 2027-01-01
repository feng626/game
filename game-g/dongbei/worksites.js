import {random} from '../snow/ice.js'
import {lantern,roof} from './village.js'
import {spots,lake} from './fishing.js'
import {openSite,outposts} from './outposts.js'

const pi=Math.PI
export function worksites(scene,c,g){
  const {m}=c,rand=random(1427),models=[]
  const ice=c.std({color:0xabcfe1,roughness:.27,metalness:.18,emissive:0x4cdcff,emissiveIntensity:.044})
  ice.userData.surface='frost'
  const shade=c.std({color:0x264751,normalMap:m.timber.normalMap,normalScale:m.metal.normalScale})
  let zone
  const barrier=(i,x,z,w,d)=>{
    zone.boxes.push(g.box(x,z,w,d))
    g.boxes.at(-1).site=i
  }
  function sign(k,text,w,y,z){
    k.box(0,y,z,w,.533,.134,m.teal)
    k.sign(text,0,y,z+.079,w-.09,.459,'#ffefc4','#164a50',true)
  }
  function shed(k,w,d,y){
    for(const s of [-1,1])for(const v of [-1,1])k.box(s*(w/2-.12),y*.393,v*(d/2-.12),.164,y*1.32,.162,m.timber)
    k.box(0,.225,0,w,.33,d,m.floor)
    k.box(0,y-.082,0,w+.18,.181,d+.13,m.oak)
    roof(k,m,w,d,y,.733,rand)
  }
  function dryer(k){
    k.box(0,1.429,0,3.04,3.98,4.41,m.darkbrick)
    roof(k,m,3.18,4.55,3.39,.884,rand)
    k.cyl(-.79,4.042,-.611,.176,1.994,m.metal)
    k.cyl(-.79,5.143,-.611,.31,.217,m.sheet,0,0,0,11,.074)
    k.box(0,1.571,2.239,2.33,1.985,.088,0x35281e)
    for(let j=0;j<5;j++){
      const y=.695+j*.351
      k.box(0,y,2.416,2.143,.073,.39,m.oak)
      for(let i=0;i<11;i++)k.ball((i-5)*.191,y+.129,2.418,.084,.089,.083,i%3?0xcf5424:0xf19329,9)
    }
    sign(k,'果 干 烘 房',2.29,2.966,2.281)
    lantern(k,m,-1.36,2.84,2.573,.621)
  }
  function weather(k){
    for(const x of [-.638,.638])for(const z of [-.638,.638]){
      k.box(x,1.057,z,.174,3.951,.178,m.timber)
      k.beam([x,.1,z],[x,2.3,-z],.061,m.timber)
    }
    k.box(0,2.329,0,1.483,1.335,1.466,m.plaster)
    for(let i=0;i<9;i++)k.box(0,1.861+i*.116,.743,1.293,.049,.12,0x798788,.255)
    k.box(0,3.062,0,1.721,.205,1.683,m.snow,0,0,0,.071)
    sign(k,'气象站',1.483,1.391,.736)
    k.cyl(0,4.216,0,.047,3.658,m.metal)
    k.box(-.609,4.948,0,1.251,.051,.051,0xd6d7d3)
    k.box(-1.08,4.948,0,.57,.353,.069,0xd03319)
    const rotor=c.kit(k.root,0,5.851,0)
    for(let i=0;i<3;i++){
      const a=i*pi*2/3,x=Math.cos(a)*.727,z=Math.sin(a)*.727
      rotor.beam([0,0,0],[x,0,z],.021,m.metal)
      rotor.ball(x,0,z,.124,.124,.157,m.sheet,12)
    }
    rotor.finish(false)
    return t=>{rotor.root.rotation.y=t*2.93+.72*Math.sin(t)}
  }
  function iceLamp(k,x,y,z,s){
    k.cyl(x,y+.182*s,z,.356*s,.38*s,m.darkbrick,0,0,0,8)
    k.cyl(x,y+.754*s,z,.31*s,.82*s,ice,0,0,0,8,.264*s)
    k.cyl(x,y+1.18*s,z,.365*s,.128*s,m.sheet,0,0,0,8)
    k.cyl(x,y+1.326*s,z,.413*s,.216*s,m.snow,0,0,0,8,.096*s)
    k.cyl(x,y+1.496*s,z,.073*s,.188*s,ice)
    for(let i=0;i<6;i++)k.box(x+Math.sin(i*pi/3)*.297*s,y+.758*s,z+Math.cos(i*pi/3)*.297*s,.024*s,.812*s,.026*s,m.metal)
  }
  function workshop(k){
    shed(k,4.063,2.966,3.182)
    k.box(0,.58,0,4.06,2.36,2.92,m.darkbrick)
    for(let j=0;j<6;j++)for(let i=0;i<3-(j%3===0?1:0);i++)
      k.box((j-2.5)*.613,1.189+i*.407,.129,.573,.397,1.391,ice,0,.036*rand(),0,.063)
    for(const s of [-1,1])iceLamp(k,s*1.231,.739,1.3,1.17)
    sign(k,'冰 灯 作 坊',2.573,2.788,1.526)
  }
  function market(k){
    shed(k,3.52,2.673,2.951)
    k.box(0,1.578,-1.229,3.322,2.39,.118,m.teal)
    for(let i=0;i<6;i++)k.box(0,.489+i*.131,.646,3.453,.119,1.248,m.oak)
    k.box(0,1.272,.642,3.38,.149,1.171,ice)
    for(let i=0;i<7;i++){
      const x=i*.457-1.354,z=.643
      k.ball(x,1.424,z,.136,.122,.403,0x6d898a,11)
      k.ball(x,1.469,z+.269,.091,.079,.112,0x6f7962,9)
      k.cyl(x,1.458,z-.432,.159,.281,m.sheet,pi/2,.28,0,4,.016)
      k.ball(x+.071,1.51,z+.305,.021,.021,.021,0x141811,7)
    }
    sign(k,'海 岛 收 鱼',2.105,2.59,1.342)
    for(const x of [-1.369,1.369])lantern(k,m,x,2.312,1.095,.62)
  }
  function stack(k){
    shed(k,2.614,2.256,2.746)
    for(let j=0;j<6;j++)for(let i=0;i<7-(j%2);i++){
      const x=(i-3+(j%2)*.5)*.303,y=.61+j*.263
      k.cyl(x,y,.019,.147,2.169,m.bark,pi/2,0,0,11)
      k.cyl(x,y,1.121,.121,.047,m.roundwood,pi/2,0,0,11)
    }
    sign(k,'护路柴棚',1.91,2.369,1.084)
  }
  for(const a of outposts){
    const {area:i,x,z,w,d}=a
    if(i===9)continue
    const floor=g.snow.foundation(x,z,0)+(i===5?.406:.054)
    const k=c.kit(scene,x,floor,z,i===7?-pi/2:i===1?pi:0)
    zone=k.site(a.name,{site:i,shift:g.groundShift(x,z)})
    const move=({1:dryer,3:weather,5:workshop,7:market,8:stack})[i](k)
    models.push({root:k.finish(),i,move})
    barrier(i,x,z,w,d)
  }
  for(const spot of spots){
    const {x,z}=spot,k=c.kit(scene,x,lake.y,z)
    zone=k.site('河湾暖棚',{site:9,floor:lake.y})
    for(const d of [-1,1]){
      for(const s of [-1,1]){
        k.box(d*1.967,1.513,s*1.917,.112,3.054,.125,m.oak)
        barrier(9,x+d*1.967,z+s*1.917,.121,.121)
      }
      k.box(d*1.967,.592,-.28,.093,1.197,3.217,shade)
      k.box(d*1.974,.993,-.28,.111,.11,3.237,0xda5922)
      barrier(9,x+d*1.967,z-.28,.116,3.22)
      k.box(d*1.039,3.241,0,2.259,.101,4.325,shade,0,0,-d*.296)
      k.box(d*1.039,3.32,0,2.149,.12,4.398,m.snow,0,0,-d*.296)
    }
    k.box(0,.673,-1.878,3.911,1.367,.093,shade)
    barrier(9,x,z-1.878,3.911,.102)
    k.box(0,2.969,1.915,4.239,.142,.172,m.oak)
    sign(k,'河 湾 暖 棚',2.347,2.855,2.053)
    lantern(k,m,-1.611,2.499,1.934,.644)
    k.cyl(1.42,.545,-1.422,.294,.892,m.darkbrick,0,0,0,9)
    k.cyl(1.42,1.011,-1.422,.334,.069,m.metal)
    k.cyl(1.42,1.167,-1.422,.24,.289,m.lamp)
    k.cyl(1.42,1.353,-1.422,.311,.147,m.sheet,0,0,0,9,.105)
    barrier(9,x+1.42,z-1.422,.641,.655)
    models.push({root:k.finish(),i:9})
  }
  const yard=c.kit(scene,14,0,4.776)
  zone=yard.site('门前冰灯')
  for(const x of [-1.75,1.75]){iceLamp(yard,x,.179,0,1.08);barrier(5,14+x,4.776,.606,.606)}
  models.push({root:yard.finish(),i:5})
  return t=>{
    const p=g.viewer
    for(const o of models){
      o.root.visible=openSite(g,o.i)&&(p.x-o.root.position.x)**2+(p.z-o.root.position.z)**2<9800
      if(o.root.visible)o.move?.(t)
    }
  }
}

import * as T from 'three'
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js'
import {clamp,random} from '../../snow/ice.js'
import {damp,angle} from '../../snow/road.js'
import {expression} from '../features.js'
import {traceStep} from '../footfall.js'
import {openingTracks} from '../snowpack.js'
import {strides} from './market-stride.js'
import {marketCloth,tailoring,hood,sleeve,feltCap} from './market-clothes.js'
import {hangBag,giftBag} from './shopping-bag.js'

const {sin,cos,PI,abs,max,min,atan2,hypot}=Math,TAU=PI*2
const colors=[0x86382c,0x24405c,0x87293b,0x4b5944,0xc3822d,0x294e4d,0xac3037,0x594337,0x2e394e,0x842114]
const trims=[0x343025,0x302826,0xd3a36a,0x242723,0xc8b585,0x193435,0x4a171d,0x221a15,0x505963,0x642c22]
const roles=[4,1,2,3,0,2,5,0,3,4]

function coat(k,shade,width,length){
  const g=new T.CylinderGeometry(1,1,1,22,27,true),p=g.attributes.position
  for(let i=0;i<p.count;i++){
    const x=p.getX(i),z=p.getZ(i),f=p.getY(i)+.5,h=f*length
    const r=1-.386*clamp((f-.866)/.134)**1.6+.058*cos(6.28*f)-.041*cos(6.28*f*6)+.015*sin(z*23+x*9+h*12)
    p.setXYZ(i,x*r*width,h+.623-length,z*r*.161-.017)
  }
  g.computeVertexNormals()
  k.add(g,shade,0,0,0)
}
// A single draw call per coat, cap, legs, bag and boots. Build the bind pose
// once and animate the joints instead of drawing separate boxes per limb.
function shopper(scene,c,tex,mat,i){
  const color=colors[i],hat=trims[i],scarf=colors[(i+6)%10],sole=0x211f1e
  const role=roles[i],woman=role===4||role===2,apron=i<2
  const cap=i%3,bag=!apron&&i%4!==2
  const width=[.221,.242,.203,.232,.222,.225,.195,.226,.248,.21][i]
  const tailor=tailoring(color,hat,scarf,cap)
  const bases=[],pieces=[]
  function joint(parent,x,y,z,build){
    const b=new T.Bone()
    if(parent)parent.add(b)
    b.position.set(x,y,z)
    const index=bases.length;bases.push(b)
    const k=c.costume(new T.Group())
    build(k)
    const part=k.finish(false)
    b.updateWorldMatrix(true,false)
    for(const mesh of part.children){
      const geo=mesh.geometry,n=geo.attributes.position.count
      geo.applyMatrix4(b.matrixWorld)
      tailor(geo)
      // One rigid influence per vertex. The full 0..255 range stores a
      // weight of exactly one, so no rounding is introduced at the joints.
      const bone=new Uint8Array(n*4),weight=new Uint8Array(n*4)
      for(let v=0;v<n*4;v+=4){bone[v]=index;weight[v]=255}
      geo.setAttribute('skinIndex',new T.BufferAttribute(bone,4))
      geo.setAttribute('skinWeight',new T.BufferAttribute(weight,4,true))
      pieces.push(geo)
    }
    return b
  }
  const trunk=joint(null,0,.888,0,k=>{
    coat(k,color,width,woman?.828:.719)
    k.ball(0,.487,-.041,width*.99,.158,.143,color,13)
    k.cyl(0,.654,.01,.07,.164,0x956a51)
    for(const d of [-1,1]){
      k.box(.112*d,.089,.137,.102,.037,.013,hat,0,.374*d,.292*d)
      k.pipe([[d*.187,.499,-.027],[d*.117,.565,.107],[d*.074,.53,.167]],.018,scarf,7)
    }
    if(apron){
      k.box(0,.115,.167,.366,.784,.029,i?0x1b3c50:0x60241c,-.021,0,0,.021)
      k.box(0,.124,.188,.267,.148,.009,i?0x325967:0x8e392a)
      k.box(0,.443,.182,.303,.023,.012,0xc7a378)
    }else{
      k.box(.004,.219,.151,.024,.656,.018,hat)
      for(let j=0;j<5;j++)k.cyl(.004,.033+.103*j,.166,.008,.013,0xad8f62,PI/2,0,0,8)
    }
    k.ball(0,.517,-.097,width*.865,.138,.129,color,16)
    hood(k,width,color,hat)
    k.cyl(0,.602,0,.181,.101,scarf,.117,.1,.043,18,.148)
    k.cyl(0,.647,0,.161,.065,scarf,-.046,.1,-.076,19,.127)
    k.cyl(0,.634,0,.164,.009,0xc49964,-.043,.1,-.076,19)
    k.box(.102,.441,.144,.091,.3,.044,scarf,-.11,.265,.294,.012)
    for(let a=0;a<5;a++)k.beam([.087+.014*a,.318,.161],[.096+.017*a,.244+.018*(a%2),.167],.0039,scarf)
  })
  const head=joint(trunk,0,.776,.029,k=>{
    const hair=role===3?0x4b4843:0x2f1c13
    k.ball(0,.017,-.037,.099,.127,.094,hair,15)
    if(woman)k.ball(0,-.011,-.117,.056,.058,.055,hair)
    feltCap(k,hat,scarf,cap)
    for(const d of [-1,1]){
      k.ball(.087*d,.013,.044,.012,.059,.023,hair,9,.154*d)
      k.ball(d*.092,-.012,.009,.011,.023,.013,0xb87958)
      if(cap===1)k.ball(d*.104,.011,.013,.016,.077,.064,hat,12,.06*d)
    }
  })
  const limbs=[]
  for(const d of [-1,1]){
    const upper=joint(trunk,d*width*.973,.519,0,k=>{
      k.ball(0,-.024,0,.094,.105,.097,color,12)
      sleeve(k,color,d)
    })
    const fore=joint(upper,0,-.277,0,k=>{
      k.ball(0,0,0,.077,.09,.081,color,11)
      sleeve(k,color,d,true)
      k.cyl(0,-.226,0,.076,.059,hat,0,0,0,16,.08)
      k.cyl(0,-.225,0,.078,.006,0xa68349,0,0,0,18)
      k.ball(0,-.309,.009,.053,.086,.049,sole,11)
      k.ball(-d*.043,-.304,.033,.023,.049,.025,sole,8)
    })
    const sack=d>0&&bag?joint(fore,0,-.322,0,k=>giftBag(k,i,hat)):null
    const thigh=joint(trunk,d*.102,0,0,k=>{
      k.cyl(0,-.196,0,.092,.433,0x282c33,0,0,0,13,.11)
      k.ball(0,-.39,.014,.091,.105,.096,0x282c33,11)
    })
    const knee=joint(thigh,0,-.414,0,k=>{
      k.cyl(0,-.122,.004,.086,.302,0x282c33,0,0,0,13,.092)
      k.cyl(0,-.293,0,.071,.242,sole,0,0,0,12,.093)
      k.cyl(0,-.211,0,.091,.021,0x483b2d)
    })
    const boot=joint(knee,0,-.414,0,k=>{
      k.ball(0,-.032,.047,.081,.076,.151,sole,12)
      k.box(0,-.089,.047,.155,.052,.284,0x342c24,0,0,0,.022)
    })
    limbs.push({d,upper,fore,thigh,knee,boot,sack})
  }
  const mesh=new T.SkinnedMesh(mergeGeometries(pieces),mat)
  const actor=new T.Group()
  scene.add(actor);actor.add(mesh)
  mesh.add(trunk)
  mesh.bind(new T.Skeleton(bases))
  mesh.boundingSphere=new T.Sphere(new T.Vector3(0,.942,0),1.19)
  mesh.castShadow=mesh.receiveShadow=true
  mesh.userData.visualOnly=true
  actor.visible=false
  actor.name=apron?(i?'鲜鱼摊主':'糖葫芦摊主'):'赶集的乡亲'
  const animate=expression(c,head,role,tex,true)
  actor.role=10+i;actor.performanceRig={head,torso:trunk,contacts:[{},{}],
    arms:limbs.map(l=>l.upper),forearms:limbs.map(l=>l.fore),legs:limbs.map(l=>l.thigh),
    knees:limbs.map(l=>l.knee),boots:limbs.map(l=>l.boot)}
  actor.scale.setScalar([.971,1.03,.915,.993,.963,.937,1.011,.969,1.05,.912][i])
  const parcel=limbs[1].sack
  const swing=parcel?hangBag(actor,parcel,width):null
  if(parcel)parcel.name='福字年货袋'
  const terrain=strides(actor,trunk,limbs)
  function move(t,distance,speed,look,reach,brace,lead=0,field=null){
    const stride=distance/(1.116*actor.scale.x),beat=stride*TAU,clock=t+i*1.383
    const idle=1-speed
    trunk.position.y=.888+.016*cos(beat*2)*speed-.097*brace+.003*sin(clock*2.5)
    trunk.rotation.set(.017+.072*speed+(parcel?.161:.294)*brace+.069*reach,.09*speed*sin(beat)+.144*look*idle+.23*lead,
      .026*speed*sin(beat)+.016*cos(clock*1.56))
    head.rotation.set(.033+reach*.186+.023*sin(clock*1.74),look*.79+.05*sin(t*1.77+i)+.641*lead,-.048*look)
    animate(clock,brace,0,0,look,head.rotation.x)
    for(const {d,upper,fore,thigh,knee,boot,sack} of limbs){
      const f=(stride+(d===1?.5:0))%1
      const raise=clamp((f-.58)/.42)
      const front=f<.58?.3236-f*1.116:-.3236+.6472*raise*raise*(3-2*raise)
      if(!field){
        const lift=.119*sin(raise*PI)*speed
        const dz=front*speed+.045*d*idle
        const height=trunk.position.y-.115-lift
        const tilt=atan2(-dz,height),flex=Math.acos(clamp(hypot(dz,height)/.828,-1,1))
        thigh.rotation.x=tilt-flex-trunk.rotation.x
        knee.rotation.x=2*flex
        boot.rotation.x=-tilt-flex-.164*sin(raise*TAU)*speed
      }
      const hand=d<0?reach:0
      const shield=sack?.181*brace:brace
      upper.rotation.set(-.126+front*speed*(sack?.426:1.07)-hand*.529-1.082*shield,0,
        d*(.082+.023*sin(beat)+.188*hand+.088*shield))
      fore.rotation.set(-.261-.069*sin(clock*1.64)-hand*.948-.967*shield,0,-d*.051)
    }
    if(field)terrain(field,t,stride,speed,brace)
    return swing?.(t)||0
  }
  const footprint=new T.Vector3()
  function plant(left){
    const leg=limbs[left?1:0]
    return leg.boot.localToWorld(footprint.set(0,-.111,.047))
  }
  return {actor,move,plant,limbs,head,trunk}
}

// The two helpers from the market both leave their parcels at the stall.
// Each has an independent rig so a cut away can't move a pedestrian or
// reset a route, and both sleeves still deform with the arm bones.
export function festivalHelper(scene,c,id){
  const cloth=marketCloth(c)
  const person=shopper(scene,c,c.tex,cloth,id)
  person.actor.name='秧歌队鼓手'
  person.actor.visible=true
  return person
}

// Sorted walking lanes leave the counter, the ring toss and both delivery
// approaches clear. Stops face a real stall. Foot travel uses metres, not time.
const lane=[[10.37,-133.81],[16.67,-133.63],[22.66,-133.076],[28.32,-133.281],[32.66,-132.53],
  [31.39,-130.73],[29.49,-128.23,3.61],[27.75,-131.01],[23.63,-131.61],[19.06,-131.76],
  [15.72,-131.46],[14.05,-128.39,3.28],[12.93,-131.26],[10.08,-131.33]]
const fixed=[[14.39,-126.17],[29.57,-124.43],[16.93,-128.33],[30.31,-127.24]]
const start=[0,0,0,0,1,3,5,8,10,12]
const bearing=(x,z,p)=>atan2(p.x-x,p.z-z)
const separation=(a,b)=>hypot(a.x-b.x,a.z-b.z)
const index=i=>(i+lane.length)%lane.length
export function streetCrowd(scene,c,g,tex){
  const rnd=random(44128)
  const cloth=marketCloth(c)
  const walkers=colors.map((_,i)=>{
    const {actor,move,plant}=shopper(scene,c,tex,cloth,i)
    const target=start[i],sign=i%3?1:-1
    const [x,z]=fixed[i]||lane[target]
    actor.position.set(x,0,z)
    const [nx,nz]=lane[index(target+sign)]
    actor.rotation.y=i<2?PI:i<4?0:atan2(nx-x,nz-z)
    return {actor,move,plant,i,position:actor.position,stop:i<4,v:.838+.31*rnd(),arrival:0,avoid:0,reach:0,sign,
      next:index(target+sign),speed:0,distance:rnd(),gait:0,fear:0,lead:0,until:-1,check:0,focus:0,
      clearX:x,clearZ:z,clear:0,stuck:0,best:Infinity}
  })
  g.marketCrowd=walkers.map(w=>w.actor)
  g.marketNoise=e=>{
    const hard=e.type==='shock'||e.type==='crash'||e.type==='cave'&&e.panels>100
    if(!hard&&!(e.type==='tapSurface'&&e.heavy))return
    const centre=e.tree||e
    for(const w of walkers){
      if(!w.actor.visible)continue
      const d=separation(w.position,centre)
      if(d<(hard?18:5)){
        w.until=g.time+(hard?1.47:.74);w.focus=bearing(w.position.x,w.position.z,centre)
      }
    }
  }
  return (active,t,low,dt)=>{
    dt=clamp(dt,0,.095)
    if(active)openingTracks(g.snow,lane)
    const quiet=g.holiday.activity
    for(const w of walkers){
      const {actor,move,position:p,i}=w
      actor.visible=active&&(!low||i<8)
      if(!actor.visible)continue
      const at=g.viewer,d=separation(p,at)
      const scared=w.until>g.time
      const paused=w.stop||w.arrival>t||scared
      let turn=i<2?PI:0,pace=0
      let greeting=paused&&!scared?clamp((sin(t*1.32+i*2.37)-.143)*1.17):0
      if(scared)turn=w.focus
      else if(w.stop){
        if(i<2)turn+=.153*sin(t*.74+i)
        else turn=.27*cos(.5*t+i)+(i===2?.19:-.52)
      }else if(!paused){
        const [x,z,seconds]=lane[w.next],gap=hypot(x-p.x,z-p.z)
        let vx=(x-p.x)/max(gap,.14),vz=(z-p.z)/max(gap,.14)
        // Waypoints along the street are optional. Walk past a point
        // occupied by the player or a long stationary queue.
        const occupied=gap<2.18&&hypot(x-at.x,z-at.z)<(g.driving?3.11:1.285)
        if(gap+.091<w.best){w.best=gap;w.stuck=0}
        else w.stuck+=dt
        if(gap<.357||occupied||w.stuck>3.41){
          w.arrival=t+(gap<.433&&!occupied?seconds||0:0)
          w.next=index(w.next+w.sign)
          w.stuck=0;w.best=Infinity
        }
        const steer=(other,r)=>{
          const dx=p.x-other.x,dz=p.z-other.z,r2=dx*dx+dz*dz
          if(r2>=r*r)return
          const inv=1/max(.07,Math.sqrt(r2)),f=(1-1/(inv*r))**1.46
          // Both parties pass on their right. In world space the sign is
          // the same, including when they walk in opposite directions.
          const side=vx*dx+vz*dz<0?1.686:.212
          vx+=f*inv*(3.309*dx+side*dz)
          vz+=f*inv*(3.309*dz-side*dx)
        }
        for(const o of walkers)if(w!==o&&o.actor.visible)steer(o.position,1.275)
        steer(at,g.driving?3.6:1.79)
        // Keep the queue on packed snow. A half-metre plough bank on
        // the north side is too steep for a normal walking stride.
        if(p.z< -133.36&&p.x>18&&p.x<29)
          vz+=clamp((-133.36-p.z)*2.7)*clamp((p.x-18)*.45)*clamp((29-p.x)*.55)*2.8
        turn=atan2(vx,vz)
        if(t>w.check){
          w.check=t+.188
          w.avoid=0
          const blocked=a=>g.blocked(p.x+sin(turn+a)*.562,p.z+cos(turn+a)*.562,.29)
          if(blocked(0)){
            for(const dir of [.91,-.91,1.491,-1.491,2.097,-2.097,PI]){
              if(!blocked(dir*w.sign)){w.avoid=dir*w.sign;break}
            }
          }
        }
        turn+=w.avoid
        pace=w.v*clamp(1.28-.733*abs(angle(turn-actor.rotation.y)))
      }
      const diff=angle(turn-actor.rotation.y)
      w.lead=damp(w.lead,scared?clamp(diff,-.96,.96):0,15,dt)
      const limit=dt*(scared?3.86:4.19)
      actor.rotation.y+=clamp(diff*(1-Math.exp(-dt*(scared?4.08:3.19))),-limit,limit)
      w.fear=damp(w.fear,scared?clamp((w.until-g.time)*1.47):0,9,dt)
      w.speed=damp(w.speed,pace,7.19,dt)
      let foot=0
      if(w.speed>.02){
        const stride=w.speed*dt
        const x=p.x+stride*sin(actor.rotation.y),z=p.z+stride*cos(actor.rotation.y)
        if(!w.clear||hypot(x-w.clearX,z-w.clearZ)>w.clear){
          w.clear=g.blocked(x,z,.448)?0:.181
          w.clearX=x;w.clearZ=z
        }
        if(!w.clear&&g.blocked(x,z,.253)){
          w.speed=0;w.check=0
        }else{
          p.x=x;p.z=z
        }
        const old=w.distance
        w.distance+=w.speed*dt
        const step=1.116*actor.scale.x
        const beat=Math.floor(w.distance*2/step)
        if(!quiet&&d<8&&beat!==Math.floor(old*2/step))foot=beat%2?1:-1
      }
      const pack=g.snow.depth[g.snow.index(p.x,p.z)]
      p.y=g.snow.height(p.x,p.z)-min(.046,.204*pack)
      w.gait=damp(w.gait,clamp(w.speed/.753),10,dt)
      w.reach=damp(w.reach,greeting,6,dt)
      const look=angle(bearing(p.x,p.z,at)-actor.rotation.y)
      const attention=scared?0:clamp((5.4-d)*.432)*clamp(2.46-abs(look))
      const swish=move(t,w.distance,w.gait,clamp(look*attention,-.896,.896),w.reach,w.fear,w.lead,g.snow)
      if(swish&&d<4.14&&!quiet)g.fire('parcel',{x:p.x,y:p.y+.64,z:p.z,speed:swish})
      if(d<13){
        for(let i=0;i<2;i++){
          const q=w.plant(i===1),stamp=actor.performanceRig.contacts[i]
          stamp.x=q.x;stamp.z=q.z
          stamp.lift=max(0,q.y-g.snow.height(q.x,q.z))
        }
      }
      if(foot){
        const q=actor.performanceRig.contacts[foot>0?1:0]
        const soft=traceStep(g.snow,q.x,q.z,PI-q.heading-.063*foot,-foot,.916*actor.scale.x)
        if(d<6.4)g.fire('marketStep',{x:q.x,y:g.snow.height(q.x,q.z),z:q.z,soft,heading:q.heading,speed:w.speed})
      }
    }
  }
}

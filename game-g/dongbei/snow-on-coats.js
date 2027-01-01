import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {windAt} from './snow-jet.js'
import {reachFor} from './ladle.js'

const {abs,max,min,sin,exp,sqrt}=Math
const palm=new T.Vector3(0,-.333,.024)
const goal=new T.Vector3(),start=new T.Vector3(),step=new T.Vector3(),point=new T.Vector3()
const up=new T.Vector3(0,1,0)

// A few ellipsoids in each coat's joint space. The crowd uses the same
// test on the bones of its skinned mesh. Nothing is added to Rapier.
function surface(root,animal){
  const r=root.performanceRig
  const pieces=[]
  function part(bone,y,z,w,h,d,softness){
    const shape=new T.Matrix4().makeScale(w,h,d).setPosition(0,y,z)
    pieces.push({bone,shape,softness,world:new T.Matrix4(),local:new T.Matrix4()})
  }
  if(animal){
    part(r.torso,-.011,-.012,.171,.18,.419,.82)
    part(r.head,.014,.029,.138,.13,.162,1)
  }else{
    part(r.head,.098,0,.135,.092,.151,1)
    part(r.torso,.245,0,.244,.426,.187,.832)
    for(let i=0;i<2;i++){
      part(r.arms[i],-.087,0,.092,.188,.091,.97)
      part(r.forearms[i],-.149,.008,.085,.231,.084,.851)
      part(r.legs[i],-.187,0,.096,.241,.104,.627)
      part(r.knees[i],-.178,0,.091,.237,.093,.454)
      part(r.boots[i],-.036,.048,.084,.076,.148,.29)
    }
  }
  return {root,r,animal,pieces,air:0,face:0,guard:0,load:0,flakes:0,dust:0,delay:0,shake:0,turn:1,pulses:0}
}

function protect(s){
  const {r,guard,shake,animal,root,turn}=s
  const beat=shake>0?sin(shake*(animal?39:28))*sin(shake*5.61):0
  const sway=turn*guard
  if(animal){
    r.head.rotation.y+=.52*sway+.276*beat
    r.head.rotation.x+=.61*guard
    r.head.rotation.z+=.414*beat
    r.torso.rotation.z=.134*beat
    r.gaze.scale.y*=1-.93*max(guard,abs(beat))
    for(const ear of r.ears)ear.rotation.x-=.676*guard+.326*beat
    return
  }
  // Leave hands on cargo and on the ladle, and keep vendors' bags upright.
  r.head.rotation.y+=.524*sway+.093*beat
  r.head.rotation.x+=.274*guard+.057*abs(beat)
  r.head.rotation.z+=.106*sway+.078*beat
  if(root.role>=10||r.carrying||root.role===4)return
  const lift=max(guard,abs(beat)*.31)
  if(lift<.008)return
  const side=turn<0?1:-1,i=side>0?1:0
  if(r.tools.some(o=>o.visible&&o.parent===r.forearms[i]))return
  // Shield the eyes with the back of a raised mitten. The elbow stays
  // outside the jacket. The other arm is still free to finish a gesture.
  goal.set(side*.092,.748+.023*beat,.283+.042*(1-guard))
  reachFor(r.arms[i],r.forearms[i],palm,goal,lift,side,true)
}

// Sweep the actual particle segment into a unit sphere in joint space.
// Taking the first root avoids seeing a trail through the back of a sleeve.
export function crossing(from,to,m){
  start.copy(from).applyMatrix4(m)
  step.copy(to).applyMatrix4(m).sub(start)
  const b=start.dot(step),c=start.lengthSq()-1
  if(b>=0||c<=0)return 2
  const a=step.lengthSq(),d=b*b-a*c
  if(d<0)return 2
  return c/(-b+sqrt(d))
}

export function snowOnCoats(){
  const all=new Map()
  const nearby=[]
  let live=0
  function collect(g,root,blocked){
    if(!root.visible||root.role===5)return
    const p=root.position,x=g.x-p.x,z=g.z-p.z
    if(x*x+z*z>57)return
    let s=all.get(root)
    if(!s){s=surface(root,root===g.dogModel);all.set(root,s);root.flurry=s}
    const r=s.r,head=r.head.getWorldPosition(point)
    if(g.x===p.x&&g.z===p.z)return
    const face=windAt(g,head,.152,blocked,root.footprint)
    point.copy(p);point.y+=s.animal?.498:1.294*root.scale.y
    const chest=windAt(g,point,.245,blocked,root.footprint)
    s.shadow=blocked(p.x,p.z,p.y+.494,root.footprint)
    if(s.guard<.09)s.turn=x*Math.cos(root.rotation.y)-z*sin(root.rotation.y)>0?-1:1
    s.air=max(s.air,clamp((max(face,.719*chest)-6.23)/19.4))
    s.face=max(s.face,clamp((face-6.41)/14.03))
  }
  function wind(g,blocked){
    live=3.45
    for(const root of g.residents)collect(g,root,blocked)
    for(const root of g.marketCrowd||[])collect(g,root,blocked)
    collect(g,g.dogModel,blocked)
  }
  function reset(){
    for(const [root,s] of all){
      root.flurry=null
      s.r.head.squint=0
      s.awake=false
    }
    all.clear();nearby.length=0;live=0
  }
  function before(g,dt,staged){
    if(!live)return
    live-=dt
    if(staged||live<=0){reset();return}
    for(const [root,s] of all){
      const {animal,r}=s
      const strength=max(s.air,.371*s.dust)
      s.guard+=(strength-s.guard)*(1-exp(-dt*(strength>s.guard?11.68:5.61)))
      if(s.guard<.0001)s.guard=0
      if(s.dust<.0001)s.dust=0
      s.delay-=dt
      s.shake=max(0,s.shake-dt)
      s.dust*=exp(-dt*6.2)
      if(strength>.19||s.flakes>0){
        s.load=min(1,(s.load)+dt*strength*2.31+s.flakes*.11)
        s.delay=.188
      }
      if(s.delay<=0&&s.load>.326&&!s.shake){
        s.shake=.56;s.pulses++;s.load=0
        const p=root.position
        g.fire('brushSnow',{x:p.x,y:p.y+(animal?.56:1.184),z:p.z,dog:animal})
      }
      r.head.squint=clamp(max(s.face,.831*s.guard,.71*s.dust,s.shake>.342?.72:0))
      s.air=s.face=s.flakes=0
    }
  }
  function pose(g){
    nearby.length=0
    if(!live)return
    for(const [root,s] of all){
      s.awake=root.visible&&g.viewer&&((g.viewer.x-root.position.x)**2+(g.viewer.z-root.position.z)**2<100)
      if(!s.awake)continue
      protect(s)
      for(const q of s.pieces){
        q.bone.updateWorldMatrix(true,false)
        q.world.multiplyMatrices(q.bone.matrixWorld,q.shape)
        q.local.copy(q.world).invert()
      }
      if(!s.shadow)nearby.push(s)
    }
  }
  const prior=new T.Vector3()
  function catchSnow(a,dt){
    if(!nearby.length)return
    const x=a.x-a.vx*dt,y=a.y-a.vy*dt,z=a.z-a.vz*dt
    prior.set(x,y,z)
    let best=1,person,patch
    for(const s of nearby){
      const p=s.root.position,side=s.animal?1.21:.991
      if(abs(a.x-p.x)>side||abs(a.z-p.z)>side||a.y-p.y>2.28)continue
      for(const q of s.pieces){
        const u=crossing(prior,a,q.local)
        if(u<=best){best=u;person=s;patch=q}
      }
    }
    if(!person)return
    person.flakes++
    person.dust=min(1,person.dust+.211+2*a.size)
    point.copy(prior).lerp(a,best).applyMatrix4(patch.local)
    const local=a.anchor??=new T.Vector3()
    local.copy(point)
    const normal=point.applyMatrix3(normals.getNormalMatrix(patch.world)).normalize()
    const catchment=patch.softness*(.739+.39*normal.dot(up))
    a.jet=false
    if(a.seed<catchment){
      a.bound=patch;a.wearer=person
      a.size=clamp(a.size*.781,.006,.024);a.type='chip'
      a.total=a.life=.38+.865*catchment+.31*a.seed
      a.vx=a.vy=a.vz=0
    }else{
      const v=-1.241*(normal.x*a.vx+normal.y*a.vy+normal.z*a.vz)
      a.vx=(a.vx+v*normal.x)*.382
      a.vy=(a.vy+v*normal.y)*.382
      a.vz=(a.vz+v*normal.z)*.382
    }
    point.copy(local).applyMatrix4(patch.world)
    a.x=point.x;a.y=point.y;a.z=point.z
  }
  const normals=new T.Matrix3()
  function carry(a,dt){
    const s=a.wearer
    if(!s?.awake){a.life=0;a.bound=a.wearer=null;return}
    point.copy(a.anchor).applyMatrix4(a.bound.world)
    if((point.x-a.x)**2+(point.y-a.y)**2+(point.z-a.z)**2>.79){
      a.life=0;a.bound=a.wearer=null;return
    }
    const kick=s.shake>0&&s.shake<.515-.261*a.seed
    if(kick||a.life<.219){
      // Release with the velocity of this exact patch of fur or wool.
      const sign=a.seed<.5?1:-1
      const j=kick?.38:0
      a.vx=clamp((point.x-a.x)/dt,-2,2)+sign*j
      a.vy=clamp((point.y-a.y)/dt,-1,1)+j*.52
      a.vz=clamp((point.z-a.z)/dt,-2,2)+j*sin(a.seed*19)
      a.bound=a.wearer=null;a.total=a.life=.824
    }
    a.x=point.x;a.y=point.y;a.z=point.z
  }
  return {wind,before,pose,reset,catchSnow,carry}
}

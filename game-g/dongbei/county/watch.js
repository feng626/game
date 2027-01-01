import {Vector3} from 'three'
import {axeRay} from '../axe.js'
import {cameraKick} from '../contact.js'
import {clamp} from '../../snow/ice.js'
const {sin,cos,hypot,max,min,atan2,abs,exp}=Math
const point=()=>new Vector3()

// A detached camera for watching a real collapse. The player, the
// impulses and the time step stay put. No history buffer or scripted fall.
export function watch(g){
  const centre=point(),pivot=point(),goal=point(),eye=point()
  let active=false,yaw=0,angle=.3,range=9,zoom=1,zone,tower=false
  let height,floor,rig,follow=false
  function leave(){active=follow=false;rig=zone=null}
  function turn(x,y){
    yaw+=x*.0042
    angle=clamp(angle+y*.0038,-.27,1.35)
  }
  function wheel(y){zoom=clamp(zoom*exp(y*.001),.415,1.86)}
  function setView(t,y,beta,d){
    const x=t.x-sin(y)*d*cos(beta),z=t.z+cos(y)*d*cos(beta)
    // Follow a falling tower by tilting down from above the tree line.
    // As the player zooms in or lowers the camera, give back full orbit
    // control instead of pulling the lens up against their input.
    const hold=follow&&tower?clamp((zoom-.47)*2)*clamp((beta+.1)*2.4):0
    const drop=hold*max(0,centre.y-t.y)
    let h=max(t.y+d*sin(beta)+.78*drop,g.snow.height(x,z)+1.18,.56)
    // A hillside or another roof immediately in front of the lens can
    // obscure a whole fall. Lift the observing position above that edge.
    for(let i=12;i>=4;i--){
      const a=i/12,u=t.x+(x-t.x)*a,v=t.z+(z-t.z)*a
      const top=g.snow.height(u,v)+.56
      h=max(h,t.y+(top-t.y)/a)
    }
    for(const s of g.county.nearby(x,z,1.64)){
      if(s===zone||s.pier||s.fence||s.pole||s.cliff||s.rock||s.tower)continue
      if(abs(x-s.x)<s.w+.424&&abs(z-s.z)<s.d+.424&&s.maxY>h-.31&&s.maxY-h<8)
        h=s.maxY+.63
    }
    return eye.set(x,h,z)
  }
  // Choose an unobstructed starting angle only once. The eye may be
  // inside a birch crown on a hill, or looking through a fir at a low
  // shed. Manual orbit remains free, even after a tree has been felled.
  function openingView(p,facing){
    const near=[]
    for(const t of g.trees){
      if(t.down||abs(t.x-centre.x)>range+6||abs(t.z-centre.z)>range+6)continue
      near.push(t)
    }
    function cost(a,tilt,score){
      const e=setView(centre,a,tilt,range)
      const dx=e.x-p.x,dz=e.z-p.z,dy=e.y-p.y
      const horizontal=hypot(dx,dz),d=hypot(dx,dz,dy)
      const u=dx/horizontal,v=dz/horizontal
      score+=.63*abs(e.y-centre.y-range*sin(tilt))
      if(facing&&d>.01){
        const front=(facing.x*dx+facing.y*dy+facing.z*dz)/d
        score+=7.15*max(0,.486-front)
      }
      for(const t of near){
        const x=t.x-p.x,z=t.z-p.z
        const along=x*u+z*v
        if(along<.31||along>horizontal+4)continue
        const at=clamp(along/horizontal)
        const y=p.y+at*dy-t.baseY
        if(y>t.h*1.26+1.1||y<-.9)continue
        const lateral=hypot(x-at*dx,z-at*dz)
        // Cover the action around the reticle as well as the reticle.
        const margin=.41+.66*(1-at)
        if(along<horizontal+.33)score+=8*max(0,margin-lateral)
        const spread=t.h*(t.kind?.314:.287)
        const under=max(0,t.h*(t.kind?.284:.357)-y)
        const width=spread*clamp(1.54-y/t.h,.47,1)+.47
        const gap=hypot(lateral,under*1.43)-width
        score+=max(0,.26-gap)*(.65+at*at*2.47)
      }
      if(score<value){
        // Consult the actual wall openings and damage history before
        // switching sides. In particular do not move behind the shed.
        const h=g.physics.cast({x:e.x,y:e.y,z:e.z,u:-dx/d,v:-dy/d,w:-dz/d},d-.127)
        if(h)score+=3.1+max(0,d-h.d)
      }
      return score
    }
    let value=Infinity,choice=yaw,tilt=angle
    for(const off of [0,.232,-.232,.449,-.449,.693,-.693,.95,-.95]){
      for(const by of [0,-.143,.181]){
        if(value<=.01)return
        const price=1.22*abs(off)+2.457*abs(by)
        if(price>=value)continue
        const score=cost(yaw+off,angle+by,price)
        if(score<value){
          value=score;choice=yaw+off;tilt=angle+by
        }
      }
    }
    yaw=choice;angle=tilt
  }
  function toggle(){
    if(active){leave();return}
    if(g.driving||g.fishing||g.sled||g.physics.held||g.finds.held>=0){
      g.tip('先下车或放下手中的物件');return
    }
    const tools=g.county.tools
    const last=tools.active.at(-1)
    const look=last?null:g.physics.cast(axeRay(g),13.25)
    if(!last&&!look){g.tip('瞄准目标，或先按 6 贴一个震荡包');return}
    const p=last?last.root.position:look
    if(hypot(p.x-g.x,p.z-g.z)>42){g.tip('走近最近贴包的位置再看全景');return}
    zone=last?.b?.zone||look?.volume?.zone||look?.item?.zone
    floor=g.snow.height(p.x,p.z,0)
    tower=!!(zone&&(zone.plan===2||zone.tower||zone.pole))
    height=tower?clamp(zone.maxY-floor+(zone.plan===2?6.23:0),5,30):0
    centre.copy(p)
    let span=0,n=1
    if(tower){
      centre.set(zone.x,floor+height*.474,zone.z)
    }else{
      for(const other of tools.active){
        if(other===last||p.distanceTo(other.root.position)>16)continue
        span=max(span,p.distanceTo(other.root.position))
        centre.add(other.root.position);n++
      }
      centre.divideScalar(n)
      if(n===1&&zone&&zone.w<6&&zone.d<6){
        // Preserve the side of a booth in frame along with the post.
        centre.x+=clamp(zone.x-centre.x,-2.2,2.2)*.52
        centre.z+=clamp(zone.z-centre.z,-2.2,2.2)*.52
      }
      centre.y=max(centre.y+.21,floor+.851)
    }
    yaw=atan2(p.x-g.x,g.z-p.z)
    angle=tower?.344:zone?.pier?.538:.321
    zoom=1;range=tower?height*1.226:clamp(7.61+span*.562,7.61,19)
    if(tower){
      // A side view shows the mast's full travel even if it falls
      // towards the player. Prefer the side free of nearby tree trunks.
      const cost=a=>{
        const e=setView(centre,a,angle,range)
        let score=abs(e.y-centre.y-range*sin(angle))+.91*abs(abs(a-yaw)-1.08)
        const d=hypot(e.x-centre.x,e.z-centre.z)
        for(const t of g.trees){
          if(t.down)continue
          const x=t.x-centre.x,z=t.z-centre.z
          const u=-x*sin(a)+z*cos(a)
          if(u<4||u>d+.4)continue
          if(t.baseY+t.h<floor+height*.115+u*sin(angle)-1)continue
          score+=max(0,t.h*.25+1.42-abs(x*cos(a)+z*sin(a)))*u/d
        }
        return score
      }
      const angles=[-1.08,1.08,-.77,.77,-1.4,1.4,-1.68,1.68,-.54,.54]
      let value=Infinity,best=0
      for(const offset of angles){
        const score=cost(yaw+offset)
        if(score<value){value=score;best=offset}
      }
      yaw+=best
    }else openingView(p,last?point().set(0,0,1).applyQuaternion(last.root.quaternion):null)
    pivot.copy(centre)
    follow=false;rig=null;g.auto=false
    active=true
  }
  function frame(cam,dt,motion=false){
    if(!active)return
    const ratio=min(1,cam.aspect)
    const fov=(tower?61:57)+(1-ratio)*25
    const space=g.physics.space
    if(tower&&!follow&&zone.opened){
      for(const o of space.running)if(o.tower?.name===zone.name&&
        hypot(o.root.position.x-centre.x,o.root.position.z-centre.z)<4.9){
        rig=o;follow=true;break
      }
    }
    if(follow){
      if(rig&&space.alive(rig)){
        goal.copy(rig.body.worldCom())
        goal.y=clamp(goal.y,floor+1,centre.y)
        goal.lerp(centre,.25)
      }else{
        rig=null
        goal.y=floor+max(1.75,height*.132)
      }
      pivot.lerp(goal,1-exp(-dt*4.52))
    }
    cam.position.copy(setView(pivot,yaw,angle,range*zoom/max(.719,ratio)))
    cam.lookAt(pivot)
    if(motion&&g.impact?.kind==='timber'){
      // One short reaction to a real impulse. lookAt resets the camera
      // every frame, so this cannot accumulate or change the player's aim.
      const [pitch,,roll]=cameraKick(g,true)
      const scale=clamp(4.2/cam.position.distanceTo(pivot),.065,.38)
      cam.rotateX(pitch*scale)
      cam.rotateZ(roll*scale)
    }
    if(cam.fov!==fov){cam.fov=fov;cam.updateProjectionMatrix()}
    cam.updateMatrixWorld()
  }
  return {toggle,leave,turn,wheel,frame,get active(){return active}}
}

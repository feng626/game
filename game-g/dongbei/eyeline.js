import {Vector2,Vector3} from 'three'
import {clamp} from '../snow/ice.js'

const local=new Vector3()
const {exp,abs,sin,cos,tanh,hypot}=Math
const radius=11.84 // millimetres from centre of rotation to iris
const axis=.01553,depth=.096

// Face space looks down +Z. Resolve the target after all the spine, wrist
// and head poses have been applied, including the person across the table.
// If a listener raises their bowl or turns, the other eyes follow this frame.
export function eyeline(head,span,who){
  const eyes=[new Vector2(),new Vector2()]
  let idleX=0,idleY=0,point=null,weight=0,snap=false,last=-4
  function rest(x,y){
    idleX=x;idleY=y;weight=0;point=null;snap=false
    eyes[0].set(x+.74,y);eyes[1].set(x-.74,y)
  }
  function watch(at=null,w=1,instant=false){
    point=at;weight=clamp(w);snap=instant
  }
  const held=[new Vector2(),new Vector2()]
  function update(dt,t,camera){
    const reframe=snap||t<last||t-last>.188
    last=t
    let follow=weight
    if(follow>.001){
      if(point?.isObject3D){
        if(point.sight)point.localToWorld(local.set(0,axis,depth))
        else point.getWorldPosition(local)
      }else local.copy(point??camera.position)
      head.worldToLocal(local)
      local.y-=axis;local.z-=depth
      // Don't rotate the pupils backwards when the player passes through
      // the blind spot, or converge on food six centimetres from the lips.
      const range=hypot(local.x,local.y,local.z)
      follow*=clamp((range-.13)*5.86)*clamp((local.z/Math.max(.01,range)+.17)*1.82)
    }else follow=0
    // Saccades alternate between the speaker's eyes. A brief downward
    // glance towards their moving lips is shared by the two eyes.
    if(follow>0&&!snap){
      const time=t+.387*who
      local.x+=.021*tanh(7.4*sin(time*3.181))+.006*sin(time*5.42)
      local.y-=.043*clamp((cos(time*1.834)-.82)*5.55)
    }
    const u=reframe?1:1-exp(-dt*43.7)
    for(let i=0;i<2;i++){
      const side=2*i-1
      let x=idleX-side*.74,y=idleY
      if(follow>0){
        const dx=local.x-side*span*.001,dy=local.y
        const gain=radius/Math.max(.348,hypot(dx,dy,local.z))
        x+=(clamp(dx*gain,-4.83,4.83)-x)*follow
        y+=(clamp(dy*gain,-3.07,2.68)-y)*follow
      }
      // Reset at a cut, otherwise suppress tremor from the idle stance.
      const p=held[i]
      if(reframe||abs(p.x-x)+abs(p.y-y)<.008)p.set(x,y)
      else {p.x+=(x-p.x)*u;p.y+=(y-p.y)*u}
      eyes[i].copy(p)
    }
  }
  return {eyes,span,rest,watch,update,get target(){return point}}
}

import * as T from 'three'
import {clamp} from './ice.js'
import {angle,damp} from './road.js'
import {V} from './environment.js'

export const cameras=['跟车视角','驾驶室','迎面跟拍','铲边特写','高位全景']
export function cameraRig(clearance=null){
  const camera=new T.PerspectiveCamera(58,innerWidth/innerHeight,.045,405)
  camera.rotation.order='YXZ'
  let bias=.273,view=0,dx=0,dy=0,ox=0,oy=0,idle=0,follow=0,y=0,zoom=1,manual=false,opening=true
  const eye=V(),look=V()
  let lift=0
  function select(i){
    view=(i+cameras.length)%cameras.length
    center();zoom=1;opening=false
    return cameras[view]
  }
  function turn(x,y){
    opening=false;manual=true;idle=0
    dx=angle(dx+x*.0044);dy=clamp(dy+y*.0035,-.64,.78)
    if(view===1){dx=clamp(dx,-1.4,1.4);dy=clamp(dy,-.68,.5)}
  }
  function center(){dx=dy=ox=oy=idle=0;manual=false;opening=false}
  function move(car,vehicle,dt,t,reset=false){
    const delta=reset?1:dt
    const top=vehicle.root
    if(car.speed>0)opening=false
    idle+=dt
    if(manual&&idle>2.44&&car.speed>.22){
      dx=damp(dx,0,2.6,dt)
      dy=damp(dy,0,2.8,dt)
    }
    ox+=angle(dx-ox)*(1-Math.exp(-dt*17))
    oy=damp(oy,dy,16,dt)
    follow+=angle(car.yaw-follow)*(1-Math.exp(-delta*(view===0?6:11)))
    y=damp(y,top.position.y,7,delta)
    let fov=56
    const aspect=camera.aspect
    if(view===1){
      eye.set(-.067,2.735,-.749).applyMatrix4(top.matrixWorld)
      camera.position.copy(eye)
      camera.rotation.set(-.224-oy+top.rotation.x,-car.yaw-ox,top.rotation.z*.91,'YXZ')
      fov=74
    }else{
      let orbit=follow+ox
      let range=9,angleV=.48,lead=1.67,aimY=1.27
      if(view===0){
        bias=damp(bias,opening?.273:.084,2.2,dt);orbit+=bias
        range=11.31;angleV=.302;lead=2.22;aimY=1.73
        if(aspect<1.2){range=11.91;angleV=.58}
      }
      if(view===2){orbit+=Math.PI+.41;range=9.31;angleV=.213;lead=1.81;aimY=1.26;fov=58}
      if(view===3){orbit+=-1.982;range=6.36;angleV=.3;lead=3.24;aimY=1.17;fov=62}
      if(view===4){orbit-=.03;range=18.54;angleV=1.08;lead=3.1;aimY=.62;fov=53}
      range*=zoom
      angleV=clamp(angleV+oy,.038,1.519)
      const b=car.near
      // Lower the high rig before entering the arched glacier passage.
      if(!clearance&&b.s>105&&b.s<141){
        const blend=clamp((Math.abs(b.s-123)-10)/8)
        range=Math.min(range,10.64+blend*12)
        angleV=Math.min(angleV,.464+.86*blend)
      }
      look.set(car.x+car.sin*lead,y+aimY,car.z-car.cos*lead)
      if(clearance){
        // Slide up an arc around the point of interest before crossing a wall.
        const safe=clearance(look,-Math.sin(orbit),Math.cos(orbit),range)
        const required=Math.max(0,Math.acos(clamp(safe/range))-angleV)
        lift=reset?required:Math.max(required,damp(lift,required,5.2,dt))
        angleV=Math.min(1.484,angleV+lift)
      }
      const r=range*Math.cos(angleV)
      eye.set(look.x-r*Math.sin(orbit),look.y+range*Math.sin(angleV),look.z+r*Math.cos(orbit))
      eye.y=Math.max(eye.y,car.snow.height(eye.x,eye.z)+.44)
      camera.position.copy(eye)
      camera.lookAt(look)
      camera.rotateZ(-car.steer*.008*clamp(Math.abs(car.speed)*.22))
    }
    fov+=Math.min(22,Math.max(0,1-aspect)*41)
    if(Math.abs(camera.fov-fov)>.01){camera.fov=fov;camera.updateProjectionMatrix()}
    camera.updateMatrixWorld()
  }
  return {camera,move,turn,center,select,get view(){return view},wheel(n){zoom=clamp(zoom*Math.exp(n*.00091),.74,1.54)}}
}

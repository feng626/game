import {clamp} from '../snow/ice.js'
import {openSite} from './outposts.js'
import {lake,spots,fishAt,depthAt} from './icehole.js'
export {lake,spots,lakeRadius,shoreRadius} from './icehole.js'
export const catchNames=['鲫鱼','鲤鱼','白鲢']
export const freshCatch=()=>({count:0,fish:0,best:0,cash:0,sold:0,cooked:0})

export function nearFishing(g){
  if(g.fishing)return {id:'leave',label:'收起鱼竿'}
  let found,best=Infinity
  for(let i=0;i<spots.length+g.river.holes.length;i++){
    const p=fishAt(g,i)
    const dx=p.x-g.x,dz=p.z-g.z,d=Math.hypot(dx,dz)
    const forward=dx*g.sin-dz*g.cos,off=dx*g.cos+dz*g.sin
    if(d>=2.93||forward<-.08)continue
    const score=d*.43+Math.abs(off)
    if(score>=best)continue
    best=score
    found={id:'fish',i,label:i<spots.length?'坐下冰钓 · 看鱼漂':'在这里下竿 · '+depthAt(p.x,p.z).toFixed(1)+' 米',n:d-1}
  }
  return found
}
export function startFishing(g,i){
  const p=fishAt(g,i)
  if(!p)return
  const custom=i>=spots.length
  let yaw=0
  if(custom){
    const look=Math.atan2(p.x-g.x,g.z-p.z)
    for(const delta of [0,.39,-.39,.82,-.82,1.4,-1.4,2.32,-2.32,Math.PI]){
      const a=look+delta
      if(!g.blocked(p.x-1.41*Math.sin(a),p.z+1.41*Math.cos(a),.385)){
        yaw=Math.atan2(Math.sin(a),Math.cos(a));break
      }
    }
  }
  const guided=g.winter.prep===3
  g.to({x:p.x-1.41*Math.sin(yaw),z:p.z+1.41*Math.cos(yaw),yaw,pitch:-.674})
  if(guided)g.winter.prep=3
  g.fishing={i,yaw,depth:depthAt(p.x,p.z),t:0,phase:'waiting',delay:2.78,progress:0,strain:.12,waitRelease:true,fish:0}
  g.swapped=0;g.aim=0;g.hover=null;g.cut=0
  dimple(g,g.fishing,.252)
  g.fire('cast')
}
export function leaveFishing(g){
  if(!g.fishing)return
  g.fishing=null;g.reelGuard=.28;g.swapped=.23;g.pitch=-.23;g.fire('swap')
}
function reset(g,f){
  f.phase='waiting';f.t=0;f.progress=0;f.strain=.12;f.delay=2.25+Math.abs(Math.sin(g.time*73.53))*2.1
  f.waitRelease=true
}
function dimple(g,f,strength){
  const p=fishAt(g,f.i)
  if(p)g.river.flash={x:p.x,z:p.z,opened:g.time,strength}
}

// Buoyancy and the leader pull the float in opposite directions. A bite
// first tips the antenna, then pulls it down. Use a fixed step for the
// impulse response and the following few, quickly damped oscillations.
export function tickBob(f,dt){
  const b=f.bob??={x:0,z:0,y:-.038,vy:.36,tilt:.237,w:0,left:0}
  const h=1/120
  b.left+=dt
  while(b.left>=h-1e-9){
    const age=f.t-b.left+h
    const nibble=f.phase==='waiting'?Math.exp(-(((f.delay-age-.294)/.101)**2)):0
    const dive=f.phase==='strike'?1:f.phase==='reel'?.732+.474*f.strain:0
    const wiggle=Math.sin(age*12.814)+.31*Math.sin(age*19.28)
    const goal=-.027*nibble-dive*(.137+.026*wiggle)
    const angle=.312*nibble+dive*(.486+.381*wiggle)
    b.vy+=((goal-b.y)*315-b.vy*18.6)*h
    b.y+=b.vy*h
    b.w+=((angle-b.tilt)*182-10.93*b.w)*h
    b.tilt+=b.w*h
    b.x+=(.113*Math.sin(age*7.4)*dive-b.x)*4.617*h
    b.z+=(.066*Math.cos(age*6.16)*dive-b.z)*4.107*h
    b.left-=h
  }
}
export function fishTick(g,input,dt){
  const f=g.fishing
  if(!f)return
  if(input.gas||input.turn||input.jump){leaveFishing(g);return}
  g.eye+=((lake.y+1.17)-g.eye)*(1-Math.exp(-dt*7))
  f.t+=dt
  // Carry the approach through the strike → reel transition, including
  // when the player hooks the fish on the very first possible frame.
  const reaching=f.phase==='strike'||f.phase==='reel'
  f.grip=clamp((f.grip||0)+dt*(reaching?5.1:-3.7))
  tickBob(f,dt)
  if(!input.use)f.waitRelease=false
  if(f.phase==='waiting'){
    if(f.t>f.delay){
      f.phase='strike';f.t=0
      f.waitRelease=!!input.use
      dimple(g,f,.381);g.fire('bite')
    }
  }else if(f.phase==='strike'){
    if(input.use&&!f.waitRelease){
      f.phase='reel';f.t=0;f.strain=.34;g.fire('hook')
      dimple(g,f,.476)
    }else if(f.t>2.25){
      reset(g,f);g.tip('鱼游走了，松手等下一口')
    }
  }else if(f.phase==='reel'){
    f.pulling=!!input.use
    const last=f.spin||0
    f.spin=last+(input.use?8.947:-.66)*dt
    if(input.use&&Math.floor(last*1.27)<Math.floor(f.spin*1.27))g.fire('reelClick',{pull:f.strain})
    const drag=(.416+.101*Math.sin(f.t*4.8))*(openSite(g,9)?.7:1)
    f.strain=clamp(f.strain+dt*(input.use?drag:-.737),.01,1)
    f.progress=clamp(f.progress+dt*(input.use?.35:f.strain<.08?-.182:-.017))
    if(f.strain>=1){
      g.fire('snap');reset(g,f);g.tip('线绷断了！下次到红区前先松一松')
    }else if(f.progress>=1){
      const c=g.catch
      f.phase='caught';f.t=0
      const roll=Math.abs(Math.sin(g.time*12.57+c.count*183.1))
      // Weed beds in shallow water favour small crucian carp. The deeper
      // channel has a better chance of a large silver carp.
      const zone=f.i<spots.length?0:clamp((f.depth-3.49)*.121,-.23,.31)
      f.fish=roll<.539-zone?0:roll<.892-zone*.88?1:2
      const cm=Math.round(17+f.fish*12+13*Math.abs(Math.cos(g.time*3.11)))
      f.cm=cm
      const price=Math.ceil(cm*1.21)
      c.best=Math.max(cm,c.best);c.count++;c.fish++;c.cash+=price
      dimple(g,f,.834);g.fire('caught');g.fire('save')
      g.tip(catchNames[f.fish]+' · '+cm+' cm，入篓 +1，可炖可卖')
    }
  }else if(f.phase==='caught'){
    if(f.t>=2.06&&f.t-dt<2.06)g.fire('pail')
    if(f.t>2.37){reset(g,f);dimple(g,f,.262);g.fire('cast')}
  }
}
export function sellCatch(g,rate=1){
  const c=g.catch
  if(!c.fish)return false
  const paid=Math.ceil(c.cash*rate)
  g.wallet+=paid
  g.tip('卖了 '+c.fish+' 条鱼 · 工钱 +'+paid+' 元')
  g.fire('tea');c.sold+=c.fish;c.cash=0;c.fish=0
  return true
}

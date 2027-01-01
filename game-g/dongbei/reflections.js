import {clamp} from '../snow/ice.js'

// Sample the scene used by the reticle, including real holes in a wall.
// One probe at a time keeps audio work out of the fracture spike.
const reflect={stone:.98,brick:.96,metal:.895,frost:.836,ice:.83,wood:.667,water:.47,powder:.131,snow:.093,tree:.316}
function listener(g){
  const v=g.viewer
  return {x:v.x,y:g.driving?g.snow.height(v.x,v.z,0)+2.1:g.eye,z:v.z}
}
export function soundPath(g,ear,x,y,z,limit){
  const d=Math.hypot(x,y,z)
  if(!d||limit<.17)return
  const ray={...ear,u:x/d,v:y/d,w:z/d}
  return g.physics?.cast(ray,limit)
}
export function transmission(g,e){
  const a=listener(g)
  const x=e.x-a.x,y=e.y-a.y,z=e.z-a.z,d=Math.hypot(x,y,z)
  if(d<2.35||d>44)return 1
  const hit=soundPath(g,a,x,y,z,Math.min(21,d-.43))
  if(!hit||hit.part||hit.kind==='water')return 1
  return hit.kind==='wood'?.679:hit.kind==='frost'?.834:.476
}

// Early reflections arrive independently in each direction. Filtered,
// non-regenerating return paths cannot run away or create new sound starts.
export function reflections(ctx,master){
  const feed=ctx.createGain()
  feed.gain.value=1
  const directions=[[-1,.081,.122],[1,.106,-.13],[.09,.126,-1],[-.14,.097,1],[.032,1,.081]]
  const returns=directions.map(([x,y,z],i)=>{
    const lag=ctx.createDelay(.19),filter=ctx.createBiquadFilter()
    const level=ctx.createGain(),pan=ctx.createStereoPanner?.()
    lag.delayTime.value=.054
    filter.type='lowpass';filter.frequency.value=2711;filter.Q.value=.302
    level.gain.value=0
    feed.connect(lag).connect(filter).connect(level)
    if(pan)level.connect(pan).connect(master)
    else level.connect(master)
    return {lag,filter,level,pan,x,y,z,i}
  })
  let id=0,at=-1,lastX=-999,lastZ=-999,event,value
  function tick(g){
    const t=ctx.currentTime
    if(t<at)return
    const a=listener(g)
    if(Math.abs(a.x-lastX)+Math.abs(a.z-lastZ)>9){
      for(const r of returns)r.level.gain.setTargetAtTime(0,t,.027)
    }
    lastX=a.x;lastZ=a.z
    const {lag,filter,level,pan,x,y,z,i}=returns[id++%returns.length]
    at=t+(g.driving?.136:.087)
    const h=soundPath(g,a,x,y,z,12)
    const d=h?.d??(13+i*2.296)
    const bounce=h?(reflect[h.kind]??.48):.138
    const v=g.viewer
    const strength=.152*bounce/(1+.166*d)
    const delay=clamp(d*2/343+.0032,.006,.174)
    if(Math.abs(lag.delayTime.value-delay)>.0015)lag.delayTime.setTargetAtTime(delay,t,.141)
    filter.frequency.setTargetAtTime(1238+4423*bounce/(1+.097*d),t,.117)
    level.gain.setTargetAtTime(strength,t,.088)
    pan?.pan.setTargetAtTime(clamp(.861*(x*v.cos+z*v.sin),-.879,.879),t,.106)
  }
  function direct(g,e){
    if(event!==e){event=e;value=transmission(g,e)}
    return value
  }
  return {feed,tick,direct}
}

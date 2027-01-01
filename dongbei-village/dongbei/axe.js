import {excavate} from './earth.js'
import {waterStrike} from './icehole.js'
import {layTree,logRay} from './lumber.js'
import {benchRay,splitPiece} from './winter.js'
import {trunkRay,lowerHeight,taproot} from './sapwood.js'
import {CELL} from '../snow/snowfield.js'
import {impulse,collect} from './contact.js'
import {barriers} from './reach.js'
import {clamp} from '../snow/ice.js'

export const reach=2.72
export const axeRay=g=>{
  const p=Math.cos(g.pitch)
  return {x:g.x,y:g.eye,z:g.z,u:g.sin*p,v:Math.sin(g.pitch),w:-g.cos*p}
}
export const resistance=(g,t)=>(t.h>10?5:4)-(g.level>=2?1:0)

export function traceTrunks(g,ray,stumps=false,limit=reach){
  let best
  for(const t of g.trees){
    if(t.down&&(!stumps||t.cleared||t.fall<1.34)||Math.abs(t.x-g.x)>3.64||Math.abs(t.z-g.z)>3.64)continue
    const p=trunkRay(g,t,ray,limit)
    if(!p||p.y<g.snow.height(p.x,p.z)-.013||barriers(g,3.2,t)(p.x,p.z,p.y))continue
    best=p;limit=p.d
  }
  return best
}
export function axeTarget(g,full=false){
  const ray=axeRay(g)
  let p=traceTrunks(g,ray,true)
  p=logRay(g,ray,p?.d??reach)??p
  p=benchRay(g,ray,p?.d??reach)??p
  if(g.eaves&&ray.v>.127)p=g.eaves.cast(ray,p?.d??reach)??p
  if((full||p?.kind==='icicle')&&g.propImpact)p=g.propImpact(ray,p?.d??reach)??p
  return p
}
export function recoil(g,e,duration,strength){
  g.strike=e;g.hold=duration
  impulse(g,'axe',strength,e.x*g.cos+e.z*g.sin>g.x*g.cos+g.z*g.sin+.07?-1:1)
}
export function chop(g,p,heavy){
  const t=p.tree,need=resistance(g,t)
  const cuts=t.cuts??=[],heights=t.heights??=[]
  if(!t.hp)t.faceAngle=p.face
  for(let i=0;i<(heavy&&!g.hammer?2:1)&&t.hp<need;i++){
    cuts.push(p.face)
    heights.push(clamp(p.height,-taproot+.001,lowerHeight-.011))
    t.hp++
  }
  t.shake=heavy?.48:.36;g.chopId=t.id
  const e={x:p.x,y:p.y,z:p.z,count:t.hp,heavy,stem:t.id,
    pan:clamp((t.x-g.x)*g.cos+(t.z-g.z)*g.sin,-.7,.7),final:t.hp>=need,kind:'tree'}
  recoil(g,e,e.final?.081:heavy?.073:.049,(heavy?1.24:1)*(e.final?1.19:.82+t.hp*.035))
  g.fire('chop',e)
  if(e.final){
    t.down=true;t.fall=0;t.dir=g.yaw;t.regrow=g.day+2
    t.breakY=Math.max(.019,heights.at(-1))
    g.physics?.space?.stem?.(t)
    layTree(g,t)
    g.auto=false;g.releaseAxe=true
    g.fire('timber',{tree:t})
  }
  return true
}
export function swingAxe(g,heavy){
  const p=axeTarget(g,true)
  g.grass?.strike(axeRay(g),p?.d??reach,heavy)
  if(p?.a){
    const e=splitPiece(g,p,heavy)
    recoil(g,e,e.final?(heavy?.075:.046):.04,heavy?1.1:e.final?.93:.62)
    return true
  }
  if(p?.kind==='tree')return chop(g,p,heavy)
  if(p?.kind==='log'){
    p.tree.bucked=true
    p.heavy=heavy
    recoil(g,{kind:p.kind,x:p.x,y:p.y,z:p.z,heavy},.07,1.16)
    g.fire('buck',p)
    g.fire('chop',{kind:'log',x:p.x,y:p.y,z:p.z,heavy,final:true,count:1})
    g.wood+=2;g.tip('碎柴 +2 · 两段原木还能接着劈');g.fire('save')
    return true
  }
  if(p?.kind==='stump'){
    const t=p.tree
    t.cleared=true
    g.refreshObstacles?.()
    g.physics?.space?.stem?.(t)
    const e={kind:p.kind,heavy,x:p.x,y:p.y,z:p.z,stem:t.id,final:true,count:1}
    recoil(g,e,.065,.88)
    g.wood++
    g.fire('chop',e);g.tip('刨掉树根 · 木柴 +1');g.fire('save')
    return true
  }
  if(!p)return false
  if(p.kind==='icicle'){
    const e={...p,heavy}
    recoil(g,e,heavy?.072:.046,heavy?.873:.687)
    g.eaves.strike(e)
    return true
  }
  if(p.kind==='snow')cleaveDrift(g,p,heavy)
  const e={...p,heavy,hammer:g.hammer,drill:g.drill}
  if(p.terrain&&p.kind==='stone'&&excavate(g,e))e.moved=true
  g.physics?.blow(e,heavy)
  if(p.kind==='snow'&&g.physics?.active)g.physics.markGround(p.x,p.z)
  waterStrike(g,e)
  const ice=p.kind==='pond'||p.kind==='frost'
  const soft=p.kind==='powder'||p.kind==='snow'||p.kind==='water'
  const h=p.kind==='wood'?.047:ice?.061:soft?.026:.034
  const mass=g.hammer&&!soft
  recoil(g,e,h+(heavy?.016:0)+(mass?.028:0),soft?.36:mass?heavy?1.35:1.08:ice?.93:.7)
  g.fire('tapSurface',e)
  return true
}

function cleaveDrift(g,p,heavy){
  if(g.inHouse)return
  const f=g.snow,r=heavy?.55:.353,left=barriers(g,3.6)
  const x0=Math.round((p.x-f.x0)/CELL),z0=Math.round((p.z-f.z0)/CELL)
  let amount=0
  for(let j=-3;j<=3;j++)for(let i=-3;i<=3;i++){
    const a=x0+i,b=z0+j
    if(a<1||a>=f.nx-1||b<1||b>=f.nz-1)continue
    const k=a+b*f.nx,x=f.x0+a*CELL,z=f.z0+b*CELL
    const d=Math.hypot(x-p.x,z-p.z)
    if(d>r||f.depth[k]<.04||left(x,z))continue
    const cut=Math.min(f.depth[k]-.013,(heavy?.43:.234)*clamp(1-(d/r)**1.41))
    f.depth[k]-=cut;f.tread[k]=0;f.mark(k)
    collect(g,k);amount+=cut*CELL*CELL
  }
  f.volume+=amount
  if(amount>0)g.truck.trackProgress()
}

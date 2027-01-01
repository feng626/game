import {CELL} from '../snow/snowfield.js'
import {updateSweeps} from './sweeps.js'

export const impactPhase=.372
export const phase=g=>g.action>0?1-g.action/g.actionLength:0
export function impulse(g,kind,strength,dir=1){
  g.impact={kind,strength,dir,age:0}
  g.contact=Math.max(g.contact,kind==='axe'?.141:.082)
}
export function collect(g,k){
  const f=g.snow
  if(f.depth[k]>.052||g.seenSnow.has(k)||f.paid[k])return false
  g.seenSnow.add(k);f.earn(k)
  if(!f.paid[k])g.dayArea+=CELL*CELL
  g.handArea+=CELL*CELL
  updateSweeps(g,k)
  return true
}
export function endStroke(g){
  g.driveBit=0;g.bitTime=0;g.hold=0;g.strike=null;g.impact=null
  g.bufferedSwing=null;g.triggerDown=false
}
export function updateImpact(g,dt){
  if(g.impact&&(g.impact.age+=dt)>.36)g.impact=null
}
export function cameraKick(g,enabled){
  const m=g.impact
  if(!m||!enabled)return [0,0,0,0]
  const a=m.age,w=m.strength*Math.exp(-a*16.2)
  const impact=m.kind==='axe',boom=m.kind==='timber'
  const rebound=Math.cos(41*a),roll=Math.sin(31*a+.37)
  const energy=w*(impact?1:boom?.78:.47)
  return [energy*(impact?-.031:-.019)*rebound,energy*m.dir*.009*roll,
    energy*m.dir*.017*rebound,energy*(impact?.069:.045)*Math.cos(27*a)]
}

import {clamp} from '../snow/ice.js'
import {ascent,appleLane} from './geography.js'
import {CELL} from '../snow/snowfield.js'

// An apron is measured along the marked path. Jobs are short on purpose:
// a player can complete one uninterrupted pass without steering a heavy tool.
const winding={
  3:appleLane,
  5:ascent,
  8:[[78.1,-89.09],[82.61,-87.32],[87.21,-87.35]],
  10:[[62.85,68.35],[62,64],[63,59],[64.18,54.02]],
  11:[[52.16,-33.4],[48,-45],[45.36,-51],[46,-56],[42.87,-58.38]]
}
export const contracts=[
  [0,'门前砖道',10.5,13.1,11.12,6.23,8],
  [0,'大门口',10.1,10.14,4.08,10.14,9],
  [0,'压水井边',14,5.28,19.47,5.99,10],
  [1,'果窖门口',-45.28,-23.01,-45.28,-17.16,12],
  [2,'林场卸料坪',-.45,-66.49,5.6,-66.49,14],
  [3,'哨亭山道',-39,-156,-36.46,-162.83,42],
  [4,'年集摊前',18.53,-129.15,18.56,-124.92,13],
  [5,'冰瀑小路',69.82,-169.94,69.46,-176.32,16],
  [6,'风场检修道',82.23,-87.35,87.21,-87.35,18],
  [7,'灯塔门口',136.76,-22,144.12,-22,22],
  [8,'营地柴道',63.15,61,64.18,54.02,27],
  [9,'河湾下坡',45.7,-51,45.7,-57.6,38]
].map(([region,name,x,z,u,v,cash],id)=>{
  const path=winding[id]||[[x,z],[u,v]]
  const parts=path.slice(1).map(([u,v],j)=>{
    const [x,z]=path[j]
    const yaw=Math.atan2(u-x,z-v),distance=Math.hypot(u-x,v-z)
    return {x,z,u,v,yaw,distance,sin:Math.sin(yaw),cos:Math.cos(yaw)}
  })
  const start=parts[0]
  return {id,region,name,cash,parts,x:start.x,z:start.z,yaw:start.yaw,distance:parts.reduce((d,p)=>d+p.distance,0)}
})
export function mastered(bits){
  let n=0
  for(;bits>0;bits=bits&(bits-1))n++
  return n
}
export function routeProgress(a){return a.done?1:clamp(a.n/a.need)}
export function prepareSweeps(g,saved=null){
  const field=g.snow
  const owners=new Map()
  const jobs=contracts.map(contract=>{
    const a={...contract,n:0,done:false,cells:[]}
    a.parts=contract.parts.map(({x,z,u,v,sin,cos,distance},index)=>{
      const cells=[]
      for(let i=Math.floor((Math.min(x,u)-1)/CELL);i<=Math.ceil((Math.max(x,u)+1)/CELL);i++)
      for(let j=Math.floor((Math.min(z,v)-1)/CELL);j<=Math.ceil((Math.max(z,v)+1)/CELL);j++){
        const dx=i*CELL-x,dz=j*CELL-z,l=dx*sin-dz*cos
        if(l<(index?-.17:.91)||l>distance||Math.abs(dx*cos+dz*sin)>.681)continue
        const k=field.index(i*CELL,j*CELL)
        if(owners.has(k)||field.initial[k]<.054||field.stream[k]>197)continue
        a.cells.push(k);cells.push(k);owners.set(k,a)
        if(g.seenSnow.has(k)||field.paid[k])a.n++
      }
      return {x,z,u,v,cells}
    })
    a.need=Math.max(1,Math.ceil(a.cells.length*.87))
    a.done=a.n>=a.need
    return a
  })
  const id=Number.isInteger(saved?.order)&&!jobs[saved.order]?.done&&jobs[saved.order]?saved.order:-1
  g.sweeps={owners,jobs,count:jobs.filter(a=>a.done).length,total:mastered(g.trailStars),
    tracked:id,onWay:id>=0&&!!saved?.onWay,working:-1,showUntil:0,notice:null}
}
export function updateSweeps(g,k){
  const state=g.sweeps,a=state.owners.get(k)
  if(!a||a.done)return
  state.working=a.id;state.showUntil=g.time+1.06
  a.n++
  if(a.n===Math.ceil(.485*a.need))g.fire('halfPass')
  if(a.n<a.need)return
  a.done=true
  state.count++
  const first=!(g.trailStars&(1<<a.id))
  g.trailStars|=1<<a.id
  state.total=mastered(g.trailStars)
  const bonus=first&&state.total===3?'换上扩口风嘴':first&&state.total===6?'吹雪机扩容':first&&state.total===contracts.length?'老院挂上清雪红旗':''
  g.wallet+=a.cash
  const left=g.snow
  // Clear the odd isolated white fleck for the finish. No wages or road
  // credit for the fringe: the money meter still measures actual blade hits.
  for(const id of a.cells){
    if(left.paid[id]||g.seenSnow.has(id)||Math.abs(left.side[id])<3.35||left.depth[id]>.75)continue
    left.volume+=Math.max(0,left.depth[id]-.014)*CELL*CELL
    left.depth[id]=Math.min(left.depth[id],.014)
    left.mark(id)
  }
  if(state.tracked===a.id){state.tracked=-1;state.onWay=false}
  state.notice={name:a.name,cash:a.cash,bonus,total:state.total,time:g.time,id:a.id}
  g.fire('sweep',{...state.notice});g.fire('save')
}
export function chooseSweep(g,id,walk=false){
  const a=g.sweeps.jobs[id]
  if(!a||a.done)return
  const rise=g.snow.height(a.parts[0].u,a.parts[0].v)-g.snow.height(a.x,a.z)
  const d=Math.hypot(a.x-a.parts[0].u,a.z-a.parts[0].v)
  if(!walk)g.to({x:a.x,z:a.z,yaw:a.yaw,pitch:clamp(Math.atan2(rise,d)*.94-.46,-.71,-.225)})
  if(!walk||g.fishing)g.equip(2)
  g.worksite=-1
  g.sweeps.onWay=walk;g.sweeps.working=-1
  g.tracking=-1;g.autoTrack=false;g.neighbors.tracking=-1
  g.sweeps.tracked=id;g.sweeps.notice=null
  if(walk)meetSweep(g)
  else g.fire('vehicle')
  g.fire('save')
}
export function meetSweep(g){
  if(!g.sweeps.onWay||g.driving)return
  const a=g.sweeps.jobs[g.sweeps.tracked]
  if(!a||a.done){g.sweeps.onWay=false;return}
  if(Math.hypot(g.x-a.x,g.z-a.z)>1.68)return
  g.sweeps.onWay=false
  if(g.tool!==2)g.equip(2)
  g.tip('到起点了 · 沿红白雪杆清过去')
  g.fire('save')
}
export function sweepGoal(g){
  const a=g.sweeps.jobs[g.sweeps.tracked]
  if(!a||a.done)return
  if(g.sweeps.onWay)return {name:a.name,chapter:'清雪单 · '+a.cash+' 元',progress:routeProgress(a),
    point:{x:a.x,z:a.z,name:'起点'},detail:'去红白杆旁的起点',key:'沿红线走　M 看路线　K 换活'}
  const k=a.cells.find(k=>!g.seenSnow.has(k)&&!g.snow.paid[k]&&g.snow.depth[k]>.052)
  const incomplete=p=>p.cells.reduce((n,id)=>n+(!g.seenSnow.has(id)&&!g.snow.paid[id]?1:0),0)>p.cells.length*.195
  const segment=a.parts.find(incomplete)||a.parts.at(-1)
  let point={x:segment.u,z:segment.v,name:'清到这里'}
  if(k!==undefined&&a.n>=a.need*.89&&segment===a.parts.at(-1)){
    point={x:g.snow.x0+(k%g.snow.nx)*CELL,z:g.snow.z0+Math.floor(k/g.snow.nx)*CELL}
  }
  return {name:a.name,chapter:'清雪单 · '+a.cash+' 元',progress:routeProgress(a),point,
    detail:'沿小路清雪　'+Math.floor(routeProgress(a)*100)+' %',key:'W ＋ 左键吹雪　X 换边　K 换活'}
}

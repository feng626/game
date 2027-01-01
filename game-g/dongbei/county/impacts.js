import {Vector3} from 'three'
import {wingDepth} from '../../snow/snowfield.js'
import {water,onPier} from '../liaoning.js'
import {woodfall,onLot,planeOfFall} from '../hexi/timber.js'
import {inPlot} from '../hexi/plans.js'
import {media,K} from '../hexi/grid.js'
import {clamp} from '../../snow/ice.js'
const {abs,max,min,hypot,floor,ceil}=Math
const vec=(...v)=>new Vector3(...v)

// Board, stump, truck and wall share world coordinates. Intersect the
// actual plough profile (V, angled or blower) and the cab behind it.
export function impacts(g,nearby,build,destroy,pierFloor,pool){
  const phys=g.physics,{book,space}=phys,t=g.truck
  const loose=(x,z,r)=>{
    const groups=new Map()
    book.near(x,z,r,row=>{
      const tag=row.tag
      if(tag&&!tag.plot&&!groups.has(tag)&&!row.zone&&row.slot!=='trim'&&
        (tag.mode==='free'||tag.mode==='pendant'||tag.boundary?.frangible)&&
        row.slot!=='cover'&&row.slot!=='tie')groups.set(tag,row)
    })
    return groups
  }
  // A heavy moving section hitting a trunk high up has more leverage
  // than a small, fast chip. Shallow contacts can shake but not fell it.
  function timberImpact(tree,point,dir,energy){
    if(tree.down)return
    const reach=clamp(point.y-tree.baseY,.32,tree.h*.79)
    const lateral=hypot(dir.x,dir.z)
    const moment=energy*min(1,lateral+.071)*min(3.2,.51+reach*.648)
    if(moment<978*(tree.radius/.208)**2){
      tree.shake=max(tree.shake,min(.255,moment/3000))
      return false
    }
    tree.dir=Math.atan2(dir.x,-dir.z)
    tree.down=true;tree.regrow=g.day+2;tree.fall=0
    tree.breakY=clamp(reach*.36*9.3/tree.h,.423,1.719)
    tree.logLength=undefined;g.fire('timber',{tree});g.refreshObstacles()
    return true
  }
  function targets(tree,plane,prepare=false){
    const {u,w,reach}=plane,site=[]
    for(const z of nearby(tree.x,tree.z,reach+.26)){
      const x=z.x-tree.x,v=z.z-tree.z
      const run=x*u+v*w,side=x*w-v*u
      const along=abs(u)*z.w+abs(w)*z.d
      if(run+along<-.21||run-along>reach+.3||
         abs(side)>abs(w)*z.w+abs(u)*z.d+tree.radius+.15)continue
      if(prepare)pool.reserve(z)
      else site.push(build(z))
    }
    if(!prepare)return {site,fixtures:loose(tree.x,tree.z,reach)}
  }
  const trees=woodfall(g,targets,null,destroy)
  function falling(tree,prev){
    if(!prev&&pool?.reserve)targets(tree,planeOfFall(tree),true)
    trees.falling(tree,prev)
  }
  t.freeDrive=()=>g.driving&&!t.cruise
  t.outside=(x,z)=>x< -83||x>163||z< -195||z>90||water(x,z)||onPier(x,z)&&pierFloor(x,z)<.3
  let old,check=-1,knock=-1
  function step(){
    if(!t.freeDrive()){old=null;return}
    const speed=abs(t.speed),turn=abs(t.yawRate)
    if(speed<.27&&turn<.1){old=null;return}
    if(g.time-check<.054)return
    const {x,z,sin:u,cos:v}=t,span=t.width*.5,dir=t.speed>=0?1:-1
    const prior=old||{x,z,u,v},yaw=abs(u*prior.v-v*prior.u)
    const swept=min(1.32,hypot(x-prior.x,z-prior.z)+3.95*yaw)
    const contact=max(speed,turn*3.4)
    check=g.time;old={x,z,u,v}
    const low=g.snow.height(x,z,0),base=low+.694*t.lift
    const axis=vec(u*dir,0,-v*dir)
    const front=(side,run,r)=>abs(side)<=span+r&&
      abs(run-wingDepth(side,t.mode))<=r+.33+swept*.53
    const cab=(side,run,r)=>abs(side)<1.492+r&&abs(run)<2.32+r
    const middle=dir>0?3.1:-1.94
    const px=x+u*middle,pz=z-v*middle
    const atGate=inPlot(x,z,6.3)
    let work=0,heavy=0
    if(contact>1.58){
      for(const a of g.trees){
        if(a.down||atGate&&onLot(a)||abs(a.x-x)>5.89||abs(a.z-z)>5.89)continue
        const dx=a.x-x,dz=a.z-z,side=dx*v+dz*u,run=dx*u-dz*v
        if(!front(side,run,a.radius)&&!cab(side,run,a.radius))continue
        a.down=true;a.regrow=g.day+2;a.fall=0;a.dir=t.yaw+(dir>0?0:Math.PI)
        a.breakY=(dir>0?.43+.69*t.lift:.69)*9.3/a.h
        a.logLength=undefined;g.chopId=a.id
        g.fire('timber',{tree:a});g.refreshObstacles();work+=695
      }
    }
    for(const [tag,row] of loose(px,pz,4.6)){
      if(space.running.size>=204)break
      if(row.removed)continue
      const {middle:p,sides}=book.shape(row),dx=p.x-x,dz=p.z-z
      const side=dx*v+dz*u,run=dx*u-dz*v,r=min(.58,sides[0]*.5)
      if(!(cab(side,run,r)&&p.y<low+2.68+r)&&
         !(front(side,run,r)&&p.y<base+1.38+r&&p.y>base-r))continue
      if(tag.mode!=='free'&&tag.mode!=='pendant'){
        if(contact>1.05){
          phys.burst(row,p,p.clone().sub(axis))
          if(row.removed){work+=251;heavy++}
        }
        continue
      }
      const o=phys.loosen(tag)
      if(o){
        phys.releaseLoad(tag)
        o.body.setLinvel(axis.clone().multiplyScalar(min(9,speed*1.016)),true)
      }
    }
    for(const s of nearby(x,z,5.25)){
      if(low+2.94<s.minY||s.maxY<low+.07||s.pier&&low<.4)continue
      const a=s.x-x,d=s.z-z
      const w=s.w*abs(v)+s.d*abs(u),depth=s.w*abs(u)+s.d*abs(v)
      if(abs(a*v+d*u)>span+w+.17||a*u-d*v< -2.47-depth||a*u-d*v>4.78+depth)continue
      const b=build(s),cuts=[]
      const loX=max(0,floor((x-5.44-b.x)*10)),hiX=min(b.w,ceil((x+5.44-b.x)*10))
      const loZ=max(0,floor((z-5.44-b.z)*10)),hiZ=min(b.d,ceil((z+5.44-b.z)*10))
      const foot=max(0,ceil((low+.107-b.y)*10-.5)),roof=min(b.h-1,floor((low+2.768-b.y)*10-.5))
      let tight=Infinity,mid,resistance=0
      for(let j=loZ;j<hiZ;j++)for(let i=loX;i<hiX;i++){
        const dx=b.x+(i+.5)*.1-x,dz=b.z+(j+.5)*.1-z
        const side=dx*v+dz*u,run=dx*u-dz*v
        if(abs(side)>span+.055||run< -2.4||run>4.81)continue
        const blade=front(side,run,.05),cabin=cab(side,run,.064)
        if(!blade&&!cabin)continue
        const bottom=cabin?foot:max(foot,ceil((base+.079-b.y)*10-.5))
        const top=cabin?roof:min(roof,floor((base+1.304-b.y)*10-.5))
        for(let h=bottom,k=b.idx(i,bottom,j);h<=top;h++,k+=b.sx){
          const id=b.data[k]
          if(!id)continue
          const hard=media[id].resist
          // At crawling speed, brittle trim gives way first. The blade
          // must bear down on thick brick or stone to advance.
          if(blade&&!cabin&&hard>1.2&&contact<1.45&&
            (abs(wingDepth(side,t.mode)-run)>.16+contact*.105||id===K.rock&&contact<.64))continue
          cuts.push(k);resistance+=hard
          const gap=abs(side)+abs(run-middle)*.38+abs(h-foot-7)*.07
          if(gap<tight){mid=k;tight=gap}
        }
      }
      if(!cuts.length)continue
      if(destroy(b,cuts,{kind:'tractor',speed:contact,spot:b.world(mid),axis})){
        work+=resistance
        heavy+=cuts.length
      }
    }
    if(work){
      const drag=clamp(work*.000226/(.86+speed*.077),.013,.469)
      t.speed*=1-drag;t.vx*=1-.63*drag;t.vz*=1-.63*drag
      if(heavy&&g.time-knock>.292){
        knock=g.time;g.fire('knock',{material:'metal',vol:min(.94,.46+speed*.086),pan:0})
      }
    }
  }
  return {step,timberImpact,falling,reset(){trees.reset();old=null;check=knock=-1}}
}

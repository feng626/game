import * as T from 'three'
import {CELL,TILE} from '../snow/snowfield.js'
import {random,clamp} from '../snow/ice.js'
import {water} from './liaoning.js'

// A patch is anchored to a snow vertex, never to the camera. Its 4 × 4
// samples hold soot, sawdust and masonry powder. Shovelling a vertex or
// burying it in new snow removes just that patch, including when offscreen.
// Only a small neighbourhood is uploaded to the terrain shader.
const sub=4,side=128,px=sub*side,length=side*CELL,limit=12400
const {max,min,abs,floor,ceil,sqrt,round}=Math
export function sediment(){
  const cells=new Map(),arrivals=[]
  const pixels=new Uint8Array(px*px*4)
  const map=new T.DataTexture(pixels,px,px)
  map.minFilter=map.magFilter=T.LinearFilter
  map.needsUpdate=true
  const rect=new T.Vector3(0,0,0)
  let left=0,top=0,dirty=false,old,sequence=0
  function clear(){
    if(cells.size){cells.clear();dirty=true}
    arrivals.length=0;sequence=0
  }

  function event(g,e){
    if(e.type==='mend'||e.type==='newDay'){clear();return}
    const blast=e.type==='shock',fall=e.type==='cave',chop=e.type==='chop'
    if(!blast&&!fall&&!chop&&e.type!=='fracture')return
    if(!Number.isFinite(e.x+e.y+e.z)||arrivals.length>=72)return
    const x=e.x,z=e.z
    if(x>110&&water(x,z))return
    const h=max(0,e.y-g.snow.height(x,z))
    if(h>7.5)return
    let material=chop?'wood':e.material,rock=false
    if(fall&&e.dust?.length){
      // A mixed roof may shed both snow and timber. Ice must not leave
      // brown smears, even if the tool reports a hard contact.
      let wood=0,stone=0,granite=0
      for(const piece of e.dust){
        if(piece.mat==='wood')wood++
        else if(piece.mat==='brick'){stone++;if(piece.rock)granite++}
      }
      if(!wood&&!stone)return
      material=wood>stone?'wood':'brick';rock=granite*2>stone
    }
    const channel=blast||rock?0:material==='wood'?1:material==='brick'?2:-1
    if(channel<0)return
    const a=e.normal||e.axis
    const vx=a?.x??a?.[0]??0,vz=a?.z??a?.[2]??0
    const spread=fall?min(1.1,e.weight||.2):e.heavy?.46:.27
    const radius=blast?2.95:.46+.36*spread+min(.46,h*.125)+(e.shock?.58:0)
    const value=(blast?.95:rock?.36:chop?.63:.52+spread*.22)*clamp(1-(h-.47)*.134,.09,1)
    const t=blast?.077:.096+sqrt(h*.204)
    const drift=blast?.22:chop?0:.114
    arrivals.push({x:x+vx*drift,z:z+vz*drift,radius,value,channel,blast,
      due:g.time+t,seed:((x*17331+z*223771)|0)^(++sequence*3739)})
  }

  function stamp(f,a){
    const rand=random(a.seed),r=a.radius,w=r/CELL
    const cx=(a.x-f.x0)/CELL,cz=(a.z-f.z0)/CELL
    const base=f.height(a.x,a.z,0)
    // Randomised narrow fingers and broad lobes, stable at a fixed location.
    const n=a.blast?35:15,edge=new Float32Array(n+1)
    for(let i=0;i<n;i++)edge[i]=.53+rand()*.47
    edge[n]=edge[0]
    for(let j=max(0,floor(cz-w));j<=min(f.nz-1,ceil(cz+w));j++){
      for(let i=max(0,floor(cx-w));i<=min(f.nx-1,ceil(cx+w));i++){
        const k=i+j*f.nx
        if(abs(f.base[k]-base)>1.35)continue
        const tag=floor(i/TILE)+floor(j/TILE)*f.cols
        let c=cells.get(k)
        for(let b=0;b<sub;b++)for(let u=0;u<sub;u++){
          const x=(i+(u+.5)/sub-.5-cx)/w,z=(j+(b+.5)/sub-.5-cz)/w
          const d=x*x+z*z
          if(d>=1)continue
          const a0=(Math.atan2(z,x)/(2*Math.PI)+.5)*n
          const q=min(n-1,floor(a0)),s=a0-q
          const t=sqrt(d)/(edge[q]+s*(edge[q+1]-edge[q]))
          if(t>1)continue
          const speck=rand(),dense=(1-t)*(1+.83*t)
          const v=a.value*(dense*(.42+.69*speck)+(speck>.899?.234:0))*(1-.42*t)
          if(v<.05)continue
          if(!c){
            if(cells.size>=limit)cells.delete(cells.keys().next().value)
            c={i,j,tag,depth:f.depth[k],data:new Uint8Array(4*sub*sub)}
            cells.set(k,c)
          }
          const id=(u+b*sub)*4+a.channel
          c.data[id]=min(255,c.data[id]+round((255-c.data[id])*v))
          dirty=true
        }
      }
    }
  }

  function update(g){
    const f=g.snow
    if(old&&old!==f)clear()
    old=f
    if(!cells.size&&!dirty&&!arrivals.length)return
    if(f.dirty.size)for(const [k,c] of cells){
      if(!f.dirty.has(c.tag))continue
      const change=f.depth[k]-c.depth
      if(change>.043||change<-.052||change<-.013&&f.depth[k]<.03){
        cells.delete(k);dirty=true
      }
    }
    for(let n=arrivals.length-1;n>=0;n--){
      if(arrivals[n].due>g.time)continue
      stamp(f,arrivals[n]);arrivals.splice(n,1)
    }
    if(!cells.size){rect.z=0;dirty=false;return}
    const p=g.viewer,i=round((p.x-f.x0)/CELL),j=round((p.z-f.z0)/CELL)
    if(!dirty&&abs(i-side/2-left)<25&&abs(j-side/2-top)<25)return
    if(!rect.z||abs(i-side/2-left)>=25||abs(j-side/2-top)>=25){
      left=i-side/2;top=j-side/2
    }
    dirty=false
    pixels.fill(0)
    let visible=0
    for(const c of cells.values()){
      const x=c.i-left,z=c.j-top
      if(x<0||x>=side||z<0||z>=side)continue
      let k=4*sub*(z*px+x)
      for(let b=0;b<4*sub*sub;b+=4*sub){
        for(let m=0;m<4*sub;m++)pixels[k+m]=c.data[b+m]
        k+=4*px
      }
      visible++
    }
    rect.set(f.x0+(left-.5)*CELL,f.z0+(top-.5)*CELL,visible?1/length:0)
    if(visible)map.needsUpdate=true
  }
  return {event,update,rect,map,get size(){return cells.size}}
}

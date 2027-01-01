import {CELL,TILE} from '../snow/snowfield.js'

const {abs,min,max,sqrt,round,floor,ceil}=Math

// Unlike wheel ruts and excavations, a change under a new wall only
// affects ambient contact. Index the casters by 8-metre terrain tile.
// Tiles share their edge samples, so both sides own an exact edge hit.
export function groundShade(game){
  const objects=new Map(),changed=new Set()
  let field,bins,version=-1,state=-1,epoch=0
  function index(o,add){
    const {x,z,w,d,r}=o
    const {x0,z0,cols,rows}=field
    const span=CELL*TILE
    const a=max(0,ceil((x-w-r-x0)/span)-1),b=min(cols-1,floor((x+w+r-x0)/span))
    const c=max(0,ceil((z-d-r-z0)/span)-1),e=min(rows-1,floor((z+d+r-z0)/span))
    for(let j=c;j<=e;j++)for(let i=a;i<=b;i++){
      const id=j*cols+i
      if(add)bins[id].add(o)
      else bins[id].delete(o)
      changed.add(id)
    }
  }
  function consider(key,w,d,r,value){
    const {x,z}=key
    let o=objects.get(key)
    if(o){
      o.seen=epoch
      if(o.x===x&&o.z===z&&o.w===w&&o.d===d&&o.r===r&&o.value===value)return
      index(o,false)
    }
    o={x,z,w,d,r,value,seen:epoch}
    objects.set(key,o);index(o,true)
  }
  function paint(id){
    const {nx,cols,x0,z0,shade}=field,xMin=id%cols*TILE,zMin=floor(id/cols)*TILE
    for(let j=zMin;j<=zMin+TILE;j++){
      const lo=j*nx+xMin
      shade.fill(0,lo,lo+TILE+1)
    }
    for(const {x,z,w,d,r,value} of bins[id]){
      const a=max(xMin,floor((x-w-r-x0)/CELL)),b=min(xMin+TILE,ceil((x+w+r-x0)/CELL))
      const c=max(zMin,floor((z-d-r-z0)/CELL)),e=min(zMin+TILE,ceil((z+d+r-z0)/CELL))
      for(let j=c;j<=e;j++){
        const dz=max(0,abs(z0+j*CELL-z)-d)
        for(let i=a;i<=b;i++){
          const k=i+j*nx
          if(shade[k]>=value)continue
          const dx=max(0,abs(x0+i*CELL-x)-w)
          if(dx*dx+dz*dz>=r*r)continue
          const f=1-sqrt(dx*dx+dz*dz)/r
          shade[k]=max(shade[k],round(value*f*f*(2-f)))
        }
      }
    }
  }
  return function update(snow){
    changed.clear()
    const built=game.level+game.town.plots*16+game.town.sites*128
    if(snow!==field){
      field=snow
      field.shade=new Uint8Array(field.nx*field.nz)
      bins=Array.from({length:field.cols*field.rows},()=>new Set())
      objects.clear()
    }else if(version===game.obstacleVersion&&built===state)return changed
    version=game.obstacleVersion;state=built;epoch++
    // The animated feet already own a moving shadow. Baking their
    // collision boxes into the lane left a stain at a previous address.
    const moving=new Set(game.residents?.map(root=>root.footprint))
    for(const b of game.boxes){
      if(b.plotProp||b.tag==='door'||moving.has(b)||!game.active(b))continue
      consider(b,b.w,b.d,max(b.w,b.d)>1?1.986:.911,113)
    }
    for(const t of game.trees){
      if(t.cleared)continue
      const r=t.radius
      consider(t,r*.71,r*.71,t.down?r*1.18+.224:r*2.74+.513,t.down?83:105)
    }
    for(const [key,o] of objects)if(o.seen!==epoch){
      index(o,false);objects.delete(key)
    }
    for(const id of changed)paint(id)
    return changed
  }
}

import assert from 'node:assert/strict'
import {test} from 'node:test'
import {groundShade} from '../dongbei/ground-shade.js'
import {CELL,TILE} from '../snow/snowfield.js'

const field=()=>({nx:321,nz:225,cols:10,rows:7,x0:-40,z0:-24,dirty:new Set(),changes:new Set()})
function village(){
  return {level:1,obstacleVersion:1,town:{plots:0,sites:0},boxes:[],trees:[],residents:[],
    active(b){return !b.wrecked&&(!b.min||this.level>=b.min)}}
}
const caster=(x,z,w=.33,d=.21)=>({x,z,w,d})
const sample=(f,x,z)=>Math.round((x-f.x0)/CELL)+Math.round((z-f.z0)/CELL)*f.nx
function reference(f,g){
  const mask=new Uint8Array(f.nx*f.nz)
  const shadow=(x,z,w,d,r,power)=>{
    const a=Math.max(0,Math.floor((x-w-r-f.x0)/CELL)),b=Math.min(f.nx-1,Math.ceil((x+w+r-f.x0)/CELL))
    const c=Math.max(0,Math.floor((z-d-r-f.z0)/CELL)),e=Math.min(f.nz-1,Math.ceil((z+d+r-f.z0)/CELL))
    for(let j=c;j<=e;j++)for(let i=a;i<=b;i++){
      const dx=Math.max(0,Math.abs(f.x0+i*CELL-x)-w),dz=Math.max(0,Math.abs(f.z0+j*CELL-z)-d)
      const factor=Math.max(0,1-Math.sqrt(dx*dx+dz*dz)/r)
      const k=i+j*f.nx
      mask[k]=Math.max(mask[k],Math.round(power*factor*factor*(2-factor)))
    }
  }
  for(const b of g.boxes)if(g.active(b)&&b.tag!=='door'&&!b.plotProp&&!g.residents.some(r=>r.footprint===b))
    shadow(b.x,b.z,b.w,b.d,Math.max(b.w,b.d)>1?1.986:.911,113)
  for(const t of g.trees)if(!t.cleared)
    shadow(t.x,t.z,t.radius*.71,t.radius*.71,t.down?t.radius*1.18+.224:t.radius*2.74+.513,t.down?83:105)
  return mask
}

test('a building at a terrain corner relights all four shared edges and leaves tracks untouched',()=>{
  const g=village(),f=field(),update=groundShade(g)
  const cabin={...caster(0,0),min:2},neighbor=caster(1.5,.25)
  g.boxes.push(cabin,neighbor,caster(-27,14))
  update(f)
  assert.equal(update(f).size,0)
  assert.equal(f.shade[sample(f,0,0)],0)
  g.level=2
  const ids=Array.from(update(f)).sort((a,b)=>a-b)
  assert.deepEqual(ids,[24,25,34,35])
  assert.equal(f.shade[sample(f,0,0)],113)
  assert.deepEqual(f.shade,reference(f,g))
  cabin.wrecked=true;g.obstacleVersion++
  assert.equal(update(f).size,4)
  assert.equal(f.shade[sample(f,0,0)],0)
  assert.equal(f.shade[sample(f,1.5,.25)],113)
  assert.deepEqual(f.shade,reference(f,g))
  assert.equal(f.dirty.size+f.changes.size,0)
})

test('incremental ground shading matches a full bake through upgrades, movement, teardown and a new day',()=>{
  const g=village(),update=groundShade(g),f=field()
  for(let i=0;i<67;i++){
    const x=-42+(i*19.43)%87,z=-26+(i*23.9)%62
    g.boxes.push({...caster(x,z,.1+(i*11%7)*.223,.26+(i*13%11)*.247),min:1+i%5})
    g.trees.push({x:x+.48,z:z-.934,radius:.138+(i%5)*.036})
  }
  g.boxes.push({...caster(0,0),tag:'door'},{...caster(22,17),plotProp:true})
  g.residents.push({footprint:g.boxes[0]})
  let prev
  for(let j=0;j<13;j++){
    g.level=Math.min(5,j+1)
    const f2=j>=10?(g.other??=field()):f
    if(j>4){
      for(let i=j%5;i<g.boxes.length;i+=7){
        const b=g.boxes[i]
        if(j===5)b.wrecked=true
        if(j===6)b.x+=7.93
        if(j===7)b.w+=.916
        if(j===8&&g.trees[i])g.trees[i].down=true
        if(j===9&&g.trees[i])g.trees[i].cleared=true
        if(j===11)b.wrecked=false
      }
      if(j===12){g.boxes.splice(12,8);g.trees.shift()}
      g.obstacleVersion++
    }
    const changed=update(f2),expected=reference(f2,g)
    assert.deepEqual(f2.shade,expected)
    if(prev&&j!==10)for(let k=0;k<expected.length;k++)if(expected[k]!==prev[k]){
      const x=k%f2.nx,z=Math.floor(k/f2.nx)
      for(let row=Math.ceil(z/TILE)-1;row<=Math.floor(z/TILE);row++)
        for(let col=Math.ceil(x/TILE)-1;col<=Math.floor(x/TILE);col++)
          if(row>=0&&row<f2.rows&&col>=0&&col<f2.cols)assert.ok(changed.has(col+row*f2.cols))
    }
    prev=expected
    assert.equal(update(f2).size,0)
  }
})

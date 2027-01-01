import test from 'node:test'
import assert from 'node:assert/strict'
import {trunkRay,stemShape} from '../dongbei/sapwood.js'

const tree=(id=0,kind=0)=>({id,kind,x:0,z:0,h:9.3,baseY:0,hp:0,regrow:0})
const cast=(t,x,y)=>trunkRay({sin:0,cos:1},t,{x,y,z:1.47,u:0,v:0,w:-1},2.72)

test('A low stroke on a flared root hits the skin, cuts it, and misses above it',()=>{
  const t=tree(),x=-.302
  const first=cast(t,x,.37)
  assert.ok(first&&!first.exposed&&first.kind==='tree')
  assert.equal(cast(t,x,1.4),undefined)
  t.hp=1;t.cuts=[first.face];t.heights=[first.height]
  const after=cast(t,x,.37)
  assert.ok(after.exposed&&after.d>first.d+.014)
  assert.equal(cast(t,x,1.4),undefined)
  assert.equal(cast(t,x,.37).d,cast({...t},x,.37).d)
})

test('The end-grain disc closes the stump and remains in reach on every bark profile',()=>{
  for(const kind of [0,1])for(let id=0;id<7;id++){
    const t=tree(id,kind),trunk=stemShape(t)
    assert.equal(trunk,stemShape(tree(id+7,kind)))
    t.down=true;t.breakY=.78+id*.293
    const geo=stemShape(t,'stump')
    assert.ok(geo.groups.some(g=>g.materialIndex===2))
    const p=trunkRay({sin:0,cos:1},t,{x:.093,y:t.breakY+1.47,z:-.026,u:0,v:-1,w:0},2.72)
    assert.ok(p.kind==='stump'&&p.exposed&&p.n[1]>.99)
    assert.ok(Math.abs(p.height-t.breakY)<.0031)
    t.down=false;t.regrow=1;t.breakY=undefined
    assert.equal(stemShape(t),trunk)
  }
})

import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'
import {excavate,fillHoles,readSoil,soilSave} from '../dongbei/earth.js'
test('A bore in frozen soil lowers the actual contact and walking height and survives reload',()=>{
  const g=new Homestead(),f=g.snow,x=9.5,z=13,k=f.index(x,z),foundation=f.foundation(x,z)
  const wallet=g.wallet,paid=g.totalPaid
  for(let j=-5;j<=5;j++)for(let i=-5;i<=5;i++){
    const idx=k+j*f.nx+i
    f.depth[idx]=.013;f.mark(idx)
  }
  const before=f.height(x,z),boot=g.ground(x,z)
  g.tool=0
  for(let j=0;j<10;j++){
    const h=f.height(x,z)
    excavate(g,{x,z,y:h,heavy:true})
    assert.ok(f.height(x,z)<=h)
  }
  assert.ok(f.pits.size>6)
  const depth=before-f.height(x,z)
  assert.ok(depth>=.4&&depth<=.68001)
  assert.ok(Math.abs(boot-g.ground(x,z)-depth)<1e-5)
  assert.equal(foundation,f.foundation(x,z))
  assert.equal(g.wallet,wallet);assert.equal(g.totalPaid,paid)
  const encoded=soilSave(f)
  assert.equal(readSoil(f,encoded+encoded,true),false)
  assert.equal(readSoil(f,btoa('xxxx')),false)
  assert.equal(readSoil(f,btoa('xx')),false)
  assert.equal(soilSave(f),encoded)
  const saved=JSON.parse(g.seedSave())
  saved.supperPot=-1
  const restored=new Homestead(parseArchive(JSON.stringify(saved),g))
  assert.ok(Math.abs(restored.snow.height(x,z)-f.height(x,z))<.0001)
  assert.equal(restored.supperPot,-1)
  assert.equal(soilSave(restored.snow),encoded)
  for(const [key,value] of [['soil','oops'],['soil',null],['supperPot',-3],['supperPot',7.7]]){
    assert.throws(()=>parseArchive(JSON.stringify({...saved,[key]:value}),g))
  }
  fillHoles(f);assert.equal(soilSave(f),'')
  assert.equal(f.height(x,z),before)
})

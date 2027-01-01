import {test} from 'node:test'
import assert from 'node:assert/strict'
import {shoulderDistance} from '../dongbei/highlands.js'
import {farmsteads} from '../dongbei/liaoning.js'
import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'

test('ordinary villages need no second height field and old holes retain their original datum',()=>{
  const current=new Homestead(null,true)
  const x=69.5,z=-181.348
  assert.equal(current.survey,undefined)
  assert.equal(current.groundShift(x,z),0)
  const old=new Homestead({county:{version:1,masks:[]}},true)
  assert.equal(old.oldGrade,true)
  assert.equal(old.buildDay,0)
  assert.ok(Math.abs(old.survey.foundation(x,z,0)-6.43560032654)<.00001)
  assert.ok(Math.abs(old.groundShift(x,z)+.5490674)<.00001)
  assert.equal(old.snow.foundation(x,z),current.snow.foundation(x,z))
  const low=old.snow.index(x,z),before=old.groundShift(x,z)
  old.snow.depth[low]=0
  assert.equal(old.groundShift(x,z),before)
  const again=new Homestead({day:6,county:{version:2,day:0,legacy:true,masks:[]}},true)
  assert.equal(again.survey.foundation(x,z,0),old.survey.foundation(x,z,0))
  assert.equal(again.survey.foundation(x,z,1),old.survey.foundation(x,z,1))
  assert.equal(again.buildDay,0)
})
test('the relief past the painted road is continuous and never changes the paid lane',()=>{
  const g=new Homestead(),f=g.snow
  const before=f.side.slice(),clock=f.arc.slice()
  const smooth=shoulderDistance(f)
  assert.deepEqual(f.side,before)
  assert.deepEqual(f.arc,clock)
  let steep=0,seam=0
  for(let j=1;j<f.nz;j++)for(let i=1;i<f.nx;i++){
    const k=i+j*f.nx,old=Math.abs(before[k])
    if(old<=5&&smooth[k]!==old)assert.fail('centre of lane moved')
    for(const n of [k-1,k-f.nx]){
      if(old>=9.9&&Math.abs(before[n])<9.9){
        seam++
        steep=Math.max(steep,Math.abs(smooth[k]-smooth[n]))
      }
    }
  }
  assert.ok(seam>1000&&steep<.26)
  const rise=(xmin,xmax,zmin,zmax)=>{
    let high=0
    for(let x=xmin;x<xmax;x+=.25)for(let z=zmin;z<zmax;z+=.25){
      const k=f.index(x,z),b=f.base
      high=Math.max(high,Math.abs(b[k]-b[k+1]),Math.abs(b[k]-b[k+f.nx]))
    }
    return high
  }
  assert.ok(rise(-28,-25,-55,-14)<.48)
  assert.ok(rise(-33,-5,-153,-130)<.81)
  assert.ok(rise(-49,-30,-165,-149)<.95)
  assert.ok(rise(-8,-4,-77,-71)<.61)
  assert.ok(rise(50,70,-172,-151)<.92)
})
test('the riverbank meets the farmhouse on the same ground after sleep and reload',()=>{
  const g=new Homestead()
  const before=g.snow.base.slice()
  const inspect=f=>{
    for(const [x,z,r] of farmsteads){
      const centre=f.height(x,z,0)
      for(const a of [-1,1])for(const b of [-1,1]){
        const u=x+a*(r%2?3.45:5.5),v=z+b*(r%2?5.5:3.45)
        const h=f.height(u,v,0)
        assert.ok(Math.abs(centre-h)<.24)
        if(x===80&&z===-38){
          assert.ok(Math.abs(centre-h)<.008)
          assert.equal(f.stream[f.index(u,v)],0)
        }
      }
    }
  }
  inspect(g.snow)
  g.sleep()
  inspect(g.snow)
  const restored=new Homestead(parseArchive(g.seedSave(),g))
  inspect(restored.snow)
  let change=0
  for(let k=0;k<before.length;k++)change=Math.max(change,Math.abs(restored.snow.base[k]-before[k]))
  assert.ok(change<.00001,'moving foundation '+change)
})

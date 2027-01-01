import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'
import test from 'node:test'
import assert from 'node:assert/strict'

test('eight eave hooks have independent, durable harvest flags even after spending grain',()=>{
  const g=new Homestead()
  const data=JSON.parse(g.seedSave())
  delete data.pickedCobs
  const check=()=>parseArchive(JSON.stringify(data),g)
  assert.equal(check().pickedCobs,0)
  for(const value of [-1,256,1.25,'8',true,null]){
    data.pickedCobs=value
    assert.throws(check)
  }
  for(const value of [3,72,255]){
    data.pickedCobs=value
    assert.equal(check().pickedCobs,value)
  }
  assert.equal(new Homestead(check()).pickedCobs,255)
})

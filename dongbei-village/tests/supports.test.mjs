import assert from 'node:assert/strict'
import test from 'node:test'
import {containsCell,mountedPieces} from '../dongbei/hexi/parcels.js'

test('a small attached corner survives body culling and reuses the precomputed group',()=>{
  const rows=Array.from({length:70},(_,i)=>[{id:3,i:3*i,j:0,l:0,w:3,h:1,d:1,count:3}])
  const b={data:[],initial:[],coords:k=>[k,0,0]}
  const loose=Int32Array.from({length:211},(_,k)=>k)
  b.initial[210]=23
  const marker=k=>({cell:k,b})
  const mounted=mountedPieces(b,loose,rows,[marker(207),marker(209),marker(210),marker(210)])
  assert.equal(mounted.size,2)
  const [corner,scrap]=mounted
  assert.equal(corner,rows[69])
  assert.equal(rows.length,70)
  assert.ok(containsCell(corner,209,0,0)&&!containsCell(corner,210,0,0))
  assert.deepEqual(scrap,[{i:210,j:0,l:0,id:23,w:1,h:1,d:1,count:1}])
  b.data[207]=23
  // Never duplicate a still-standing cell, a tool on an unrelated
  // building, or a direct hit which no longer has a backing fragment.
  assert.equal(mountedPieces(b,loose,rows,[marker(207),{cell:208,b:{}},marker(211)]),null)
})

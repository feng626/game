import {test} from 'node:test'
import assert from 'node:assert/strict'
import {frameHistory} from '../dongbei/frame-meter.js'

test('the overlay reads raw display intervals, including the first spike and a 120 Hz display',()=>{
  const h=frameHistory()
  for(let i=0;i<=1440;i++)h.record(i*1000/120)
  const s=h.read()
  assert.equal(Math.round(s.fps),120)
  assert.ok(s.peak>8.3&&s.peak<8.4)
  h.record(12177)
  assert.equal(h.read().peak,177)
  assert.ok(h.read().fps<105)
  for(let i=1;i<=178;i++)h.record(12177+i*1000/60)
  assert.equal(Math.round(h.read().fps),60)
  assert.equal(h.read().peak,177)
  for(let i=179;i<=185;i++)h.record(12177+i*1000/60)
  assert.ok(h.read().peak<17)
  h.reset()
  h.record(90000)
  assert.equal(h.read().peak,0)
  assert.ok(h.read().bars.every(x=>x===0))
})

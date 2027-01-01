import fs from 'node:fs'
import assert from 'node:assert/strict'
import {game} from './engine.mjs'
const e=await game()
e.options(1280,720,1,4,0,0,0)
const rows=fs.readFileSync('.work/weblab/native.csv','utf8').trim().split('\n').slice(1)
const worst=Array(16).fill(0)
let mode=-1
for(const row of rows){
  const expect=row.split(',').map(Number)
  const [m,t]=expect
  if(m!==mode){assert(e.start(m,0,-1,7));mode=m}
  if(t)e.advance(40,0,1,0,0,1,t===40?1:0)
  const s=e.prepare(),p=e.packet
  const now=[m,t,s[4],s[5],s[6],s[1],s[8],s[2],s[10],s[11],s[20],s[24],p[31],p[32],e.uints(p[8],180)[177],p[19]]
  now.forEach((v,i)=>{assert(Number.isFinite(v));worst[i]=Math.max(worst[i],Math.abs(v-expect[i]))})
  if((m&&t===480)||t===1520||!t)console.log(m,t,e.text(0),e.text(2),now.slice(5,11).map(a=>a.toFixed(3)).join('/'))
  if(!m&&t===800){const data=e.save();assert(data?.length);assert(e.restore(data));console.log('resume ok',data.length)}
}
console.log('max delta',worst.map(n=>+n.toFixed(5)))
for(let m=1;m<=12;m++){assert(e.start(m));e.prepare();assert(e.packet[19]>0);assert(!e.save())}
for(let m=0;m<10;m++){assert(e.start(101,m,-1,22));e.prepare();assert(e.packet[19]>0)}
console.log('12 trials, 10 stations',e.sizeMiB, 'MiB')

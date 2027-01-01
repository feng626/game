// Offline companion to county-stats. Keep the underlying frame durations,
// not the instantaneous FPS, so a long stall occupies its real time span.
import {readFile,writeFile} from 'node:fs/promises'
import assert from 'node:assert/strict'
const batch=process.argv[2]
assert.match(batch||'',/^[a-zA-Z0-9_-]+$/)
const read=async suffix=>JSON.parse(await readFile('test-results/burst-'+batch+'-'+suffix+'.json','utf8'))
const {browser,route,rows}=await read('overview')
const names={wind:'王八岭风电站',ice:'吊死鬼沟冰瀑',island:'海岛灯塔',market:'阴魂镇年集',mill:'擦屁股岭林场'}
const stages=route.map(id=>({id,name:names[id],runs:[]}))
const all=[[],[]]
for(let n=0;n<rows.length;n++){
  const run=await read((n%2?'new':'old')+(1+(n>>1)))
  assert.deepEqual(run.map(r=>r.name),route)
  assert.deepEqual(run.map(({rows,...v})=>v),rows[n])
  for(const [i,site] of run.entries()){
    const {fps,count,slow,max,elapsed}=site
    const seq=site.rows.map(({ms,lost})=>[ms,lost])
    assert.ok(seq.every(([dt,d])=>dt>0&&d>=0))
    assert.ok(Math.abs(seq.reduce((s,[dt])=>s+dt,0)-elapsed)<1)
    assert.equal(seq.filter(([dt])=>dt>33.34).length,slow)
    assert.equal(Math.max(...seq.map(q=>q[0])),max)
    if(!(n%2))stages[i].runs.push([])
    else assert.equal(stages[i].runs.at(-1)[0].count,count)
    stages[i].runs.at(-1).push({fps,count,slow,max,elapsed,seq})
    all[n%2].push(site)
  }
}
const totals=all.map(values=>({
  frames:values.reduce((n,q)=>n+q.rows.length,0),
  slow:values.reduce((n,q)=>n+q.slow,0),
  charges:values.reduce((n,q)=>n+q.count,0)
}))
const data={browser,stages,totals,gpu:rows[0][0].gpu}
const template=await readFile(new URL('county-chart.html',import.meta.url),'utf8')
const dest='dongbei/逐帧对比.html'
await writeFile(dest,template.replace('/*__RECORDS__*/',JSON.stringify(data).replaceAll('<','\\u003c')))
console.log(dest,JSON.stringify(totals))

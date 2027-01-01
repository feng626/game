// Recompute pooled, time-weighted frame rates from the per-frame capture.
// Usage: node scripts/county-stats.mjs r1 r2
import {readFile} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {join} from 'node:path'

const sites={market:'阴魂镇年集',mill:'擦屁股岭林场',wind:'王八岭风电站',ice:'吊死鬼沟冰瀑',island:'海岛灯塔'}
const labels=process.argv.slice(2)
if(!labels.length)throw Error('请传入 county-burst --compare 的批次名')
const sum=(data,key)=>data.reduce((s,row)=>s+row[key],0)
function collect(takes){
  const ms=takes.flatMap(site=>site.rows.map(row=>row.ms)).sort((a,b)=>a-b)
  const duration=sum(takes,'elapsed')/1000
  const quantile=q=>ms[Math.floor((ms.length-1)*q)].toFixed(1)
  return [sum(takes,'count'),ms.length,(ms.length/duration).toFixed(1),quantile(.5),quantile(.95),quantile(.99),quantile(1),ms.filter(m=>m>33.34).length,sum(takes,'physics').toFixed(1),duration.toFixed(1)]
}
const table=(name,values)=>console.log('| '+[name,...values].join(' | ')+' |')
const read=async name=>JSON.parse(await readFile(join('test-results','burst-'+name+'.json'),'utf8'))
for(const id of labels){
  assert.match(id,/^[a-zA-Z0-9_-]+$/)
  const {browser,route,rows}=await read(id+'-overview')
  const reference=rows[0][0]
  const old=[],current=[],pairs=[],scaled=[]
  for(let i=0;i<rows.length;i++){
    const data=await read(id+'-'+(i%2?'new':'old')+(Math.floor(i/2)+1))
    assert.deepEqual(data.map(d=>d.name),route)
    assert.deepEqual(data.map(({rows,...r})=>r),rows[i])
    for(const mark of data){
      assert.equal(mark.gpu,reference.gpu)
      // The canvas is allowed to scale internally under automatic
      // quality. Keep every sample, record actual buffer sizes and
      // verify that the window aspect ratio has been preserved.
      const [w,h]=mark.viewport
      assert.ok(w>0&&h>0&&Math.abs(w/h-1440/900)<.004)
      if(w!==1440||h!==900)scaled.push((i%2?'新版':'旧版')+'第 '+(Math.floor(i/2)+1)+' 趟的'+(sites[mark.name]||mark.name)+'为 '+w+'×'+h)
      assert.ok(mark.lost>0&&mark.rows.length>0)
      assert.ok(Math.abs(sum(mark.rows,'ms')-mark.elapsed)<1)
      assert.equal(mark.rows.filter(r=>r.ms>33.34).length,mark.slow)
    }
    if(i%2)assert.deepEqual(data.map(d=>d.count),rows[i-1].map(d=>d.count))
    const step=i%2?current:old
    step.push(...data)
    pairs.push(collect(data))
  }
  assert.equal(old.length,current.length)
  console.log('\n'+id+' · Chrome '+browser+' · '+reference.viewport.join(' × ')+' · '+reference.gpu+'\n')
  table('版本',['贴包数','总帧数','平均 FPS','中位帧 / ms','P95 / ms','P99 / ms','最慢 / ms','超过 33.34 ms','物理 / 秒','实测 / 秒'])
  table('---',Array(10).fill('---:'))
  table('旧版',collect(old));table('新版',collect(current))
  console.log('')
  table('趟次',['旧版 FPS','新版 FPS','旧版慢帧','新版慢帧','旧版峰值 / ms','新版峰值 / ms'])
  table('---',Array(6).fill('---:'))
  for(let i=0;i<pairs.length;i+=2){
    const a=pairs[i],b=pairs[i+1]
    table(i/2+1,[a[2],b[2],a[7],b[7],a[6],b[6]])
  }
  console.log('')
  if(scaled.length)console.log('各站结束时记录了内部画面尺寸。'+scaled.join('，')+'。其他记录均为 1440×900。所有样本均纳入统计。\n')
  table('地点',['旧版 FPS','新版 FPS','旧版 P95 / ms','新版 P95 / ms','旧版慢帧','新版慢帧'])
  table('---',Array(6).fill('---:'))
  for(const name of route){
    const [a,b]=[old,current].map(q=>collect(q.filter(t=>t.name===name)))
    table(sites[name]||name,[a[2],b[2],a[4],b[4],a[7],b[7]])
  }
}

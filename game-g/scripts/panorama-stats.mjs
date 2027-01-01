// Read-only summary of the two real keyboard sequences. Do not average
// individual FPS values. Pool frame counts and wall times for each group.
import {readFile} from 'node:fs/promises'
import assert from 'node:assert/strict'

const labels=process.argv.slice(2)
if(!labels.length)throw Error('请传入全景测试或第一人称测试的批次名')
const names={wind:'王八岭风电站',island:'海岛灯塔'}
const fmt=n=>n.toFixed(1)
const sum=r=>r.reduce((a,b)=>a+b,0)
const row=columns=>console.log('| '+columns.join(' | ')+' |')
function measurements(series,cycle){
  const frames=series.flatMap(s=>s.rows.filter(r=>r.cycle===cycle))
  const times=name=>frames.filter(r=>r.phase===name).map(r=>r.ms).sort((a,b)=>a-b)
  const falling=times('fall'),view=times('watch')
  const n=falling.length
  const duration=sum(falling)
  assert.ok(n>0&&duration>0&&falling[0]>=0)
  return [view.length?fmt(view.at(-1)):'—',n,fmt(1000*n/duration),
    fmt(falling[Math.floor((n-1)*.95)]),fmt(falling.at(-1)),falling.filter(v=>v>33.34).length]
}
for(const label of labels){
  assert.match(label,/^[a-z0-9_-]+$/i)
  const series=JSON.parse(await readFile('test-results/panorama-'+label+'.json','utf8'))
  const ref=series[0]
  assert.ok(ref)
  for(const take of series){
    for(const k of ['overview','quality','browser','gpu','density','viewport'])assert.deepEqual(take[k],ref[k])
    assert.deepEqual(take.cycles.map(c=>c.cycle),[1,2])
    for(const sample of take.cycles){
      for(const phase of ref.overview?['plant','watch','fall']:['plant','fall']){
        const frames=take.rows.filter(r=>r.cycle===sample.cycle&&r.phase===phase)
        const times=frames.map(r=>r.ms)
        assert.equal(frames.length,sample[phase].n)
        assert.ok(Math.abs(sum(times)-sample[phase].ms)<.06)
        assert.equal(Math.max(...times),sample[phase].max)
        assert.equal(times.filter(v=>v>33.34).length,sample[phase].slow)
      }
    }
  }
  const sites=[...new Set(series.map(s=>s.spot))]
  const canvas=new Set(series.flatMap(s=>s.rows.filter(r=>r.phase==='fall').map(r=>r.w+' × '+r.h)))
  const openTimes=series.map(s=>s.startup).sort((a,b)=>a-b)
  assert.ok(openTimes.every(ms=>Number.isFinite(ms)&&ms>0))
  const mid=openTimes.length/2,median=(openTimes[Math.ceil(mid)-1]+openTimes[Math.floor(mid)])/2
  const mode=ref.overview?'全景':'第一人称'
  console.log('### '+mode+' · '+ref.viewport.width+' × '+ref.viewport.height+' · '+ref.density+' 倍像素密度\n')
  console.log('Chrome '+ref.browser+'，'+['自动','精细','流畅'][ref.quality]+'画质。本地打开到显示游戏界面的中位时间为 '+(median/1000).toFixed(2)+' 秒。引爆时画布尺寸为 '+[...canvas].join('、')+'。\n')
  row(['地点','顺序','次数','切全景最慢 / ms','帧数','平均 FPS','P95 / ms','最慢 / ms','慢帧'])
  row(['---','---',...Array(7).fill('---:')])
  for(const spot of sites){
    const take=series.filter(s=>s.spot===spot)
    assert.equal(take.length*sites.length,series.length)
    assert.equal(new Set(take.map(x=>x.run)).size,take.length)
    for(const cycle of [1,2])row([names[spot]||spot,cycle===1?'进场后':'复原后',take.length,...measurements(take,cycle)])
  }
  console.log('')
}

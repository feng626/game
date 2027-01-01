// Run only against the local dev preview. The release files are never built.
import {spawn} from 'node:child_process'
import {pathToFileURL,fileURLToPath} from 'node:url'
import {createHash} from 'node:crypto'
import {mkdirSync,openSync,closeSync,appendFileSync,readFileSync} from 'node:fs'
import assert from 'node:assert/strict'

const [url,group]=process.argv.slice(2)
const workshop=url===pathToFileURL('test-results/real-yard/workbench.html').href
assert.ok(workshop||url===pathToFileURL('test-results/dongbei-preview.html').href)
const groups={
  timber:['yard-orders','yard-haft','yard-crown','yard-crown --birch','yard-offcuts --split','yard-offcuts --crate','yard-offcuts --frost','yard-offcuts --icehouse','fruit'],
  holiday:['year-journey','year-neighbors','year-map','year-challenges','year-disasters','year-frame','year-save','year-clock','year-construction','year-walk'],
  story:['year-journey','year-neighbors','year-disasters','year-map','year-frame','year-save'],
  mobile:['year-journey --touch','year-journey --touch --land','year-journey --blast','year-journey --touch --blast','year-map-touch'],
  play:['county-cookhouse','hexi-timber','river','county-sounds','room-sound','impact-life','physics-play','swing-space','swing-space --hammer','county-table','county-controls','county-controls --touch'],
  focus:['yard-photo','yard-listen','yard-greeting','yard-table','year-frame'],
  details:['yard-detail','yard-market','yard-audio','yard-routes','yard-table','yard-greeting','yard-tracks','yard-wood','yard-hello','yard-work','yard-parade','yard-friends','yard-blower','yard-photo','yard-listen','yard-parcels','yard-flurry','yard-hills','yard-optics','yard-view','yard-eyes','yard-threshold','house-revision','yard-basket','yard-serving','yard-serving --steady'],
  village:['county-challenges','county-world','county-mounts','county-views','county-support','county-save','open-world','county-coast'],
  durability:['county-endurance','county-cliff','county-links','county-camera','county-staging','hexi-matter','hexi-hammer','hexi-embers','hexi-load','materials','cordwood','reticle','impact'],
  legacy:['village-migrate','archive','navigation','footpaths','walk-order','body','ambience','eaves','winter','supper','freeplay-touch'],
  outside:['village','liaoning','village-economy','regional-build','rural-touch','drive-trial','ground-check','county-paths','lanes','carto','quickstart','keepsakes','sled','map-layers','arrival'],
  houses:['yard-turn','hexi-controls','hexi-touch','hexi-views','hexi-journey','physics-load','sandbox','county-render','yard-reload'],
  timings:['yard-post normal','hexi-render','yard-entry upgraded-finish upgrade','year-frames yard-finish','county-burst yard-finish --shaders','yard-fps festival-finish','yard-fps mobile-finish touch','yard-fps bench-finish desktop bench','yard-travel mouse-finish mouse','yard-travel rapid-finish rapid','yard-travel key-finish keyboard','yard-fps canopy-finish desktop forest','yard-entry voyage-finish voyage','yard-post trace'],
  scenes:['county-cookhouse','hexi-timber','river','yard-detail','yard-market'],
  branch:['year-neighbors','year-map','year-map-touch','year-challenges','year-walk']
}
assert.ok(Object.hasOwn(groups,group))
const dir=workshop?'test-results/real-yard/recheck':'test-results/real-yard'
mkdirSync(dir,{recursive:true})
const digest=()=>createHash('sha256').update(readFileSync(fileURLToPath(url))).digest('hex')
const hash=digest()
console.log('preview',hash)
async function run(spec){
  const [name,...args]=spec.split(' '),t=Date.now()
  console.log('start',spec)
  // Stream diagnostics so a stalled Chrome launch or shutdown cannot
  // swallow all the completed assertions. A timeout still fails this test.
  const path=dir+'/'+spec.replaceAll(' --','-').replaceAll(' ','-')+'.log'
  const fd=openSync(path,'w')
  let r
  try{
    r=await new Promise(resolve=>{
      const child=spawn(process.execPath,['--import','./tests/yard-stdio.mjs','tests/'+name+'.mjs',url,...args],{
        stdio:['ignore',fd,fd],timeout:240000,killSignal:'SIGKILL'})
      child.once('error',error=>resolve({error}))
      child.once('close',(status,signal)=>resolve({status,signal}))
    })
  }finally{closeSync(fd)}
  if(r.error||r.signal)appendFileSync(path,'\n'+(r.error?.message||r.signal)+'\n')
  console.log(r.status===0?'pass':'FAIL',spec,((Date.now()-t)*.001).toFixed(1)+'s')
  if(r.status!==0)process.exitCode=1
}
// Only independent functional checks may run side by side on the
// workbench. Finish the full story recording before any consumers read
// its checkpoints. Keep timing tests separate, and use at most two pages
// from independent scripts at a time.
const concurrent=workshop&&['details','mobile','holiday','village','durability','legacy','outside','houses'].includes(group)
const solo=new Set(['year-journey','year-clock','year-construction','yard-turn','hexi-controls',
  'county-render','yard-listen','county-staging','county-camera','yard-hello'])
const active=new Set()
for(const spec of groups[group]){
  if(!concurrent||solo.has(spec)){
    await Promise.all(active)
    await run(spec)
    continue
  }
  if(active.size===2)await Promise.race(active)
  const task=run(spec).finally(()=>active.delete(task))
  active.add(task)
}
await Promise.all(active)
assert.equal(digest(),hash,'Local preview changed during the suite')

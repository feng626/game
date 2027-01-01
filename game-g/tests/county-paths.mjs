import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {places,fixtures} from '../dongbei/homestead.js'
import {spots} from '../dongbei/fishing.js'
import {favors} from '../dongbei/neighbors.js'
import {stops} from '../dongbei/tour.js'
import {outposts} from '../dongbei/outposts.js'

// Flood fill from the starting yard at walking width, without calling travel.
// Use the live village collision list so walls, fences, production sites,
// the parked snowplow, the shoreline, and trees all obstruct the search.
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage()
  p.on('pageerror',e=>errors.push(e.message))
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
  await p.waitForFunction(()=>window.game)
  for(const level of [1,5]){
    const destinations=places.filter((a,i)=>level===5||i<4||i>6)
    const targets=[
      ...destinations.map(p=>({...p,range:.72})),
      ...spots.map((p,i)=>({...p,name:'冰眼'+(i+1)})),
      ...stops.map(p=>({...p,name:p.label})),...favors,
      ...fixtures.filter(a=>level>=(a.min||1)).map(p=>({...p,range:p.r-.3}))
    ]
    const result=await p.evaluate(({level,targets,sites})=>{
      const {g}=game
      g.level=level;g.door=true
      if(level===5){g.town.plots=7;g.town.opened=15;g.town.sites=sites}
      g.refreshObstacles()
      const w=499,h=579,count=w*h
      const lengths=new Int32Array(count).fill(-1)
      const heights=new Float32Array(count)
      const queue=new Int32Array(count)
      const index=(x,z)=>Math.round((z+196.5)*2)*w+Math.round((x+84.5)*2)
      const start=index(10.5,13)
      queue[0]=start;lengths[start]=0;heights[start]=g.ground(10.5,13)
      const offsets=[1,-1,w,-w]
      let n=1
      for(let j=0;j<n;j++){
        const k=queue[j]
        for(const o of offsets){
          const i=k+o
          if(lengths[i]!==-1)continue
          const x=(i%w)*.5-84.5,z=Math.floor(i/w)*.5-196.5
          if(g.blocked(x,z,.34)){lengths[i]=-2;continue}
          const y=g.ground(x,z)
          if(Math.abs(y-heights[k])>.81)continue
          queue[n++]=i
          lengths[i]=lengths[k]+1;heights[i]=y
        }
      }
      const missing=[],far=[]
      for(const {x,z,name,range=2.48} of targets){
        const center=index(x,z),r=Math.ceil(range*2)
        let d=Infinity
        for(let i=-r;i<=r;i++)for(let j=-r;j<=r;j++){
          const k=center+i+j*w,steps=lengths[k]
          if(steps>=0&&Math.hypot((k%w)*.5-84.5-x,Math.floor(k/w)*.5-196.5-z)<=range)d=Math.min(d,steps*.5)
        }
        if(!Number.isFinite(d))missing.push(name)
        else far.push([name,d])
      }
      return {reached:n,total:targets.length,missing,furthest:far.sort((a,b)=>b[1]-a[1]).slice(0,3)}
    },{level,targets,sites:outposts.reduce((b,p)=>b|1<<p.area,0)})
    console.log('From the open yard at level',level,result)
    assert.deepEqual(result.missing,[])
  }
  assert.deepEqual(errors,[])
}finally{await browser.close()}

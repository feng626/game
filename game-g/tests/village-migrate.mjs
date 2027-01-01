import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {Drive} from '../snow/drive.js'
import {Road} from '../snow/road.js'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:967,height:640}})
  const url=(process.argv[2]||pathToFileURL('dongbei.html').href)+'?test'
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  const old=new Drive(new Road(),2)
  old.blade=1;old.action('KeyC')
  for(let i=0;i<760;i++)old.tick(.04,{gas:0,turn:0,brake:false})
  const expected=old.credit+111
  const k=old.snow.index(11.48,11.26)
  old.snow.depth[k]=.017;old.snow.mark(k)
  const legacy={version:1,day:2,x:10.5,z:13.1,yaw:.09,pitch:-.15,tool:1,level:3,truck:JSON.parse(old.save()),handArea:11.5,dayArea:10,paid:[k],wallet:149,totalPaid:50,wood:29,fallen:[[0,3,2,0]],teas:3,onceWarm:true,door:true,felled:1}
  await p.addInitScript(legacy=>{
    if(location.protocol==='about:')return
    if(!localStorage.getItem('songlintun.winter.1'))localStorage.setItem('songlintun.winter.1',JSON.stringify(legacy))
  },legacy)
  for(let j=0;j<2;j++){
    await p.goto(url)
    await p.waitForFunction(()=>window.game)
    const data=await p.evaluate(()=>{
      const {g,save}=game
      save()
      const k=g.snow.index(11.48,11.26)
      return [g.level,g.day,g.wood,g.money,g.trees[0].down,g.seenSnow.has(k),Math.round(g.snow.depth[k]*1000),g.handArea,g.tool,JSON.parse(localStorage.getItem('liaoning.winter.2')).version]
    })
    assert.deepEqual(data,[3,2,29,expected,true,true,17,11.5,1,2])
    console.log(j===0?'v1 migrated':'reload v2',JSON.stringify(data))
    await p.goto('about:blank')
  }
  assert.deepEqual(errors,[])
}finally{await browser.close()}

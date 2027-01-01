// Matched viewpoints, fixed game clock. Run against a local studio build.
import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
import {writeFile} from 'node:fs/promises'
const label=process.argv[3]||'latest'
const series=(process.argv[4]||'market,ice,door,wind,winter,cliff').split(',')
await verify(async({p,errors})=>{
  await p.evaluate(()=>{
    const {g,draw,r,cam,cfg}=game
    const {pose,aim,frames}=ev
    let current
    const key=(code,down)=>window.dispatchEvent(new KeyboardEvent(down?'keydown':'keyup',{code}))
    const tap=code=>{key(code,true);key(code,false)}
    document.querySelector('#hud').style.visibility='hidden'
    cfg.motion=true;cfg.audio=false
    function beat(n,hit=0){for(let k=0;k<n;k++){frames(1,k===0?hit:0);draw(1/60,true)}}
    async function jump(area){
      if(g.countyStop!==area){
        tap('Digit8')
        document.querySelector('[data-a=countyAt'+area+']').click()
      }
      tap('KeyO')
      g.action=0;g.swapped=0;g.showtime=0
      frames(11);draw(.11,true)
      await new Promise(ok=>setTimeout(ok,72))
      draw(.12,true)
    }
    Object.assign(ev,{beat,jump,tap})
  })
  const run=(fn,k)=>p.evaluate(fn,k)
  const snap=async(name,fn=()=>{})=>{
    await run(fn)
    const {image,...state}=await run(()=>{
      const {draw,g,r,cam}=game
      draw(.016,true)
      return {image:r.domElement.toDataURL('image/png'),clock:g.clock,
        lost:g.county.totals.lost,where:[g.x,g.z],running:g.physics.space.running.size,
        sight:g.physics.aim()?.name||'-',hands:g.hammer,colors:r.info.programs.length}
    })
    await writeFile('test-results/'+label+'-'+name+'.png',Buffer.from(image.split(',')[1],'base64'))
    console.log(name,JSON.stringify(state))
  }
  const jump=n=>run(n=>ev.jump(n),n)
  for(const part of series){
    if(part==='market'){
      await jump(4)
      await snap('market')
      await snap('shove',()=>ev.beat(22,2))
      await snap('fallen',()=>ev.beat(36))
      await jump(4)
      await snap('marketfar',()=>ev.pose(13.98,-128.8,18,3.4,-121.5))
    }else if(part==='blast'){
      await jump(4)
      await snap('charge',()=>{ev.tap('Digit6');ev.pose(13.98,-128.8,18,3.4,-121.5)})
      await snap('f4',()=>{ev.tap('Digit7');ev.beat(4)})
      await snap('f12',()=>ev.beat(8))
      await snap('f24',()=>ev.beat(12))
      await snap('f52',()=>ev.beat(28))
      await snap('f142',()=>ev.beat(90))
      await snap('bed',()=>{ev.pose(15.7,-125.83,15.55,ev.g.snow.height(15.4,-122.56),-122.68);ev.beat(25)})
      await snap('remains',()=>{ev.pose(14.95,-125.03,16,1.76,-122.6);ev.beat(19)})
    }else if(part==='people'){
      await jump(4);await snap('stall',()=>ev.pose(14.72,-127.95,15.08,1.59,-124.85))
      await snap('aunt',()=>{ev.pose(14.98,-125.72,15.08,ev.g.snow.height(15.08,-124.85)+1.407,-124.85);ev.beat(17)})
      await snap('auntwide',()=>{ev.pose(16.7,-126.86,15.08,1.5,-124.85);ev.beat(19)})
      await snap('ward',()=>{ev.pose(-4.25,11.82,-5.64,ev.g.snow.height(-5.64,11.78)+1.411,11.78);ev.beat(18)})
      await jump(2);await snap('ranger',()=>{ev.pose(4.39,-69.84,5.8,ev.g.snow.height(5.8,-69.17)+1.412,-69.17);ev.beat(17)})
    }else if(part==='light'){
      await jump(0)
      await snap('eaves',()=>ev.pose(17.9,5.25,7.02,4.03,13.7))
      await snap('rim',()=>ev.pose(12.87,10.51,3.552,3.712,16.69))
      await snap('overlook',()=>{ev.pose(7.9,9.16,23.12,3.52,19.72)})
      await snap('west',()=>{ev.pose(16.99,-3.6,8.58,3.416,4.03)})
      await snap('backlit',()=>{ev.pose(32.1,-9.21,20.84,4.9,-1.22)})
      await snap('lane',()=>{ev.pose(14.11,11.54,8.14,.46,7.67);ev.beat(80)})
    }else if(part==='drive'){
      await jump(2);await snap('sawmill')
      await snap('cab',()=>{ev.g.toggleCar();ev.beat(15)})
      await snap('splits',()=>{ev.frames(112,0,{gas:1})})
      await snap('fragments',()=>{ev.frames(67,0,{gas:1})})
    }else if(part==='ice'){
      await jump(5);await snap('ice')
      await snap('ice25',()=>ev.beat(24,2))
      await snap('ice50',()=>ev.beat(26))
      await snap('ice100',()=>ev.beat(50))
    }else if(part==='door'){
      await jump(1);await snap('door')
      await snap('door2',()=>{ev.tap('Digit2');ev.beat(29)})
      await snap('door25',()=>ev.beat(21,2))
      await snap('door100',()=>ev.beat(54))
    }else if(part==='wind'){
      await jump(6);await snap('wind')
      await snap('high',()=>{ev.tap('Digit6');ev.tap('Digit0');ev.beat(12)})
      await snap('fall',()=>{ev.tap('Digit7');ev.beat(90)})
    }else if(part==='winter'){
      await jump(0);await snap('shed')
      await snap('yard',()=>ev.pose(13.86,15.85,14,1.45,4))
      await snap('rang',()=>ev.pose(17.187,6.55,15.7,1.91,3.51))
      await snap('snow',()=>{ev.pose(14.11,11.54,14,.33,9);ev.tap('Digit1');ev.beat(33)})
      await snap('pushed',()=>{ev.beat(51,1)})
      await snap('ash',()=>{ev.pose(15.11,11.58,16.82,1.06,9.6);ev.beat(18)})
      await snap('lanterns',()=>{ev.pose(13.06,16.44,14,1.83,3.99);ev.draw(.25,true)})
    }else if(part==='wall'){
      await jump(0)
      await snap('facade',()=>ev.pose(11.41,5.7,11.41,1.54,3.42))
      await snap('hole',()=>ev.beat(45,2))
      await snap('spalls',()=>ev.beat(46,2))
      await snap('trap',()=>{ev.tap('Digit6');ev.tap('Digit7');ev.beat(58)})
    }else if(part==='cliff'){
      await jump(3);await snap('hut')
      await jump(7);await snap('tower')
      await jump(8);await snap('wood')
      await jump(9);await snap('pond')
      await jump(2);await snap('mill')
    }
  }
  assert.deepEqual(errors,[])
  console.log('Matched scenes checked',label,series)
},'county')

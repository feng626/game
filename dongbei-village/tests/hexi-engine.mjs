import {chromium} from 'playwright-core'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
export async function verify(plot,mode='hexi'){
  const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1280,height:766}})
  const errors=[]
  p.on('pageerror',e=>{errors.push(e.message);console.log(e.stack?.slice(0,550))})
  p.on('console',e=>{if(e.type()==='error'){errors.push(e.text());console.log(e.text().slice(0,360))}})
  await mkdir('test-results',{recursive:true})
  const entry=process.argv[2]||pathToFileURL(mode==='year'?'test-results/dongbei-preview.html':'dongbei.html').href
  await p.goto(entry+(mode==='year'?'?story=1':'?try='+mode)+'&studio')
  await p.waitForFunction(()=>window.game||document.querySelector('.loader').hidden)
  if(!await p.evaluate(()=>!!window.game))throw Error(await p.innerText('#boot'))
  await p.evaluate(()=>{
    const {g,r,events,draw}=game
    const hits=[]
    let slow=[]
    function frames(n,button=0,cmd={}){
      for(let i=0;i<n;i++){
        const start=performance.now()
        g.tick(1/60,{gas:0,turn:0,use:i===0&&button>0,heavy:button===2,...cmd})
        if(performance.now()-start>5)slow.push(Math.round(performance.now()-start))
        for(const e of g.events)if(e.type==='tapSurface'){
          hits.push([e.volume?.name,e.kind,e.item?.tag?.name,e.part?.tag?.name,e.cells,e.x,e.y,e.z])
        }
        events()
      }
    }
    const pose=(x,z,tx,ty,tz)=>{
      g.to({x,z});g.tool=1;g.action=g.hold=g.swapped=0
      aim(tx,ty,tz)
      draw(.017,true)
      frames(8)
    }
    const aim=(x,y,z)=>{
      g.yaw=Math.atan2(x-g.x,g.z-z)
      g.pitch=Math.atan2(y-g.eye,Math.hypot(x-g.x,z-g.z))
    }
    const status=()=>{
      draw(.03,true)
      const h=g.hexi,v=g.viewer
      return {aim:g.physics.aim()?.name,blocked:g.truck.obstacles.filter(b=>Math.abs(b.x-g.truck.x)<b.w&&Math.abs(b.z-g.truck.z)<b.d).slice(0,2),pos:[v.x,g.eye,v.z,v.yaw,g.pitch].map(x=>+x.toFixed(3)),
        hits:hits.splice(0),stats:{...h.stats},phys:g.physics.space.info(),slow:slow.splice(0),
        motor:g.driving?[g.truck.speed,g.truck.blocked]:undefined}
    }
    window.ev={g,r,h:g.hexi,d:g.physics.space,frames,hits,pose,aim,status,draw}
    frames(8)
  })
  async function shot(name,fn){
    if(fn)await p.evaluate(fn)
    const a=await p.evaluate(()=>ev.status())
    console.log(name,JSON.stringify(a))
    await p.screenshot({path:'test-results/'+mode+'-'+name+'.png'})
    return a
  }
  const press=async key=>{await p.keyboard.press(key);await p.evaluate(()=>ev.frames(9))}

  await plot({p,shot,press,errors})
}finally{await browser.close()}
}

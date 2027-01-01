import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
await mkdir('test-results',{recursive:true})
const hammer=process.argv.includes('--hammer')
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:576,height:342}}),errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  await p.goto((process.argv[2]&&!process.argv[2].startsWith('--')?process.argv[2]:pathToFileURL('dongbei.html').href)+(hammer?'?studio&try=hexi&spot=hammer':'?studio&try=axe'))
  await p.waitForFunction(()=>window.game)
  await p.evaluate(()=>{
    const {g,h,cam,r,draw}=game
    document.getElementById('hud').hidden=true
    const gl=r.getContext()
    let buf
    g.tool=1;g.swapped=0
    window.setMode=(heavy,down)=>{
      g.heavy=heavy;g.downSwing=down
      g.pitch=down?-.845:-.34
      g.action=0;g.aim=0
      draw(.016,true)
    }
    window.frameAt=(t,shot=false)=>{
      g.actionLength=1;g.action=1-t;g.strike=null
      if(shot){draw(.016,true);return}
      h.move(g,cam,.016,game.env)
      const w=r.domElement.width,H=r.domElement.height
      if(!buf||buf.length!==w*H*4)buf=new Uint8Array(w*H*4)
      r.setClearColor(0);r.clear();r.render(h.scene,h.camera)
      gl.readPixels(0,0,w,H,gl.RGBA,gl.UNSIGNED_BYTE,buf)
      let count=0,mid=0,band=0
      for(let i=0;i<buf.length;i+=16){
        const x=(i/4%w)/w,y=Math.floor(i/4/w)/H
        const centre=Math.abs(x-.5)<.113&&Math.abs(y-.5)<.122
        if(centre)band++
        if(buf[i]+buf[i+1]+buf[i+2]>1){count++;if(centre)mid++}
      }
      return {t,frame:count*16/buf.length,centre:mid/band}
    }
  })
  let worst=0,centre=0,mode
  for(const [w,H] of [[576,342],[288,531]]){
    await p.setViewportSize({width:w,height:H})
    // Viewport changes and the resize event arrive on separate ticks.
    await p.waitForFunction(([w,h])=>game.r.domElement.width===w&&game.r.domElement.height===h&&
      Math.abs(game.cam.aspect-w/h)<1e-5,[w,H])
    for(const heavy of [true,false])for(const down of [true,false]){
      await p.evaluate(([a,b])=>setMode(a,b),[heavy,down])
      if(heavy&&down&&w===576){
        for(const [i,t] of [.03,.08,.11,.14,.17,.19,.213,.237,.261,.286,.315,.341,.376,.455,.613,.865].entries()){
          await p.evaluate(t=>frameAt(t,true),t)
          await p.screenshot({path:(hammer?'test-results/hammer-lift-':'test-results/windup-')+i+'.png'})
        }
      }
      const data=await p.evaluate(()=>Array.from({length:62},(_,i)=>frameAt(i/62)))
      const a=data.reduce((a,b)=>a.frame>b.frame?a:b)
      const b=data.filter(d=>d.t<.27).reduce((a,b)=>a.centre>b.centre?a:b)
      if(a.frame>worst){mode={heavy,down,w,t:a.t};worst=a.frame}
      centre=Math.max(centre,b.centre)
      console.log(w,heavy?'heavy':'fast',down?'down':'level','coverage',a.frame.toFixed(3),a.t.toFixed(3),'early centre',b.centre.toFixed(3),b.t.toFixed(3))
    }
  }
  assert.deepEqual(errors,[])
  console.log('Maximum tool coverage',worst,mode)
  assert.ok(worst<.48,'Swing occludes too much of the screen')
  assert.ok(centre<.32,'Keep the target visible during the windup')
  console.log('Swing clearance across 496 rendered frames OK')
}finally{await browser.close()}

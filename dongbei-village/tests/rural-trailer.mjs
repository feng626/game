import {countyShots,countyTake} from './county-film.mjs'
import {hexiShots,hexiTake} from './hexi-film.mjs'
import {winterShots,winterTake} from './winter-film.mjs'
import {chromium} from 'playwright-core'
import {spawn,execFileSync} from 'node:child_process'
import {once} from 'node:events'
import {mkdir,writeFile,rename} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {strict as assert} from 'node:assert'

const width=1280,height=720,fps=30,rate=48000
const review=process.argv.includes('--review')
const county=process.argv.includes('--county')
const hexi=county||process.argv.includes('--hexi')
const winter=hexi||process.argv.includes('--winter')
const dir='test-results/'+(county?'county-take-':hexi?'hexi-take-':winter?'winter-':'tour-')
const shots=county?countyShots:hexi?hexiShots:winter?winterShots:[
  [126,'老牛圈村','按住 W 和左键吹雪，X 换边',0],
  [112,'擦屁股岭','左键快砍，按 R 抡重斧',1],
  [87,'大裤裆沟','带上劈好的柴，按 E 点火',2],
  [103,'辽宁乡村 · 十区地图','按 M 选地方，跟着红线走',9],
  [108,'老秃顶子','按 K 接清雪单，沿红白杆推上山',10],
  [74,'吊死鬼沟','沿着溪沟，去冰瀑下采冰',11],
  [141,'老母猪河','鱼漂一沉，收线！',3],
  [99,'老牛圈村','开履带车，打通村路',4],
  [76,'老秃顶子山路','按 Q 换上旋转抛雪机',5],
  [83,'海鸭子拉屎','过海上栈桥，看灯塔',6],
  [78,'老牛圈村','冰灯亮了，金匾挂上了',7],
  [108,'老牛圈村 · 灯会','回家过大年',8]
]
const frames=shots.reduce((a,b)=>a+b[0],0)
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
const ffmpeg=(...args)=>spawn('ffmpeg',['-v','error','-y',...args],{stdio:['pipe','inherit','inherit']})
let output
try{
  const p=await browser.newPage({viewport:{width,height},deviceScaleFactor:1})
  p.on('pageerror',e=>{errors.push(e.message);console.error(e)})
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text());if(m.type()==='log'||m.type()==='error')console.log(m.text())})
  const target=process.argv.find(a=>a.startsWith('file:')||a.startsWith('http:'))||pathToFileURL('dongbei.html').href
  await p.goto(target+(county?'?studio&try=county':hexi?'?studio&try=hexi':'?studio'))
  await p.waitForFunction(()=>window.game)
  if(county)await p.evaluate(countyTake)
  else if(hexi)await p.evaluate(hexiTake)
  else if(winter)await p.evaluate(winterTake)
  await p.evaluate(({rate,frames,width,height,fps,shots,winter,hexi,county})=>{
    // Manually step the same WebAudio events as the game at a fixed frame rate.
    let now=0
    const contexts=[]
    window.AudioContext=class extends OfflineAudioContext{
      constructor(){
        super(2,Math.ceil(frames*rate/fps),rate)
        contexts.push(this)
      }
      get currentTime(){return now}
    }
    window.mix=async()=>{
      const buffers=await Promise.all(contexts.map(c=>c.startRendering()))
      const pcm=new Float32Array(Math.ceil(frames*rate/fps)*2)
      for(const buffer of buffers)for(let channel=0;channel<2;channel++){
        const data=buffer.getChannelData(channel)
        for(let i=0;i<data.length;i++)pcm[i*2+channel]+=data[i]
      }
      let str=''
      const bytes=new Uint8Array(pcm.buffer)
      for(let i=0;i<bytes.length;i+=16384)str+=String.fromCharCode(...bytes.subarray(i,i+16384))
      return btoa(str)
    }
    const {g,rig,r,draw,events,ui}=game
    const cv=document.createElement('canvas')
    cv.width=width;cv.height=height
    const ctx=cv.getContext('2d',{alpha:false})
    const ease=n=>{n=Math.max(0,Math.min(1,n));return n*n*(3-2*n)}
    function point(x,z,yaw,pitch,tool,clock,level){
      g.to({x,z,yaw,pitch});g.tool=tool;g.clock=clock;g.level=level
      g.swapped=0;g.rebound=0;g.contact=0;g.fire('vehicle')
    }
    function set(id){
      if(id===0)g.chooseSweep(0)
      if(id===9){
        point(10.5,13.1,.16,-.15,0,14.55,2)
        ui.show('map',3)
      }
      if(id===10){
        ui.close()
        g.chooseSweep(5);g.clock=15.09
      }
      if(id===11)point(69,-168.15,.183,.083,0,14.47,2)
      if(id===1){
        g.travel(1,true)
        const a=g.trees[130]
        const dirs=[-2.14,-1.57,1.1,-.12,0,2.62,Math.PI,-2,-.9]
        const head=dirs.find(h=>!g.blocked(a.x-1.91*Math.sin(h),a.z+1.91*Math.cos(h)))
        point(a.x-1.91*Math.sin(head),a.z+1.91*Math.cos(head),head,-.127,1,14.85,2)
      }
      if(id===2){
        if(!g.wood)throw Error('no wood after forest stop')
        point(63.94,55.644,.115,-.303,1,17.55,2)
        if(g.findAction()?.stop?.area!==8)throw Error('campfire out of reach')
      }
      if(id===3){
        g.travel(7,true);g.clock=14.7
        g.use()
        if(!g.fishing)throw Error('No fishing spot')
        for(let j=0;j<70;j++)g.tick(1/fps,{gas:0,turn:0,use:false})
      }
      if(id===4||id===5){
        if(id===4){
          if(!g.catch.count)throw Error('missed fish')
          point(10.5,13.1,.1,0,0,14.41,3)
          g.truck.blade=1;g.refreshObstacles();g.toggleCar()
        }
        g.truck.place(id===4?8:179)
        g.truck.blower=id===5;g.truck.cruise=true;g.truck.lowered=true
        g.truck.power=2;g.truck.speed=4.3
        rig.select(id===4?0:2)
      }
      if(id===6){
        point(114.8,-22,Math.PI*.5,.056,1,16.87,4);g.beacon=true
      }
      if(id===7){
        g.town.plots=7;g.town.sites=938;g.souvenirs=1023
        point(10.81,14.742,.036,.011,0,18.45,5)
        g.stove=g.pit=190
      }
      if(id===8){
        point(10.24,10.27,-1.42,.296,1,18.72,5)
        g.showtime=49.74;g.town.festival=true
      }
      events()
    }
    window.frameAt=(index,j,frame,output)=>{
      const [duration,place,action,id]=shots[index]
      now=frame/fps
      const t=j/fps,u=j/duration
      let cmd
      if(county)cmd=window.countyFrame(id,j,t,u,ease)
      else if(hexi)cmd=window.hexiFrame(id,j,t,u,ease)
      else if(winter)cmd=window.winterFrame(id,j,t,u,ease)
      else{
        if(j===0)set(id)
        cmd={turn:0,gas:0,use:false}
        if(id===0){
          g.pitch=-.128-.446*ease((t-.064)*2.31)-.096*ease((t-2.55)*1.39)+.356*ease((t-3.27)*1.18)
          g.yaw=.09+.687*ease((t-2.97)*.784)
          cmd.gas=t>1.14&&t<2.72?.92:0;cmd.use=t>.42&&t<.61||t>1.155&&t<2.63
        }
        if(id===1){
          cmd.use=t>.16&&t<2.53&&!g.trees[g.chopId]?.down
          cmd.heavy=t>.579&&t<1.37
          cmd.gas=t>1.95&&t<2.55?-.73:0
          g.pitch=-.138-.126*ease(t*3.65)+.284*ease((t-1.87)*1.97)-.221*ease((t-2.56)*1.69)
        }
        if(id===9){g.pitch=-.127+ease(u)*.19;g.yaw=.053+.301*ease(u)}
        if(id===10){
          cmd.use=t>.31&&t<2.923;cmd.gas=t>.32&&t<3.04?.934:0
          g.pitch=.029-.371*ease(t*2.44)+.357*ease((t-2.85)*1.82)
          g.yaw=1.28+.23*ease((t-1.119)*1.3)+.435*ease((t-3.08)*1.97)
        }
        if(id===11){
          cmd.gas=t>.06&&t<1.37?.676:0
          g.pitch=.063+.422*ease(u)
          g.yaw=.121-.311*ease(u)
        }
        if(id===2){
          if(j===11)g.use()
          g.pitch=-.223-.147*ease(u*2)
          g.yaw=.041+.176*ease(u)
        }
        if(id===3){
          const f=g.fishing
          cmd.use=f.phase==='strike'||f.phase==='reel'&&f.strain<.741
        }
        if(id===6){
          cmd.gas=.908
          g.pitch=.011+.218*ease(u)
        }
        if(id===7){g.yaw=.033+.375*ease(u);g.pitch=-.09+.063*ease(u)}
        if(id===8){g.yaw=-1.42-.287*ease(u);g.pitch=.236+.186*ease(u)}
      }
      const dt=(county&&g.slowTime?.25:1)/fps
      g.tick(dt,cmd);events()
      if(!output)return
      draw(dt,!j)
      ctx.drawImage(r.domElement,0,0,width,height)
      if(county?![0,8,9,14,15,16].includes(id):hexi&&![0,8,9].includes(id)){
        // The exact centre of the game's unwarped projection.
        ctx.save()
        ctx.translate(width*.5,height*.5)
        ctx.lineWidth=1.8;ctx.shadowColor='#142634';ctx.shadowBlur=2
        ctx.strokeStyle=g.contact>0?'#ffd175':'#ffffffe5'
        if(g.contact>0)ctx.rotate(Math.PI/4)
        for(let i=0;i<4;i++){
          ctx.beginPath();ctx.moveTo(0,-7);ctx.lineTo(0,-12);ctx.stroke();ctx.rotate(Math.PI/2)
        }
        ctx.fillStyle='white';ctx.fillRect(-1,-1,2,2);ctx.restore()
      }
      const dark=ctx.createLinearGradient(0,height*.59,0,height)
      dark.addColorStop(0,'#07152500');dark.addColorStop(1,'#031123ea')
      ctx.fillStyle=dark;ctx.fillRect(0,0,width,height)
      if(id===9&&!winter){
        const map=document.getElementById('overview')
        const left=width-623,top=35
        ctx.save()
        ctx.fillStyle='#102533';ctx.beginPath();ctx.roundRect(left-8,top-8,595,666,15);ctx.fill()
        ctx.beginPath();ctx.roundRect(left,top,579,650,9);ctx.clip()
        ctx.drawImage(map,left,top,579,650);ctx.restore()
      }
      ctx.save()
      ctx.shadowColor='#07121e66';ctx.shadowBlur=6
      ctx.fillStyle='#ffd28a';ctx.font='650 19px system-ui'
      ctx.fillText('辽 宁    /    '+place,51,height-98)
      ctx.fillStyle='#fbf7ee';ctx.font='730 35px system-ui'
      ctx.fillText(action,50,height-47)
      ctx.font='600 16px system-ui';ctx.textAlign='right'
      ctx.fillStyle='#fcfbf9d9';if(id!==9||winter)ctx.fillText(county?'东北人家    /    辽宁全境':hexi?'东北人家    /    河西老宅':winter?'东北人家    /    雪后的一天':'东北人家    /    实机导览',width-50,height-47)
      ctx.restore()
      if(county&&(id===17||id===19)&&g.aunt.caption){
        ctx.save()
        ctx.font='620 23px system-ui'
        ctx.textAlign='center'
        const words='桂枝姐　'+g.aunt.caption,w=ctx.measureText(words).width+40
        ctx.fillStyle='#0b1525c8'
        ctx.beginPath();ctx.roundRect((width-w)/2,height-203,w,46,9);ctx.fill()
        ctx.fillStyle='#fff6df';ctx.fillText(words,width/2,height-172)
        ctx.restore()
      }
      const shade=Math.max(index>0?0:1-ease(j/10),index===shots.length-1?1-ease((duration-j-1)/15):0)
      if(shade){ctx.fillStyle='rgba(2,13,21,'+shade+')';ctx.fillRect(0,0,width,height)}
      return cv.toDataURL('image/jpeg',.949).slice(23)
    }
  },{rate,frames,width,height,fps,shots,winter,hexi,county})
  await p.keyboard.press('l')
  await p.keyboard.press('l')
  if(!review)output=ffmpeg('-f','image2pipe','-framerate',String(fps),'-vcodec','mjpeg','-i','pipe:0','-pix_fmt','yuv420p','-c:v','libx264','-preset','veryfast','-crf','17','-an',dir+'picture.mp4')
  let frame=0
  for(const [id,[length,name]] of shots.entries()){
    const still=shots[id][4]??Math.floor(length*(id===2?.78:id===1?.35:.6))
    for(let j=0;j<length;j++,frame++){
      const take=!review||j===still||j===0||winter&&j%5===0
      const raw=await p.evaluate(a=>window.frameAt(...a),[id,j,frame,take])
      if(!take)continue
      const bytes=Buffer.from(raw,'base64')
      if(j===still)await writeFile(dir+id+'.jpg',bytes)
      if(review&&winter)await writeFile(dir+id+'-'+j+'.jpg',bytes)
      if(!review&&!output.stdin.write(bytes))await once(output.stdin,'drain')
    }
    const state=await p.evaluate(()=>{const g=game.g;return [g.wood,!!g.camp,g.catch.count,Math.round(g.truck.distance),g.fishing?.phase,g.fishing?.t]})
    console.log(name,frame,JSON.stringify(state))
  }
  assert.deepEqual(errors,[])
  if(!review){
    output.stdin.end()
    assert.equal((await once(output,'close'))[0],0)
    const audio=Buffer.from(await p.evaluate(()=>window.mix()),'base64')
    assert.equal(audio.length,Math.ceil(frames*rate/fps)*8)
    await writeFile(dir+'sound.f32',audio)
    const fade='afade=t=in:st=0:d=0.23,afade=t=out:st='+(frames/fps-.48).toFixed(3)+':d=0.48'
    execFileSync('ffmpeg',['-v','error','-y','-i',dir+'picture.mp4','-f','f32le','-ar',String(rate),'-ac','2','-i',dir+'sound.f32','-c:v','copy','-af','highpass=f=32,volume=1.61,aresample=96000,alimiter=limit=0.713:attack=4:release=66:level=0:latency=1,aresample=48000,'+fade,'-c:a','aac','-b:a','192k','-movflags','+faststart',dir+'final.mp4'])
    await rename(dir+'final.mp4',county?'东北人家-辽宁全境.mp4':hexi?'东北人家-河西老宅.mp4':winter?'东北人家-雪后的一天.mp4':'辽宁乡村-实机导览.mp4')
  }
}finally{
  if(output&&!output.stdin.writableEnded)output.stdin.end()
  await browser.close()
}

import {springRadio,radioBank} from './newyear/radio.js'
import {fieldSound,readFieldTape} from './field-sound.js'
import words from './assets/foley/guizhi.mp3'
import tools from './assets/foley/breaker.mp3'
import {yardBank,yardSound} from './yard-sound.js'
import {reflections} from './reflections.js'
import {impactMix} from './county/mix.js'
import {engineSound} from '../snow/audio.js'
import {random,clamp} from '../snow/ice.js'

import demolition from './assets/foley/impact.pcm'
import effects from './assets/foley/index.json'
import packed from './assets/winter.pcm'
import record from './assets/radio.mp3'
import {findCount} from './keepsakes.js'
import bank from './assets/foley.json'

const awards=new Set(['find','halfPass','sweep','orderDone','tea','build'])
export function soundscape(settings={}){
  let holiday,field,fieldTape,firstReply,firstYard
  const motor=engineSound(),rng=random(143)
  let ctx,master,buffer,wind,crackle,steam,driving=false
  let crack=0,chirp=6,enabled=true,tape,hearth,yard
  let sliding,runner,impacts,room
  const played=new Map()
  let tune,loading=false,unavailable=false,playing=false
  function radio(g,cfg){
    const on=!!(cfg.radio&&cfg.audio&&findCount(g)>=6)
    if(on&&!tune&&!loading&&!unavailable){
      loading=true
      ctx.decodeAudioData(record.slice().buffer).then(audio=>{
        const src=ctx.createBufferSource(),vol=ctx.createGain()
        src.loop=true;src.buffer=audio;vol.gain.value=0
        src.connect(vol).connect(master);src.start()
        tune=vol.gain
      }).catch(()=>{unavailable=true;g.tip('当前浏览器无法播放收音机')})
      .finally(()=>{loading=false})
    }
    if(!tune||playing===on)return
    playing=on
    tune.setTargetAtTime(on?.224:0,ctx.currentTime,on?.26:.12)
  }
  const recent=new Map()
  function sample(id,level,rate=1,delay=0,pan=0,loop=false){
    if(!ctx||!tape)return
    const cells=bank.clips[id]
    let j=Math.floor(rng()*cells.length)
    if(cells.length>1&&recent.get(id)===j)j=(j+1)%cells.length
    recent.set(id,j)
    const [start,n]=cells[j],a=ctx.createBufferSource(),gain=ctx.createGain()
    a.buffer=tape;a.playbackRate.value=rate;gain.gain.value=level
    a.connect(gain)
    if(!loop&&id!=='flame')gain.connect(room.feed)
    if(pan&&ctx.createStereoPanner){
      const side=ctx.createStereoPanner()
      side.pan.value=pan;gain.connect(side).connect(master)
    }else gain.connect(master)
    const t=ctx.currentTime+delay
    if(loop){
      a.loop=true;a.loopStart=start/bank.hz;a.loopEnd=(start+n)/bank.hz
      a.start(t,a.loopStart)
    }else a.start(t,start/bank.hz,n/bank.hz)
    return gain.gain
  }
  function collapse(g,e,id,volume,pitch,interval=.161){
    const [start,n]=effects.clips[id]
    const v=g.viewer,x=e.x-v.x,z=e.z-v.z
    const dist=Math.hypot(x,z,e.y-(g.driving?g.snow.height(v.x,v.z,0)+2.1:g.eye))
    if(dist>56||ctx.currentTime<(played.get(id)??-1)+interval)return
    played.set(id,ctx.currentTime)
    const src=ctx.createBufferSource(),gain=ctx.createGain(),lp=ctx.createBiquadFilter()
    src.buffer=impacts;src.playbackRate.value=pitch*(g.slowTime?.727:1)
    const clear=room.direct(g,e)
    gain.gain.value=volume*clear/(1+.088*Math.max(0,dist-2)+.0018*dist*dist)
    lp.type='lowpass';lp.frequency.value=clamp(16200*clear*clear/(1+.107*dist),950,12000)
    src.connect(lp).connect(gain);gain.connect(room.feed)
    if(ctx.createStereoPanner){
      const p=ctx.createStereoPanner()
      p.pan.value=clamp((x*v.cos+z*v.sin)/Math.max(dist,2.7),-.87,.87)
      gain.connect(p).connect(master)
    }else gain.connect(master)
    src.start(ctx.currentTime+dist/343,start/effects.hz,n/effects.hz)
  }
  function noise(freq,q=.6){
    const a=ctx.createBufferSource(),f=ctx.createBiquadFilter(),b=ctx.createGain()
    a.buffer=buffer;f.type='bandpass';f.frequency.value=freq;f.Q.value=q
    a.connect(f).connect(b).connect(master)
    return {a,b:b.gain,f:f.frequency}
  }
  function bed(freq,q){
    const n=noise(freq,q)
    n.b.value=0;n.a.loop=true;n.a.start(0,rng()*2)
    return n
  }
  // Expanding the PCM and filling the wind bed used to take place on
  // the first input event. These buffers don't start any audio sources.
  function loadFoley(audio){
    const raw=new DataView(packed.buffer,packed.byteOffset,packed.byteLength)
    tape=audio.createBuffer(1,raw.byteLength/2,bank.hz)
    const pcm=tape.getChannelData(0)
    for(let i=0;i<pcm.length;i++)pcm[i]=raw.getInt16(i*2,true)/32768
    const shots=new DataView(demolition.buffer,demolition.byteOffset,demolition.byteLength)
    impacts=audio.createBuffer(2,shots.byteLength/4,effects.hz)
    for(let ch=0;ch<2;ch++){
      const channel=impacts.getChannelData(ch)
      for(let n=0;n<channel.length;n++)channel[n]=shots.getInt16(n*4+ch*2,true)/32768
    }
    buffer=audio.createBuffer(1,audio.sampleRate*4,audio.sampleRate)
    const data=buffer.getChannelData(0)
    for(let i=0;i<data.length;i++)data[i]=rng()*2-1
  }
  let prepared
  function prepare(welcome=false,kitchen=false){
    if(ctx||prepared||!settings.audio||!window.AudioContext)return
    try{
      prepared=new AudioContext()
      if(prepared.state==='running')prepared.suspend().catch(()=>{})
      loadFoley(prepared)
      fieldTape=readFieldTape(prepared)
      if(welcome)firstReply=radioBank(prepared,true)
      if(kitchen)firstYard=yardBank(prepared,words,tools)
      motor.prepare(prepared)
    }catch{/* A browser that requires a gesture can allocate the context later. */}
  }
  function arm(){
    if(!window.AudioContext||!enabled)return
    if(ctx){if(ctx.state==='suspended')ctx.resume().catch(()=>{});if(driving)motor.arm(ctx);return}
    ctx=prepared||new AudioContext()
    if(prepared){prepared=null;ctx.resume().catch(()=>{})}
    master=ctx.createGain();master.gain.value=.4
    const limiter=ctx.createDynamicsCompressor()
    limiter.threshold.value=-14;limiter.knee.value=7;limiter.ratio.value=4
    master.connect(limiter).connect(ctx.destination)
    room=reflections(ctx,master)
    field=fieldSound(ctx,master,room,fieldTape||readFieldTape(ctx))
    yard=yardSound(ctx,master,room,words,tools,firstYard)
    holiday=springRadio(ctx,master,firstReply)
    if(!buffer)loadFoley(ctx)
    hearth=sample('flame',0,1,0,0,true)
    sliding=bed(1698,.928);runner=bed(180,2.45)
    wind=bed(285,1.55);crackle=bed(820,.55);steam=bed(3400,.53)
    if(driving)motor.arm(ctx)
  }
  function play(n,start,end,vol,duration,delay=0,attack=.009){
    const t=ctx.currentTime+delay
    n.b.setValueAtTime(.0001,t)
    n.b.exponentialRampToValueAtTime(vol,t+attack)
    n.b.exponentialRampToValueAtTime(.0001,t+duration)
    n.f.setValueAtTime(start,t);n.f.exponentialRampToValueAtTime(end,t+duration)
    if(n.a.buffer)n.a.start(t,rng()*1.6);else n.a.start(t)
    n.a.stop(t+duration+.005)
  }
  const rustle=(f,...p)=>play(noise(f),f,...p)
  function ring(...p){
    const osc=ctx.createOscillator(),gain=ctx.createGain()
    osc.connect(gain).connect(master)
    play({a:osc,b:gain.gain,f:osc.frequency},...p)
  }
  function event(g,e){
    if(e.type==='vehicle'){
      driving=g.driving
      if(driving&&enabled&&ctx)motor.arm(ctx)
      else motor.silence()
    }
    if(!ctx||!enabled||settings.tones===false&&awards.has(e.type))return
    if(field.event(g,e))return
    const a=e.weight||1,k=.84+.27*rng()
    switch(e.type){
      case 'spring':holiday.event(g,e);break
      case 'auntQuiet':yard.silence();break
      case 'aunt':yard.say(g,e);break
      case 'chime':{
        const hz=[523.25,659.25,784,987.77,1046.5,880,784,1046.5][e.id]
        for(const [f,v,t] of [[1,.126,1.48],[1.003,.061,1.36],[2.002,.057,.921],[2.714,.048,.676],[4.153,.029,.325]]){
          ring(hz*f,hz*f*.999,v,t,0,.003)
        }
        rustle(1760,721,.31,.115)
        break
      }
      case 'find':
        for(const [n,hz] of [523,784,988,1175].entries()){
          ring(hz,hz*.999,.051,.823,.057*n+.132,.018)
          ring(hz*2.01,hz*2,.013,.314,.058*n+.133)
        }
        break
      case 'handleFind':sample('body',.095,1.372);rustle(924,1123,.16,.202);break
      case 'halfPass':
        ring(698,670,.022,.172);ring(1397,1346,.008,.114)
        break
      case 'sweep':
        for(const [j,hz] of (e.bonus?[523,659,784,1046,1318]:[587,880,1175]).entries()){
          ring(hz,hz*.997,.043,.394,.021+j*.072,.008)
          ring(hz*2.007,hz*1.998,.014,.18,.023+j*.072,.008)
        }
        break
      case 'step':
        if(!e.solid)sample('step',.34*a,.92*k,0,g.stepId%2?.119:-.119)
        else rustle(390,176,.39*a,.15*k)
        ring(94*k,46,.095*a,.116)
        break
      case 'swing':
        if(e.hammer){rustle(654,102,e.heavy?.5:.39,e.heavy?.361:.255,.053,e.heavy?.253:.177);break}
        if(e.heavy){rustle(857,141,.46,.304,.05,.202);break}
        rustle(e.axe?1070:630,162,e.axe?.31:.125,e.axe?.23:.17,e.axe?.041:0,e.axe?.156:.084);break
      case 'orderDone':
        for(const [i,f] of [440,554,659,880].entries()){
          ring(f,f*.996,.052,.58,.174+.088*i)
          ring(f*2.016,f*2,.014,.31,.185+.088*i)
        }
        break
      case 'split':
        if(e.kind==='ice'){
          sample('frost',e.final?.68:.58,k*1.11)
          if(e.final)sample('ice',.76,.993*k,.025)
          ring(1196,742,.043,.239,.004)
          ring(192,69,.19,.148,.012)
        }else if(e.kind==='crate'){
          sample('body',.44,k)
          if(e.final){
            sample('break',.64,k*1.329,.005,-.126)
            sample('clatter',.29,k*1.02,.138,.314)
          }else sample('axe',.29,k*1.28,.006)
        }else{
          sample('axe',.78,k*.94)
          sample('body',.6,.795*k,.014)
          if(e.final)sample('break',.41,k*1.46,.031)
        }
        if(e.heavy){ring(114,44,.234,.239);sample('body',.344,.62*k,.022)}
        if(e.final&&e.chain>1&&settings.tones!==false){
          const note=[349,392,440,523,587,698][(e.chain-2)%6]
          ring(note,note*.998,.032,.393,.088,.009)
          ring(note*2.018,note*2,.011,.212,.093,.009)
        }
        break
      case 'iceFall':
        sample('frost',.327,1.13*k,0,e.pan)
        sample('ice',.164,1.34*k,.033,e.pan)
        sample('step',.246,.76*k,.027,e.pan)
        break
      case 'landPiece':
        if(e.kind==='ice')sample('frost',.121,1.42*k,0,e.pan)
        else sample('body',.172,1.007*k,0,e.pan)
        break
      case 'pack':sample('step',.306,k*.908);rustle(934,366,.181,.15);break
      case 'landSnow':{
        const ear=g.viewer,x=e.x-ear.x,z=e.z-ear.z,d=Math.hypot(x,z)
        const pan=clamp((x*ear.cos+z*ear.sin)/(1.8+d),-.91,.91)
        const gain=(1+(e.weight||0)*.89)/(1+.091*d)
        sample('step',.253*gain,k*.786,0,pan)
        rustle(1078,431,.113*gain,.188)
        if(e.weight>.61)sample('fling',.223*gain,.83*k,.047,pan)
        break
      }
      case 'feed':sample('body',.29,k*.893);rustle(1642,876,.314,.415);break
      case 'pickup':sample('body',.106,1.57*k);rustle(1325,409,.07,.101);break
      case 'toss':rustle(1895,512,e.heavy?.252:.161,.207);break
      case 'shock':
        collapse(g,e,'boom',2.73,.755+.21*rng(),.078)
        collapse(g,e,'rubble',.93,.78+.21*rng(),.152)
        break
      case 'cave':{
        const mass=e.weight
        if(e.material==='ice')collapse(g,e,'ice',.811+mass*.53,k*1.13,.129)
        else if(e.panels>16||mass>.208){
          if(e.material==='wood')collapse(g,e,'timber',.77+.58*mass,k*(1.29-mass*.217),.286)
          if(e.material==='brick')collapse(g,e,'rubble',.72+.81*mass,k*(1.39-mass*.31),.272)
          if(e.panels>679)collapse(g,e,'boom',.42+.38*mass,k*1.18,.651)
        }
        if(e.shock||Math.hypot(e.x-g.viewer.x,e.z-g.viewer.z)>18)break
        if(e.material==='pane')sample('frost',.52,1.62*k,.011,e.pan)
        else if(e.material==='snow')sample('step',.516,1.16*k,.019,e.pan)
        else sample(e.material==='wood'?'break':'ice',.19+mass*.184,k*(1.17-.354*mass),.019,e.pan)
        if(e.panels>=20){
          ring(97,36,.101+.113*mass,.226+mass*.313,.067)
          sample('body',.23+.196*mass,.69*k,.245,e.pan)
          sample('break',.283+.291*mass,.75*k,.115,e.pan)
          rustle(1161,172,.52+.34*mass,.251+.152*mass,.152)
        }
        break
      }
      case 'fracture':
        if(e.material==='tin'||e.material==='metal'){yard.touch(g,e,k);break}
        if(e.material==='wood'){
          sample('break',.52,k*1.24,.012,e.pan)
          sample('axe',.38,k*.858,.002,e.pan)
        }else if(e.material==='china'||e.material==='pane'){
          sample('frost',.423,k*1.71,.009,e.pan)
          for(let i=0;i<6;i++){
            const freq=(e.material==='china'?1104:2200)+rng()*2898
            ring(freq,freq*.998,.033,.214,.018+i*.036,.002)
          }
        }else sample('ice',.428,.642*k,.015,e.pan)
        break
      case 'knock':{
        const vol=e.vol
        if(e.soft)sample('step',vol*.345,k*.878,0,e.pan)
        else if(e.material==='tin'||e.material==='metal'){
          ring(482*k,446*k,.11*vol,.36)
          ring(1521*k,1447*k,.052*vol,.289)
          sample('body',vol*.392,k*1.2,0,e.pan)
        }else if(e.material==='pane'||e.material==='ice'||e.material==='china'){
          sample('frost',vol*.473,k*1.59,0,e.pan)
          ring(2249*k,2164*k,.045*vol,.135)
        }else sample('body',vol*.665,k*.913,0,e.pan)
        break
      }
      case 'tapSurface':
        if(e.bore){
          sample('frost',e.final?.407:.498,k*(e.heavy?.864:1.12),0,e.pan)
          if(e.final)sample('ice',.516,.84*k,.117,e.pan)
          break
        }
        if(e.kind==='metal'||e.kind==='wood')yard.touch(g,e,k)
        if(e.drill){
          if(e.kind==='frost'||e.kind==='pond')sample('frost',.364,k*1.467)
          else if(e.kind==='snow'||e.kind==='powder')sample('bite',.254,k)
          else sample('body',e.heavy?.397:.274,e.kind==='stone'?.88*k:k*1.25)
          break
        }
        if(e.hammer&&['stone','metal','wood'].includes(e.kind)){
          const power=e.heavy?1:.68
          sample('body',power*.74,.675*k,.006,e.pan)
          ring(112*k,38,power*.212,.193)
          ring(773*k,707*k,power*(e.kind==='wood'?.018:.054),.187,.005)
          if(e.kind==='stone'){
            rustle(3821,680,.365,.17,.008)
            sample('body',.21,k*1.49,.087,e.pan)
          }
          break
        }
        if(e.kind==='water'){
          rustle(1522,774,.41,.378,.06)
          for(let j=0;j<9;j++){
            const hz=253+852*rng()
            ring(hz,hz*1.912,.036,.127,.078+j*.029,.004)
          }
        }else if(e.kind==='snow'||e.kind==='powder'){
          sample('bite',.61,.92*k);sample('fling',.28,1.38*k,.026)
          ring(97,49,.162,.16)
        }else if(e.kind==='frost'||e.kind==='pond'){
          sample('axe',.174,1.56*k)
          sample('frost',.64,k)
          ring(1730*k,1184*k,.064,.328);ring(362*k,57,.14,.15)
          rustle(4570,880,.298,.274,.015)
          for(let i=0;i<6;i++){const f=1438+rng()*2760;ring(f,f*.853,.019,.12,.054+i*.031)}
        }else if(e.kind==='metal'){
          rustle(7231,1806,.32,.072)
          for(const n of [1,2.78,4.42,5.96])ring(n*566*k,n*514*k,.084/Math.sqrt(n),.56/n)
          sample('body',.35,1.22*k)
        }else if(e.kind==='wood'){
          sample('body',.555,1.21*k)
          sample('axe',.37,1.124*k,.007)
          ring(203,121,.093,.126)
        }else{
          sample('body',.21,1.632*k)
          rustle(3342,700,.42,.138)
          ring(461,309,.091,.071)
        }
        break
      case 'chop':
        if(g.drill&&!e.final){yard.touch(g,e,k);break}
        sample('axe',.82,k*(1.025-.024*(e.count||1)),0,e.pan||0)
        sample('body',e.heavy?.637:.47,k*(e.heavy?.68:.8),.008,e.pan||0)
        if(e.heavy)ring(92*k,38,.246,.189,.014)
        ring(141*k,53,.232,.165)
        rustle(3570,812,.156,.24,.069)
        break
      case 'timber':
        sample('crack',.62,.92*k,.007)
        rustle(840,176,.39,1.28,0,.74)
        break
      case 'crash':
        sample('drop',.705,.94*k)
        rustle(143,109,.469,.682)
        ring(79,43,.128,.457)
        sample('step',.208,.817*k,.115,-.313)
        sample('step',.121,1.023*k,.228,.273)
        break
      case 'ignite':rustle(1888,117,.79,1.23,.016,.1);ring(118,54,.152,.53);break
      case 'door':rustle(882,150,.47,.26);ring(g.door?485:380,g.door?770:220,.041,.47,.023,.083);rustle(160,90,.64,.33,.28);break
      case 'water':
        rustle(2790,1279,.27,1.03,0,.154)
        for(let i=0;i<12;i++){const f=440+rng()*349;ring(f,f*1.6,.049,.086,i*.056)}
        break
      case 'reelClick':
        rustle(2370,620,.075,.026)
        ring(1241*k,768,.018+e.pull*.013,.026)
        ring(3774*k,2612,.008,.018,.011)
        break
      case 'pail':
        rustle(1320,643,.267,.19)
        ring(642,538,.043,.274,.031)
        ring(314,693,.047,.096,.059)
        break
      case 'cast':rustle(842,378,.24,.307);ring(623,1421,.053,.087,.064);break
      case 'bite':ring(1357,1048,.082,.286);ring(1665,1331,.061,.24,.116);break
      case 'hook':rustle(2215,732,.19,.33);break
      case 'snap':rustle(4110,184,.29,.174);break
      case 'caught':rustle(1967,606,.38,.686);ring(490,580,.062,.32,.117);ring(730,792,.042,.46,.27);break
      case 'sizzle':
        if(e.volume!=null){
          rustle(4937,2120,.537,.708);rustle(2817,1017,.314,.553,.069)
          break
        }
        sample('body',.24,k*.84)
        ring(377,354,.071,.318);ring(648,616,.036,.463,.039)
        rustle(2519,1680,.37,1.146,.049,.109)
        break
      case 'serve':
        // Ladle on enamel, then the movement of liquid as the bowl rises.
        for(const [hz,v] of [[859,.042],[1651,.018],[3786,.013]]){
          ring(hz,hz*.995,v,.283,.025,.002)
          ring(hz,hz*.995,v*.55,.222,.151,.002)
        }
        rustle(1137,430,.144,.515,.04,.081)
        rustle(437,224,.16,.523,1.341,.106)
        for(let i=0;i<5;i++){
          const f=rng()*271+281
          ring(f,f*1.395,.021,.063,1.395+i*.057)
        }
        break
      case 'pot':ring(761,750,.07,.34);ring(995,1008,.064,.49,.083);break
      case 'boiled':ring(1440,1830,.042,.87,0,.24);break
      case 'swap':rustle(690,320,.26,.21);rustle(3220,1614,.188,.123,.134);break
      case 'jump':rustle(544,870,.27,.34);break
      case 'burst':
        rustle(135,62,.68,1.36);ring(81,39,.103,.56);rustle(1962,857,.105,.76,.18)
        break
      case 'bark':
        for(const t of [0,.246]){
          rustle(496,401,.239,.19,t,.052)
          for(const multiple of [1,2,3,4,6]){
            ring(220*multiple,327*multiple,.055/multiple,.092,t,.044)
            ring(312*multiple,107*multiple,.061/multiple,.188,t+.054,.013)
          }
        }
        break
      case 'tea':case 'build':
        ;(e.type==='tea'?[490,653]:[329,493,659,822]).forEach((f,i)=>ring(f,f,.057,.84,.112*i,.024))
        break
    }
  }
  function tick(g,dt,cfg,inside){
    enabled=cfg.audio
    if(!ctx)return
    const v=cfg.audio?cfg.volume:0
    radio(g,cfg)
    yard.tick(g,v>0)
    field.tick(g,v>0)
    holiday?.tick(g,v>0)
    if(v>0)room.tick(g)
    if(g.driving!==driving)event(g,{type:'vehicle'})
    if(g.driving)motor.tick(g.truck,inside,v)
    const set=(p,value,t=.08)=>p.setTargetAtTime(value,ctx.currentTime,t)
    set(master.gain,v*.87,.038)
    const p=g.viewer
    const level=(x,z,r)=>clamp(1-Math.hypot(p.x-x,p.z-z)/r)
    const lit=id=>g[id]>0&&!g.county?.broken.has(id)
    const fire=Math.max(g.aunt?.warmth||0,g.hexi?.fire.warmth||0,lit('pit')&&!g.inHouse?level(16.83,9.66,8):0,lit('stove')&&g.inHouse?level(17.55,1.44,9):0,lit('camp')?level(64.21,53,9):0)
    const speed=g.sled?g.sled.v*.119:0
    const scraping=g.sled?Math.abs(g.sled.bank)*3.76+Number(g.sled.braking):0
    set(sliding.b,speed*(.073+.088*scraping));set(sliding.f,993+speed*993+Math.sin(18.407*g.time)*246)
    set(runner.b,speed*(.143+.196*scraping));set(runner.f,93+74*speed+Math.sin(18.407*g.time)*17)
    set(wind.b,(.074+.017*Math.cos(g.time*.61))*(g.inHouse?((g.door||g.physics?.doorMissing)?.483:.162):g.inGreenhouse?.365:1),.28)
    set(wind.f,217+48*Math.cos(g.time*.74))
    set(crackle.b,fire*.052)
    set(hearth,fire*.56,.149)
    const cooking=g.cooking&&g[g.cooking.id]>0&&(g.cooking.id==='stove')===g.inHouse?fire:0
    set(steam.b,g.cooking?.left<3?cooking*(g.cooking?.fish?.033:.064):0)
    if(cooking>.01&&g.cooking.fish){
      const boil=clamp(1-g.cooking.left/6.8)
      if(rng()<dt*(1.5+6.75*boil)){
        const f=147+rng()*212
        ring(f,f*1.937,fire*(.016+boil*.022),.076,0,.017)
        rustle(1561,1269,fire*.039,.113,.016)
      }
    }
    if(fire>.01&&(crack-=dt)<0){
      crack=.021+rng()**2*.33
      rustle(1157+rng()*4511,366,fire*(.015+rng()*.106),.039+rng()*.174)
    }
    if((chirp-=dt)<0&&!g.inHouse&&!g.driving){
      chirp=13+rng()*37
      for(let i=0;i<4;i++)ring(2964+rng()*377,2130+rng()*438,.008,.156,i*.124,.035)
    }
  }
  function silence(){holiday?.silence();yard?.silence();field?.silence();if(ctx)master.gain.setTargetAtTime(0,ctx.currentTime,.03);motor.silence()}
  const mix=impactMix()
  function batch(g,list){
    if(!ctx){for(const e of list)event(g,e);return}
    mix.apply(g,list,ctx.currentTime,event)
  }
  return {prepare,arm,event,batch,tick,silence}
}

// 村口的风 — original 6/8 miniature for plucked strings and a breathy flute.
// No samples, streaming or runtime sequencer. All notes are relative to D4.
import {spawnSync} from 'node:child_process'
import {random} from '../snow/ice.js'
const rate=32000,bar=2.16,measures=32,time=bar*measures,n=Math.round(rate*time)
const left=new Float32Array(n),right=new Float32Array(n),rnd=random(1015)
const sine=x=>Math.sin(Math.PI*2*x)
const gain=(x)=>Math.min(1,Math.max(0,x))
function voice(type,offset,step,beats,volume,pan){
  const fl=type==='flute',bass=type==='bass',echo=type==='chime'
  const d=beats*bar/6
  const seconds=fl?d+.34:bass?3.65:echo?3.48:2.95
  const pitch=293.6647679*2**(step/12)*(1+(rnd()-.5)*.0018)
  const offsetFrame=Math.round((offset+.028*rnd()+time)*rate)%n
  const L=volume*Math.sqrt(1-pan),R=volume*Math.sqrt(1+pan)
  const breath=4.63+.55*rnd(),phase=rnd(),tone=.19+.23*rnd()
  let theta=0,filtered=0
  for(let i=0;i<seconds*rate;i++){
    const t=i/rate
    let sound
    if(fl){
      const pitchBend=1-.022*Math.exp(-48*t)+.0032*gain((t-.09)*3)*sine(t*breath+phase)
      theta+=pitch*pitchBend/rate
      filtered+=.116*(rnd()-.5-filtered)
      const env=gain(t/.089)*Math.exp(-t*.21)*gain((d+.296-t)/.357)*(.89+.038*sine(t*breath+.137))
      sound=env*(sine(theta)+.244*sine(2*theta+.028)+.092*sine(3*theta+.031)+.059*sine(4*theta-.15)+filtered*.148)
    }else{
      const a=t*pitch
      const amp=gain(t/(bass?.029:.006))*gain((seconds-t)*6)
      const attack=type==='wire'?(.056*(rnd()-.5))*Math.exp(-162*t):0
      const k=bass?1.41:echo?1.56:2.27
      const plain=sine(a+.043*Math.exp(-k*12*t))+.251*sine(a*1.00167)
      const upper=echo?.44*sine(a*2.669)+.143*sine(a*4.174):
        tone*sine(a*2.00063+.022)+.211*sine(a*3.0031-.05)+.119*sine(a*4.012)
      sound=amp*(plain*Math.exp(-t*k)+upper*Math.exp(-t*k*2.1)+attack)
    }
    const j=(offsetFrame+i)%n
    left[j]+=L*sound;right[j]+=R*sound
  }
}
const chords=[
  [-12,-5,4,7,14,16],[-15,-8,0,4,7,12],[-19,-12,2,5,9,14],[-17,-10,2,7,9,14],
  [-12,-5,4,7,12,16],[-8,-1,4,7,12,16],[-19,-12,5,9,12,17],[-12,-5,4,7,9,12]
]
const phrase=[
  [[3,7,1.35],[5,9,.67]],[[0,12,2],[2,9,.7],[3,7,2.1]],[[1,5,1.22],[3,4,1.35],[5,2,.66]],[[0,2,3.98]],
  [[1,4,1.37],[3,7,1.07],[4,9,1.44]],[[0,11,2.18],[3,7,2.36]],[[0,5,1.28],[2,7,.69],[3,4,1.38],[5,2,.67]],[[0,0,3.6]],
  [[0,12,2.31],[3,14,1.62]],[[0,16,2.5],[3,12,1.23],[5,9,.67]],[[0,9,1.29],[2,7,.58],[3,5,1.94]],[[0,7,2.39],[4,4,1.26]],
  [[0,2,1.32],[2,4,.69],[3,7,2.26]],[[0,4,1.36],[2,2,.62],[3,-1,1.52]],[[0,0,2.22],[3,2,1.51]],[[0,0,3.75]]
]
for(let i=0;i<measures;i++){
  const chord=chords[i%8]
  const start=i*bar
  const line=phrase[i%16]
  const open=i<4||i>=28
  voice('bass',start,chord[0]-12,5,.188,-.033)
  if(i%4!==3)voice('bass',start+bar*.5,chord[1]-12,2,.073,-.053)
  const pattern=i%2?[1,2,3,4,2,3]:[1,3,2,4,3,2]
  for(const [j,degree] of pattern.entries()){
    if(j>3&&i%4===3||open&&[2,4].includes(j))continue
    voice('wire',start+j*bar/6,chord[degree],2,.075*(.97+rnd()*.191),j%2?-.363:.226)
  }
  for(const [j,step,len] of line){
    const at=start+j*bar/6
    if(!open)voice('flute',at,step,len,.138,.149)
    if(open||i>14&&i<24||i%3===2)voice('wire',at+.014,step+(open?12:0),len,open?.121:.061,-.186)
    if(j===0&&i%2===1)voice('chime',at+.069,step+12,2,.032,.443)
  }
  if(i%4===3&&i<29)for(const [j,d] of [2,3,4].entries())voice('wire',start+(4+j*.68)*bar/6,chord[d]+12,.6,.046,-.573+j*.22)
}
// Short cross-channel returns with progressively less treble.
const pcm=new Float32Array(n*2)
let peak=.001
for(const [side,w] of [left,right].entries()){
  for(let i=0;i<n;i++)pcm[2*i+side]=w[i]
  for(let j=0;j<13;j++){
    const at=Math.round((.027+j*.044+rnd()*.034)*rate)
    const mult=.112*Math.exp(-j*.18)
    let tap=0
    for(let i=0;i<n;i++){
      tap+=.21*(w[i]-tap)
      pcm[2*((i+at)%n)+(side+j+1)%2]+=tap*mult
    }
  }
}
for(const v of pcm)peak=Math.max(peak,Math.abs(v))
for(let i=0;i<pcm.length;i++)pcm[i]*=.79/peak
const run=spawnSync('ffmpeg',['-hide_banner','-v','error','-y','-f','f32le','-ar',String(rate),'-ac','2','-i','pipe:0','-map_metadata','-1','-metadata','title=村口的风','-codec:a','libmp3lame','-b:a','96k','dongbei/assets/radio.mp3'],{input:Buffer.from(pcm.buffer)})
if(run.status)throw Error(String(run.stderr))
console.log('Composed and mixed',time.toFixed(2),'seconds')

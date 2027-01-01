// Adapt only the drawing resolution. The simulation remains fixed at 120 Hz.
export class Picture {
  constructor(app){
    this.app=app
    this.change=0;this.width=0;this.height=0;this.tier=-1;this.samples=0
    this.reset()
  }
  reset(){
    this.mean=0;this.missed=0;this.measured=0;this.spare=0;this.frames=0;this.stamp=performance.now()+650
  }
  range(tier){
    const limit=this.app.backend==='WebGL 2'?[1152,1440,1808][tier]:[1248,1808,2056][tier]
    const px=Math.min(devicePixelRatio||1,2)
    const ratio=innerWidth/Math.max(1,innerHeight)
    const max=Math.min(Math.max(512,innerWidth*px),limit,limit*Math.min(1,ratio*1.24),Math.sqrt(limit*limit*.633*ratio))
    const floor=Math.min(max,[736,896,1024][tier]*Math.min(1,Math.sqrt(ratio*.64)))
    return [Math.max(320,floor),Math.max(320,max)]
  }
  async configure(reset=false){
    const app=this.app,p=app.pref,game=app.game,r=app.renderer
    if(!r||!game)return
    const seq=++this.change,tier=p.tier,samples=(app.backend==='WebGL 2'||tier===0)?1:4
    if(samples!==this.samples)await r.quality(samples)
    if(seq!==this.change)return
    const [min,max]=this.range(tier)
    const changed=this.tier!==tier
    if(changed||reset||!p.adapt)this.budget=p.adapt?Math.min(max,[1024,1280,1504][tier]):max
    this.budget=Math.max(min,Math.min(max,this.budget))
    const w=Math.round(this.budget/8)*8,h=Math.min(4096,Math.max(128,Math.round(w*innerHeight/Math.max(1,innerWidth)/4)*4))
    const resize=changed||w!==this.width||h!==this.height||samples!==this.samples
    this.tier=tier;this.samples=samples;this.width=w;this.height=h
    if(resize){
      app.canvas.width=w;app.canvas.height=h
      this.reset()
    }
    const mapTier=app.backend==='WebGL 2'?Math.max(0,tier-1):tier
    game.options(w,h,mapTier,samples,p.calm,p.hidden||app.view==='photo',p.assist)
    if(resize)r.resize(game,w,h,tier,samples)
    app.dirty=true
  }
  measure(ms){
    this.last=ms
    if(!this.app.playing||!this.app.pref.adapt||!Number.isFinite(ms))return
    const now=performance.now()
    if(now<this.stamp)return
    this.mean+=Math.min(75,ms)
    ++this.measured
    if(now-this.stamp<1750||this.measured<14)return
    const average=this.mean/this.measured
    const stalls=this.missed/Math.max(1,this.frames)
    this.sample=average
    const goal=[15.9,18.8,24.5][this.tier],prev=this.budget
    const [min,max]=this.range(this.tier)
    if(average>goal*1.19||stalls>.21){
      this.budget=Math.max(min,prev*(average>goal*1.6?.8:.902))
      this.spare=0
    }else if(average<goal*.75&&stalls<.036){
      if(++this.spare>1){this.budget=Math.min(max,prev*1.09);this.spare=0}
    }else this.spare=0
    this.mean=this.measured=this.frames=this.missed=0;this.stamp=now
    if(Math.abs(this.budget-prev)>28)this.app.configure()
  }
}

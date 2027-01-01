// Measure the presentation clock, not dt after the physics cap or
// slow-motion multiplier. A 100 ms frame must read as 100 ms here.
export function frameHistory(){
  const bars=new Float32Array(96),times=new Float64Array(1024)
  let n=0,cursor=0
  function reset(){n=0;cursor=0}
  function record(t){
    times[cursor]=t;cursor=(cursor+1)%times.length
    if(n<times.length)n++
  }
  function read(){
    bars.fill(0)
    if(n<2)return {fps:0,peak:0,bars}
    const now=times[(cursor-1+times.length)%times.length]
    let start=now,samples=0,peak=0,left=now
    for(let i=2;i<=n&&now-left<3000;i++){
      const at=times[(cursor-i+times.length)%times.length],ms=left-at
      if(now-left<1000){start=at;samples++}
      peak=Math.max(peak,ms)
      const col=bars.length-1-Math.floor((now-left)*bars.length/3000)
      bars[col]=Math.max(bars[col],ms)
      left=at
    }
    return {fps:1000*samples/Math.max(1,now-start),peak,bars}
  }
  return {record,read,reset}
}

export function frameMeter(node){
  let last=-Infinity,ctx
  const history=frameHistory()
  const fps=node.querySelector('b'),peak=node.querySelector('span')
  function reset(){
    history.reset()
    last=-Infinity
    if(!node.hidden)node.hidden=true
  }
  function tick(now){
    history.record(now)
    if(now-last<230)return
    last=now
    const h=history.read()
    if(!h.fps)return
    node.hidden=false
    fps.textContent=Math.round(h.fps)+' FPS'
    peak.textContent='3 秒峰值 '+h.peak.toFixed(1)+' ms'
    ctx??=node.querySelector('canvas').getContext('2d')
    if(!ctx)return
    const {width:w,height:t}=ctx.canvas
    ctx.clearRect(0,0,w,t)
    const scale=t/67
    ctx.fillStyle='#ffffff33'
    ctx.fillRect(0,t-33.334*scale,w,1)
    for(let i=0;i<h.bars.length;i++){
      const v=h.bars[i]
      if(!v)continue
      ctx.fillStyle=v>33.34?'#ff9667':v>22?'#fada88':'#92e0cc'
      ctx.fillRect(i*3,t,2,-Math.min(t,Math.ceil(v*scale)))
    }
  }
  return {tick,reset}
}

// A single traversal or shader upload can take a long time. Only sustained
// pressure during a collapse should affect the view. Keep the scene physics,
// tool model and controls at full fidelity at both levels.
export function debrisBudget(){
  let level=0,pressure=0,clear=0
  function sample(dt,busy,automatic=true,hz=52){
    if(!automatic){level=pressure=clear=0;return 0}
    // On a 60 Hz display, a GPU under sustained load may alternate
    // 16.7 and 33.3 ms. Count missed time even when the next frame is
    // short, so a single recovered frame does not cancel a missed one.
    // Integrate the time missed against a 52 fps target. 20 ms can be a
    // steady 50 fps even when no single frame crosses a 21 ms threshold.
    // Cap the contribution of stalls unrelated to rendering (e.g. a save).
    pressure=busy?Math.max(0,pressure+Math.min(.015,dt-1/hz)):0
    if(busy&&pressure>0){
      clear=0
      if(level===2)pressure=0
      else if(pressure>=(level?.117:.044)){
        level++
        pressure=0
      }
    }else{
      clear+=dt
      if(level&&clear>=(busy?3.1:.62)){
        level=busy?level-1:0
        pressure=clear=0
      }
    }
    return level
  }
  return {sample,get level(){return level}}
}

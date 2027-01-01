import * as T from 'three'
import {vec} from './mesh.js'
import {hash,cx,cy,cz} from './mountain.js'
import {ores} from './terrain.js'
export function effects(scene,m){
  const capacity=384,particles=[],matrix=new T.Object3D()
  const chips=new T.InstancedMesh(new T.IcosahedronGeometry(1),new T.MeshLambertMaterial(),capacity)
  chips.count=0
  chips.frustumCulled=false
  scene.add(chips)
  const verts=[]
  for(let i=0;i<8;i++){
    const a=i*Math.PI/4,b=(i+1)*Math.PI/4,r=i%2?.22:1,s=i%2?1:.22
    verts.push(0,0,0,Math.cos(a)*r,Math.sin(a)*r*1.28,0,Math.cos(b)*s,Math.sin(b)*s*1.28,0)
  }
  const star=new T.BufferGeometry()
  star.setAttribute('position',new T.Float32BufferAttribute(verts,3))
  const sparks=new T.InstancedMesh(star,new T.MeshBasicMaterial({color:0xfffee4,side:T.DoubleSide,depthWrite:false}),256)
  sparks.frustumCulled=false
  scene.add(sparks)
  const beam=new T.Mesh(new T.CylinderGeometry(.078,.15,1,8),new T.MeshBasicMaterial({color:0xa4fbff,transparent:true,depthWrite:false}))
  const plasma=new T.Mesh(new T.IcosahedronGeometry(1,1),new T.MeshBasicMaterial({color:0x9efff9,transparent:true,depthWrite:false}))
  beam.visible=plasma.visible=false
  scene.add(beam,plasma)
  let zap=0
  function hit(camera,point,result,tool){
    const rand=Math.random
    const count=10+Math.min(109,Math.ceil(Math.sqrt(result.removed.length)*5))
    for(let j=0;j<count;j++){
      const cell=result.removed[j<8?0:Math.floor(rand()*result.removed.length)]
      const pos=j<8?point.clone():vec(cx(cell),cy(cell),cz(cell))
      const size=(.04+rand()*.127)*(1+.14*tool)
      const velocity=vec((rand()-.5)*6,rand()*3+2,(rand()-.5)*6).multiplyScalar(1+tool*.22)
      const c=m.initial[cell]
      const shade=c===1?[0xb76b38,0xd8894d,0x86503b,0xf3bf82,0x6a524c][j%5]:ores[c][j%3]
      particles.push({pos,velocity,size,shade:new T.Color(shade),life:.37+rand()*.45,spin:rand()*18})
    }
    if(particles.length>capacity)particles.splice(0,particles.length-capacity)
    if(tool===4){
      zap=.18
      const p=vec(.5,-.33,-1).applyQuaternion(camera.quaternion).add(camera.position)
      beam.position.copy(p).lerp(point,.5)
      beam.scale.y=p.distanceTo(point)
      beam.quaternion.setFromUnitVectors(vec(0,1,0),point.clone().sub(p).normalize())
      plasma.position.copy(point)
    }
  }
  function draw(dt,time,camera,glints){
    let n=0
    for(let i=particles.length-1;i>=0;i--){
      const p=particles[i]
      p.life-=dt
      if(p.life<=0){particles.splice(i,1);continue}
      p.velocity.y-=16*dt
      p.pos.addScaledVector(p.velocity,dt)
      if(p.pos.y<.04){p.pos.y=.04;p.velocity.y*=-.35}
      matrix.position.copy(p.pos)
      matrix.rotation.set(p.spin*p.life,p.spin,p.spin*p.life)
      matrix.scale.setScalar(p.size*Math.min(p.life*4,1))
      matrix.updateMatrix()
      chips.setColorAt(n,p.shade)
      chips.setMatrixAt(n++,matrix.matrix)
    }
    chips.count=n
    if(n){chips.instanceMatrix.needsUpdate=true;chips.instanceColor.needsUpdate=true}
    let t=0
    for(let i=0;i<glints.length&&t<256;i++){
      const peak=Math.sin(time*2.16+hash(i)*51)
      if(peak<.86)continue
      matrix.position.copy(glints[i])
      matrix.quaternion.copy(camera.quaternion)
      matrix.rotateZ(time*1.13+i)
      matrix.scale.setScalar((peak-.86)*1.46)
      matrix.updateMatrix()
      sparks.setMatrixAt(t++,matrix.matrix)
    }
    sparks.count=t
    sparks.instanceMatrix.needsUpdate=true
    beam.visible=plasma.visible=zap>0
    if(zap>0){
      const a=zap/.18
      beam.material.opacity=plasma.material.opacity=a*.82
      plasma.scale.setScalar((1-a)*3.92+.1)
      zap-=dt
    }
  }
  return {hit,draw,clear(){particles.length=0;zap=0}}
}
export function audio(state){
  let ctx,buffer,out,previous=0,combo=0
  function unlock(){
    if(!state.sound)return
    try{
      if(!ctx){
        ctx=new AudioContext()
        out=ctx.createGain()
        out.gain.value=.31
        out.connect(ctx.destination)
        buffer=ctx.createBuffer(1,ctx.sampleRate*.46,ctx.sampleRate)
        const noise=buffer.getChannelData(0)
        for(let j=0;j<noise.length;j++)noise[j]=Math.random()*2-1
      }
      if(ctx.state==='suspended')ctx.resume().catch(()=>{})
    }catch{ctx=null}
  }
  function tone(type,hz,to,duration,strength,delay=0){
    if(!ctx||!state.sound)return
    const n=ctx.currentTime+delay
    const gain=ctx.createGain()
    const src=type==='noise'?ctx.createBufferSource():ctx.createOscillator()
    if(type==='noise'){
      src.buffer=buffer
      const filter=ctx.createBiquadFilter()
      filter.type='lowpass';filter.frequency.setValueAtTime(hz,n)
      filter.frequency.exponentialRampToValueAtTime(to,n+duration)
      src.connect(filter).connect(gain)
    }else{
      src.type=type
      src.frequency.setValueAtTime(hz,n)
      src.frequency.exponentialRampToValueAtTime(to,n+duration)
      src.connect(gain)
    }
    gain.gain.setValueAtTime(.0001,n)
    gain.gain.linearRampToValueAtTime(strength,n+.006)
    gain.gain.exponentialRampToValueAtTime(.0001,n+duration)
    gain.connect(out)
    src.start(n);src.stop(n+duration)
  }
  function strike(result,i){
    if(!ctx||!state.sound)return
    const rare=result.rare>1
    const t=ctx.currentTime
    combo=t-previous<.52?(combo+1)%5:0;previous=t
    tone('noise',3500+Math.random()*1400,240,.175,.64)
    tone('triangle',145+Math.random()*36,47,.174,.61)
    tone('sine',[659,784,880,988,1175][combo],rare?1570:1190,.102,.12,.028)
    if(i===4)tone('sawtooth',743,54,.31,.16)
    if(rare){
      tone('sine',988,988,.25,.28,.038)
      tone('sine',1480,1480,.25,.23,.099)
    }
    if(result.collapse>7||i===4){
      tone('noise',680,120,.43,.93,.043)
      tone('sine',91,25,.416,.76,.031)
    }
  }
  function fanfare(win=false){
    unlock()
    const notes=win?[392,494,587,784,988,1175,1568]:[659,880,1318]
    notes.forEach((hz,i)=>tone('sine',hz,hz,win?.56:.25,.37,(win?.12:.074)*i))
  }
  return {unlock,strike,fanfare,click(){unlock();tone('sine',630,950,.1,.25)},jump(){tone('triangle',150,340,.175,.26)},toggle(){if(out)out.gain.value=state.sound?.31:0}}
}

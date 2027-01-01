import * as T from 'three'
import {random} from '../../snow/ice.js'
export function kitchenSteam(scene){
  const rnd=random(1317)
  const c=document.createElement('canvas');c.width=c.height=96
  const ctx=c.getContext('2d')
  const f=ctx.createRadialGradient(48,48,0,48,48,46)
  f.addColorStop(0,'rgba(255,255,255,.56)');f.addColorStop(.39,'rgba(247,251,251,.39)');f.addColorStop(1,'rgba(255,251,246,0)')
  ctx.fillStyle=f;ctx.fillRect(0,0,96,96)
  const map=new T.CanvasTexture(c)
  const group=new T.Group()
  group.visible=false;scene.add(group)
  const steam=Array.from({length:18},(_,i)=>{
    const p=new T.Sprite(new T.SpriteMaterial({map,depthWrite:false,transparent:true,color:0xfdf9ef}))
    group.add(p)
    return {p,x:(rnd()-.5)*.27,z:(rnd()-.5)*.27,t:rnd(),speed:.568+.319*rnd()}
  })
  return {root:group,tick(x,y,z,t,s=1){
    group.visible=s>0
    if(!s)return
    group.position.set(x,y,z)
    for(const {p,x,z,t:b,speed} of steam){
      const u=(t*speed+b)%1
      p.position.set(x+u*(Math.sin(t*2.6+b*12)*.076-.136),s*u*.683,z+u*.073*Math.sin(t*2.23+x))
      const k=(.176+u*.293)*s
      p.scale.set(k,k*(1.5+u*.35),k)
      p.material.opacity=.462*Math.sin(u*3.14)
    }
  }}
}

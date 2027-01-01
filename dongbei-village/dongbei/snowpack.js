import {random} from '../snow/ice.js'

// Rubbed snow is a surface trace, like a footprint. It must not alter the
// collision height, road credits or the depth that a blower can remove.
export function walked(f,k,x,z,yaw,foot,amount=1){
  if(!f.depth[k]||f.depth[k]<.054||f.tread[k]===255)return
  const worn=f.worn??=new Map()
  const old=worn.get(k)
  if(old&&intact(f,old)){
    old.count=Math.min(11,old.count+amount)
    return
  }
  if(worn.size>=1024)worn.delete(worn.keys().next().value)
  worn.set(k,{k,x,z,yaw,flip:foot,depth:f.depth[k],count:amount})
}
export function intact(f,a){
  return f.tread[a.k]!==255&&Math.abs(f.depth[a.k]-a.depth)<.018
}

// The first delivery crews crossed the square before the player arrived.
// Use the same lanes as the walkers and preserve the untouched patches
// between queues. Never stamp over a blown path when reloading a save.
export function openingTracks(f,lane){
  if(f.openMarket)return
  f.openMarket=true
  const rnd=random(73111+(f.day||0))
  const walk=(a,b,passes=3)=>{
    const dx=b[0]-a[0],dz=b[1]-a[1],d=Math.hypot(dx,dz)
    if(d<.1)return
    for(let n=0;n<passes;n++){
      const spacing=.447+rnd()*.139,offset=(rnd()-.5)*1.08
      let flip=n%2?1:-1
      for(let s=rnd()*.489;s<d;s+=spacing*(.93+.145*rnd())){
        const lateral=offset+flip*.106+.114*Math.sin(1.64*s+n)+.08*(rnd()-.5)
        const x=a[0]+(s*dx+lateral*dz)/d,z=a[1]+(s*dz-lateral*dx)/d
        const k=f.index(x,z)
        // Consume a full step even on bare ground. A single cleared patch
        // must not shift all subsequent prints after reloading.
        const yaw=Math.atan2(dx,-dz)+(n%2)*Math.PI+flip*.123+.31*(rnd()-.5)
        const amount=2+Math.floor(rnd()*6)
        if(Math.abs(f.initial[k]-f.depth[k])<.012&&!f.tread[k]&&!f.stream[k])
          walked(f,k,x,z,yaw,flip,amount)
        flip=-flip
      }
    }
  }
  for(let i=0;i<lane.length;i++)walk(lane[i],lane[(i+1)%lane.length])
  walk([18.05,-139.2],[18.87,-129.16],6)
  walk([21.52,-134.52],[25.51,-128.24],4)
  walk([13.58,-133.52],[9.17,-125.84],3)
}

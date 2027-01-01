import {TAU} from './road.js'
import {clamp} from './ice.js'
const amber='#ffb240',ice='#8ce2ff',base='#1a3245'
export function drawMap(canvas,g,full=false){
  const c=canvas.getContext('2d'),w=canvas.width,h=canvas.height,r=g.road
  const scale=full?Math.min(w/157,h/192):w/75
  const rot=full?0:-g.yaw
  const x=full?35:g.x,z=full?-48:g.z
  const color=(value)=>{c.strokeStyle=value;c.fillStyle=value}
  c.setTransform(1,0,0,1,0,0)
  c.clearRect(0,0,w,h)
  c.save();c.translate(w/2,h*(full?.5:.56));c.rotate(rot)
  c.scale(scale,scale);c.translate(-x,-z)
  c.fillStyle=base;c.fillRect(x-280,z-280,560,560)
  c.fillStyle='#18445e';c.fillRect(-205,-375,445,231)
  c.beginPath()
  for(let i=-240;i<=240;i+=10){
    c.moveTo(i,-260);c.lineTo(i,260);c.moveTo(-260,i);c.lineTo(260,i)
  }
  c.lineWidth=.19;c.strokeStyle='#c8e1ff11';c.stroke()
  c.lineCap='round';c.lineJoin='round'
  const path=new Path2D()
  for(let i=0;i<r.count;i+=4){const p=r.points[i];path.lineTo(p.x,p.z)}
  path.closePath()
  for(const [a,b] of [[29,'#213b4f9c'],[20,'#284659ba'],[9,'#11283e'],[7,'#55768d'],[6,'#344f65']]){
    c.lineWidth=a;c.strokeStyle=b;c.stroke(path)
  }
  for(const [u,v,s,d,yaw] of [[21,-43,16,7,.9],[10,-151,45,9,.03],[-17,-96,23,8,0],[63,-57,6,6,0],[100,-79,6,6,0],[13,15,6,6,0]]){
    c.save();c.translate(u,v);c.rotate(yaw);c.fillStyle='#6a889b8a';c.fillRect(-s/2,-d/2,s,d);c.restore()
  }
  c.lineWidth=full?2.9:1.7
  for(let i=0;i<r.bins;i++){
    const s=i*2+1,p=r.at(s-1),q=r.at(s+1)
    const ratio=g.snow.binClear[i]/(g.snow.binTotal[i]||1)
    c.strokeStyle=ratio>=.648?ice:r.sector(s)===g.sector?amber:'#b0c9db9c'
    c.beginPath();c.moveTo(p.x,p.z);c.lineTo(q.x,q.z);c.stroke()
  }
  for(let i=0;i<4;i++){
    const p=r.at(r.boundaries[i]+(r.boundaries[i+1]-r.boundaries[i])*.5)
    const done=g.snow.jobs.has(i)
    c.save();c.translate(p.x,p.z);c.rotate(-rot)
    if(full)c.scale(1.52,1.52)
    c.beginPath();c.arc(0,0,4.78,0,TAU);color(done?ice:g.sector===i?amber:'#95b0c9');c.fill()
    c.font='bold 6px Arial';c.textAlign='center';c.textBaseline='middle'
    c.fillStyle='#122331';c.fillText(done?'✓':i+1,0,.314);c.restore()
  }
  c.translate(g.x,g.z);c.rotate(g.yaw)
  const size=full?1.55:1
  c.scale(size,size)
  c.beginPath();c.moveTo(0,-5.3);c.lineTo(3.72,3.9);c.lineTo(0,2.36);c.lineTo(-3.72,3.9);c.closePath()
  c.lineWidth=1.2;c.strokeStyle='#142337';c.stroke();c.fillStyle='white';c.fill()
  c.restore()
  c.save();c.translate(w*.5,h*.5)
  const a=full?0:-g.yaw
  if(!full){
    c.strokeStyle='#e9faff4c';c.lineWidth=2
    c.beginPath();c.arc(0,0,w*.472,0,TAU);c.stroke()
    c.rotate(a)
    for(let i=0;i<48;i++){
      c.rotate(TAU/48);c.beginPath()
      c.moveTo(0,w*.472);c.lineTo(0,w*(i%3===2?.443:.457));c.stroke()
    }
    c.translate(0,-w*.392);c.rotate(-a)
  }else c.translate(-w*.43,-h*.38)
  c.font='bold '+(full?26:29)+'px Arial'
  c.textBaseline='middle';c.textAlign='center'
  c.strokeStyle='#112432';c.lineWidth=6;c.strokeText('N',0,0)
  c.fillStyle='#d3e6ee';c.fillText('N',0,0)
  c.restore()
}

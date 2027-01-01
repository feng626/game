import {angle,damp} from '../snow/road.js'
import {clamp} from '../snow/ice.js'
import {pawContact} from './footfall.js'

export const favors=[
  {name:'老马',role:'农机手',job:'大门前的雪',x:-5.64,z:11.78,yaw:1.43,cash:45,
    ask:'小院门口雪太厚，车进不来。把门里那段路清出来吧，够两个人并排走就行。',need:10,unit:'m²',
    target:{x:7.62,z:10.5,name:'院门内侧'},done:'门口敞亮多了！工钱你收好，再凑点木料就能扩院了。'},
  {name:'林师傅',role:'护林员',job:'给林场送柴',x:5.8,z:-69.17,yaw:-1.13,cash:80,
    ask:'巡山回来得烤烤火。送来 5 份干柴，我给你结工钱。',need:5,unit:'木柴',target:null,
    done:'这捆柴够烧一宿了。雪深路滑，回去慢点走。'},
  {name:'于婶',role:'阴魂镇村民',job:'包饺子缺水',x:15.08,z:-124.85,yaw:2.79,cash:65,
    ask:'我正预备和面包饺子，井冻上了。帮我从你家压水井带两壶水来呗。',need:2,unit:'壶水',
    target:{x:20.36,y:1.2,z:6.85,name:'院里的井'},done:'可帮大忙了！拿着工钱，赶集时买点冻梨尝尝。'}
]
export function initialNeighbors(){
  return {tracking:-1,finished:[-1,-1,-1],total:0,snow:0,following:false,found:0,travel:0}
}
export function markedSnow(g){
  const field=g.snow
  let cells=0
  for(let i=0;i<=19;i++)for(let j=0;j<=13;j++){
    const k=field.index(5.18+i*.25,8.79+j*.25)
    if(g.seenSnow.has(k)||field.paid[k])cells++
  }
  g.neighbors.snow=Math.floor(cells/16)
}
export const value=(g,i)=>[g.neighbors.snow,g.wood,g.water][i]
export const finished=(g,i)=>g.neighbors.finished[i]===g.day
export const ready=(g,i)=>value(g,i)>=favors[i].need
export function favorGoal(g){
  const i=g.neighbors.tracking,a=favors[i]
  if(!a||finished(g,i))return null
  const done=ready(g,i)
  return {name:a.job,point:done?a:a.target||g.nearestTree(),
    detail:done?'找'+a.name+'交差 · '+a.cash+' 元':a.name+'　'+value(g,i)+' / '+a.need+' '+a.unit,
    key:done?'走近按 E 交差':i===0?'在院门内侧清雪':i===1?'2 换斧头，靠近树干':'M 回自家小院打水',progress:clamp(value(g,i)/a.need)}
}
export function talk(g,i){
  const a=favors[i],n=g.neighbors
  if(!a||finished(g,i)||!ready(g,i)||Math.hypot(g.x-a.x,g.z-a.z)>3.52)return false
  if(i===1)g.wood-=a.need
  if(i===2)g.water-=a.need
  g.wallet+=a.cash;n.finished[i]=g.day;n.total++
  if(n.tracking===i)n.tracking=-1
  g.fire('tea');g.fire('save');g.tip('帮了'+a.name+'的忙 · 工钱 +'+a.cash+' 元')
  return true
}
export function nearFriend(g){
  const options=[]
  const add=(p,id,label,i,r=2.86)=>{
    const dx=p.x-g.x,dz=p.z-g.z,d=Math.max(.001,Math.hypot(dx,dz))
    const dot=(dx*g.sin-dz*g.cos)/d
    if(d>r||dot<.37)return
    options.push({id,i,label,n:d-dot*1.94})
  }
  for(const [i,a] of favors.entries())add(a,'friend',finished(g,i)?'和'+a.name+'聊聊':ready(g,i)?'给'+a.name+'交差':'和'+a.name+'说话',i)
  if(g.pitch<-.27)add(g.dog,'dog',g.neighbors.following?'让大黄回院里':'摸摸大黄 · 带它一起走',-1,2.42)
  return options
}
export function newDog(){return {x:13.17,z:6.37,yaw:-.4,stride:0,pace:0,wag:0,sit:0,stuck:0}}
export function pet(g){
  const s=g.neighbors
  s.following=!s.following
  g.dog.wag=3
  g.fire('bark')
  g.tip(s.following?'大黄跟上来了 · 遛一段能叼回干树枝':'大黄回小院了')
}
export function updateDog(g,dt){
  const d=g.dog,s=g.neighbors
  const home=!s.following||g.driving||g.inHouse
  const tx=home?13.17:g.x-g.sin*1.1+g.cos*.89,tz=home?6.37:g.z+g.cos*1.1+g.sin*.89
  const px=g.x-d.x,pz=g.z-d.z,dist=Math.hypot(px,pz)
  const dx=tx-d.x,dz=tz-d.z,len=Math.hypot(dx,dz)
  const moving=len>(home?.41:1.375)&&(!s.following||home||dist>1.52)
  const facing=moving?Math.atan2(dx,dz):!g.driving&&dist<11?Math.atan2(px,pz):-.465
  d.yaw+=angle(facing-d.yaw)*(1-Math.exp(-dt*7.47))
  d.wag=Math.max(0,d.wag-dt)
  d.twig=Math.max(0,(d.twig||0)-dt)
  d.sit=damp(d.sit,!moving&&dist<4.3?1:0,7,dt)
  d.pace=damp(d.pace,moving?Math.min(len*1.68,6.53):0,9,dt)
  if(len>18||d.stuck>2.34){
    for(let j=0;j<18;j++){
      const x=tx+Math.sin(j*2.41)*1.52,z=tz+Math.cos(j*2.41)*1.52
      if(!g.blocked(x,z,.29)){d.x=x;d.z=z;d.stuck=0;return}
    }
  }
  if(!moving)return
  const v=Math.min(dt*d.pace,len)
  for(const a of [0,.55,-.55,1.09,-1.09]){
    const x=d.x+v*Math.sin(facing+a),z=d.z+v*Math.cos(facing+a)
    if(g.blocked(x,z,.21))continue
    const previous=d.stride
    d.x=x;d.z=z;d.stride+=v*5.72;d.stuck=0
    pawContact(g,previous,d.stride)
    if(!home&&g.velocity>.51){
      s.travel+=v
      if(s.travel>=36&&s.found<6){
        s.travel=0;s.found++;g.wood++;d.wag=2.46;d.twig=4.83
        g.fire('bark');g.tip('大黄叼来一根干树枝 · 木料 +1')
      }
    }
    return
  }
  d.stuck+=dt
}

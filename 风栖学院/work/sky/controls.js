const {abs,min,max,sign}=Math
function axis(v,dead=.135){
 const response=max(0,(abs(v)-dead)/(1.-dead))
 return sign(v)*min(1,.39*response+.61*response**1.73)
}
// The pad is optional. A small dead zone prevents stick drift and the
// fine centre response leaves room for precise course corrections.
export function controller(act){
 const pad={side:0,up:0,gas:0,boost:0,brake:0,yaw:0,pitch:0,active:false}
 let last=0
 function read(){
   let source=null
   if(navigator.getGamepads){
     try{
       for(const item of navigator.getGamepads()){
         if(item?.connected&&item.mapping==='standard'){source=item;break}
       }
     }catch{}
   }
   if(!source){
     if(pad.active){
       pad.side=pad.up=pad.gas=pad.boost=pad.brake=pad.yaw=pad.pitch=0
       pad.active=false;last=0
     }
     return
   }
   const button=i=>source.buttons[i]?.value||0
   const move=i=>axis(source.axes[i]||0)
   pad.active=true
   pad.side=move(0)
   pad.up=-move(1)+button(5)-button(4)
   pad.brake=button(6)
   pad.boost=button(7)
   pad.gas=button(0)
   pad.yaw=move(2)*Math.PI
   pad.pitch=-move(3)*.89
   const current=+!!button(0)+2*!!button(1)+4*!!button(2)+8*!!button(3)+16*!!button(9)
   const down=current&~last
   last=current
   if(down)act(down)
 }
 return {read,pad}
}
export function steerIndicator(){
 const zone=document.getElementById('stick'),dot=zone.firstElementChild
 return {
  start(e,radius){
    if(e.pointerType==='mouse')return
    zone.style.left=e.clientX+'px';zone.style.top=e.clientY+'px'
    zone.style.width=zone.style.height=2*radius+'px'
    zone.style.opacity='1';dot.style.transform='translate(-50%,-50%)'
  },
  move(x,y,radius){
    const scale=min(.92,.92/Math.max(.01,Math.hypot(x,y)))*radius
    dot.style.transform='translate(-50%,-50%) translate('+x*scale+'px,'+-y*scale+'px)'
  },
  stop(){zone.style.opacity='0'}
 }
}

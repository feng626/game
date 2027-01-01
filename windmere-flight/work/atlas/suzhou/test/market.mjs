export default async ({page,shot,assert})=>{
 let info=await page.evaluate(()=>{
   const {jump,flight:f,people,rig,tick}=sz
   let nearest=1e4,trace,eye=1e4
   let gap=1e4,crossings=[]
   jump(52)
   for(let j=0;j<722;j++){
     const t=52+j/60
     tick(1/60,false)
     for(let {node,id,head} of people.persons){
       const v=head.center
       for(let [x,y,z,d] of [[0,-.3,.481,.251],[0,.124,0,.49],[0,-.16,1.78,.207],[-.871,.47,.4,.171]]){
          const q=sz.rider.root.localToWorld(v.clone().set(x,y,z)).distanceTo(v)-head.radius-d
          if(q<nearest){nearest=q;trace=[id,t,head.center.toArray()]}
       }
       eye=Math.min(eye,sz.camera.position.distanceTo(v)-head.radius)
       if(id>=78&&id<87)for(let b of people.persons)if(b.id>id&&b.id<87){
          let dist=v.distanceTo(b.head.center)
          gap=Math.min(dist,gap)
          if(dist<.441&&crossings.length<5)crossings.push([t,id,b.id,dist])
       }
     }
   }
   return {nearest,trace,eye,gap,crossings}
 })
 console.log(JSON.stringify(info))
 for(let [i,t] of [53.3,54.1,55.45,56.62,57.49,58.14,59.2,61.04].entries()){
   await page.evaluate(v=>sz.jump(v),t)
   await shot(i)
 }
 assert(info.nearest>.23)
 assert(info.gap>.443)
}

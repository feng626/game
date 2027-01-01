// Local, world-space reach tests shared by thrown snow, the blower and the axe.
// A ray ending behind a barrier must never earn credit on its other side.
function hit(x,z,dx,dz,w,d){
  const a=(-w-x)/(dx||1e-10),b=(w-x)/(dx||1e-10)
  const c=(-d-z)/(dz||1e-10),e=(d-z)/(dz||1e-10)
  return Math.max(0,Math.min(a,b),Math.min(c,e))<=Math.min(1,Math.max(a,b),Math.max(c,e))
}
export function barriers(g,range,ignore){
  const p=g.x,q=g.z,list=[]
  for(const b of g.boxes){
    if(Math.abs(b.x-p)>b.w+range||Math.abs(b.z-q)>b.d+range)continue
    if(b!==ignore&&g.active(b)&&!(b.tag==='door'&&g.door))list.push(b)
  }
  const stems=[]
  for(const t of g.trees){
    if(t===ignore||t.down||Math.abs(t.x-p)>range+.43||Math.abs(t.z-q)>range+.43)continue
    stems.push(t)
  }
  const car=g.truckReady&&Math.abs(g.truck.x-p)<range+6&&Math.abs(g.truck.z-q)<range+6?g.truck:null
  return (x,z,y,recipient)=>{
    const dx=x-p,dz=z-q
    if(g.hexi?.obstructs(p,q,x,z,y))return true
    for(const b of list){
      if(b===recipient)continue
      if(b.top!=null&&y!=null&&Math.min(g.eye,y)>b.top+.018)continue
      if(hit(p-b.x,q-b.z,dx,dz,b.w,b.d))return true
    }
    if(car){
      const s=car.sin,c=car.cos,a=p-car.x,b=q-car.z
      const u=c*a+s*b,v=s*a-c*b,du=c*dx+s*dz,dv=s*dx-c*dz
      if(hit(u,v,du,dv,1.52,2.32)||hit(u,v-3.245,du,dv,car.width*.5,.685))return true
    }
    for(const t of stems){
      const a=t.x-p,b=t.z-q
      const f=Math.max(0,Math.min(1,(a*dx+b*dz)/(dx*dx+dz*dz||1)))
      if((a-dx*f)**2+(b-dz*f)**2<t.radius*t.radius)return true
    }
    return false
  }
}

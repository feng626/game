import {random,clamp} from '../snow/ice.js'
const {cos,sin,hypot,abs,min,max}=Math

// A deterministic stress path, shared by the mark, travelling crack and
// sound position. The receiving surface, not the camera, owns the path.
export function iceFront(x,z,time,force,angle,sequence){
  const rnd=random((x*127739|0)^(z*81967|0)^sequence*97111)
  const rays=[]
  let tip
  function grow(px,pz,a,len,width,delay,branch){
    const line=[]
    let d=0
    const bend=rnd()-.5,count=Math.ceil(len/.043)
    line.push([px,pz,width,delay])
    for(let i=1;i<=count;i++){
      const f=i/count,b=a+(rnd()-.5)*.83+bend*f+.145*sin(f*14)
      const delta=(len-d)/(count-i+1)
      px+=delta*sin(b);pz+=delta*cos(b)
      d+=delta
      const t=delay+d*.151
      line.push([px,pz,width*(1-.91*f)*(.77+.41*rnd()),t])
      if(!branch&&i>1&&f<.75&&rnd()<.235){
        const w=width*.447*(1-f*.79)
        grow(px,pz,b+(rnd()<.5?-1:1)*(.49+.41*rnd()),min(.32,len*.38)*(.38+.73*rnd()),w,t,true)
      }
    }
    rays.push(line)
    if(!branch&&!tip)tip={x:px,z:pz,travel:d*.151}
  }
  const extent=[0,.671,1.078,1.568][min(3,force)]
  grow(x,z,angle+.45*(rnd()-.5),extent,.011+force*.0027,time,false)
  const n=6+force
  for(let i=1;i<n;i++)grow(x,z,angle+(i+rnd()*.622)*Math.PI*2/n,
    extent*(.23+.53*rnd()),.005+.004*rnd()+force*.0008,time,false)
  return {rays,tip}
}

// Floating pieces are small enough to solve in the plane of a single
// opening. Their submerged thickness determines vertical force. Contact
// impulses in the plane share momentum according to each piece's mass.
export function freshFloes(hole){
  const rnd=random((hole.x*2849|0)^(hole.z*99277|0))
  const pieces=Array.from({length:10},(_,i)=>{
    const angle=(i+rnd()*.28)*.6283185,sa=sin(angle),ca=cos(angle)
    const r=.028+rnd()*.033,thick=r*(.66+.34*rnd()),d=.092+rnd()*.126
    const push=.32+.64*rnd(),mass=917*Math.PI*r*r*thick
    return {x:d*sa,z:d*ca,y:.071+.035*rnd(),vx:sa*push,vz:ca*push,vy:.31+rnd()*1.46,
      tilt:rnd()-.5,spin:(rnd()-.5)*18,yaw:angle,r,thick,mass,aspect:.76+.36*rnd()}
  })
  return {pieces,time:hole.opened,hit:hole.opened,age:0}
}
export function splash(floes,x,z,strength){
  for(const p of floes.pieces){
    const dx=p.x-x,dz=p.z-z,d=max(.015,hypot(dx,dz))
    const kick=strength*clamp(1-d/.55)*.57/(.73+p.mass*2.13)
    p.vx+=dx/d*kick;p.vz+=dz/d*kick;p.vy+=kick
    p.spin+=(p.x>0?-1:1)*kick*6
  }
  floes.age=0
}
export function advanceFloes(w,dt){
  for(const p of w.pieces){
    // Positive y is above the free surface. A settled piece exposes
    // about eight percent of its volume above water.
    const wet=clamp(.5-p.y/p.thick)
    p.vy+=9.81*(wet/.917-1)*dt
    // A broad chip landing flat loses far more of its entry velocity
    // than its slow rise back to the surface (quadratic water drag).
    p.vy*=Math.exp(-dt*wet*(9.8+27.8*abs(p.vy)))
    p.y+=dt*p.vy
    const drag=Math.exp(-dt*(.45+wet*4.17))
    p.vx*=drag;p.vz*=drag
    p.x+=dt*p.vx;p.z+=dt*p.vz
    p.tilt+=p.spin*dt
    p.spin=(p.spin-148*p.tilt*wet*dt)*Math.exp(-10*wet*dt)
    p.yaw+=p.spin*dt*.29
  }
  for(let i=1;i<w.pieces.length;i++){
    const p=w.pieces[i]
    for(let j=0;j<i;j++){
      const b=w.pieces[j]
      if(abs(p.y-b.y)>(p.thick+b.thick)*.5)continue
      const dx=p.x-b.x,dz=p.z-b.z,sum=b.r+p.r
      if(dx*dx+dz*dz>=sum*sum)continue
      const d=max(.0001,hypot(dx,dz)),nx=dx/d,nz=dz/d
      const w1=b.mass/(b.mass+p.mass),w2=1-w1
      const imp=1.28*min(0,(p.vx-b.vx)*nx+(p.vz-b.vz)*nz)
      const energy=.5*w1*p.mass*(imp/1.28)**2
      if(energy>.004&&energy>(w.knock?.energy||0))w.knock={energy,x:p.x-nx*p.r,z:p.z-nz*p.r}
      p.vx-=imp*nx*w1;p.vz-=imp*nz*w1
      b.vx+=imp*nx*w2;b.vz+=imp*nz*w2
      p.x+=nx*(sum-d)*w1;p.z+=nz*(sum-d)*w1
      b.x-=nx*(sum-d)*w2;b.z-=nz*(sum-d)*w2
    }
  }
  for(const p of w.pieces){
    const dist=hypot(p.x,p.z)
    if(dist+p.r>.343){
      const nx=p.x/dist,nz=p.z/dist
      const imp=1.24*max(0,p.vx*nx+p.vz*nz)
      const energy=.5*p.mass*(imp/1.24)**2
      if(energy>.004&&energy>(w.knock?.energy||0))w.knock={energy,x:p.x+nx*p.r,z:p.z+nz*p.r}
      p.vx-=imp*nx;p.vz-=imp*nz
      p.x=nx*(.343-p.r);p.z=nz*(.343-p.r)
    }
  }
  w.age+=dt
}
export function tickFloes(w,now){
  // Bound catch-up after a camera cut. Old pools start at equilibrium.
  if(now-w.time>.731){
    for(const p of w.pieces){
      const d=.274/hypot(p.x,p.z)
      p.x*=d;p.z*=d;p.y=-.417*p.thick;p.vx=p.vy=p.vz=p.tilt=p.spin=0
    }
    w.time=now;w.age=4
  }
  if(w.age>3.1){w.time=now;return}
  const dt=1/120
  while(now-w.time>=dt-1e-8){advanceFloes(w,dt);w.time+=dt}
}

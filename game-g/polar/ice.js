// A sample is a signed distance in metres. Positive is ice, negative is air.
export const W=86,D=54,H=43,P=W*D,N=P*H,U=.16,CUBE=U**3
export const clamp=(v,lo=0,hi=1)=>Math.min(hi,Math.max(lo,v))
export const X=i=>(i%W-W/2+.5)*U,Y=i=>(Math.floor(i/P)-.5)*U,Z=i=>(Math.floor(i/W)%D-D/2+.5)*U
export const key=(x,y,z)=>Math.floor(x/U+W/2)+W*Math.floor(z/U+D/2)+P*(1+Math.floor(y/U))
export function random(seed){
  return ()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
}
const rng=random(213523)
const table=Float32Array.from({length:65536},()=>rng()*2-1)
const smooth=t=>t*t*(3-2*t)
const lerp=(a,b,t)=>a+(b-a)*t
export function noise(x,y,z){
  const a=Math.floor(x),b=Math.floor(y),c=Math.floor(z),i=a+b*223+c*6037
  const u=smooth(x-a),v=smooth(y-b),w=smooth(z-c)
  const row=k=>lerp(table[k&65535],table[(k+1)&65535],u)
  return lerp(lerp(row(i),row(i+223),v),lerp(row(i+6037),row(i+6260),v),w)
}
// radius, elevation and tilt of the individual broken seracs
const seracs=[
  [-1.7,-1.2,2.23,1.77,5.78,.16,.08,.27,-.54],
  [-.24,-1.6,1.6,1.6,4.53,.22,.05,-.16,.7],
  [1.82,-1.2,1.82,1.48,5.06,-.11,-.112,.17,.34],
  [3.64,-.83,1.26,1.93,3.85,.115,-.07,-.31,-.43],
  [4.87,.08,.98,1.41,2.13,.19,-.18,.36,-.39],
  [-3.81,-.56,1.65,2,3.83,.21,.25,-.19,.37],
  [-4.9,-.07,1.21,1.39,2.94,.14,.06,.5,-.61],
  [-2.68,1.26,1.36,1.34,3.41,.03,.16,.42,.41],
  [-.1,1.39,1.89,1.68,3.3,.22,-.086,-.25,-.26],
  [1.36,1.61,1.26,1.16,2.83,.15,.03,.04,.47],
  [2.72,1.31,1.1,.96,3.38,.19,-.22,-.38,-.48],
  [3.76,1.48,.94,1.12,1.64,.08,-.3,-.3,-.4],
  [-4.42,1.57,1.2,.95,1.65,-.17,-.3,-.19,.5],
  [-1.47,2.1,.75,1.2,2.05,-.22,-.21,.02,.4],
  [.96,2.83,.73,.55,1.38,.08,-.21,-.4,-.4],
  [-3.26,2.58,.83,.6,.72,-.17,0,.04,-.36],
  [3.51,2.52,.56,.76,.63,.21,-.21,-.12,-.37]
].map(([x,z,w,d,h,tilt,slope,angle,rake])=>({x,z,w,d,h,tilt,slope,cos:Math.cos(angle),sin:Math.sin(angle),rake}))
function field(x,y,z){
  const n=noise(x*1.27,y*.57,z*1.2)
  const p=x+.23*n+.058*noise(x*4,y*1.97,z*3)
  const q=z+.24*noise(z*1.5,y*.65,x*1.19)+.062*noise(z*4.09,x*3,y*2.4)
  let density=.57-.7*((x/6.46)**2+(z/3.78)**2)-y+.25*n
  for(let j=0;j<seracs.length;j++){
    const s=seracs[j]
    const a=p-s.x-y*s.tilt,b=q-s.z-y*s.slope
    const dx=a*s.cos+b*s.sin,dz=-a*s.sin+b*s.cos
    const u=Math.abs(dx)/s.w,v=Math.abs(dz)/s.d
    if(u>1.48||v>1.48)continue
    const side=(1-Math.max(u,v,(u+v)*.723))*Math.min(s.w,s.d)-Math.max(0,y-.6)*.073
    const top=s.h+dx*s.rake-dz*.31+.156*noise(p*2,1,q*1.43)-y
    density=Math.max(density,Math.min(top,side,(top+side-.08)*.707))
  }
  // vertical fractures and wind-eroded breaks in the upper layers
  const crack=p+y*.21+z*.32+.049*noise(x*2,y*2,z*1.4)
  const split=Math.min(Math.abs(crack+1.31),Math.abs(crack-1.8),Math.abs(crack+3.2))
  density=Math.min(density,Math.max(split-.11,.83+.18*n-y))
  return density+.039*noise(x*4.3,y*3.6,z*4.1)
}
export const burners=[
  {name:'便携喷火器',range:8.2,radius:.36,speed:1.65,price:0},
  {name:'增压喷嘴',range:9.5,radius:.55,speed:1.86,price:125},
  {name:'涡流燃烧器',range:12.2,radius:.86,speed:2.48,price:820},
  {name:'等离子熔枪',range:17,radius:1.33,speed:3.14,price:3400}
]
const offsets=[1,-1,W,-W,P,-P]
export class Glacier{
  constructor(){
    const s=this.values=new Float32Array(N)
    s.fill(-.245)
    this.changed=new Uint8Array(N)
    this.queue=new Int32Array(N)
    this.mark=new Uint8Array(N)
    this.left=0
    for(let i=P;i<N-P;i++){
      if(i%W===0||i%W===W-1||i%P<W||i%P>=P-W)continue
      const v=field(X(i),Y(i),Z(i))
      s[i]=clamp(v,-.245,.19)
      if(v>0)this.left++
    }
    this.disconnect()
    this.changed.fill(0)
    this.total=this.left
    this.initial=s.slice()
    this.costs=0
  }
  reset(){
    this.values.set(this.initial)
    this.changed.fill(0)
    this.left=this.total
    this.costs=0
  }
  get volume(){return (this.total-this.left)*CUBE}
  get credit(){return Math.floor(this.volume*100)-this.costs}
  get level(){
    let l=0,sum=0
    for(let i=1;i<burners.length;i++){sum+=burners[i].price;if(this.costs>=sum)l=i}
    return l
  }
  upgrade(){
    const next=burners[this.level+1]
    if(!next||next.price>this.credit)return false
    this.costs+=next.price
    return true
  }
  solid(x,y,z){
    return y>=0&&y<(H-1)*U&&Math.abs(x)<W*U/2&&Math.abs(z)<D*U/2&&this.values[key(x,y,z)]>0
  }
  // Remove ice in a smooth falloff around the flame cone. The probe is on the
  // current surface; cutting a long tunnel requires maintaining the flame.
  heat(pos,dt,efficiency,level=this.level){
    const s=this.values
    const tool=burners[level]
    let removed=0
    const r=tool.radius
    const core=tool.speed*dt*efficiency
    const row=clamp(Math.floor(pos.y/U)+1,1,H-2),cx=clamp(Math.floor(pos.x/U+W*.5),1,W-2),cz=clamp(Math.floor(pos.z/U+D*.5),1,D-2)
    const n=Math.ceil(r/U)
    for(let y=Math.max(1,row-n);y<=Math.min(H-2,row+n);y++)
      for(let z=Math.max(1,cz-n);z<=Math.min(D-2,cz+n);z++)
        for(let x=Math.max(1,cx-n);x<=Math.min(W-2,cx+n);x++){
          const i=x+z*W+y*P
          if(s[i]<=-.24)continue
          const d=((X(i)-pos.x)**2+(Y(i)-pos.y)**2+(Z(i)-pos.z)**2)/(r*r)
          if(d>=1)continue
          const delta=core*(1-d)**1.16
          if(s[i]>0&&s[i]-delta<=0)removed++
          s[i]=Math.max(-.245,s[i]-delta)
          this.changed[i]=1
        }
    this.left-=removed
    return removed
  }
  disconnect(){
    const {values:s,queue,mark}=this
    mark.fill(0)
    let head=0,n=0
    for(let i=P;i<P*2;i++)if(s[i]>0){queue[n++]=i;mark[i]=1}
    while(head<n){
      const i=queue[head++]
      for(let k=0;k<6;k++){
        const j=i+offsets[k]
        if(!mark[j]&&s[j]>0){mark[j]=1;queue[n++]=j}
      }
    }
    if(n===this.left)return []
    const fallen=[]
    for(let i=P*2;i<N-P;i++){
      if(s[i]>0&&!mark[i]){s[i]=-.24;this.changed[i]=1;fallen.push(i)}
    }
    this.left=n
    return fallen
  }
  // Aim recovery helps the player locate single shards in snow.
  focus(){
    let best=0,value=-1
    for(let i=P;i<N-P;i++){
      if(this.values[i]<=0)continue
      const v=Y(i)*.64+Z(i)*.24+.04*X(i)+2
      if(v>value){best=i;value=v}
    }
    return best
  }
  pack(){
    const s=this.values,bytes=new Uint8Array(N)
    for(let i=0;i<N;i++)if(this.changed[i]){
      const b=Math.ceil(s[i]*500)
      bytes[i]=clamp(b+124,1,255)
    }
    let data=''
    for(let i=0;i<bytes.length;i+=8192)data+=String.fromCharCode(...bytes.subarray(i,i+8192))
    return {blocks:btoa(data),total:this.total,costs:this.costs}
  }
  load(data){
    if(!data||data.total!==this.total)return false
    const arr=atob(data.blocks)
    if(arr.length!==N)return false
    this.reset()
    for(let i=0;i<N;i++){
      const b=arr.charCodeAt(i)
      if(!b)continue
      this.values[i]=Math.min(this.values[i],(b-124)/500)
      this.changed[i]=1
      if(this.initial[i]>0&&this.values[i]<=0)this.left--
    }
    if([0,125,945,4345].includes(data.costs)&&data.costs<=this.credit)this.costs=data.costs
    return true
  }
}

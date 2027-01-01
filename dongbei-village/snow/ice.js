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
function field(x,y,z,kind,seed){
  if(kind!=='massif'){
    const a=noise(x*.7,y*.81,z*.94+seed)
    const b=noise(x*2.12,y*1.21+seed,z*1.83)
    const c=noise(x*4,y*3.12,z*4.1+seed)
    const edge=.21*a+.138*b+.053*c
    const px=Math.abs(x+.18*a),pz=Math.abs(z+.21*b)
    if(kind==='cave'){
      const shell=Math.min(5.97-px,2.59-pz,5.94-y+Math.sin(x*1.63)*.35,6.44-px*.59-pz*.51-y*.46)
      const tunnel=Math.hypot(x+.38*a,Math.max(0,y-.8)*.94)-3.37+.15*Math.cos(z*2.)
      return Math.min(shell,tunnel)+edge
    }
    if(kind==='floe'){
      const radius=Math.hypot(px*.91,pz*1.14)
      return Math.min(3.83-radius,2.93-y-.21*radius+.41*(Math.sin(x*1.8)+Math.sin(z*2.13)),3.58-y*.66-radius*.41)+edge
    }
  }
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
export class Glacier{
  constructor(kind='massif',seed=0){
    const s=this.values=new Float32Array(N)
    s.fill(-.245)
    this.changed=new Uint8Array(N)
    for(let i=P;i<N-P;i++){
      if(i%W===0||i%W===W-1||i%P<W||i%P>=P-W)continue
      s[i]=clamp(field(X(i),Y(i),Z(i),kind,seed),-.245,.19)
    }
  }
}

import * as T from 'three'
import {clamp,damp,turnDelta,metres,peak,direction} from './flight.js'
const {sin,cos,asin,atan2,abs,min,max,PI}=Math
// x, altitude, z, airspeed (km/h), operator pan, operator pitch.
// The director specifies a sparse camera bias, not a second flight model.
// Motion, trailing cloth, banking and the chase spring are shared with free flight.
const shots=[
  [  13, 64, 218,355, .19,-.048],
  [ -10, 46, 148,412,-.16,-.031],
  [   8, 38,  94,428,-.34,-.009],
  [   1, 31,  49,375, .07, .02],
  [  -1, 29,  24,357, .02, .03],
  [   0, 31, -19,397, .0, .025],
  [ 1.3, 32, -62,418, .04, .01],
  [0, 31,-104,417,-.03,.01],
  [  33, 45,-182,408, .15,-.048],
  [  96, 73,-173,421, .39,-.23],
  [ 135, 82,-128,428, .53,-.24],
  [ 137, 80, -41,424, .77,-.25],
  [ 128, 87,  64,428, .78,-.205],
  [ 108, 82, 139,386, .66,-.26],
  [  43, 77, 161,355, .21,-.27],
  [   9, 69, 134,332, .08,-.3],
  [ -23, 55,  84,386,-.32,-.17],
  [ -58, 71,  59,402,-.31,-.14],
  [-109, 72,  27,419,-.19,-.07],
  [-153, 54, -41,428, .31,-.07],
  [-181, 40,-139,412, .22,.017],
  [-204, 34,-221,329, .08, .01],
  [-257, 37,-257,289, .19,-.07],
  [-303, 29,-239,248, .17,-.084],
  [-315, 23,-190,318, .03, .016],
  [-315, 22,-139,386, .0, .04],
  [-322, 20, -79,403,-.18, .06],
  [-313, 28, -27,376,-.11,.035],
  [-312, 46,  11,304, .011,-.09],
  [-350, 60,  28,248, .066,-.18],
  [-384, 69, -12,251, .17,-.26],
  [-355, 75, -58,255, .26,-.26],
  [-314, 83, -67,321, .17,-.29],
  [-250, 90, -44,405,-.22,-.21],
  [-184, 96,  25,428,-.33,-.19],
  [-139,104, 136,428,-.72,-.27],
  [ -66,108, 213,428,-.92,-.24],
  [  69, 88, 243,428,-.65,-.10],
  [ 178, 49, 202,397,-.21,-.05],
  [ 242, 12, 111,369,-.09,.052],
  [ 249,  7,  48,369,-.01,.086],
  [ 249,  7,  15,399,-.09,.073],
  [ 262,  4, -84,428,-.31,.072],
  [ 305, 20,-199,428,-.79,.02],
  [ 322, 66,-321,428,-1.29,-.08],
  [ 246,101,-386,420,-.78,-.17],
  [ 129,112,-361,419,-.51,-.23],
  [  37,101,-286,401,-.14,-.22],
  [   4, 81,-206,355,-.02,-.13],
  [   2, 65,-139,312, .04,-.094]
]
const keys=shots.map(p=>new T.Vector3(...p)),base=new T.CatmullRomCurve3(keys)
const count=keys.length-1
base.arcLengthDivisions=count*128
const initial=base.getLengths(base.arcLengthDivisions)
// Sample the guide in metres so a short segment does not produce a sudden
// yaw impulse. A symmetric kernel smooths curvature without introducing lag.
const length0=base.getLength()
const n=Math.ceil(length0/1.8),uniform=Array.from({length:n+1},(_,i)=>base.getPointAt(i/n))
const smooth=uniform.map((p,i)=>{
  const q=new T.Vector3()
  const radius=Math.min(i,n-i,18)
  let sum=0
  for(let j=-radius;j<=radius;j++){
    const weight=Math.exp(-.5*j*j/33)
    q.addScaledVector(uniform[i+j],weight);sum+=weight
  }
  return q.multiplyScalar(1/sum)
})
const curve=new T.CatmullRomCurve3(smooth)
curve.arcLengthDivisions=n*4
const table=curve.getLengths(curve.arcLengthDivisions)
const sections=shots.map((_,i)=>table[Math.min(n*4,Math.round((initial[i*128]/length0)*n*4))])
const length=curve.getLength()
const a=new T.Vector3(),b=new T.Vector3()
function interpolate(i,j,v){
 const x0=shots[max(0,i-1)][j],x1=shots[i][j],x2=shots[i+1][j],x3=shots[min(count,i+2)][j]
 const k1=.5*(x2-x0),k2=.5*(x3-x1)
 return x1+v*(k1+v*(3*(x2-x1)-2*k1-k2+v*(2*(x1-x2)+k1+k2)))
}
export class Tour {
 constructor(){
   this.distance=0;this.section=0;this.duration=0;this.bias=0;this.tilt=0;this.done=false
 }
 reset(f){
   this.distance=0;this.section=0;this.duration=0;this.done=false
   f.speed=shots[0][3]/(metres*3.6);f.roll=0;f.hit=0;f.pull=0
   this.update(f,0)
 }
 update(f,dt){
   this.duration+=dt
   this.distance+=f.speed*dt
   const s=min(length,this.distance)
   while(this.section<count-1&&s>=sections[this.section+1])this.section++
   const i=this.section,u=clamp((s-sections[i])/(sections[i+1]-sections[i]),0,1)
   this.done=s>=length
   this.bias=interpolate(i,4,u);this.tilt=interpolate(i,5,u)
   f.speed=min(peak,interpolate(i,3,u)/(metres*3.6))
   const ratio=f.speed/peak
   f.boost=ratio**2.55;f.lean=ratio*.96
   curve.getPointAt(s/length,f.p)
   // A centred finite difference keeps the heading differentiable at course knots.
   const tangent=(offset,out)=>{
     curve.getPointAt(min(1,(s+offset+9)/length),out)
     curve.getPointAt(clamp((s+offset-9)/length,0,1),b)
     out.sub(b).normalize()
   }
   tangent(0,a)
   f.yaw=atan2(a.x,-a.z);f.pitch=asin(a.y);f.velocity.copy(a).multiplyScalar(f.speed)
   tangent(17,a)
   const next=atan2(a.x,-a.z)
   const rate=turnDelta(next-f.yaw)*f.speed/17
   f.rate=damp(f.rate,rate,5.3,dt)
   f.roll=damp(f.roll,-clamp(rate*.715,-1.06,1.06),8.9,dt)
   f.hit=0
 }
}


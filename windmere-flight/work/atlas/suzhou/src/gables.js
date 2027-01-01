import {R,PI,TAU,sin,cos,rand,choose,shade,min,max,abs,round} from './mesh.js'
import {lantern,bambooBlind} from './objects.js'
import {shrub,sprig} from './leaves.js'
const beam=0x563728,granite=0x999389,ink=0x353737
// A patterned wood screen inside two concentric rings, not a decal.
function plumWindow(b,x,y,r,light){
  const A=(t,d,z)=>[x+sin(t)*d,y+cos(t)*d,z]
  for(let j=0;j<24;j++){
    const a=j*TAU/24,t=a+TAU/24
    b.tri([x,y,.027],A(a,r,.027),A(t,r,.027),light?0xca9449:0x443c33,light?R.pearl:R.wood)
    for(let off of [0,.071])b.rod(A(a,r+off,.066),A(t,r+off,.066),off?.061:.031,off?granite:beam,off?R.stone:R.wood,5)
  }
  for(let j=-4;j<=4;j++){
    const w=j*.206*r,h=Math.sqrt(r*r-w*w)
    b.box(x+w,y-h,.056,.036,h*2,.038,beam,R.post)
    if(j===0||abs(j)>2)b.box(x,y+w,.058,h*2,.045,.041,beam,R.wood)
  }
  for(let j=0;j<4;j++){
    let a=j*PI/2
    const point=t=>[x+sin(t)*r*.29+sin(a)*r*.266,y+cos(t)*r*.29+cos(a)*r*.266,.083]
    b.pipe(Array.from({length:13},(_,i)=>[...point(i*TAU/12),.028]),0x63432c,R.wood,4)
  }
}
function lintel(b,x,y,w){
  b.box(x,y-.127,.094,w,.166,.214,beam,R.wood)
  b.box(x,y+.028,.271,w+.3,.094,.645,ink,R.roof)
  for(const s of [-1,1])b.rod([x+s*(w*.5-.127),y-.401,.082],[x+s*(w*.5-.127),y,.513],.049,beam,R.wood,5)
  for(let k=0;k<=round(w*6.56);k++){
     const X=x+(w+.184)*(k/round(w*6.56)-.5)
     b.rod([X,y+.142,.0],[X,y+.103,.612],.052,0x4a4a44,R.tile,5,.058,true)
  }
}
function wash(b,x,y,seed){
  const r=rand(seed),c=choose(r,[0x314969,0x728f88,0x7798a1,0x944738])
  for(let s of [-1,1])b.rod([x+s*1.41,y+.012,.048],[x+s*1.41,y+.012,.931],.034,beam,R.wood,5)
  b.rod([x-1.698,y,.831],[x+1.768,y,.831],.035,0x9a713f,R.mat,7)
  for(let j=-1;j<=1;j++){
    const col=j===0?0xece3ce:j===1?0xb7846e:c
    const w=.596+r()*.236,h=.684+r()*.577
    const point=(u,v)=>[x+j*.938+(u-.5)*w+.028*sin(u*8.)*v,y+.032-v*h+.035*v*sin(4.5*u+j),.89+.058*sin(15*u+j)*(v+.2)+.043*cos(22.*u)*v]
    for(let i=0;i<12;i++)for(let [a,d] of [[0,.337],[.337,.775],[.775,.84],[.84,.884],[.884,.934],[.934,1]]){
       b.face(point(i/12,a),point((i+1)/12,a),point((i+1)/12,d),point(i/12,d),a===.775||a===.884?shade(col,j===0?.536:1.68):col,R.cloth)
    }
  }
}
export function endWall(b,d,h,s,seed,sash){
  const [X,Y,Z]=b.pt(0,0,0)
  const key=abs(round(X*34.7+Z*55.39+seed*7.42)),r=rand(8867*key+19)
  const layout=key%5,rich=abs(X)<60&&abs(Z)<123
  const W=min(2.06,d*.28)
  const style=key%16
  const window=(x,y,w,H,kind,door=false)=>{
    sash(b,x,y,.046,w,H,kind)
    b.box(x,y-.076,.088,w+.194,.116,.243,door?granite:beam,door?R.stone:R.wood)
    for(let i of [-1,1])b.box(x+i*(w*.5+.012),y,.057,.096,H,.117,beam,R.post)
    lintel(b,x,y+H+.051,w+.168)
  }
  if(layout===0||layout===3){
    const q=layout===3?1.32:-1.319
    window(q,.089,W,2.535,style,true)
    b.stone(q,.006,.268,W+.456,.129,.682,granite,R.slab,.023)
    plumWindow(b,-q,1.881,.547,style%2===0)
    if(rich&&layout===0)lantern(b,q-.718,2.383,.413,.589,true,false)
  }else if(layout===1){
    plumWindow(b,0,1.861,.833,false)
    for(let s of [-1,1])window(s*d*.294,1.029,.873,1.425,(style+5)%16)
  }else{
    for(let s of [-1,1])window(s*d*.189,.931,W,1.63,(key+s+16)%16)
    if(layout===2&&rich)bambooBlind(b,d*.189,2.454,.249,W*.885,.673)
  }
  if(h>5.12){
    if(layout%2===1){
      for(let j=-1;j<=1;j++)window(j*1.791,3.59,1.337,min(1.586,h-3.815),(style+4)%16)
      if(rich)wash(b,0,3.82,key+73)
    }else{
      plumWindow(b,0,h-.893,.713,style%3===1)
      if(rich)for(let s of [-1,1])sash(b,s*2.039,h-1.571,.036,.78,.937,style)
    }
  }
  const airBricks=key%3===0?0:1
  if(layout!==2)for(let j=-airBricks;j<=airBricks;j++){
     const k=h+.46,X=j*.348
     b.box(X,k,.039,.157,.4,.117,0x62594c,R.stone)
     b.box(X,k+.034,.099,.103,.315,.016,0x221f1a,R.wood)
  }
  if(!rich)return
  const q=s*(d*.5-.772)
  b.pot(q,0,.427,[[0,.229],[.081,.266],[.432,.349],[.53,.312],[.592,.366],[.623,.294],[.57,.278]],choose(r,[0x766258,0x4e5955,0x965f3b]),R.pottery,12)
  shrub(b,q,.512,.427,1.17+r()*.883,.588,key+341,key%3?0xf8829a:0xe8dcb5)
  if(key%3===0){
    const x=-q
    b.pipe([[x,0,.124,.029],[x-.234,1.573,.138,.027],[x+.238,2.696,.194,.014],[x,3.361,.128,.009]],0x625132,R.post,4)
    for(let i=0;i<11;i++)sprig(b,x+sin(i*1.32)*.377,.719+.273*i,.174,1,.367+r()*.361,r)
  }
}

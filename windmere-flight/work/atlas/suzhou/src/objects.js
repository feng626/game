import * as T from 'three'
import {canvas} from './textures.js'
import {R,sin,cos,rand,shade,PI,TAU,floor,choose} from './mesh.js'
const titles=['听雨茶楼','松风阁','吴门绣庄','平江书局','临水人家','春和糕团','云水居','评弹茶社','烟雨巷','桂花糖藕','碧螺春','茉莉花茶','清溪小筑','得月楼','河埠头','漱玉坊','观云亭','枕河','山塘','乌篷','织造','枫桥','茶','酒','琴','绣','香','墨','春','诗','福','书']
export function signs(){
 const ctx=canvas(2048)
 ctx.fillStyle='#33221b';ctx.fillRect(0,0,2048,2048)
 titles.forEach((t,i)=>{
   ctx.save();ctx.translate(512*(i%4),256*floor(i/4))
   const silk=i>=22,fill=i===30?'#b31e17':silk?'#eddbc1':i%3===0?'#241911':i%3===2?'#303b31':'#432a1b'
   ctx.fillStyle=fill;ctx.fillRect(0,0,512,256)
   ctx.strokeStyle=i===30?'#da8d36':silk?'#6c3723':'#b99c5e'
   for(const w of [13,18]){ctx.lineWidth=w===13?3:1;ctx.strokeRect(w,w,512-2*w,256-2*w)}
   ctx.fillStyle=i===30?'#2b0f08':silk?'#2b1913':'#f8d286'
   ctx.textAlign='center';ctx.textBaseline='middle'
   ctx.translate(256,133);if(i===30){ctx.scale(2,1);ctx.rotate(-PI/4);ctx.scale(.75,.75)}else ctx.scale(t.length<2?1.8:1,t.length>2?1.29:1)
   ctx.font='bold '+(t.length<2?'172':t.length===2?'145':t.length===3?'125':'102')+'px "STKaiti","Kaiti SC","Songti SC",serif'
   ctx.fillText(t,0,0)
   ctx.restore()
 })
 const map=new T.CanvasTexture(ctx.canvas);map.anisotropy=8;return map
}
export function plaque(b,x,y,z,w,h,i){
 const a=(i%4)*.25+.003,e=a+.244,f=1-floor(i/4)*.125-.003,g=f-.119
 b.box(x,y-h*.5-.019,z,w+.042,h+.038,.076,0x412919,R.wood)
 b.face([x-w*.5,y-h*.5,z+.042],[x+w*.5,y-h*.5,z+.042],[x+w*.5,y+h*.5,z+.042],[x-w*.5,y+h*.5,z+.042],0xffedc9,R.sign,false,[a,g,e,g,e,f,a,f])
}
export function lantern(b,x,y,z,scale=1,red=true,hi=true){
 b.at(x,y,z,0,()=>{
   const gold=0xc79846,wire=0x553123
   const W=red?.299:.211,H=red?.348:.31
   b.col(0,H,0,.009,.366,wire,R.bronze,5)
   b.pot(0,0,0,[[-H,.124,.64],[-H*.84,W*.667,.796],[-H*.57,W*.88,.89],[-H*.23,W*.983,1],[0,W,1],[H*.24,W*.978,1],[H*.57,W*.88,.89],[H*.84,W*.663,.79],[H,.122,.62]],red?0xd62620:0xffb258,R.lit,hi?20:10)
   for(const s of [-1,1]){
     b.col(0,H*s-.051,0,.132,.094,wire,R.wood,12)
     b.col(0,H*s-.013,0,.137,.026,gold,R.bronze,12)
   }
   if(hi)for(let j=0;j<12;j++){
      const a=j*TAU/12
      b.pipe(Array.from({length:12},(_,i)=>{
        const u=(i/11-.5)*2,r=W*Math.sqrt(1-.79*u*u)+.001
        return [r*cos(a),u*H,r*sin(a),.004]
      }),red?0x7e270f:0x965525,R.wood,4)
   }
   b.oval(0,-H-.087,0,.044,.047,.044,gold,R.bronze,8,5)
   if(red){
     b.col(0,-H-.347,0,.028,.243,0xa82514,R.silk,9,.014)
     if(hi)for(let j=0;j<19;j++){
       const a=j*2.383
       b.rod([.012*cos(a),-H-.113,.012*sin(a)],[.023*cos(a)+.012,-H-.313-.029*cos(23*a),.023*sin(a)],.005,0xbd2714,R.silk,4,.002)
     }
   }
 },scale)
}
const oak=0x794829
export function table(b,x,y,z,w,d,h=.738,c=oak){
 b.box(x,y+h-.071,z,w,.071,d,c,R.wood,true)
 b.box(x,y+h-.15,z,w-.097,.088,d-.109,shade(c,.71),R.plank)
 for(let s of [-1,1]){
    b.box(x,y+.147,z+s*(d*.5-.115),w-.138,.047,.027,c,R.wood)
    for(const k of [-1,1]){
      const X=x+k*(w*.5-.104),Z=z+s*(d*.5-.094)
      b.box(X,y,Z,.073,h-.095,.073,shade(c,.86),R.wood)
      b.box(X,y,Z,.08,.028,.079,0x4f4131,R.bronze)
      b.box(X,y+h-.207,Z,.091,.04,.096,0x956137,R.wood)
    }
 }
}
export function stool(b,x,y,z,c=oak){
 b.col(x,y+.395,z,.19,.04,c,R.wood,18)
 for(let s of [-1,1])for(let k of [-1,1])b.rod([x+s*.143,y,z+k*.143],[x+s*.074,y+.412,z+k*.074],.019,c,R.wood,5,.027)
 b.box(x,y+.118,z,.285,.028,.037,c,R.wood)
}
export function tea(b,x,y,z,scale=1){
 b.at(x,y,z,0,()=>{
   b.box(0,0,0,.524,.019,.376,0x4f2b1e,R.plank)
   for(let s of [-1,1]){
      b.box(0,.019,s*.179,.514,.022,.016,0x774527,R.wood)
      b.box(s*.25,.019,0,.018,.022,.374,0x774527,R.wood)
      for(let k of [-1,1]){
        const X=s*.157,Z=k*.082
        b.pot(X,.021,Z,[[0,.025],[.022,.045],[.061,.052],[.062,.047],[.028,.031]],0xffefd3,R.porcelain,12)
        b.col(X,.054,Z,.039,.009,0x873b0e,R.glass,10)
      }
   }
   const c=0x953c21
   b.pot(0,.021,0,[[0,.061],[.025,.084],[.078,.101],[.118,.076],[.128,.046],[.133,.059],[.149,.028],[.153,.01]],c,R.pottery)
   b.oval(0,.181,0,.017,.016,.017,c,R.pottery)
   b.pipe([[-.075,.066,0,.024],[-.124,.086,0,.018],[-.154,.143,0,.014],[-.165,.149,0,.012]],c,R.pottery,9)
   b.pipe([[.046,.131,0,.011],[.117,.146,0,.01],[.138,.108,0,.011],[.109,.067,0,.012],[.089,.061,0,.01]],c,R.pottery,7)
 },scale)
}
export function bambooBlind(b,x,y,z,w,h){
 const color=0xc68b4a
 b.box(x,y-h,z,w,h,.027,color,R.mat)
 const count=floor(h/.031)
 for(let i=0;i<count;i++)b.box(x,y-h*(i+1)/count,z+.017,w,.015,.015,shade(color,i%2?.82:1.),R.wood)
 b.rod([x-w*.514,y-h,z],[x+w*.514,y-h,z],.053,0xbc8449,R.mat,13,.053,true)
 for(const s of [-.383,-.12,.12,.383]){
    b.box(x+s*w,y-h,z+.029,.014,h,.008,0x483326,R.post)
    b.box(x+s*w,y-h-.048,z+.055,.023,.115,.014,0x42301c,R.leather)
 }
}
export function bike(b,x,y,z,rot,color=0x26433a){
 const black=0x2b2927,steel=0xa6a495
 b.at(x,y,z,rot,()=>{
    const curve=(arr,r,c)=>b.pipe(arr.map(p=>[...p,r]),c,R.bronze,6)
    const spoke=(a,d,r,c)=>b.rod(a,d,r,c,R.bronze,7)
    for(let j of [-1,1]){
       const X=j*.593
       for(const [w,r,c] of [[.331,.023,black],[.305,.011,steel]]){
         curve(Array.from({length:37},(_,i)=>[X+w*cos(TAU*i/36),.351+w*sin(TAU*i/36),0]),r,c)
       }
       for(let i=0;i<22;i++){
         const a=i*TAU/22
         spoke([X,.35,(i%2?1:-1)*.032],[X+.31*cos(a),.35+.31*sin(a),0],.0024,steel)
       }
       spoke([X,.351,-.057],[X,.351,.057],.033,steel)
       curve(Array.from({length:15},(_,i)=>{
         const a=i*2.56/14+.314
         return [X+.368*cos(a),.354+.368*sin(a),0]}),.025,color)
    }
    for(let s of [-1,1]){
       curve([[.59,.35,s*.045],[.532,.397,s*.041],[.402,.863,s*.022]],.017,color)
       curve([[-.593,.35,s*.034],[-.182,.816,s*.023]],.016,color)
       curve([[-.593,.35,s*.034],[-.063,.303,s*.051]],.016,color)
       spoke([-.058,.317,s*.074],[-.054+s*.1,.331+s*.125,s*.085],.018,steel)
       b.box(-.054+s*.1,.319+s*.125,s*.132,.103,.025,.115,black)
       curve([[.385,.924,0],[.397,1.027,s*.159],[.349,1.044,s*.253],[.209,1.032,s*.282]],.014,steel)
       spoke([.221,1.038,s*.282],[.325,1.044,s*.277],.02,black)
    }
    spoke([-.054,.308,0],[-.224,.922,0],.024,color)
    curve([[-.152,.632,0],[.203,.65,0],[.44,.789,0]],.026,color)
    curve([[-.054,.312,0],[.147,.416,0],[.443,.733,0]],.024,color)
    spoke([.471,.686,0],[.38,.936,0],.027,steel)
    b.oval(-.192,.952,0,.165,.047,.098,0x572e18,R.leather,14,6)
    spoke([-.118,.343,.021],[-.275,0,.151],.011,black)
    b.box(.636,.722,0,.272,.18,.349,0xb99061,R.mat)
    for(const s of [-1,1])b.box(.636,.902,.173*s,.296,.015,.014,0x613d26,R.wood)
 },.967)
}


import {R,PI,sin,cos,rand,abs,floor,round,ceil,shade,choose,min,max,clamp} from './mesh.js'
import {plaque,lantern,bambooBlind,table,stool,tea,bike} from './objects.js'
import {tiles,temple} from './roof.js'
import {height,edge,graniteBank} from './quays.js'
const walnut=0x583627,dark=0x422a1f,paper=0xffe2a5
function screen(b,x,y,z,w,h,timber,light,quality=1,shutter=false){
 const rail=.057,col=shade(timber,1.16)
 if(!shutter)b.box(x,y,z-.061,w,h,.066,light?0xe9af72:0x534e43,light?R.screen:R.glass)
 for(let s of [-1,1]){
   b.box(x+s*(w*.5-rail*.5),y,z,rail,h,.083,timber,R.wood)
   b.box(x,y+(h-.077)*(s+1)*.5,z,w,.077,.086,timber,R.wood)
 }
 const n=quality?max(3,round(w/.144)):3
 for(let j=1;j<n;j++){
   b.box(x-w*.5+j*w/n,y,z,.019,h,.032,col,R.wood)
 }
 for(const v of quality?[.178,.297,.767,.883]:[.24,.758]){
    b.box(x,y+h*v,z,w,.025,.039,timber,R.wood)
 }
 if(quality===2){
    for(let j=0;j<n;j++){
      for(let s of [.232,.816]){
         const p=x-w*.5+(j+.5)*w/n,q=y+s*h
         b.rod([p-w/n*.45,q,z+.018],[p,q+.071,z+.021],.012,col,R.wood,4)
         b.rod([p+w/n*.45,q,z+.018],[p,q+.071,z+.021],.012,col,R.wood,4)
      }
    }
 }
}
function woodPanel(b,x,y,z,w,h,c,hi){
 b.box(x,y,z,w,h,.048,shade(c,.75),R.post)
 for(let s of [-1,1]){
   b.box(x+s*(w/2-.04),y,z+.022,.077,h,.049,c,R.wood)
   b.box(x,y+(h-.066)*(s+1)/2,z+.022,w,.066,.049,c,R.wood)
 }
 if(hi)b.box(x,y+.106,z+.026,w-.191,h-.209,.025,shade(c,.916),R.plank)
}
function column(b,x,y,z,c,h,hi){
 b.col(x,y,z,.153,h,c,R.post,hi?14:8,.127)
 if(!hi)return
 b.pot(x,y,z,[[0,.203],[.163,.19],[.217,.168],[.233,.181],[.247,.152]],0x857969,R.stone,10)
 for(const H of [.282,h-.311])b.col(x,y+H,z,.158,.038,0x604024,R.bronze,12)
 for(let k of [-1,1]){
   b.rod([x,y+h-.735,z],[x+.58*k,y+h-.15,z],.068,c,R.wood,6,.101)
   b.box(x+k*.173,y+h-.38,z,.213,.112,.234,shade(c,1.11),R.wood)
 }
 b.box(x,y+h-.176,z,.611,.15,.375,c,R.wood)
}
function teaShop(b,w,h,seed,teaHouse){
 const r=rand(seed+529),bar=0x69361f
 // A real recess, with a counter in front, aisles and tea tins on shelves behind.
 b.box(0,0,-2.076,w,.085,4.23,0x75604a,R.plank,true)
 b.box(0,0,-4.136,w,h,.162,0x4a2514,R.post,true)
 b.box(0,h-.122,-2,w,.137,4.47,0x4e2915,R.wood,true)
 for(let i=-1;i<=1;i++){
   b.box(i*w/3,.174,-3.942,w/3-.134,2.76,.099,0x6e3518,R.plank)
   for(let j=0;j<5;j++){
      const v=.286+j*.485
      b.box(i*w/3,v,-3.75,w/3,.065,.392,0x623728,R.wood)
      for(let k=0;k<10;k++){
        const x=i*w/3+w/3*((k+.5)/10-.5)
        if(r()<.27)continue
        const c=choose(r,[0x803019,0x46221b,0xae8248,0x54382b,0xe2bd87,0x50665b])
        const d=.151+r()*.193
        b.col(x,v+.064,-3.706,.086,d,c,R.pottery,8,.094)
        b.col(x,v+.072+d,-3.706,.091,.032,0xbe8c4a,R.bronze,8)
        if(r()<.42)b.box(x,v+.113,-3.61,.09,d*.6,.009,0xf8d9a8,R.screen)
      }
   }
 }
 for(const s of [-1,1]){
    const x=s*(w/2-.128)
    b.box(x,0,-1.878,.221,h,3.847,0x795334,R.plank,true)
    b.at(x-.1*s,.823,-2.31,-s*PI/2,()=>{
       screen(b,0,0,0,1.7,1.544,walnut,true,2)
    })
    for(let j=0;j<3;j++){
       b.at(x-s*(j*.126+.18),0,0,s*(1.196+j*.13),()=>{
         screen(b,0,.766,0,.923,h-.93,bar,false,2,true)
         woodPanel(b,0,.076,0,.943,.753,bar,true)
       })
    }
 }
 for(let i=-1;i<=1;i++){
    const x=i*w*.267
    lantern(b,x,h-.79,-1.537,.71,false,true)
    b.col(x,h-.56,-1.537,.012,.602,0x6f462e,R.bronze)
    b.box(x,h-.26,-1.788,.147,.15,4.27,walnut,R.wood)
 }
 const span=w*.79
 b.box(-.24,.063,-.298,span,.854,.646,0x593522,R.post,true)
 b.box(-.24,.889,-.226,span+.114,.073,.878,0x98603e,R.wood)
 const n=round(span/.673)
 for(let i=0;i<n;i++)woodPanel(b,-.24+span*((i+.5)/n-.5),.115,.0505,span/n,.709,bar,true)
 for(let j=0;j<7;j++){
    const x=(j-3)*.668
    if(!j||j===1)continue
    if(j%2===0)tea(b,x,.966,.039,.786)
    else for(let k=-1;k<=1;k++){
      const c=choose(r,[0x743511,0x554133,0xe9d6ba,0x446967])
      const v=.091+r()*.124
      b.pot(x+k*.213,.963,0,[[0,.077],[.048,.091],[v,.091],[v+.026,.072],[v+.05,.073],[v+.066,.016]],c,R.pottery,12)
    }
 }
 tea(b,0,.966,-.066,1.16)
 const y=h-.455
 for(let k of [-1,1])bambooBlind(b,1.69*k,y+.349,.152,2.83,k===1?.55:.721)
 b.box(0,h-.169,0,w+.086,.236,.416,walnut,R.wood)
 plaque(b,0,h-.381,.309,1.778,.534,teaHouse?0:5)
 for(const k of [-1,1]){
   const x=(w*.5-.603)*k
   b.rod([x,h-.119,0],[x,h-.11,1.298],.041,dark,R.wood,8,.035,true)
   lantern(b,x,h-.703,1.063,1.028,true)
 }
}
export function house(b,{w=9,d=8,h=6,seed=1,hi=0,teaHouse=false,shop=false}={}){
 const r=rand(seed*876+87),front=teaHouse||shop
 const paint=choose(r,[0xf5eee5,0xe9e6da,0xe9e5db,0xeee9db,0xe3ded3,0xefe9d9])
 const timber=shade(walnut,.871+r()*.4),mixwall=seed%4!==0
 const base=height
 const g=h>5.3?(front?3.391:3.092):h
 b.hull(0,-.26,-d/2-(front?2.17:0),w,h+.292,d-(front?4.28:0))
 b.box(0,-1.37,-d/2,w,1.382,d,0x969180,R.brick)
 b.box(0,.01,-d+.087,w,h,.183,paint,R.wall)
 for(const s of [-1,1]){
   b.box(s*(w/2-.103),0,-d/2,.206,h,d,paint,R.wall,true)
   b.box(s*(w/2-.105),0,-d/2,.266,.375,d+.231,0x878077,R.brick)
   if(hi&&d>5.5)b.at(s*(w/2+.012),0,-d*.63,s*PI/2,()=>{
     screen(b,0,1.11,0,d*.21,1.37,timber,false,0)
     b.box(0,2.594,.063,d*.28,.12,.384,0x393735,R.tile)
   })
 }
 if(front){
    teaShop(b,w,g,seed,teaHouse)
    // The occupied area behind the counter is closed up to the low lintel.
    b.hull(0,0,-1.96,w-.162,g+.067,3.953)
 }
 else {
    b.box(0,-.041,-.052,w,g+.052,.138,paint,R.wall)
    b.box(0,-.017,0,w,.53,.187,0x817d75,R.brick)
    if(seed%7!==1){
       const count=max(3,round(w/2.06))
       const W=(w-.565)/count
       for(let j=0;j<count;j++){
          const x=(j+.5-count/2)*W
          const isDoor=j===floor(count/2)
          if(!isDoor&&((seed+j)%6===2||r()<.18))continue
          const ht=isDoor?2.59:1.47,Y=isDoor?.049:.936
          const width=W*(isDoor?.91:mixwall?.689:.901)
          if(isDoor){
             for(let k of [-1,1]){
                woodPanel(b,x+k*width/4,Y,.124,width/2,ht,timber,hi)
                if(hi){
                  screen(b,x+k*width/4,1.26,.166,width/2-.091,1.133,timber,false,hi)
                  b.oval(x+k*.106,1.08,.193,.036,.035,.031,0xaa8841,R.bronze,8,5)
                }
             }
             b.stone(x,.006,.223,width+.337,.108,.541,0x9f9384,R.stone,.016)
          }else screen(b,x,Y,.147,width,ht,timber,r()<.203,hi)
          b.box(x,Y+ht,.158,width+.218,.108,.313,dark,R.wood)
          b.box(x,Y+ht+.084,.189,width+.292,.058,.532,0x383738,R.tile)
          if(!isDoor)b.box(x,Y-.054,.141,width+.143,.079,.25,0x837865,R.stone)
          if(hi&&isDoor&&seed%3===1)plaque(b,x,Y+ht+.267,.154,1.214,.352,seed%15)
       }
    }
 }
 if(h>g){
    b.box(0,g-.095,-d/2,w,h-g+.112,d,front?0x5d3928:paint,front?R.plank:R.wall)
    b.hull(0,g,-d/2,w,h-g,d)
    b.box(0,g-.084,.196,w+.512,.179,.877,timber,R.wood)
    b.box(0,g+.088,.235,w+.643,.069,1.161,0x474540,R.tile)
    const n=max(3,round(w/(front?1.074:1.654)))
    const pitch=(w-.407)/n
    for(let j=0;j<n;j++){
       if(!front&&mixwall&&((j*7+seed)%4===1))continue
       const x=(j+.5-n/2)*pitch
       screen(b,x,g+.631,.142,pitch*(front?.97:.826),h-g-.98,timber,r()<.23,hi)
       if(hi&&front&&j%3===1)bambooBlind(b,x,h-.366,.216,pitch,.434+j*.069)
    }
    b.box(0,g+.479,.126,w,.137,.477,timber,R.wood)
 }
 const poles=front?4:seed%3===1?2:0
 if(poles)for(let j=0;j<poles;j++){
    const x=(j/(poles-1)-.5)*(w-.42)
    column(b,x,-.03,.319,timber,g+.018,hi)
 }
 b.box(0,h-.203,.098,w+.361,.19,.413,timber,R.wood)
 if(!front&&hi&&seed%3===0)lantern(b,w*.296,g-.866,.591,.83,true)
 tiles(b,w,d,h,seed%5,hi>0,seed)
 b.flush(teaHouse?'听雨茶楼':'枕水民居')
}
export function street(b){
 for(let side of [-1,1]){
    const line=side===1?[
     [-26,-15,8.447,6.1,2],[-15,-5.6,7.77,4.17,5],[-5.6,-2.123,9.66,3.639,7],
     [2.36,8.241,8.17,6.224,11],[8.241,17.816,7.35,6.574,15],[17.816,27.1,8.53,4.04,14],[27.1,37.7,7.97,6.426,8]
    ]:[
     [-26,-19,7.74,6.159,3],[-19,-9.13,8.19,4.69,12],[-9.13,-2.161,7.099,6.201,9],
     [2.3,8.73,7.952,5.983,6],[8.73,15.146,8.69,4.626,8],[15.146,25.31,8.484,6.332,23],[25.31,37.8,7.667,5.75,13]
    ]
    for(const [a,c,x,h,seed] of line)b.at(side*x,height,(a+c)/2,-side*PI*.5,()=>{
       house(b,{w:c-a-.134,d:9.75,h,seed,hi:a>2&&c<25?2:1,teaHouse:side===1&&a===8.241})
    })
 }
 b.at(-8.648,height,12.611,PI*.5,()=>{
    const dark=0x3e261c
    b.box(0,0,.023,1.759,2.492,.158,dark,R.wood,true)
    for(let i=-4;i<4;i++)b.box((i+.5)*.188,.144,.127,.184,2.318,.12,shade(0x46241b,.887+.117*sin(21*i)),R.post)
    for(let s of [-1,1]){
       b.box(.844*s,0,.131,.171,2.652,.244,0x7b7569,R.rock)
       b.stone(.849*s,.024,.171,.261,.361,.348,0x88847c,R.rock)
       b.oval(s*.082,1.045,.202,.071,.071,.03,0x8e5b33,R.bronze,9,6)
       b.pipe(Array.from({length:17},(_,i)=>[s*.082+.054*cos(i*PI/8),.994+.063*sin(i*PI/8),.24,.009]),0x8f6a3c,R.bronze,6)
    }
    b.box(0,2.414,.16,2.023,.211,.319,0xa39c89,R.rock)
    b.box(0,2.64,.223,2.371,.16,.432,0x5f4631,R.wood)
    b.stone(0,-.028,.39,2.051,.173,.89,0x908877,R.stone)
    for(let j=-6;j<=6;j++){
       const x=j*.181
       b.face([x-.094,2.73,.744],[x+.094,2.73,.744],[x+.094,3.042,0],[x-.094,3.042,0],0x41464a,R.tile)
       b.rod([x,2.707,.784],[x,3.053,0],.055,0x474642,R.rock,8)
    }
    b.face([0,1.267,.193],[.342,1.609,.193],[0,1.951,.193],[-.342,1.609,.193],0xfff0e0,R.sign,false,[.502,.002,.748,.002,.748,.123,.502,.123])
    b.flush('春福门')
 })
 b.at(6.173,height,11.216,-PI*.5,()=>{
    table(b,0,0,0,1.379,.625)
    tea(b,.205,.739,0,1.23)
    stool(b,-.73,0,.029);stool(b,.871,0,.058)
 })
 bike(b,4.649,.917,15.985,PI/2-.215,0x27232a)
 b.flush('茶席')
 b.at(17.4,0,-152.4,0,()=>temple(b),.869)
}


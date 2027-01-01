import * as T from 'three'
import {colors} from './craft.js'

const pi=Math.PI
const {iron,rust,grey,cream,black,red}=colors
export function roofHardware(k,m,rng,own,variant,rise){
  if(own||rng()>.64){
    const X=own?-3.486:2.93+rng()*.4
    const y=4.14+rise*.77,z=1.412
    const high=.87+rng()*.42
    k.cyl(X,y+high*.26,z,.039,high+.661,iron)
    k.box(X,y-.124,z,.422,.203,.68,m.sheet,.38)
    for(const s of [-1,1])k.beam([X,y+high*.67,z],[X+s*.51,y-.127,z+.283],.016,grey)
    // Aluminium reflector, feed arm and short coaxial run over the eave.
    const profile=Array.from({length:18},(_,i)=>new T.Vector2(i*.032,.163*(i/17)**2))
    const metal=m.dish??=new T.MeshStandardMaterial({color:0xc3c9c5,metalness:.21,roughness:.424,side:T.DoubleSide})
    const a=.94
    k.add(new T.LatheGeometry(profile,34),metal,X,y+high,z,a)
    k.add(new T.TorusGeometry(.54,.016,6,34),m.metal,X,y+high+Math.cos(a)*.164,z+Math.sin(a)*.164,a-pi*.5)
    k.beam([X,y+high-.368,z+.274],[X,y+high+.112,z+.743],.019,grey)
    k.beam([X,y+high+.111,z+.745],[X,y+high+.25,z+.71],.022,iron)
    k.cyl(X,y+high+.226,z+.686,.058,.144,cream,a)
    k.cyl(X,y+high+.199,z+.626,.073,.054,grey,a)
    k.pipe([[X,y+high+.13,z+.74],[X+.07,y+high-.391,z+.319],[X+.04,y-.055,z],
      [X-.249,4.81,2.62],[X-.322,4.263,4.28],[X-.89,3.47,4.184],[X-1.14,3.43,3.56]],.01,black,23)
  }
  if(own||variant===2){
    k.box(5.502,2.988,3.583,.371,.591,.224,0x7d8785)
    k.box(5.502,3.086,3.702,.247,.212,.015,iron)
    k.box(5.502,3.087,3.717,.183,.096,.009,0xbda989)
    k.cyl(5.521,1.447,3.587,.035,2.557,grey)
    k.pipe([[5.501,3.18,3.612],[5.49,3.43,3.676],[5.051,3.488,3.701],[3.27,3.398,3.679],[1.094,3.54,3.676]],.013,black)
  }
  if(own){
    // Dark eave boards, corroded rain chain and insulated supply wires.
    for(const s of [-1,1]){
      k.beam([s*5.307,3.354,3.649],[s*5.277,3.743,4.016],.026,0x693b25)
      k.box(s*5.481,1.961,3.542,.149,3.292,.084,m.timber)
      k.cyl(s*5.295,3.46,4.026,.038,.248,cream,0,0,.19*s)
      k.pipe([[s*1.308,3.609,4.08],[s*2.857,3.473,4.053],[s*4.015,3.486,4.028],[s*5.309,3.599,4.018]],.011,black)
      for(let i=0;i<3;i++){
        const x=s*(1.863+i*1.492)
        k.box(x,1.135,3.741,.072,.112,.081,iron)
        k.box(x,1.095,3.703,.085,.064,.106,m.timber)
      }
    }
    for(const [x,z] of [[-4.19,3.784],[4.15,3.784]]){
      // Serrated paper rosettes on the two outer window panes.
      const face=new T.Shape(),r=.159
      for(let j=0;j<=40;j++){
        const t=j*pi/20,v=j%2?r:r*.813
        if(j)face.lineTo(v*Math.sin(t),v*Math.cos(t))
        else face.moveTo(0,v)
      }
      for(let j=0;j<8;j++){
        const a=j*pi/4,hole=new T.Path()
        hole.absarc(Math.sin(a)*.085,Math.cos(a)*.085,.024,0,2*pi)
        face.holes.push(hole)
      }
      k.add(new T.ShapeGeometry(face,5),0xc43116,x,1.84,z)
    }
  }
}
export function mailbox(k,m,g){
  const x=8.96,z=4.431,green=0x345a4d
  const post={mode:'post',name:'老信箱',material:'tin',boundary:g.box(x,z,.628,.33)}
  k.site('老信箱',{boxes:[post.boundary]})
  k.mark(post,'post','wood')
  k.box(x,.571,z,.098,1.144,.125,m.timber)
  k.mark(post,'case')
  k.box(x,1.306,z,.644,.529,.362,green,0,0,0,.019)
  k.mark(post,'trim')
  k.box(x,1.281,z+.184,.572,.384,.027,0x4f6e53)
  k.box(x,1.403,z+.205,.44,.049,.024,black)
  k.box(x,1.437,z+.227,.493,.034,.073,green,.27)
  k.box(x,1.567,z,.716,.064,.461,green,.101)
  k.mark(post,'cover','snow')
  k.box(x,1.614,z,.708,.085,.463,m.snow,.102,0,0,.031)
  k.mark(post,'trim')
  k.sign('信　箱',x,1.239,z+.202,.383,.157,'#f3d181',null)
  k.box(x-.26,1.248,z+.22,.028,.079,.019,grey)
  for(let i=0;i<3;i++)k.cyl(x+.263,1.119+i*.106,z+.214,.016,.058,m.metal)
  k.mark();k.site()
}
function bucket(k,m,x,y,z,r=.21,tone=0x5d7176){
  const pail={mode:'free',name:'铁皮桶',material:'tin',density:47}
  k.mark(pail,'vessel')
  k.cyl(x,y+.209,z,r*.751,.426,tone,0,0,0,19,r)
  k.mark(pail,'trim')
  k.cyl(x,y+.426,z,r+.006,.026,iron,0,0,0,19)
  k.cyl(x,y+.442,z,r-.006,.02,m.snow,0,0,0,19)
  k.cyl(x,y+.061,z,r*.794,.021,grey)
  k.pipe([[x-r,y+.371,z],[x-r*.832,y+.531,z-.04],[x,y+.64,z-.062],[x+r*.832,y+.531,z-.04],[x+r,y+.371,z]],.012,0x3a312b)
  k.mark()
}
export function farmTools(k,m,g,rng){
  // Winter cabbage crock, lid boards and brick weight by the kitchen end.
  const X=18.836,Z=4.252
  const profile=[[0,.055],[.239,.055],[.327,.148],[.438,.694],[.402,.856],[.372,.974],[.42,1.02],[.414,1.074],[.368,1.079],[.356,.859],[.398,.684],[.282,.144],[0,.144]]
  const ceramic=new T.MeshStandardMaterial({color:0x6c3c20,roughness:.338,metalness:.185})
  const vat={mode:'free',name:'酸菜缸',material:'china',density:82,link:'sour',boundary:g.box(X,Z,.872,.81)}
  const lid={mode:'free',name:'木缸盖',material:'wood',density:386,link:'sour',layer:1}
  k.mark(vat,'vessel')
  k.add(new T.LatheGeometry(profile.map(([x,y])=>new T.Vector2(x,y)),31),ceramic,X,0,Z)
  k.mark(vat,'trim')
  for(const h of [1.016,.943,.912,.315])k.cyl(X,h,Z,h>.91?.419:.37,.028,0x503521,0,0,0,28)
  k.mark(lid,'board')
  k.cyl(X,1.117,Z,.463,.072,m.floor,0,0,0,20)
  k.mark(lid,'cover','snow')
  k.cyl(X,1.167,Z,.479,.058,m.snow,0,0,0,21,.448)
  k.mark({mode:'free',name:'压缸砖',material:'brick',link:'sour',layer:2})
  k.box(X+.047,1.227,Z,.27,.104,.138,0x954328,0,-.461)
  k.mark()
  bucket(k,m,X-.756,.164,Z+.045,.213,0x2e575d)
  // A broom tied with wire, leaning on the left side of the front door.
  const foot=[12.18,.254,4.417]
  const broom={mode:'free',name:'高粱扫帚',material:'wood'}
  k.mark(broom,'handle')
  k.beam(foot,[12.635,2.056,3.708],.026,m.oak)
  k.mark(broom,'trim')
  for(let i=0;i<46;i++){
    const x=12.295+rng()*.07,z=4.224+rng()*.058
    k.beam([x,.739,z],[12.13+(rng()-.5)*.433,.242+rng()*.083,4.419+(rng()-.5)*.14],.009+rng()*.009,i%2?0x9d7741:0xd5a762,5,.006)
  }
  for(let i=0;i<4;i++)k.cyl(12.268+i*.016,.594+i*.037,4.29-i*.017,.078-i*.01,.017,0x3c514a,-.405,0,-.194)
  k.mark()
  // Split logs rest against a timber cradle. Endgrain faces the path.
  const rest=g.box(10.585,4.061,1.684,.678)
  k.site('木柴架',{boxes:[rest]})
  for(const x of [9.82,11.37]){
    k.mark({name:'柴架',mode:'panel',material:'wood',link:'cradle',layer:-1,boundary:rest})
    k.box(x,.536,4.103,.112,.976,.691,m.timber,0,0,.034)
  }
  for(let j=0;j<4;j++)for(let i=0;i<6;i++){
    const x=9.997+.226*i+.062*(j%2),y=.332+j*.207,z=4.004+rng()*.064
    const r=.097+.009*rng(),d=.58+rng()*.124
    const billet={mode:'free',name:'劈柴',material:'wood',link:'cradle',layer:j,boundary:rest}
    k.mark(billet,'billet')
    const tilt=.017*rng(),roll=.03*rng()
    k.cyl(x,y,z,r,d,m.bark,pi*.5,tilt,roll,14,r*.918)
    k.mark(billet,'trim')
    k.cyl(x+Math.sin(tilt)*d*.5,y,z+Math.cos(tilt)*d*.5,r*.833,.003,m.roundwood,pi*.5,tilt,roll,18)
    if(j===3)k.ball(x,y+.105,z,.163,.067+rng()*.054,d*.56,m.snow,8)
  }
  k.mark()
  k.site()
  bucket(k,m,5.2,.19,6.324,.216,0x723222)
  // A coat of snow and broken mortar on the step.
  for(let i=0;i<9;i++){
    const x=12.856+rng()*2.29
    if(Math.abs(x-14)<.649)continue
    k.ball(x,.292,4.286,.118+rng()*.176,.03+rng()*.053,.136,m.snow,8)
  }
}
export function homeFurnishings(k,m,g,rng,shell){
  // Lime plaster above a traditional timber dado. The structural brick
  // remains on the outside of the room.
  k.site(shell.zone)
  shell.wall(k,0,2.349,-3.156,10.416,2.416,.053,m.plaster)
  shell.wall(k,0,.864,-3.155,10.521,1.074,.071,m.floor,'wood')
  k.box(14,1.391,-3.113,10.531,.064,.128,m.oak)
  for(const x of [8.812,19.188]){
    shell.wall(k,x-14,2.396,0,.065,2.37,6.311,m.plaster)
    shell.wall(k,x-14,.817,0,.083,1.067,6.365,m.floor,'wood')
    k.box(x,1.391,0,.121,.064,6.364,m.oak)
  }
  for(const x of [11.916,16.605])k.box(x,2.452,-3.107,.151,2.275,.142,m.timber)
  // Lunar wall calendar and old tin thermos.
  k.box(11.135,2.22,-3.109,.654,.82,.026,0xf0dcc3)
  k.sign('腊 月',11.135,2.519,-3.089,.655,.21,'#fff2c4','#a71d10')
  k.sign('冬',11.135,2.129,-3.085,.594,.461,'#8f1810','#ecd8bb')
  k.site()
  const X=13.358,Z=-2.647
  const flask={mode:'free',name:'红暖壶',material:'tin',density:58,shadow:1.126,link:'dinner',layer:1}
  k.mark(flask,'vessel')
  k.cyl(X,1.315,Z,.106,.379,0x9f2315,0,0,0,26)
  k.mark(flask,'trim')
  for(const y of [1.163,1.424,1.481])k.cyl(X,y,Z,.108,.011,cream,0,0,0,24)
  k.cyl(X,1.523,Z,.108,.046,iron,0,0,0,24,.07)
  k.cyl(X,1.561,Z,.061,.047,m.oak,0,0,0,22)
  k.pipe([[X-.09,1.462,Z],[X-.177,1.441,Z],[X-.189,1.283,Z],[X-.092,1.241,Z]],.014,red)
  for(let i=0;i<7;i++){
    const a=i*6.283/7,u=.033*Math.sin(a)
    k.ball(X+u,1.301+.041*Math.cos(a),Z+.105-4.6*u*u,.015,.028,.004,0xf3b7a1,10,-a)
  }
  k.ball(X,1.301,Z+.107,.013,.013,.004,0xe3a32f,11)
  // Two padded round stools under the sideboard.
  for(const x of [12.984,14.574]){
    const stool={mode:'free',name:'圆凳',material:'wood',density:337}
    k.mark(stool,'leg')
    for(const d of [-1,1])for(const b of [-1,1])k.box(x+d*.175,.542,-1.505+b*.159,.064,.398,.067,m.oak,0,0,.045*d)
    k.mark(stool,'seat')
    k.cyl(x,.782,-1.511,.313,.082,m.timber,0,0,0,17)
    k.mark(stool,'trim','cloth')
    k.cyl(x,.852,-1.511,.288,.068,x<14?0x914035:0x4b6868,0,0,0,19,.27)
  }
  k.mark()
  // Softly folded blankets and two cotton pillows.
  for(let i=0;i<2;i++){
    const x=10.48+i*.742
    k.box(x,1.452,-2.72,.628,.174,.442,i?0xa3a480:0xc4ad89,0,rng()*.19,0,.087)
  }
  k.box(10.204,1.462,-1.556,.814,.084,.651,m.oak)
  for(const x of [9.872,10.538])for(const z of [-1.292,-1.851])k.box(x,1.39,z,.059,.159,.058,m.oak)
  for(let i=0;i<5;i++)k.ball(10.03+rng()*.283,1.579,-1.672+rng()*.224,.073,.075,.072,i%2?0x902e16:0xc57328,9)
}

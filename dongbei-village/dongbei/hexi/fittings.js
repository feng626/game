import * as T from 'three'
import {random} from '../../snow/ice.js'
import {deck} from './plans.js'
import {colors} from '../craft.js'
const {amber,red,cream,iron,black,rust}=colors
const pi=Math.PI
const label=['老收音机','花暖瓶','马灯']
export const keeps=label

// Fixtures share the same physical archive as the rest of the village.
// Moorings point to occupied cells. A decoration falls when the last nail
// leaves the wall, regardless of whether the cause is a car, fire or axe.
export function furnish(scene,c,g){
  const {m}=c,k=c.kit(scene,0,deck,0),rng=random(75413)
  const glaze=c.std({color:0x2e706b,roughness:.291,metalness:.167,normalMap:m.sheet.normalMap,
    normalScale:new T.Vector2(.081,.081)})
  const brown=c.std({color:0x693926,roughness:.28,metalness:.22})
  const green=c.std({color:0x234633,roughness:.194,metalness:.34})
  const copper=c.std({color:0xbe8344,roughness:.36,metalness:.653})
  const socket=(name,material,home,nails,density=389)=>({name,mode:'mount',homeIndex:home,nails,material,density})
  const prop=(name,material,other={})=>({name,mode:'free',material,plot:true,...other})
  const barrier=(tag,x,z,w,d)=>{
    const b=g.box(x,z,w,d);b.plotProp=true;tag.boundary=b
  }
  function paper(name,text,x,y,z,w,h,attach,nail,turn=0,bg='#ac1a0b',ink='#ffce70'){
    const tag=socket(name,'cloth',attach,[nail],47)
    if(name!=='木匾'&&name!=='户牌')tag.paper={x,y:y+deck,z,w,h}
    k.mark(tag,'vessel')
    k.box(x,y,z,w,h,.011,0x96220c,0,0,turn)
    k.mark(tag,'trim')
    k.sign(text,x,y,z+.007,w,h,ink,bg,true,0,turn)
    k.mark()
  }
  function lantern(x,y,z,s,home,nail){
    const tag=socket('大红灯笼','cloth',home,[nail],6.3)
    k.mark(tag,'vessel')
    k.ball(x,y,z,.314*s,.354*s,.314*s,m.lantern,19)
    k.mark(tag,'trim')
    k.cyl(x,y+.493*s,z,.01,.366*s,black)
    for(const d of [-1,1]){
      k.cyl(x,y+d*.319*s,z,.146*s,.052*s,copper)
      k.cyl(x,y+d*.375*s,z,.081*s,.06*s,rust)
    }
    for(let j=0;j<14;j++){
      const a=2*pi*j/14
      k.pipe([-.3,-.151,0,.151,.3].map(v=>{
        const d=.319*s*Math.sqrt(1-(v/.354)**2)
        return [x+d*Math.cos(a),y+v*s,z+d*Math.sin(a)]
      }),.006*s,0xa30b08,10)
    }
    for(let j=0;j<17;j++)k.cyl(x+.041*Math.sin(j*3.61),y-.543*s,z+.036*Math.cos(j*3.61),.006*s,(.377-.142*rng())*s,red,.041,0,j*.009-.065,6)
    k.cyl(x,y-.442*s,z,.062*s,.029*s,amber)
    k.mark()
  }
  // A worn floor and stoop, low enough to step over. The short boards
  // are aligned with the walls and sit at the player's actual foot height.
  k.site('老宅地板',{addition:true,floor:deck})
  k.box(5.5,.008,-91.05,10.615,.181,6.324,m.floor)
  k.site('门口石阶',{addition:true,floor:deck})
  k.box(5.5,.004,-87.164,2.783,.155,.957,m.plaster,0,0,0,.032)
  k.site(false)
  paper('门楣','家 和 业 兴',5.5,2.832,-87.491,2.219,.334,0,[66,28,77])
  for(const s of [-1,1]){
    const x=5.5+s*.923
    paper('春联',s>0?'迎春接福家兴旺':'喜气盈门岁月甜',x,1.474,-87.485,.222,2.102,0,[s>0?75:56,21,77])
    lantern(5.5+1.614*s,2.58,-86.658,1.098,0,[s>0?82:50,32,86])
    for(let j=0;j<6;j++){
      const u=5.5+s*(4.942+.103*j)
      const r=1.019+rng()*.872
      const tag=socket(s<0?'苞米串':'干辣椒','cloth',0,[[Math.floor((u+1.1)*10),32,86]],73)
      k.mark(tag,'vessel')
      k.cyl(u,3.151-r*.5,-86.773,.011,r,m.timber)
      k.mark(tag,'trim')
      for(let a=0;a<6;a++){
        const y=3.146-r+a*.144+rand(.044),v=s<0?.055:.034
        k.cyl(u+rand(.038),y,-86.732+rand(.062),v,.217,s<0?(rng()<.65?0xf5af33:0xd07916):(rng()<.6?0xb4140b:0x8f0b04),
          rand(.429),rand(.15),rand(.42),8,v*.364)
      }
      k.mark()
    }
  }
  function rand(radius){return radius*(rng()*2-1)}
  paper('户牌','河 西 屯   16',4.206,2.19,-87.582,.724,.346,0,[53,22,77],0,'#10455c','#e6eef6')
  paper('窗花','春',1.128,2.212,-87.584,.306,.306,0,[22,22,77],0,'#c4180a','#f2c565')
  paper('窗花','福',8.265,2.196,-87.589,.308,.311,0,[93,21,77],0,'#b8180a','#e9c967')
  for(const [i,y] of [[0,1.54],[1,1.54]]){
    const x=5.917-i*.816
    paper('门神',i?'春':'福',x,y,-87.585,.492,.535,0,[i?62:70,15,77],0,'#b0190a','#efc669')
    const t=socket('铜门环','metal',0,[[i?63:69,12,77]],734)
    k.mark(t,'vessel')
    k.cyl(i?5.321:5.718,1.244,-87.545,.052,.094,copper,pi*.5)
    k.mark(t,'trim')
    k.add(new T.TorusGeometry(.072,.011,6,24),copper,i?5.321:5.718,1.176,-87.49)
    k.mark()
  }
  // A narrow strip of hanging rime follows the eaves. Every icicle has
  // its own attachment and is released by a missing fascia board.
  for(const [home,x,z,len,y,i0,kz] of [[0,-.764,-86.722,12.428,3.16,3,86],[1,9.706,-80.858,5.826,2.461,0,47]]){
    for(let u=.075;u<len;u+=.066+rng()*.437){
      const n=home?[Math.floor((x+u-9.62)*10),25,kz]:[Math.floor((x+u+1.1)*10),32,kz]
      const t=socket('檐冰','ice',home,[n],852)
      const h=.085+rng()**2*.439
      k.mark(t,'vessel')
      k.cyl(x+u,y-h*.5,z,.003,h,m.ice,.021,0,rand(.063),8,.019+.051*h)
      k.mark()
    }
  }
  for(const x of [3.593,9.398]){
    lantern(x,2.579,-74.973,.858,3,[x>7?63:5,30,8])
    paper('院门年画',x>7?'四季平安':'五谷丰登',x,1.646,-75.185,.414,1.673,3,[x>7?63:5,19,8])
  }
  paper('木匾','东 柴 房',12.58,2.55,-80.826,1.346,.37,1,[30,25,47],0,'#54301c','#ffdfa0')
  paper('木匾','鸡 舍',-2.245,1.769,-81.627,.706,.312,2,[23,18,37],0,'#265754','#ffe6a7')
  // Storage, work benches and objects of sentimental value.
  function table(x,y,z,len,width,h){
    const link={}
    const t=prop('榆木桌','wood',{density:385,link})
    barrier(t,x,z,len,width)
    k.mark(t,'leg')
    for(const s of [-1,1])for(const d of [-1,1])k.box(x+s*(len*.5-.1),y+(h-.081)*.5,z+d*(width*.5-.085),.074,h-.081,.074,m.timber)
    k.mark(t,'seat')
    k.box(x,y+h-.04,z,len,.08,width,m.oak,0,0,0,.014)
    k.mark(t,'trim')
    for(const d of [-1,1])k.box(x,y+h-.137,z+d*(width*.5-.068),len-.169,.118,.044,m.timber)
    k.mark()
    return {link,layer:1,shadow:deck+y+h}
  }
  function pot(x,y,z,r,container){
    const jar=prop('酱坛子','china',{...container,density:183})
    k.mark(jar,'vessel')
    const form=[[0,0],[.68,.003],[.91,.28],[1,1.14],[.76,1.48],[.62,1.69],[.678,1.77],[.61,1.82],[.53,1.8],[.53,1.61],[.91,1.18],[.827,.25],[0,.08]]
    k.add(new T.LatheGeometry(form.map(([a,b])=>new T.Vector2(a*r,b*r)),18),rng()>.45?glaze:brown,x,y,z)
    k.mark(jar,'trim')
    k.cyl(x,y+1.86*r,z,.723*r,.124*r,0xcab492)
    k.cyl(x,y+1.951*r,z,.265*r,.116*r,brown)
    k.cyl(x,y+1.16*r,z,1.004*r,.033*r,0xd1ad74)
    k.mark()
  }
  function bottle(x,y,z,container){
    const jar=prop('汽水瓶','pane',{...container,density:205})
    k.mark(jar,'vessel')
    k.add(new T.LatheGeometry([[0,0],[.068,0],[.074,.013],[.074,.227],[.069,.25],[.036,.287],[.028,.379],[.032,.39],[0,.39]].map(v=>new T.Vector2(...v)),16),green,x,y,z)
    k.mark(jar,'trim')
    k.cyl(x,y+.395,z,.034,.018,copper)
    k.cyl(x,y+.108,z,.075,.113,cream)
    k.cyl(x,y+.108,z,.076,.072,red)
    k.mark()
  }
  function heirloom(i,x,y,z,container){
    const item=prop(label[i],'metal',{...container,heirloom:i,density:i===0?39:68})
    k.mark(item,'vessel')
    if(i===0){
      k.box(x,y+.223,z,.612,.446,.263,m.timber,0,0,0,.037)
      k.mark(item,'trim')
      k.box(x,y+.221,z+.136,.566,.388,.024,copper,0,0,0,.017)
      k.box(x,y+.246,z+.15,.514,.296,.014,0x252323)
      for(let a=0;a<11;a++)k.box(x-.125,y+.121+a*.024,z+.164,.24,.012,.011,0xb7804e)
      k.box(x+.119,y+.304,z+.159,.213,.078,.016,m.lamp)
      for(let a=0;a<15;a++)k.box(x+.027+a*.013,y+.284,z+.172,.003,a%4?.019:.042,.006,iron)
      for(const d of [1,-1])k.cyl(x+.122+.063*d,y+.161,z+.169,.037,.04,cream,pi*.5)
      k.sign('红 星',x+.129,y+.061,z+.164,.137,.042,'#edd6ae','#642213')
      k.pipe([[x-.168,y+.437,z],[x-.127,y+.551,z],[x+.16,y+.551,z],[x+.169,y+.436,z]],.019,iron)
    }else if(i===1){
      k.cyl(x,y+.326,z,.141,.652,red,0,0,0,20)
      k.mark(item,'trim')
      k.cyl(x,y+.656,z,.14,.077,copper,0,0,0,20,.074)
      k.cyl(x,y+.739,z,.072,.127,cream)
      for(const h of [.067,.532,.59])k.cyl(x,y+h,z,.143,.023,amber,0,0,0,20)
      k.pipe([[x+.125,y+.504,z],[x+.202,y+.486,z],[x+.193,y+.168,z],[x+.131,y+.217,z]],.017,cream)
      for(let i=0;i<12;i++){
        const a=i*2.4,r=.037+.036*Math.sin(3.4*i)
        k.ball(x+r*Math.cos(a),y+.331+r*1.253*Math.sin(a),z+.135,.022,.037,.008,i%3?cream:amber,7,a)
      }
    }else{
      k.cyl(x,y+.262,z,.137,.524,iron,0,0,0,16,.09)
      k.mark(item,'trim')
      k.cyl(x,y+.062,z,.173,.124,glaze,0,0,0,17,.15)
      k.ball(x,y+.287,z,.126,.177,.126,m.lamp,14)
      k.cyl(x,y+.5,z,.152,.1,glaze,0,0,0,20,.064)
      for(const s of [-1,1])k.pipe([[x+s*.1,y+.119,z],[x+s*.183,y+.273,z],[x+s*.165,y+.438,z],[x+s*.076,y+.496,z]],.018,glaze)
      k.pipe([[x-.156,y+.425,z],[x-.16,y+.681,z],[x,y+.771,z],[x+.16,y+.681,z],[x+.157,y+.425,z]],.009,iron)
    }
    k.mark()
    item.origin=[x,deck+y+.231,z]
  }
  const front=table(11.308,.013,-82.425,1.823,.711,.799)
  heirloom(1,11.447,.813,-82.239,front)
  pot(10.738,.813,-82.401,.217,front)
  bottle(11.972,.813,-82.231,front)
  bottle(11.828,.813,-82.459,front)
  const side=table(-2.39,.013,-83.342,2.511,.657,.761)
  heirloom(2,-2.307,.776,-83.205,side)
  pot(-3.261,.776,-83.238,.234,side)
  const inner=table(4.874,.1,-90.318,2.117,.841,.839)
  heirloom(0,5.166,.94,-90.143,inner)
  bottle(4.162,.941,-90.113,inner)
  bottle(4.357,.941,-90.367,inner)
  pot(4.648,.941,-90.379,.19,inner)
  // Split birch firewood on three separated trestles. Each stack has
  // independent support so a rolling piece can knock into the next one.
  function stack(x,z,n,height,r){
    const link={}
    const base=prop('托木','wood',{link,layer:-1})
    k.mark(base,'seat')
    k.box(x,.091,z,2*n*r+.226,.138,.803,m.timber)
    k.mark()
    for(let j=0;j<height;j++)for(let i=0;i<n-j;i++){
      const u=x+2.018*r*(i-(n-j-1)*.5)
      const v=.172+j*r*1.763+r
      const size=.794+rng()*.141
      const piece=prop('桦木柴','wood',{link,layer:j,density:364})
      k.mark(piece,'billet')
      k.cyl(u,v,z,r,size,j%3?m.bark:m.birch,pi/2,0,0,13,r*.949)
      k.mark(piece,'trim')
      for(const d of [-1,1])k.cyl(u,v,z+size*.502*d,r*.928,.007,0xdbb480,pi/2,0,0,13)
      k.cyl(u,v,z+size*.508,r*.525,.007,0xcba275,pi/2,0,0,13)
      k.mark()
    }
  }
  stack(14.049,-82.776,7,5,.114)
  stack(11.336,-84.354,9,5,.11)
  stack(13.918,-84.36,7,6,.14)
  for(let i=0;i<3;i++)pot(7.578+i*.643,.216,-86.868,.259)
  // An old kang, a curtain rail, a stack of folded quilts and a tin kettle.
  const bed=prop('火炕围板','wood',{density:248,link:{}})
  barrier(bed,1.726,-92.696,2.771,2.16)
  k.mark(bed,'seat');k.box(1.726,.429,-92.696,2.771,.658,2.16,m.timber)
  k.mark(bed,'trim')
  k.box(1.726,.781,-92.696,2.79,.061,2.19,0x763f2d)
  for(let j=0;j<8;j++)k.box(1.726,.818,-93.647+j*.272,2.77,.009,.019,0xab6e3e)
  k.mark()
  for(let j=0;j<4;j++){
    k.mark(prop('棉被','cloth',{link:bed.link,layer:j+1,density:31}))
    k.box(1.055,.899+j*.144,-92.969,.856,.148,1.292,j%2?0x7f3126:0x315253,0,.027*j,0,.069)
    k.mark()
  }
  const cooker=prop('大铁锅','metal',{density:115,nails:[[98,8,38],[106,8,39]],homeIndex:0})
  k.mark(cooker,'vessel')
  k.add(new T.LatheGeometry([[0,0],[.22,0],[.325,.041],[.393,.133],[.413,.206],[.387,.206],[.316,.081],[0,.048]].map(v=>new T.Vector2(...v)),24),iron,8.948,.898,-91.283)
  k.mark(cooker,'trim')
  k.cyl(8.948,1.112,-91.283,.424,.047,m.oak)
  k.box(8.948,1.149,-91.283,.19,.072,.051,m.timber)
  k.mark()
  for(let i=0;i<5;i++){
    const link={},z=-78.341
    for(let j=0;j<4;j++){
      const q=prop('院里红砖','brick',{link,layer:j})
      k.mark(q,'brick')
      k.box(12.641+i*.327,.371+j*.118,z,.315,.116,.161,m.brick,0,rand(.038),0,.007)
      k.mark()
    }
  }
  return k.finish()
}

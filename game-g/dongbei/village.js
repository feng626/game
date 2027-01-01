import {lanternLight} from './lantern-light.js'
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js'
import {brickRange} from './kitchen.js'
import {mailbox,roofHardware,farmTools,homeFurnishings} from './yard.js'
import {dwelling,glazing,workroom} from './dwelling.js'
import {farmsteads} from './liaoning.js'
import {growHouse} from './crops.js'
import * as T from 'three'
import {V} from './environment.js'
import {random,noise} from '../snow/ice.js'
import {TAU,damp} from '../snow/road.js'
import {colors} from './craft.js'
const {red,cream,orange,rust,iron,black,white,amber,grey,blue}=colors
const cos=Math.cos,sin=Math.sin
export function lantern(k,m,x,y,z,s=1){
  const r=.297*s,h=.329*s
  const pendant={mode:'pendant',name:'红灯笼',material:'cloth',density:6}
  k.mark({mode:'panel',name:'吊绳',material:'cloth',bears:[pendant]})
  k.cyl(x,y+.521*s,z,.012,.458*s,iron)
  k.mark(pendant,'vessel')
  const silk=new T.SphereGeometry(1,40,22),p=silk.attributes.position
  for(let j=0;j<p.count;j++){
    const a=p.getX(j),b=p.getY(j),l=p.getZ(j)
    const w=r*(.987+.019*Math.cos(10*Math.atan2(l,a))+.081*b*b)
    p.setXYZ(j,a*w,b*h,l*w)
  }
  silk.computeVertexNormals()
  k.add(silk,m.lantern,x,y,z,0,0,0,['round',r*2,h*2,r*2])
  k.mark(pendant,'trim')
  for(const d of [-1,1]){
    k.cyl(x,y+d*.297*s,z,.143*s,.071*s,m.gilt,0,0,0,24)
    k.cyl(x,y+d*.254*s,z,.188*s,.032*s,m.cord,0,0,0,24)
    k.cyl(x,y+d*.35*s,z,.094*s,.064*s,m.cord,0,0,0,22)
    k.cyl(x,y+d*.312*s,z,.154*s,.012*s,m.gilt,0,0,0,24)
    k.cyl(x,y+d*.262*s,z,.191*s,.006*s,m.gilt,0,0,0,24)
  }
  for(let j=0;j<10;j++){
    const a=j*TAU/10
    k.pipe([-.285,-.193,0,.193,.285].map(v=>{
      const f=Math.sqrt(1-(v/.328)**2)*r
      return [x+sin(a)*f,y+v*s,z+cos(a)*f]
    }),.0057*s,m.cord,11)
  }
  const fringe=[]
  for(let i=0;i<19;i++){
    const a=i*2.39996,f=.034*Math.sqrt((i+1)/19)
    const u=cos(a)*f,l=sin(a)*f
    const path=new T.CatmullRomCurve3([V(.48*u,-.398,.41*l),V(.73*u+.007,-.479,.69*l),
      V(1.18*u+.014,-.594,l),V(u*1.573+.02,-.689+.029*sin(a*4.21),1.29*l)])
    fringe.push(new T.TubeGeometry(path,5,.0058+(i%3)*.0014,4))
  }
  const tufts=mergeGeometries(fringe)
  tufts.translate(0,.543,0);tufts.scale(s,s,s)
  k.add(tufts,m.cord,x,y-.543*s,z,0,0,0,['surface',.11*s,.287*s,.104*s])
  k.cyl(x,y-.414*s,z,.038*s,.049*s,m.gilt,0,0,0,18)
  k.ball(x,y-.38*s,z,.046*s,.04*s,.046*s,m.cord,14)
  k.mark()
}
function pane(k,m,x,y,z,w,h,inside=false,lit=true){
  glazing(k,m,x,y,z,w,h,lit)
  for(const d of [-1,1]){
    k.box(x+d*(w*.5+.04),y,z-.111,.116,h+.155,.446,m.timber)
    k.box(x+d*w*.504,y,z+.122,.079,h+.114,.14,m.teal)
    k.box(x,y+d*(h*.5+.043),z-.134,w+.215,.116,.428,m.timber)
    k.box(x,y+d*h*.507,z+.127,w+.147,.077,.155,m.teal)
  }
  k.box(x,y-h*.58,z+.144,w+.36,.128,.32,m.plaster)
  k.box(x,y-h*.523,z+.246,w+.26,.105,.21,m.snow,0,0,0,.049)
  if(inside){
    for(const d of [-1,1])k.box(x+d*w*.471,y,z-.078,.212,h+.065,.041,0xb43b23)
    for(const d of [-1,1])k.box(x+d*w*.503,y,z-.296,.15,h+.088,.046,m.teal)
  }
}
export function roof(k,m,w,d,base,rise,rng,fancy,looseIce=false){
  const half=d*.5+.597
  const a=Math.atan2(rise,half),r=Math.hypot(half,rise),l=w+1.196
  for(const dir of [-1,1]){
    k.box(0,base+rise*.5,dir*half*.5,l,.23,r+.096,m.tile,dir*a)
    k.box(0,base+rise*.5-.158,dir*half*.5,l-.124,.127,r-.085,m.timber,dir*a)
    k.box(0,base-.101,dir*(half-.105),l,.178,.19,0x6d3822)
    k.box(0,base+.022,dir*(half+.075),l,.054,.126,0x314147)
    const N=fancy?53:25,M=fancy?14:5
    const snow=new T.PlaneGeometry(1,1,N,M)
    const p=snow.attributes.position
    for(let i=0;i<p.count;i++){
      const X=p.getX(i)*l,Z=p.getY(i)+.5
      const height=.373+.076*noise(X*.85,Z*2.51,d)+.022*noise(X*4,Z*4,dir)
      p.setXYZ(i,X,base+rise*(1-Z)+height,dir*Z*(half+.191))
    }
    snow.computeVertexNormals()
    if(dir<0){
      const index=snow.index.array
      for(let i=0;i<index.length;i+=3){const t=index[i];index[i]=index[i+1];index[i+1]=t}
      snow.computeVertexNormals()
    }
    const uv=snow.attributes.uv
    for(let i=0;i<uv.count;i++)uv.setXY(i,uv.getX(i)*3,uv.getY(i)*1.5)
    k.add(snow,m.snow,0,0,0)
    k.box(0,base+rise*.5+.214,dir*half*.5,l+.035,.246,r+.26,m.snow,dir*a,0,0,.116)
    // One continuous overhanging cornice, broken up by melt and refreeze.
    const crust=new T.CylinderGeometry(1,1,l+.095,fancy?14:8,fancy?84:28)
    const st=crust.attributes.position
    for(let j=0;j<st.count;j++){
      const x=st.getY(j),u=st.getX(j),v=st.getZ(j)
      const wave=noise(x*.99,dir*17,7)*.086+noise(x*3.94,91,dir)*.028
      st.setXYZ(j,x,base+.213-dir*u*(.192+wave*.53)+wave*.54,dir*(half+.064+v*(.254+wave)+wave*.41))
    }
    crust.computeVertexNormals()
    k.add(crust,m.snow,0,0,0)
    for(let i=0;i<l-.14;){
      i+=(fancy?.11:.35)+rng()*.69
      const x=i-l*.5
      if(x>l*.5-.1||rng()>.81)continue
      const length=.087+rng()**1.8*.546
      const n=fancy?1+(rng()*4|0):1
      for(let j=0;j<n;j++){
        const h=length*(j?(.24+rng()*.59):1)
        const X=x+j*.048+.037*rng(),Z=dir*(half+.236+rng()*.036)
        const tilt=rng()*.085-.052
        // Loose ice is batched separately. Consume the same random sequence
        // here so roof fixtures on old saves stay where they were.
        if(looseIce)continue
        k.cyl(X,base+.111-h*.5,Z,.0031,h,m.ice,.015,0,tilt,7,.017+.036*h)
        if(j===0&&fancy)k.ball(X,base+.091-h,Z,.007,.012,.007,m.ice,7)
      }
    }
    for(let i=0;i<l;i+=.59)k.box(i-l*.5+.15,base-.18,dir*(half-.45),.112,.133,.856,m.timber,dir*a)
    const gable=new T.Shape()
    gable.moveTo(-d*.5,0);gable.lineTo(d*.5,0);gable.lineTo(0,rise);gable.lineTo(-d*.5,0)
    const tri=new T.ShapeGeometry(gable)
    const tuv=tri.attributes.uv
    for(let i=0;i<tuv.count;i++)tuv.setXY(i,tuv.getX(i)*.366,tuv.getY(i)*.366)
    k.add(tri,m.brick,dir*(w*.5-.02),base-.026,0,0,dir*Math.PI*.5)
  }
}
function farmhouse(scene,c,g,chimneys,x,z,rot,variant=0,own=false){
  const {m}=c
  function footing(f){
    if(own)return 0
    let y=f.foundation(x,z,0)-.087
    const turn=Math.abs(sin(rot))>.7
    for(let i=-5;i<=5;i++)for(let j=-3;j<=3;j++)
      y=Math.max(y,f.foundation(x+(turn?j:i),z+(turn?i:j))-.279)
    return y
  }
  const y=footing(g.snow),shift=g.survey?y-footing(g.survey):0
  const shell=dwelling(g,x,y,z,rot,own)
  const k=c.kit(scene,x,y,z,rot)
  const homeSite=k.site(own?'老牛圈村 · 正房':'农家小院',{house:true,own,shift,boxes:shell.row.boxes||[shell.row.box],floor:y+.339})
  shell.zone=homeSite
  const rng=random(Math.round(24000+x*106+z*31))
  const w=10.86,h=3.78,d=6.74
  const wall=variant===1?m.plaster:variant===2?m.darkbrick:m.brick
  for(const sign of [-1,1]){
    shell.wall(k,sign*w*.5,h*.5-.081,0,.274,h+.39,d,wall)
    // Cut a 2.91 × 1.411 opening out of the facade itself.
    const lo=1.961-1.411/2,hi=1.961+1.411/2
    shell.wall(k,sign*3.127,(lo+.75)/2,d*.5,4.65,lo-.75,.324,wall)
    shell.wall(k,sign*3.127,(hi+h)/2,d*.5,4.65,h-hi,.324,wall)
    shell.wall(k,sign*1.2305,1.961,d*.5,.857,1.411,.324,wall)
    shell.wall(k,sign*5.0105,1.961,d*.5,.883,1.411,.324,wall)
    shell.wall(k,sign*3.127,.375,d*.5+.024,4.65,.75,.376,m.darkbrick)
    shell.wall(k,sign*(w*.5+.076),.34,0,.253,.81,d,m.darkbrick)
    for(let j=0;j<4;j++)k.box(sign*(w*.5+.022),1.1+j*.743,d*.5,.371,.194,.365,m.plaster)
    pane(k,m,sign*3.114,1.961,3.54,2.91,1.411,own,variant!==2||sign===1)
    if(own||variant===0||variant===1&&sign<0)lantern(k,m,sign*1.351,2.89,4.041,own?1.015:.827)
  }
  shell.wall(k,0,h/2,-3.33,w,h+.44,.265,wall)
  k.box(0,3.202,3.37,1.77,1.31,.32,wall)
  k.mark({name:'地板',mode:'protected',material:'wood'})
  k.box(0,.133,.03,w,.412,d,m.floor)
  k.mark()
  k.box(0,.112,3.853,2.78,.328,1.144,m.plaster,0,0,0,.038)
  for(const dir of [-1,1])k.box(dir*.857,1.433,3.52,.185,2.367,.313,m.timber)
  k.box(0,2.633,3.549,1.934,.18,.256,m.timber)
  if(own||variant!==2)for(const d of [-1,1])k.sign(d>0?'福满家门万事兴':'春回大地百花开',d*1.017,1.537,3.689,.257,2.342,'#ffbe44','#c4110a')
  k.sign(own?'平 安 喜 乐':variant===0?'五 福 临 门':variant===1?'春 满 人 间':'家 和 业 兴',0,2.907,3.61,1.93,.331,'#ffcc60','#b51206',true)
  k.box(0,3.643,3.645,w+.56,.138,.126,m.timber)
  if(own)k.sign('老牛圈村  08',1.696,2.393,3.58,.639,.284,'#eaf4f6','#125270',true)
  if(!own){
    k.box(0,-.433,0,w+.21,1.017,d+.244,m.darkbrick)
    const entry=shell.section(0,1.429,3.47,1.62,2.377,.118,{mode:'door',name:'木门',material:'wood',density:269})
    k.mark(entry,'plank')
    k.box(0,1.429,3.47,1.62,2.377,.165,m.teal)
    k.mark(entry,'trim')
    k.box(0,1.665,3.558,.676,.676,.013,0xb81e0a,0,0,Math.PI/4);k.sign('福',0,1.665,3.569,.615,.615,'#ffdc67',null)
    k.mark()
    workroom(k,m,variant,shell.section)
  }
  const rise=own?1.47:1.107+rng()*.85
  roof(k,m,w,d,h,rise,rng,own,true)
  roofHardware(k,m,rng,own,variant,rise)
  k.box(3.87,4.94,.31,.696,3.315,.653,m.darkbrick)
  k.box(3.87,6.53,.31,.853,.173,.811,m.plaster)
  k.cyl(3.87,6.822,.31,.25,.524,iron)
  k.cyl(3.87,7.067,.31,.307,.081,m.snow)
  chimneys.push(homeSite.chimney={x:x+cos(rot)*3.87+sin(rot)*.31,z:z+cos(rot)*.31-sin(rot)*3.87,y:y+7.12,own})
  // Loose harvest on the main house is attached separately to the fascia.
  if(!own&&variant===0)for(const sign of [-1,1])for(let j=0;j<7;j++){
    const u=(4.553+j*.127)*sign
    const r=.31+rng()*.49
    k.beam([u,3.481,3.674],[u,2.51-r,3.674],.014,0x6e5124)
    for(let a=0;a<5;a++){
      const v=3.24-r*.55-.161*a
      k.cyl(u+.038*(a%2),v,3.71,.049,.246,sign<0?(a%2?0xe59b12:0xefbb3a):(a%2?0xc91508:0x930603),.25,0,.166*(a%2?1:-1),7,.019)
    }
  }
  if(own){
    k.box(0,3.575,0,10.82,.123,6.69,m.timber)
    for(let i=-4;i<=4;i++)k.box(i*1.113,3.39,0,.219,.246,6.71,m.oak)
  }
  k.finish()
  if(own)k.root.shell=shell
  return k.root
}
function fence(k,m,x0,z0,x1,z1,rng,stone=false){
  const dx=x1-x0,dz=z1-z0,len=Math.hypot(dx,dz)
  const yaw=dx?0:Math.PI*.5,row={panels:[]}
  const zone=k.site(stone?'砖院墙':'木栅栏',{fence:true,row})
  row.zone=zone.id
  const count=Math.ceil(len/2.78),span=len/count
  const pier=stone?.504:.209
  function part(u,width,depth,post){
    const x=x0+dx*u/len,z=z0+dz*u/len
    const tag={mode:stone?'wall':'picket',material:stone?'brick':'wood',
      name:stone?post?'砖垛':'院墙':post?'木桩':'栅栏',row,x,z,w:dx?width:depth,d:dx?depth:width}
    row.panels.push(tag)
    const y=post?1.72:stone?1.568:1.438+rng()*.161
    const lean=post||stone?0:rng()*.076-.038
    const base=stone?-.072:0
    k.mark(tag,stone?'wall':'slat')
    k.box(x,(y+base)*.5,z,width,y-base,depth,stone?post?m.darkbrick:m.brick:m.timber,0,yaw,lean)
    const snow=stone?.154:post?.132:.084,r=stone?.065:post?.056:.035
    k.mark(tag,'cover','snow')
    k.box(x,y+snow*.25,z,width+(post?.061:stone?0:.034),snow,depth+(stone?.114:.048),m.snow,0,yaw,lean,r)
    if(!stone&&!post){
      k.mark(tag,'tie')
      for(const h of [.671,1.217])
        k.box(x+(dx?0:.075),h,z+(dx?.075:0),width+.056,.09,.065,m.timber,0,yaw)
    }
    k.mark()
  }
  for(let j=0;j<=count;j++){
    part(j*span,pier,pier,true)
    if(j===count)break
    const n=stone?Math.max(1,Math.round((span-pier)/.981)):Math.round((span-pier)/.224)
    const step=(span-pier)/n
    for(let i=0;i<n;i++)part(j*span+pier*.5+(i+.5)*step,stone?step:step-.055,stone?.331:.103,false)
  }
  k.site()
  return row
}
function yardProps(scene,c,g,shell){
  const {m}=c,k=c.kit(scene)
  const door=c.kit(scene,13.226,.343,3.413)
  const entry={mode:'door',home:true,name:'木门',material:'wood',density:385,boundary:g.boxes.find(b=>b.tag==='door')}
  door.mark(entry,'plank')
  for(let i=0;i<5;i++)door.box(.156+.31*i,1.113,0,.309,2.226,.064,m.teal,0,0,0,.004)
  for(const d of [-1,1]){
    door.mark(entry,'brace')
    for(const y of [.27,.986,2.068])door.box(.774,y,d*.052,1.533,.106,.043,m.timber)
    door.mark(entry,'trim','metal')
    door.cyl(1.375,1.11,d*.114,.059,.109,amber,Math.PI/2)
    door.box(1.278,1.11,d*.164,.264,.05,.06,iron)
  }
  door.mark(entry,'trim','wood')
  door.box(.771,1.532,.044,.643,.643,.012,0xb51b07,0,0,Math.PI/4);door.sign('福',.771,1.532,.051,.624,.624,'#ffd977',null)
  door.finish()
  const rng=random(73)
  for(const [x,z,a,b,brick] of [[4.62,-6.3,4.62,7.56,1],[4.62,12.793,4.62,16,1],[4.62,16,23.95,16],[23.95,16,23.95,10.74],[23.95,6.3,23.95,-6.3],[4.62,-6.3,23.95,-6.3]]){
    const row=fence(k,m,x,z,a,b,rng,brick)
    row.box=g.box((x+a)*.5,(z+b)*.5,Math.abs(a-x)+.27,Math.abs(b-z)+.27)
  }
  for(const z of [7.56,12.79]){
    k.site('院门砖垛')
    k.box(4.62,1.42,z,.745,2.84,.745,m.darkbrick)
    k.box(4.62,2.89,z,1.074,.244,1.074,m.tile)
    k.box(4.62,3.048,z,1.116,.214,1.116,m.snow,0,0,0,.083)
    k.beam([4.62,2.82,z],[5.68,2.82,z],.041,rust)
    lantern(k,m,5.5,2.104,z,1)
    k.sign('迎春',4.999,1.66,z,.391,1.241,'#ffcc61','#b2170b',false,Math.PI/2)
  }
  k.site()
  mailbox(k,m,g)
  farmTools(k,m,g,rng)
  homeFurnishings(k,m,g,rng,shell)
  // Raised masonry kang, quilts, red enamel basin and newspapers on the wall.
  const kang=k.site('火炕',{floor:.34,fixture:'bed'})
  k.mark({mode:'protected',name:'火炕'})
  k.box(10.243,.755,-1.799,2.838,.852,2.62,m.brick)
  k.box(10.243,1.198,-1.799,2.99,.16,2.769,m.floor)
  k.box(10.243,1.299,-1.799,2.856,.092,2.714,0xb85135,0,0,0,.045)
  for(let j=0;j<6;j++)k.box(10.243,1.347,-2.893+j*.462,2.883,.012,.049,0xc8a85f)
  for(let i=0;i<3;i++)k.box(9.414,1.443+i*.171,-1.641,1.031,.17,2.14,[red,blue,rust][i],0,0,0,.079)
  kang.boxes.push(g.box(10.243,-1.799,2.838,2.62))
  k.site()
  const table={mode:'free',name:'方桌',link:'dinner',material:'wood',density:298,boundary:g.box(14,-2.32,2.273,1.242)}
  k.mark(table,'seat')
  k.box(14,1.083,-2.32,2.273,.083,1.232,m.oak,0,0,0,.01)
  k.mark(table,'leg')
  for(const d of [-1,1])for(const a of [-1,1])k.box(14+d*.976,.691,-2.32+a*.464,.089,.699,.087,m.timber)
  const basin={mode:'free',name:'搪瓷盆',shadow:1.126,link:'dinner',layer:1,material:'tin',density:39}
  k.mark(basin,'vessel')
  k.cyl(14.45,1.23,-2.44,.218,.2,cream,0,0,0,24,.292)
  k.mark(basin,'trim')
  k.cyl(14.45,1.331,-2.44,.309,.032,red)
  k.cyl(14.45,1.352,-2.44,.269,.012,0xdfebde)
  k.mark()
  const cupboards=k.site('灶间木架',{floor:.34})
  k.box(14.2,2.04,-3.147,1.436,1.267,.074,m.oak)
  const frame={x:14.2,y:2.05,z:-3.099,site:cupboards}
  frame.material=k.sign('瑞雪丰年',frame.x,frame.y,frame.z,1.33,1.17,'#c62314','#f4deae',true)
  for(let i=0;i<4;i++){
    const link='shelf'+i
    k.mark({name:'碗架隔板',mode:'panel',material:'wood',link})
    k.box(18.526,.921+i*.567,-2.02,1.194,.072,2.37,m.timber)
    for(let j=0;j<3;j++){
      const z=-2.738+j*.655,y=1.168+i*.567
      const pot={mode:'free',name:'瓦罐',shadow:.959+i*.567,material:'china',link,layer:1,density:167}
      k.mark(pot,'vessel')
      k.cyl(18.189,y,z,.189,.416,j%2?0x7a4b30:0x583c2e,0,0,0,14,.146)
      k.mark(pot,'trim')
      k.cyl(18.189,y+.206,z,.168,.027,0xae6c43,0,0,0,14)
      k.cyl(18.189,y+.227,z,.05,.031,m.oak)
    }
    k.mark()
  }
  cupboards.boxes.push(g.box(18.6,-2,1.4,2.524))
  k.cyl(14,3.046,0,.016,.757,iron)
  k.cyl(14,2.72,0,.34,.174,0x196e64,0,0,0,24,.083)
  k.ball(14,2.617,0,.098,.136,.098,m.lamp)
  const light=new T.PointLight(0xffc47b,9,8,1.48)
  light.position.set(14,2.531,0);scene.add(light)
  k.mark({mode:'protected',name:'灶台'})
  const hearth=k.site('砖灶',{floor:.34,fixture:'stove'})
  brickRange(k,m,colors)
  hearth.boxes.push(g.box(18.089,1.431,1.57,1.8))
  const hearthRock=k.site('院里火塘',{fixture:'pit'})
  // Outdoor fire ring and water pump.
  const px=16.83,pz=9.66
  k.cyl(px,.188,pz,.833,.358,0x26282b,0,0,0,24)
  for(let i=0;i<13;i++){
    const a=i*TAU/13
    k.box(px+.789*sin(a),.293,pz+.789*cos(a),.379,.503,.239,m.darkbrick,0,a,0,.027)
  }
  for(const d of [-1,1]){
    k.beam([px+d*.626,.328,pz+.385],[px,1.82,pz],.029,iron)
    k.beam([px+d*.626,.328,pz-.385],[px,1.82,pz],.029,iron)
  }
  k.beam([px,1.82,pz],[px,1.36,pz],.017,iron)
  hearthRock.boxes.push(g.box(px,pz,1.457,1.473))
  k.mark()
  const well=c.kit(scene,20.36,0,6.85,-.976)
  const pumpSite=well.site('压水井',{fixture:'pump'})
  well.mark({mode:'protected',name:'压水井',material:'metal'})
  well.cyl(0,.342,0,.714,.67,m.darkbrick,0,0,0,24)
  well.cyl(0,.676,0,.762,.135,m.snow,0,0,0,24)
  well.cyl(0,1.077,0,.114,.922,0x296050)
  well.cyl(0,1.557,0,.141,.238,0x20605b)
  well.pipe([[0,1.317,0],[0,1.32,.289],[0,1.265,.413],[0,1.14,.427]],.054,0x21524d)
  for(const h of [.792,1.142,1.396,1.647])well.cyl(0,h,0,.134,.041,m.sheet,0,0,0,18)
  well.cyl(0,1.665,0,.051,.348,m.metal,0,0,Math.PI*.5)
  const lever=c.kit(well.root,0,1.667,0)
  lever.beam([0,0,.036],[0,.371,-.834],.029,m.sheet,10,.037)
  lever.cyl(0,.361,-.82,.043,.382,m.oak,0,0,Math.PI*.5,12)
  lever.finish()
  well.cyl(0,.889,.455,.162,.31,grey,0,0,0,16,.185)
  well.cyl(0,1.046,.455,.177,.02,0x18272f)
  well.pipe([[-.173,1.028,.456],[-.141,1.086,.643],[0,1.113,.681],[.141,1.086,.643],[.173,1.028,.456]],.008,m.metal)
  const stream=c.kit(well.root)
  stream.site(false)
  const liquid=c.std({color:0x94c5cb,metalness:.38,roughness:.076,transparent:true,opacity:.777})
  stream.cyl(0,1.097,.433,.022,.112,liquid,0,0,0,14,.036)
  stream.cyl(0,1.057,.455,.163,.008,liquid,0,0,0,24)
  stream.finish(false)
  const droplets=[]
  for(let i=0;i<13;i++){
    const p=c.kit(stream.root)
    p.ball(0,0,0,.006,.011,.006,m.ice,6)
    droplets.push(p.finish(false))
  }
  const pump=t=>{
    const elapsed=t-(g.pumpedAt??-11)
    const working=elapsed<1.41&&!g.county?.broken.has('pump')
    lever.root.rotation.x=working?-.617*Math.sin(Math.PI*elapsed/.705)**2:0
    stream.root.visible=working&&elapsed>.151
    if(!stream.root.visible)return
    for(const [j,o] of droplets.entries()){
      const a=j*TAU/13,s=(elapsed*3.74+j*.713)%1
      o.position.set(.157*s*Math.sin(a),1.065+.243*s*(1-s),.439+.148*s*Math.cos(a))
    }
  }
  well.finish();pumpSite.boxes.push(g.box(20.36,6.85,1.21,1.21))
  k.finish()
  return {door:door.root,light,pump,frame}
}
function buildings(scene,c,g){
  const {m}=c,items=[]
  const shed=c.kit(scene,21.75,0,13.9,Math.PI)
  const shedSite=shed.site('柴房')
  for(const u of [-1.85,1.85])for(const z of [-1.06,1.06])shed.box(u,1.318,z,.182,2.655,.182,m.timber)
  for(let j=0;j<7;j++)shed.box(0,.371+j*.279,-1.084,3.74,.244,.141,m.timber)
  roof(shed,m,3.9,2.39,2.73,.776,random(87),false)
  for(let j=0;j<5;j++)for(let i=0;i<9;i++){
    const x=-1.52+i*.342+(j%2)*.14
    shed.cyl(x,.53+j*.28,-.25,.166,1.3,m.bark,Math.PI/2,0,0,10)
    shed.cyl(x,.53+j*.28,.414,.142,.024,m.roundwood,Math.PI/2,0,0,10)
  }
  shed.sign('柴 房',0,2.509,1.183,1.2,.455,'#ffe399','#4c3221',true)
  items.push(shed.finish())
  shedSite.boxes.push(g.box(21.75,13.9,4,2.43,2))
  const garage=c.kit(scene,-11,0,12,Math.PI*.5)
  const garageSite=garage.site('老牛圈农机站',{floor:.479})
  for(const d of [-1,1]){
    garage.box(d*4.106,2.247,0,.36,4.74,7.3,m.brick)
    garage.box(d*3.76,2.29,3.634,.371,4.62,.515,amber)
    lantern(garage,m,d*3.593,3.662,4.087,1.3)
  }
  garage.box(0,2.29,-3.69,8.4,4.67,.28,m.brick)
  garage.box(0,4.253,3.69,8.22,1.051,.18,0x315365)
  garage.sign('老牛圈农机站',0,4.298,3.818,5.236,.866,'#f2e6bd','#1f5262',true)
  garage.box(0,.306,0,8.3,.347,7.46,m.plaster)
  roof(garage,m,8.76,7.85,4.924,1.43,random(33),true)
  for(let i=0;i<7;i++)garage.cyl(-2.6,.674+i*.294,-2.371,.832,.281,0x141b22)
  items.push(garage.finish())
  garageSite.boxes.push(g.box(-14.69,12,.39,8.43,3))
  for(const d of [-1,1])garageSite.boxes.push(g.box(-11,12+d*4.1,7.3,.35,3))
  const greenhouse=growHouse(scene,c,g)
  items.push(greenhouse.root)
  items.update=greenhouse.update
  const store=c.kit(scene,13.94,0,-21.6,-Math.PI/2)
  const supply=store.site('供销社',{floor:.225,store:true})
  store.box(0,2.04,-3.466,11.26,4.23,.278,m.plaster)
  store.box(0,.062,0,11.26,.326,7.21,m.floor)
  store.box(0,3.635,3.466,11.26,1.072,.278,m.plaster)
  for(const sign of [-1,1]){
    store.box(sign*5.49,2.04,0,.28,4.23,7.21,m.plaster)
    store.box(sign*3.415,.455,3.466,4.428,.919,.278,m.darkbrick)
    store.box(sign*3.415,2.985,3.466,4.428,.34,.278,m.plaster)
    for(const xx of [1.589,5.276])store.box(sign*xx,1.863,3.466,.805,1.91,.278,m.plaster)
    for(let i=0;i<4;i++){
      store.box(sign*4.83,.68+i*.644,-1.17,.946,.078,3.905,m.oak)
      for(const t of [-1,1])store.box(sign*4.83,.99+i*.644,-1.17+t*1.831,.916,.64,.118,m.timber)
      for(let j=-2;j<=2;j++){
        const pack={name:'搪瓷罐',mode:'free',material:'tin',density:141}
        store.mark(pack,'vessel')
        store.cyl(sign*4.534,.885+i*.644,-1.17+j*.614,.177,.329,[0x4d7863,0x9d3425,0xc3a976][(i+j+3)%3])
        store.mark(pack,'trim')
        store.cyl(sign*4.534,1.061+i*.644,-1.17+j*.614,.183,.034,m.metal)
        store.mark()
      }
    }
  }
  store.box(0,1.684,3.65,2.454,2.892,.25,m.teal)
  for(const d of [-1,1]){
    pane(store,m,d*3.451,1.87,3.648,2.944,1.881)
    lantern(store,m,d*4.98,3.082,4.26,1.22)
  }
  store.box(0,3.91,3.736,10.574,1.06,.37,red)
  store.sign('老牛圈村供销社',0,3.877,3.961,8.49,.923,'#fff5bd','#bd230d',true)
  roof(store,m,11.7,7.43,4.66,1.559,random(9),true)
  items.push(store.finish())
  supply.boxes.push(g.box(13.94,-21.6,7.27,11.23,5))
  return items
}
function streets(scene,c,g){
  const {m}=c,k=c.kit(scene),rng=random(618)
  const points=[]
  for(let s=2;s<g.road.length;s+=21){
    const {x,z,yaw}=g.road.at(s,-4.53),y=g.snow.foundation(x,z,0)
    const pole=k.site('路灯杆',{pole:true,shift:g.groundShift(x,z)})
    k.cyl(x,y+4,z,.158,8.45,m.plaster,0,0,0,10,.102)
    k.box(x,y+7.553,z,2.05,.118,.156,m.timber)
    for(let i=-1;i<=1;i++){
      k.cyl(x+.852*i,y+7.724,z,.049,.314,iron)
      k.cyl(x+.852*i,y+7.862,z,.091,.111,cream)
    }
    const dx=cos(yaw)*1.63,dz=sin(yaw)*1.63
    k.beam([x,y+5.32,z],[x+dx,y+6.028,z+dz],.047,steelColor)
    k.box(x+dx,y+6,z+dz,.714,.162,.34,grey,0,-yaw)
    k.box(x+dx,y+5.91,z+dz,.681,.074,.302,m.lamp,0,-yaw)
    points.push({x,y,z,pole})
    pole.lamp={x:x+dx,y:y+5.85,z:z+dz}
    pole.boxes.push(g.box(x,z,.264,.264))
  }
  // The house drop connects the left eaves insulator to the nearest pole.
  const span=p=>(p.x+.852-8.72)**2+(p.z-4.02)**2
  const post=points.reduce((a,b)=>span(a)<span(b)?a:b)
  const lead=[]
  for(let n=0;n<=10;n++){
    const u=n*.1
    lead.push([8.72+(post.x+.852-8.72)*u,3.44+(post.y+7.88-3.44)*u-5.06*u*(1-u),4.02+(post.z-4.02)*u])
  }
  k.site('入户线',{cable:[c.zones.find(z=>z.own),post.pole],paths:[lead]})
  k.pipe(lead,.014,black,18)
  for(let i=0;i<points.length;i++){
    const a=points[i],b=points[(i+1)%points.length]
    const line=k.site('架空线',{cable:[a.pole,b.pole],paths:[]})
    for(let j=-1;j<=1;j++){
      const u=.85*j
      const path=[[a.x+u,a.y+7.88,a.z],[(a.x+b.x)*.5+u,(a.y+b.y)*.5+6.91+j*.061,(a.z+b.z)*.5],[b.x+u,b.y+7.88,b.z]]
      line.paths.push(path)
      k.pipe(path,.018,black,12)
    }
  }
  const granary=k.site('玉米楼子')
  // A ventilated corn store and the split-rail fence across the lane.
  for(const d of [-1,1])for(const a of [-1,1])k.box(-8+d*1.3,1.472,-9+a*3.06,.119,2.994,.132,grey)
  k.box(-8,1.82,-9,2.41,1.732,6.1,0xb5741e)
  for(let j=0;j<20;j++)for(let i=0;i<8;i++)k.cyl(-6.743,1.075+i*.211,-11.921+j*.301,.087,.293,rng()>.6?0xefba34:0xc88a19,Math.PI*.36,0,.46,6,.061)
  for(let i=0;i<21;i++)k.box(-6.61,1.877,-12+i*.3,.046,2.12,.026,grey)
  for(let i=0;i<6;i++)k.box(-6.59,.985+i*.374,-9,.04,.038,6.1,iron)
  k.box(-8,3.048,-9,3.17,.108,6.597,m.sheet)
  k.box(-8,3.206,-9,3.242,.24,6.663,m.snow,0,0,0,.104)
  granary.boxes.push(g.box(-8,-9,2.89,6.34))
  const row=fence(k,m,-6.1,-26,-6.1,-12.83,rng)
  row.box=g.box(-6.1,-19.446,.24,13.17)
  k.finish()
}
const steelColor=0x687782
export function village(scene,c,g){
  const {m}=c,chimneys=[],homes=[]
  homes.push(farmhouse(scene,c,g,chimneys,14,0,0,0,true))
  const props=yardProps(scene,c,g,homes[0].shell),items=buildings(scene,c,g)
  streets(scene,c,g)
  const candles=lanternLight(scene,c,g)
  for(const [x,z,r,v] of farmsteads){
    homes.push(farmhouse(scene,c,g,chimneys,x,z,r*Math.PI*.5,v))
  }
  const walk=c.kit(scene)
  for(const [x,z] of [[9.95,8.06],[18.42,11.87]]){
    const lanternPost=walk.site('院灯')
    lanternPost.lamp={x,y:1.594,z}
    walk.cyl(x,.853,z,.057,1.69,m.teal)
    walk.cyl(x,1.544,z,.147,.293,m.lamp,0,0,0,8)
    walk.cyl(x,1.36,z,.172,.081,m.teal)
    for(let i=0;i<4;i++){
      const a=i*TAU/4
      walk.cyl(x+.144*sin(a),1.541,z+.144*cos(a),.015,.314,m.teal)
    }
    walk.cyl(x,1.765,z,.234,.181,m.teal,0,0,0,8,.056)
    walk.cyl(x,1.822,z,.241,.168,m.snow,0,0,0,8,.055)
    lanternPost.boxes.push(g.box(x,z,.17,.17,2))
  }
  c.m.lantern.emissiveIntensity=.142
  c.m.glass.emissiveIntensity=.21
  walk.finish(false)
  return {homes,chimneys,items,frame:props.frame,update(dt,low){
    const p=g.viewer
    for(const root of homes)root.visible=(root.position.x-p.x)**2+(root.position.z-p.z)**2<(low?4536:8000)
    props.pump(g.time)
    props.door.rotation.y=damp(props.door.rotation.y,g.door?1.63:0,9.6,dt)
    props.light.intensity=g.county?.broken.has('ceiling')?0:g.level>=2?13:6.8
    walk.root.visible=g.level>=2
    for(let i=0;i<4;i++)items[i].visible=g.level>i+1
    if(g.level>=4)items.update()
    g.lanternBounce=candles(dt,low)
  }}
}

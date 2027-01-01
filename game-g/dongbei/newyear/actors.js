import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {bundled} from '../people.js'
import {packMarketBasket} from './market-basket.js'
import {streetCrowd} from './market-people.js'
import {greeting} from './greeting.js'
import {photoPose} from './portrait.js'
import {deliverTo} from './handoff.js'
import {steaming} from '../simmering.js'
import {mouthAt} from '../phrasing.js'
import {angle} from '../../snow/road.js'
import {dancePose,silkFan} from './yangge.js'
import {table,stall,elder,dist} from './geography.js'
import {lamp,red,ink,gold,placeSettings} from './props.js'
import {supperPose,setTable} from './supper.js'
import {stations} from './lanterns.js'
import {wishes} from './wishes.js'
import {lines,finished,lots,rankName} from './almanac.js'

const {PI,sin,cos}=Math

function dressing(scene,c,g){
  const {m}=c,y=g.year
  const cornice=c.kit(scene),bundle=c.kit(scene)
  const tassels=stations.map(p=>{
    const prop=g.holiday.buildings.districtLanterns[p.i]
    const k=c.kit(scene,p.post.x,prop.floor,p.post.z,p.a)
    for(let i=-3;i<=3;i++)
      k.beam([.588*p.sign+i*.009,1.786,0],[.588*p.sign+i*.029,1.193+.035*cos(i),.012*sin(i)],.012,gold)
    k.cyl(.588*p.sign,1.728,0,.07,.082,red)
    k.sign('福',.588*p.sign,1.341,.048,.232,.232,'#fff1b9','#ad1711',true,0,PI*.25)
    return {node:k.finish(),prop}
  })
  const badges=lots.map((p,i)=>[2,3].map(n=>{
    const k=c.kit(scene,p.x,g.snow.height(p.x,p.z),p.z)
    const x=-1.086,z=1.136
    k.box(x,1.611,z,.504,.618,.043,0x88210e)
    k.sign(rankName[n],x,1.616,z+.031,.495,.589,'#fff1b1','#a21c0e',true)
    for(const d of [-1,1])k.box(x+d*.22,1.981,z,.021,.256,.016,gold)
    for(let j=0;j<n;j++)k.ball(x+.108*(j-(n-1)/2),1.227,z,.043,.037,.044,gold)
    return k.finish(false)
  }))
  const tableY=g.holiday.buildings.desk.floor+.864
  const meal=c.kit(scene,table.x,tableY,table.z)
  const {stew}=setTable(c,meal)
  placeSettings(meal)
  meal.finish()
  // Window cutouts and the three sets of handwritten couplets.
  const home=g.county.all.find(z=>z.own)
  const zero=home.root.position.y
  const paper=[]
  for(let n=0;n<3;n++){
    const group=[]
    for(let j=0;j<3;j++){
      const k=c.kit(scene,14,zero,0),v=j===2
      k.sign(lines[n][j],v?0:j?-1.017:1.017,v?2.946:1.539,v?3.657:3.714,v?2.118:.303,v?.385:2.404,'#ffd578','#c8180d',true)
      group.push(k.finish(false))
    }
    paper.push(group)
  }
  for(const d of [-1,1])for(let j=0;j<2;j++){
    const x=14+d*(2.703+j*.758)
    cornice.sign('福',x,zero+1.832,3.717,.323,.323,'#ffc35e','#b92315',true,0,PI*.25)
  }
  cornice.finish(false)
  // The old couplets are still on their original meshes and keep their
  // save IDs. Hide only the matching printed faces while pasting new ones.
  const old=[]
  for(const b of g.physics.book.batches.values()){
    for(const r of b.rows){
      const d=r.desc
      if(d.zone===home&&d.shape==='paper'&&(d.h===2.342||d.w===1.93))old.push([b.mesh,d.h===2.342?d.x>0?0:1:2])
    }
  }
  const charms=[]
  for(const d of [-1,1]){
    const from=[14+d*5.18,zero+3.578,3.833],to=[d===-1?4.62:23.945,3.316,15.893]
    bundle.cyl(to[0],1.734,to[2],.058,3.46,m.bark)
    const p=t=>from.map((n,i)=>n+(to[i]-n)*t-(i===1?.54*sin(PI*t):0))
    for(let i=0;i<12;i++){
      const a=p(i/12),b=p((i+1)/12)
      bundle.beam(a,b,.014,ink,5)
      if(i%2)lamp(bundle,m,a[0],a[1]-.31,a[2],.639)
      else if(i===0)bundle.box(a[0],a[1]-.166,a[2],.254,.326,.008,red,0,d*-.777,.063)
      else{
        const index=charms.length,k=c.kit(scene,...a,-d*1.133)
        k.root.name='福签 · '+wishes[index][0]
        k.pipe([[0,0,0],[0,-.161,0],[0,-.304,0]],.007,gold,5)
        k.box(0,-.394,0,.286,.408,.012,0xad160d)
        for(const v of [-1,1]){
          k.sign(wishes[index][0],0,-.381,v*.009,.261,.333,'#ffdc77','#ad160d',true,v>0?0:PI)
          k.box(0,-.394+v*.21,0,.302,.029,.024,m.gilt)
        }
        for(let j=-2;j<=2;j++)
          k.beam([0,-.599,0],[j*.027,-.79+.016*cos(j),0],.008,gold,5)
        const node=k.finish(false)
        node.visible=false;charms.push(node)
      }
    }
  }
  bundle.finish()
  const tin=c.kit(scene,13.51,g.snow.height(13.51,23.61)-.035,23.69,-.231)
  tin.box(0,.091,0,.367,.149,.251,0x9e2919,0,0,0,.025)
  tin.box(0,.172,0,.376,.031,.256,m.gilt,0,0,0,.012)
  tin.box(0,.187,0,.32,.009,.208,red)
  tin.sign('五 仁',0,.088,.128,.236,.079,'#f6ce8c','#8d130c',true)
  tin.cyl(0,.201,0,.072,.009,gold)
  tin.cyl(0,.209,0,.054,.009,red)
  tin.finish()
  const glow=new T.Mesh(new T.RingGeometry(.271,.289,42),new T.MeshBasicMaterial({color:0xffdb8b,transparent:true,side:T.DoubleSide,depthWrite:false}))
  glow.rotation.x=-PI*.5;glow.position.y=.024;tin.root.add(glow)
  const spare=c.kit(scene,table.x,tableY-.083,table.z)
  spare.box(0,.018,0,1.667,.093,1.667,m.oak)
  for(const d of [-1,1])for(const f of [-1,1])spare.box(d*.68,-.41,f*.68,.088,.81,.088,m.oak)
  spare.finish()
  return (t,mode,seated)=>{
    const intro=mode==='welcome',near=dist(g.viewer,table)<48||intro
    for(let j=0;j<tassels.length;j++){
      const {node,prop}=tassels[j]
      node.visible=!!(y.lamp&1<<j)&&!prop.opened&&dist(g.viewer,stations[j])<48
    }
    for(let i=0;i<lots.length;i++){
      const variant=y.lots[i]-1
      for(let n=2;n<=3;n++){
        const badge=badges[i][n-2]
        badge.visible=y.ranks[i]===n&&dist(g.viewer,lots[i])<39&&!g.holiday.buildings.plotSites[i][variant]?.opened
        if(badge.visible&&variant===3){
          badge.position.x=lots[i].x+1.08
          badge.position.z=lots[i].z-1.017
        }
      }
    }
    const homeUp=(y.started||intro)&&near&&!home.opened
    const arch=g.holiday.buildings.gate
    if(near)arch.root.visible=arch.present()
    bundle.root.visible=near&&(y.started||intro)
    for(let i=0;i<charms.length;i++){
      const f=charms[i]
      f.visible=bundle.root.visible&&!!(y.wishes&1<<i)
      if(f.visible)f.rotation.z=.062*sin(1.937*t+i*.68)+.052*cos(1.611*t+i)
    }
    const picture=mode==='dinner'&&!seated||mode==='portrait'
    const scars=g.holiday.buildings.desk.opened
    meal.root.visible=near&&(picture||finished(y,'dinner')&&!scars&&(!mode||mode==='welcome'))
    if(meal.root.visible)stew(t,picture?.251:0,null,t,dist(g.viewer,table))
    spare.root.visible=scars&&!seated&&['dinner','portrait','wrap','bun','join','borrow'].includes(mode)
    tin.root.visible=y.shed>=100&&!finished(y,'box')&&near
    if(tin.root.visible){
      tin.root.position.y=g.snow.height(13.51,23.69)-.02
      glow.material.opacity=.622+.253*cos(t*4)
    }
    const pasted=mode==='paste'||finished(y,'paste')||y.stuck>0
    for(const [mesh,j] of old)if(!home.opened)mesh.visible=!pasted
    for(let n=0;n<3;n++)for(let j=0;j<3;j++){
      const group=paper[n][j]
      group.visible=near&&n===y.paper&&y.stuck>j&&(homeUp||arch.present()&&!arch.opened)
      if(group.visible){
        group.position.z=homeUp?0:j===2?1.554:1.488
        group.position.y=homeUp?zero:arch.floor-(j===2?.129:0)
      }
    }
    cornice.root.visible=homeUp&&finished(y,'paste')
  }
}

export function villagersAtNewYear(scene,c,tex,g){
  const y=g.year,h=g.holiday
  const zhao=new T.Group(),self=new T.Group()
  scene.add(zhao,self)
  self.perform=bundled(c,self,5,tex)
  self.name='老陆家的孩子';self.visible=false
  zhao.perform=bundled(c,zhao,3,tex);zhao.name='赵叔'
  const welcome=greeting(g,zhao)
  const residents=[zhao,...[2,4,0,1].map(i=>g.residents.find(r=>r.role===i))]
  // Keep the speaker's position available to the shared listener even
  // during a camera cut to the table or to the far end of a delivery.
  h.speakers=residents
  zhao.role=3;self.role=5
  const picture=photoPose(g,[...residents,self].sort((a,b)=>a.role-b.role))
  g.residents.push(zhao,self)
  const parcels=[0,1,2].map(i=>{
    const k=c.kit(scene)
    if(i===0)for(let j=0;j<3;j++)k.box(0,.047*j,.026*(j%2),.546,.046,.116,c.m.oak,0,j*.069,0,.008)
    if(i===1)for(const d of [-1,1])for(let j=0;j<2;j++)k.box(d*.097,.068*j,0,.191,.066,.131,c.m.darkbrick,0,0,0,.009)
    if(i===2)for(let j=0;j<4;j++){
      k.add(new T.TorusGeometry(.128,.014,7,28),c.m.metal,0,.032*j,0,PI/2)
    }
    for(const d of [-1,1])k.box(d*.111,.04,0,.012,.167,i===2?.201:.164,0xd2ae76)
    const node=k.finish()
    node.name=['捆好的木方','回收的青砖','锯台铁箍'][i]
    node.visible=false
    return node
  })
  const deliver=residents.map(actor=>deliverTo(g,actor))
  const poses=residents.map(r=>supperPose(c,r.performanceRig,r))
  const styles=residents.map((root,i)=>{
    const {forearms}=root.performanceRig
    const fans=[silkFan(c,forearms[0],i,-1),silkFan(c,forearms[1],i,1)]
    root.performanceRig.fans=fans
    return fans
  })
  const dress=dressing(scene,c,g),crowd=streetCrowd(scene,c,g,tex)
  const pos=[[-.557,-1.346],[.552,-1.335],[1.292,-.741],[-1.346,-.611],[1.542,.16]]
  const gateLook={x:10.847,z:14.861}
  const vendor={who:1,point:{host:{x:stall.x,z:stall.z+.898}}}
  const kiosk=h.buildings.stalls[1]
  const buns=new T.Group()
  scene.add(buns);buns.position.set(stall.x-.411,kiosk.floor+1.231,stall.z);buns.scale.setScalar(.69)
  const steam=steaming(buns,tex)
  const basket=packMarketBasket(scene,c,g,kiosk,residents[1])
  const wallTall=zhao.footprint=g.box(elder.x,elder.z,.382,.382)
  wallTall.holiday=()=>y.started
  // Each villager has exactly one footprint. Moving a delivery recipient
  // vacates the old spot, including the collision used by the walking map.
  const homes=residents.map(({footprint:b})=>({x:b.x,z:b.z}))
  let visiting=-1,post=null
  function moveVisitor(customer){
    const who=customer?.who??-1,target=customer?.point.host??null
    if(who===visiting&&post===target)return
    // Never insert a new obstacle inside the player's feet.
    const occupied=p=>Math.abs(p.x-g.x)<.54&&Math.abs(p.z-g.z)<.54
    if(visiting>=0&&occupied(homes[visiting])||target&&occupied(target))return
    if(visiting>=0)Object.assign(residents[visiting].footprint,homes[visiting])
    if(who>=0)Object.assign(residents[who].footprint,target)
    visiting=who;post=target
    g.refreshObstacles()
  }
  g.refreshObstacles()
  let phase=0
  const greet=residents.map(()=>0)
  return (t,dt,cam,mode,low,a,flare)=>{
    const intro=mode==='welcome',party=mode==='dinner'||mode==='portrait',dance=mode==='dance'
    const market=mode==='shop'||mode==='ring'
    const active=y.started||intro
    const together=mode==='portrait'&&a?.inFrame
    if(mode!=='shop'||post!==vendor.point.host)basket.hide()
    const nearby=active&&!kiosk.opened&&dist(g.viewer,stall)<14
    buns.visible=nearby
    if(nearby)steam(t,.551)
    if(!party&&!dance){
      flare.intensity=nearby?1.324*clamp((14-dist(g.viewer,stall))*.29):0
      flare.position.set(stall.x-.438,kiosk.floor+2.036,stall.z-.347)
      flare.color.setHex(0xffdcaa)
    }
    self.visible=!!together
    if(together)picture(self,t,dt,cam,true,null,a.age,h.stage.taking)
    zhao.visible=false
    for(const parcel of parcels)parcel.visible=false
    if(!active){
      crowd(false,t,low,dt)
      dress(t,false)
      for(const pose of poses)pose(null,t)
      for(const pair of styles)for(const item of pair)item.visible=false
      return
    }
    crowd(dist(g.viewer,stall)<24,t,low,dt)
    const dinner=mode==='dinner'?a.dinner:null
    dress(t,mode,dinner?.seated)
    phase+=dt
    const visitor=mode?null:h.store.client()
    const client=visitor&&dist(visitor.point,g.viewer)<16?visitor:null
    const onDuty=!party&&!dance&&!intro&&!client&&(market||
      g.neighbors.tracking!==2&&dist(g.viewer,homes[1])>2.82&&dist(g.viewer,stall)<24)
    moveVisitor(client??(onDuty?vendor:null))
    for(let j=0;j<residents.length;j++){
      const root=residents[j],rig=root.performanceRig
      const z=j===0,far=dist(g.viewer,elder)>38
      for(const f of styles[j])f.visible=dance
      for(const tool of rig.tools)tool.visible=!party&&!dance
      if(dance){
        poses[j](null,t)
        const line=h.line?.who===j?h.line:null
        const speech=mouthAt(j,line?.line,line?g.time-line.start:-1)
        dancePose(root,j,a.time,a.platform,styles[j],speech)
        continue
      }
      const line=h.line?.who===j?h.line:null,age=line?g.time-line.start:-1
      const speech=mouthAt(j,line?.line,age)
      const gesture=line?clamp(3.8*age)*clamp((line.end-g.time)*3.4)*(.771+.225*sin(age*4.25)):0
      greet[j]+=(gesture-greet[j])*(1-Math.exp(-dt*8.3))
      const seat=dinner?.pose(j,t)
      if(seat){
        root.visible=true
        root.perform(t+j*.23,seat.pitch,seat.turn,0,Math.max(seat.mouth,speech.jaw),0,0,speech.round,seat.smile)
        poses[j](seat,t)
        // After every diner is seated the eyes resolve the other guest's
        // latest pose, right down to an individual head turn during a line.
        const aim=seat.look
        rig.head.sight.watch(aim>=0?residents[aim].performanceRig.head:
          aim===-2?seat.portion:aim===-3?seat.centre:null)
        continue
      }
      poses[j](null,t)
      if(mode==='portrait'){
        root.visible=true
        picture(root,t,dt,cam,together,speech,a.age,h.stage.taking)
        continue
      }
      let p=null,yaw=0
      if(client?.who===j&&post===client.point.host){
        p=client.point.host
        yaw=Math.atan2(g.x-p.x,g.z-p.z)
      }else if(party){
        root.visible=dinner.attended(j)
        if(!root.visible)continue
        const [x,q]=pos[j]
        p={x:table.x+x,z:table.z+q}
        yaw=Math.atan2(-x,1.13-q)
      }else if(z){
        if(far&&!intro)continue
        p=intro?{x:15.16,z:8.432}:elder
        const target=intro?gateLook:g.viewer
        yaw=Math.atan2(target.x-p.x,target.z-p.z)
      }else if(j===1&&onDuty&&post===vendor.point.host){
        p=post
        yaw=PI-.171
      }else continue
      root.visible=true
      const floor=g.snow.height(p.x,p.z)
      const sink=clamp(g.snow.depth[g.snow.index(p.x,p.z)]*.195,.009,.065)
      root.position.set(p.x,floor-sink,p.z)
      if(client?.who===j&&p===client.point.host){
        deliver[j](t,dt,client,speech,greet[j],parcels[client.type])
        continue
      }
      if(z&&!party){
        welcome(t,dt,g.viewer,yaw,intro,line,speech,age)
        continue
      }
      root.rotation.y=yaw
      const turn=angle(Math.atan2(g.viewer.x-p.x,g.viewer.z-p.z)-yaw)
      const attention=party?.061:clamp((9.3-dist(g.viewer,p))*.25)
      const glance=clamp(turn*attention+.088*sin(t*.78+j)*(1-.63*attention),-.68,.68)
      const pitch=(party?.121:0)+greet[j]*.066*sin(5.3*age)
      const smile=party?.756:mode==='shop'?.516:.15
      root.perform(t+j*.131,pitch,glance,0,speech.jaw,0,0,speech.round,smile)
      rig.head.sight.watch(null,attention)
      if(j===1&&mode==='shop'){
        basket.serve(t,dt,a.purchase,greet[j])
      }else if(z||party&&j<2||j===1&&onDuty){
        const greeting=party?Math.max(0,cos(t*1.663+j)):greet[j]
        rig.arms[1].rotation.z+=.82*greeting
        rig.arms[1].rotation.x-=.57*greeting
        rig.forearms[1].rotation.x-=1.227*greeting
        rig.forearms[1].rotation.z+=.351*sin(t*6.55)*greeting
      }
    }
  }
}

import {random} from '../../snow/ice.js'
import {marketProduce} from './produce.js'
import {red,gold,ink,lamp} from './props.js'
import {stillCarp} from '../carp.js'
import {stations} from './lanterns.js'
import {plans,lots,finished} from './almanac.js'
import {shed,stall,booth,table} from './geography.js'
const {PI,cos,sin}=Math

// Append after ALL legacy structural IDs, including old lantern spans.
// Static and damage geometry both consult the same visibility predicate.
// Newly built sites participate in the county's bearing and debris solver.
export function settlement(scene,c,g){
  const {m}=c,y=g.year,sites=[]
  const rng=random(6028)
  const on=()=>y.started
  function base(p,name,opt={},present=on,yaw=0,lift=0){
    const {x,z}=p,h=g.snow.foundation(x,z)-.071+lift
    const k=c.kit(scene,x,h,z,yaw)
    const tag=k.site({root:k.root,name,boxes:[],floor:h,holiday:true,shift:g.groundShift(x,z,1),present,...opt})
    c.season.push(tag);sites.push(tag)
    k.root.name=name
    k.root.visible=present()
    k.bounds=(u,v,w,d)=>{
      const b=g.box(x+u*cos(yaw)+v*sin(yaw),z+v*cos(yaw)-u*sin(yaw),w,d)
      b.holiday=present;tag.boxes.push(b)
    }
    k.zone=tag
    return k
  }

  const barn=base(shed,'陆家老仓房',{oldBarn:true})
  for(const d of [-1,1]){
    for(const s of [-1,1]){
      const x=d*2.06,z=s*1.47
      barn.box(x,1.105,z,.182,2.668,.191,m.oak)
      barn.box(x,.073,z,.361,.387,.362,m.darkbrick)
      barn.bounds(x,z,.284,.28)
      barn.beam([x,1.724,z],[x-.589*d,2.34,z],.071,m.timber)
      barn.beam([x,1.823,z],[x,2.34,z-s*.49],.076,m.timber)
    }
    barn.box(d*2.06,2.364,0,.21,.22,3.47,m.floor)
    barn.box(0,2.348,d*1.47,4.55,.214,.212,m.floor)
    for(let i=0;i<14;i++){
      const x=d*2.06,z=-1.312+i*.206
      barn.box(x,.984,z,.109,2.384,.184,i%5?m.timber:m.oak,.021*(rng()-.5))
    }
    for(let j=0;j<3;j++)barn.box(d*1.988,.313+j*.832,0,.107,.144,3.112,m.timber)
    barn.bounds(d*2.06,0,.185,2.949)
    const r=d===1?.245:-.245
    barn.box(0,2.671,d*.919,5.01,.109,1.967,m.sheet,r)
    barn.box(.024,2.742,d*.932,5.057,.095,1.993,m.snow,r)
    for(let i=0;i<8;i++)barn.box(i*.67-2.34,2.552,d*.897,.101,.142,1.974,m.oak,r)
  }
  for(let j=-9;j<=9;j++)barn.box(j*.219,1.043,-1.48,.198,2.454,.098,j%3?m.timber:m.oak)
  barn.bounds(0,-1.47,4.297,.147)
  for(const x of [-1.563,.855]){
    barn.box(x,1.136,1.456,.125,2.441,.184,m.oak)
    barn.bounds(x,1.45,.141,.19)
  }
  // The patched-up double doors fail plank by plank or together if the
  // lintel goes. Old wood under the red square is the first suggested cut.
  for(let j=0;j<15;j++){
    const x=j*.227-1.646,h=2.122-rng()*(j%3?.113:.34)
    barn.box(x,2.23-h*.5,1.48,.212,h,.112,j%5?m.floor:m.timber,0,rng()*.114-.057,rng()*.019-.009)
  }
  barn.bounds(0,1.48,3.497,.184)
  for(const d of [-1,1]){
    for(const h of [.524,1.78])barn.box(d*.857,h,1.564,1.674,.125,.061,m.oak)
    barn.box(d*.872,1.141,1.571,1.86,.118,.056,m.timber,0,0,d*.655)
    barn.box(d*.138,1.27,1.609,.124,.185,.048,m.metal)
    barn.cyl(d*.14,1.235,1.691,.017,.18,ink)
  }
  barn.box(-.584,1.11,1.634,.268,.293,.021,0x992a14,0,0,.771)
  barn.sign('福',-.584,1.11,1.649,.224,.241,'#efc46c',null)
  barn.sign('一九八八',0,2.342,1.596,1.018,.163,'#ecd299','#503423')
  barn.finish()

  const desk=base(table,'陆家八仙桌',{familyTable:true})
  desk.bounds(0,0,1.596,1.613)
  for(let i=-4;i<=4;i++)desk.box(i*.18,.819,0,.178,.082,1.623,i%2?m.floor:m.oak,0,0,0,.008)
  for(const d of [-1,1]){
    desk.box(0,.711,.695*d,1.481,.136,.074,m.timber)
    desk.box(.695*d,.711,0,.074,.136,1.481,m.timber)
    desk.box(0,.756,.746*d,1.493,.018,.013,0x60250f)
    for(const s of [-1,1]){
      if(s===1&&d===1)continue
      desk.box(.677*d,.351,.677*s,.097,.926,.097,m.timber)
      desk.box(.677*d,.18,.677*s,.113,.139,.113,m.oak)
    }
  }
  desk.finish()
  const props=base(table,'垫桌腿的旧砖',{support:true},()=>on()&&y.table<3)
  for(let j=0;j<6;j++)props.box(.676,j*.123+.048,.677,.201,.122,.169,m.darkbrick,0,j*.091)
  props.finish()
  const leg=base(table,'补好的榆木腿',{support:true},()=>on()&&y.table>=3)
  leg.box(.677,.376,.677,.118,.832,.118,m.oak)
  leg.box(.677,.196,.677,.132,.149,.132,m.timber)
  leg.finish()

  // The opposite courtyard gives Zhao a real boundary to react to.
  const wall=base({x:6.1,z:24.46},'赵叔家的院墙',{relative:0})
  for(const s of [-1,1]){
    const x=s*1.35
    wall.box(x,.594,0,.478,1.662,.456,m.darkbrick)
    wall.box(x,1.456,0,.61,.118,.624,m.plaster)
    wall.box(x,1.557,0,.621,.108,.629,m.snow)
    wall.sign(s===-1?'赵 家':'12号',x,1.18,.24,.366,.189,'#f7ebdd','#215761',true)
    wall.box(x,1.52,0,.091,.105,1.41,m.oak)
    lamp(wall,m,x,1.141,.65,.81)
    wall.box(s*2.995,.333,0,2.814,1.211,.289,m.brick)
    wall.box(s*2.995,.969,0,2.834,.124,.324,m.snow)
    wall.bounds(s*2.353,0,4.157,.38)
  }
  for(let j=-7;j<=7;j++)wall.box(.145*j,.666,0,.131,1.534,.106,m.teal)
  for(let i=0;i<2;i++)wall.box(0,.277+i*.731,.086,2.324,.112,.087,m.timber)
  wall.bounds(0,0,2.42,.16)
  wall.finish()

  const booths=[],produce=marketProduce(c)
  for(const [i,p] of [{x:14.45,z:-126.97},stall,{x:29.53,z:-125.27}].entries()){
    const k=base(p,['关东糖葫芦','于家年货摊','河湾鲜鱼摊'][i],{relative:1,vendor:i},on,PI)
    booths.push(k.zone)
    k.bounds(0,.027,3.6,1.155)
    kiosk(k,i)
    // Baskets and the counter fall together. Fine details ride on loose
    // objects, instead of becoming hundreds of separate rigid bodies.
    for(let s=0;s<4;s++){
      const x=s*.828-1.245,h=.911
      const carrier={mode:'free',name:['糖葫芦筐','大集年货筐','河鱼筐'][i],material:'wood',density:84}
      k.mark(carrier)
      produce.wicker(k,x,h,0)
      if(i===2){
        k.mark(carrier,'trim','fruit')
        stillCarp(k,c,x,h+.202,0,.489+.021*s,-1.524+.091*sin(4*s),s%2?PI-.39:.274)
      }
      else if(i===1&&s===2)produce.steamed(k,x,h+.146,0)
      else if(!i&&s===1){
        k.cyl(x,h+.283,0,.154,.461,0x8b441a,0,0,0,13,.111)
        for(let a=-3;a<=3;a++)produce.stick(k,x,h+.466,a*.033,1.128,a*.161)
      }else if(s===0)produce.ears(k,x,h+.074,0)
      else produce.mound(k,x,h+.152,0,i===1&&s===1,s===3)
      if(i===1&&(s===1||s===2)){
        k.box(x,h+.095,.343,.226,.11,.016,m.oak,-.17)
        k.sign(s===1?'冻梨 16':'粘豆包',x,h+.096,.361,.214,.084,'#692a14','#f1ca85')
      }
      k.mark()
    }
    k.finish()
  }
  function kiosk(k,i){
    for(const s of [-1,1]){
      for(const t of [-1,1])k.box(1.735*s,1.1,t*.48,.093,2.467,.093,m.timber)
      k.box(s*1.741,2.33,0,.101,.115,2.028,m.oak,.161)
      k.beam([s*1.741,1.855,.484],[s*1.741,2.231,.965],.044,m.oak)
      lamp(k,m,s*1.557,1.881,.712,.68)
    }
    k.box(0,.579,-.37,3.472,.104,.075,m.oak)
    k.box(0,.795,.393,3.471,.108,.077,m.timber)
    k.box(0,.868,.018,3.718,.083,1.175,m.floor)
    if(i===1){
      // A canvas windbreak behind the seller. The ropes, supports and
      // canvas can all be torn down with the rest of the stall.
      k.mark(undefined,'windbreak')
      for(const d of [-1,1]){
        k.beam([d*1.735,2.308,-.515],[d*1.735,1.996,-1.36],.033,m.oak,9)
        k.beam([d*1.74,1.978,-1.33],[d*.935,1.979,-1.33],.031,m.oak)
        k.beam([d*1.42,2.176,.202],[d*1.42,1.469,.202],.008,m.cord)
        for(let j=0;j<10;j++){
          const x=d*(1.42+.056*cos(j*2.39)),y=2.012-.051*j,z=.202+.052*sin(j*2.39)
          k.ball(x,y,z,.037,.09,.033,j%3?0xa51b0a:0xea4313,11,.413*cos(j*2.39))
          k.cyl(x,y+.086,z,.014,.041,0x6f542b,0,0,0,6)
        }
      }
      k.beam([-1.733,1.982,-1.321],[1.733,1.982,-1.321],.028,m.oak)
      k.mark(undefined,'windbreak','cloth')
      for(let n=0;n<13;n++){
        const x=(n-6)*.177
        k.box(x,1.421,-1.304+.017*sin(n*2.2),.19,1.128,.034,n%2?0x725332:0x83613c,0,.177*cos(n*3.141))
      }
      k.mark(undefined,'windbreak')
      k.sign('福',-.649,1.524,-1.246,.391,.391,'#ffdc86','#a9150c',true,0,PI*.25)
      k.cyl(.438,2.175,.347,.066,.128,m.metal,0,0,0,12,.023)
      k.ball(.438,2.093,.347,.051,.071,.05,m.lamp,11)
      k.mark()
    }
    k.box(0,.573,.557,3.51,.537,.052,i===2?0x215060:0x95140e)
    k.box(0,2.37,0,3.931,.066,2.116,i===1?0x9e2417:0xb4250d,.13)
    k.box(0,2.399,-.46,3.968,.079,1.261,m.snow,.13)
    k.box(0,2.196,.998,3.825,.207,.067,i===2?0x1d4251:0x902016)
    for(let j=-8;j<=8;j++){
      k.box(j*.221,2.122,1.026,.219,.081,.028,j%2?0xeaa12b:red)
      if(!(j%2))k.ball(j*.221,2.078,1.026,.102,.087,.022,red)
    }
    k.sign(['糖 葫 芦','于 婶 的 年 货','冰 湖 鲜 鱼'][i],0,1.976,.804,2.116,.355,'#ffe6a7','#a71d11',true)
    k.sign(['酸酸甜甜    九元一串','冻秋梨   粘豆包   黄米面','老母猪河    大鲤子'][i],0,.592,.591,2.729,.333,'#ffe9bc',i===2?'#1f4c59':'#b41c10',true)
  }
  const ring=base(booth,'年集套圈场',{relative:1,toss:true},on,PI)
  for(const d of [-1,1]){
    ring.box(d*1.972,.961,-1.417,.128,2.571,.131,m.oak)
    ring.box(d*1.971,.174,0,.076,.124,3.1,m.cord)
    ring.bounds(d*1.977,-1.427,.19,.19)
    lamp(ring,m,d*1.769,1.819,-1.332,.754)
  }
  ring.box(0,2.215,-1.418,4.377,.122,.164,m.oak)
  ring.box(0,1.932,-1.397,2.726,.524,.104,red)
  ring.sign('套 圈 儿',0,1.941,-1.338,2.758,.538,'#ffe08c','#b11808',true)
  ring.box(0,.288,-1.412,4.045,.408,.077,m.teal)
  ring.bounds(0,-1.422,4.022,.102)
  ring.finish()
  const aerial=base({x:21.72,z:-129.83},'年集大红灯笼串',{relative:1,garland:true})
  for(let t=-1;t<=1;t++){
    aerial.box(t*9.266,2.247,0,.132,4.987,.132,m.bark)
    aerial.box(t*9.266,4.644,0,.183,.122,.887,m.oak)
    aerial.bounds(t*9.266,0,.18,.18)
  }
  for(const d of [-1,1]){
    const at=j=>[d*9.266*j/12,4.623-.68*sin(j*PI/12),0]
    for(let j=0;j<12;j++){
      aerial.beam(at(j),at(j+1),.017,ink,5)
      if(j%2)lamp(aerial,m,...at(j).map((a,i)=>i===1?a-.379:a),.847)
      else if(j)aerial.box(d*9.266*j/12,at(j)[1]-.166,0,.238,.316,.014,j%4?0xdc3317:0xe49928)
    }
  }
  aerial.finish()
  const plotSites=lots.map((p,i)=>plans.map((a,n)=>{
    const k=base(p,a.name,{yardSlot:i,variant:n},()=>on()&&y.lots[i]===n+1)
    k.bounds(0,0,n===3?.649:3.218,n===3?.649:1.989)
    if(n===3){
      k.cyl(0,.104,0,.469,.43,m.darkbrick,0,0,0,8)
      k.cyl(0,1.916,0,.109,3.787,m.oak)
      for(let j=0;j<8;j++){
        const x=1.398*sin(j*PI/4),z=1.398*cos(j*PI/4)
        k.beam([0,3.57,0],[x,3.103,z],.061,m.timber)
        lamp(k,m,x,2.646,z,.887)
      }
      k.cyl(0,3.576,0,.603,.431,red,0,0,0,8,.146)
      k.cyl(0,3.92,0,.149,.314,gold)
      k.sign('丰',0,1.943,.117,.607,.607,'#ffdc8e','#c92108',true,0,PI/4)
    }else{
      for(const s of [-1,1]){
        for(const t of [-1,1])k.box(s*1.478,1.047,t*.834,.159,2.595,.159,m.oak)
        k.box(0,2.257,s*.836,3.366,.153,.16,m.floor)
        k.box(0,2.517,s*.599,3.686,.112,1.333,n===1?m.sheet:m.timber,s*.264)
        k.box(0,2.612,s*.596,3.733,.096,1.361,m.snow,s*.264)
        lamp(k,m,s*1.344,1.904,1.07,.666)
      }
      k.box(0,.607,0,3.167,.092,1.722,m.timber)
      k.box(0,.348,-.826,3.11,.133,.112,m.oak)
      k.sign(a.name,0,2.187,.933,1.539,.313,'#ffe3a1','#8f1909',true)
      if(n===0){
        k.box(0,1.206,.01,2.96,1.173,1.588,0xbc7025)
        for(let j=-9;j<=9;j++){
          for(let v=.71;v<1.689;v+=.297)k.cyl(j*.153,v+.103,.803,.066,.274,j%2?gold:0xe49016,0,0,.096,8,.039)
          if(j%2)k.box(j*.151,1.247,.866,.068,1.62,.076,m.oak)
        }
        k.box(0,1.976,.832,3.102,.121,.143,m.timber)
      }else if(n===1){
        for(let j=0;j<5;j++)k.box(0,.71+j*.097,-.104,2.691-j*.07,.092,.377,m.oak,0,j*.03)
        for(let j=-4;j<=4;j++)k.cyl(j*.274,.786,.506,.131,.517,m.birch,PI/2)
        k.box(-1.032,1.482,.032,.129,.763,.113,m.oak,0,0,.246)
        k.box(-1.108,1.873,.059,.443,.243,.127,m.metal,0,0,.212)
      }else{
        for(const x of [-.783,.783]){
          k.cyl(x,1.036,0,.439,.904,m.sheet)
          for(let j=0;j<3;j++)k.cyl(x,.763+j*.324,0,.451,.054,ink)
          k.cyl(x,1.483,0,.413,.018,0x40231a)
          for(let j=0;j<12;j++)k.ball(x+.306*sin(j*2.4),1.513,.286*cos(j*2.4),.087,.061,.143,j%2?0xb5511c:0x85331c,8,.3)
        }
      }
    }
    k.finish()
    return k.zone
  }))
  const districtLanterns=stations.map(({i,title,post,a,sign})=>{
    const k=base(post,title+'年灯',{districtLantern:i},()=>on()&&!!(y.medals&1<<i),a)
    k.bounds(0,0,.279,.269)
    k.box(0,.094,0,.39,.39,.39,m.darkbrick)
    k.cyl(0,1.379,0,.073,2.716,m.bark,0,0,0,10)
    k.cyl(0,2.767,0,.108,.139,m.gilt)
    k.box(.231*sign,2.652,0,.977,.074,.078,m.timber)
    k.beam([0,2.231,0],[.401*sign,2.65,0],.028,m.timber)
    lamp(k,m,.588*sign,2.123,.008,.997)
    k.box(0,1.269,.06,.303,1.431,.074,red)
    k.sign(title,0,1.269,.109,.283,1.401,'#ffe4a2','#a71910',true)
    for(const d of [-1,1]){
      k.cyl(0,1.305+d*.78,0,.084,.066,gold)
      k.box(d*.163,1.269,.063,.018,1.463,.063,gold)
    }
    k.finish()
    return k.zone
  })
  const silk=base({x:13.83,z:15.947},'红绸迎春门',{silk:true},()=>on()&&!!(y.goods&32))
  for(const d of [-1,1]){
    silk.box(d*2.18,1.681,0,.168,3.667,.198,m.timber)
    silk.bounds(d*2.18,0,.199,.199)
    silk.box(d*2.18,.184,0,.441,.622,.44,m.darkbrick)
    lamp(silk,m,d*1.761,2.517,0,.932)
  }
  silk.box(0,3.053,0,5.072,.221,.231,m.timber)
  silk.box(0,3.356,0,3.185,.669,.101,red)
  silk.sign('阖 家 欢 乐',0,3.34,.061,3.112,.618,'#ffe598','#b1190d',true)
  for(let j=-11;j<=11;j++){
    const x=j*.196
    silk.box(x,2.841-.293*cos(x*1.823),.124,.222,.158,.077,red,0,0,.433*sin(x*1.823))
  }
  silk.finish()
  // A freestanding arch for a family who have lost their front wall.
  // Its posts sit either side of the entrance, leaving the opening clear.
  const replacement=()=>on()&&!!g.county?.all.find(b=>b.own)?.opened&&
    (y.stuck>0||g.holiday?.activity==='paste')
  const gate=base({x:14,z:5.081},'老屋迎春门架',{spareGate:true},replacement)
  for(const d of [-1,1]){
    const u=d*1.017
    gate.bounds(u,0,.334,.519)
    gate.box(u,1.334,0,.351,3.018,.212,m.timber)
    gate.box(u,.124,0,.497,.443,.624,m.darkbrick)
    gate.box(u,2.671,0,.412,.151,.266,0x821c11)
    gate.box(u+d*.352,2.811,0,.668,.095,.127,m.timber)
    gate.beam([u,.274,-.277],[u,1.066,-.064],.063,m.oak)
    lamp(gate,m,u+d*.563,2.402,0,.744)
  }
  gate.box(0,2.822,0,2.443,.429,.214,m.oak)
  gate.box(0,3.061,0,2.681,.106,.337,m.tile)
  gate.box(0,3.139,0,2.698,.117,.363,m.snow,0,0,0,.025)
  gate.finish()
  function sync(){
    for(const z of sites)z.root.visible=z.present()
  }
  return {sites,sync,barn:barn.zone,wall:wall.zone,desk:desk.zone,stalls:booths,ring:ring.zone,plotSites,districtLanterns,gate:gate.zone}
}

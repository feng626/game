import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {reachFor} from '../ladle.js'
import {marketProduce} from './produce.js'
import {stall} from './geography.js'
import {stillCarp} from '../carp.js'
import {goods} from './almanac.js'

const {PI,sin,cos}=Math
const grip=new T.Vector3(0,-.316,.017),point=new T.Vector3()
const up=u=>u*u*(3-2*u)
const red=0xbc150c,gold=0xeeb658
const mass=[.553,.992,.125,.113,.816,.158]

// A shallow wicker basket, with its two handles woven into the rim.
// All dimensions here are metres in the world, not in the actor's rig.
function weave(c,scene){
  const k=c.costume(scene),m=c.m
  const base=new T.CylinderGeometry(.173,.173,.012,42).scale(1,1,.587)
  k.add(base,m.oak,0,.008,0)
  for(let i=0;i<40;i++){
    const a=PI*i/20,s=sin(a),t=cos(a)
    k.beam([s*.167,.008,t*.093],[s*.202,.124,t*.125],.0063,i%3?0x76451e:0x925728,5)
  }
  for(let i=0;i<9;i++){
    const u=i/8,pts=[]
    for(let j=0;j<=80;j++){
      const a=PI*j/40,r=.0036*cos(20*a+i*PI)
      pts.push([sin(a)*(.168+.034*u+r),.018+.099*u,cos(a)*(.096+.029*u+r)])
    }
    k.pipe(pts,i===8?.009:.0071,i===8?0x6d3719:[0xbb8548,0xbd8645,0xba7434][i%3],96)
  }
  for(const d of [-1,1]){
    const a=.245*d
    k.pipe([[d*.169,.088,-.073],[a,.133,-.051],[a,.14,0],[a,.133,.051],[d*.169,.088,.073]],.012,m.oak,21)
    for(let i=-5;i<=5;i++)k.cyl(a,.14-.00021*i*i,i*.0067,.014,.0062,0xc9924b,PI/2,0,0,9)
  }
  k.box(0,.066,.124,.089,.09,.008,red,-.19,0,.785,.004)
  k.sign('福',0,.067,.131,.086,.086,'#ffe495','#ad1207',true,0,.785)
  const root=k.finish()
  root.name='于婶的年货篮'
  return root
}
function fill(c,parent){
  const produce=marketProduce(c)
  return goods.map(([name],i)=>{
    const k=c.costume(parent)
    if(i===0){
      produce.single(k,0,.099,.064,-.006,.06)
      produce.single(k,0,.02,.091,.044,.047,.69)
    }else if(i===1){
      const bag=new T.LatheGeometry([[0,.0],[.057,0],[.063,.027],[.058,.089],[.029,.133],[.022,.144],[.043,.177],[0,.184]]
        .map(q=>new T.Vector2(...q)),23)
      const p=bag.attributes.position
      for(let j=0;j<p.count;j++){
        const x=p.getX(j),y=p.getY(j),z=p.getZ(j)
        p.setXYZ(j,x+sin(113*z+31*y)*.003,y+.007*sin(x*72),z*.826+sin(x*126+28*y)*.004)
      }
      bag.computeVertexNormals()
      k.add(bag,0xf1c98b,-.082,.034,.006)
      k.cyl(-.082,.178,.006,.025,.015,red,0,0,0,21)
      k.sign('米',-.082,.121,.067,.061,.063,'#ffebaf','#a2270d',true)
    }else if(i===2){
      for(let n=0;n<3;n++){
        const x=.016+n*.036,a=-.135-n*.117,y=.176-.012*n
        const at=h=>[x-h*sin(a),y+h*cos(a),-.071]
        k.cyl(...at(0),.017,.282,n===2?0xac0804:0xe11c08,0,0,a,18)
        for(const h of [-.072,.07])k.cyl(...at(h),.0177,.014,gold,0,0,a,17)
        k.cyl(...at(.142),.014,.002,0x723615,0,0,a,17)
      }
    }else if(i===3){
      produce.stick(k,-.111,.045,-.054,.468,-.287)
    }else if(i===4){
      // The fish rests across the front edge, clear of the paper rolls.
      stillCarp(k,c,.007,.174,.086,.393,-.591,-.08)
    }else{
      for(let n=0;n<3;n++)k.box(-.026,.034+.017*n,-.029,.209,.018,.113,n===1?0xef3412:0xbb0c06,0,.15*n,.05*n,.008)
      for(let j=-1;j<=1;j++)k.pipe([[-.119,.066,.056],[-.157,.131,.071],[-.081,.141,.108],
        [-.073,.099,.148+.006*j],[-.115,.049,.146+.004*j],[-.131,.013,.115+.009*j]],.011,j?red:0xe33211)
      k.cyl(-.142,.136,.085,.024,.023,gold,0,.503,.06,11)
    }
    const obj=k.finish()
    obj.visible=false;obj.name=name
    return obj
  })
}
export function packMarketBasket(scene,c,g,shop,actor){
  const {torso,arms,forearms,head}=actor.performanceRig
  const basket=weave(c,scene),items=fill(c,basket)
  const anchor=shop.floor+.91
  basket.visible=false
  let time=0,mask=-1,load=0,weight=0,lowered=true
  function hide(){
    if(!basket.visible)return
    basket.visible=false;time=0;lowered=true
  }
  function serve(t,dt,purchase,hello){
    if(mask!==g.year.goods){
      mask=g.year.goods;weight=0
      for(let i=0;i<items.length;i++){
        items[i].visible=!!(mask&1<<i)
        if(items[i].visible)weight+=mass[i]
      }
      weight=clamp(weight/2.73)
    }
    load=basket.visible?load+(weight-load)*(1-Math.exp(-dt*13)):weight
    // Successive purchases extend the same gesture. No animation wait
    // gates a sale, and even a full basket follows a continuous arc.
    const support=!shop.opened,old=time
    if(!support)time=1
    else if(purchase<1.466)time=clamp(time+dt/(.432+.207*load))
    else time=clamp(time-dt/(.536+.109*load))
    const lift=up(time),pend=sin(PI*time),breath=sin(t*2.36)
    const upstroke=time>old
    const elbow=.31*pend*(upstroke?1:-1)
    basket.visible=true
    const seat=support?anchor:actor.position.y+1.04
    basket.position.set(stall.x+(.018*breath+.024*pend)*lift,seat+(.346-.048*load+.005*breath)*lift,
      stall.z+.472-.071*lift+.048*pend)
    basket.rotation.set((-.034+.029*load-.047*elbow)*lift,PI+(.071*breath-.04)*lift,
      (.022*sin(t*2.177)+.066*elbow)*lift)
    if(time>.3)lowered=false
    if(!lowered&&time===0){
      lowered=true
      const {x,y,z}=basket.position
      g.fire('spring',{name:'lid',x,y,z,gain:.46+.31*load,rate:.981-.176*load})
    }
    const look=clamp(1.48*pend)
    torso.rotation.x=.272-.15*lift+.087*pend+.034*load+.013*breath
    torso.rotation.y=-.113
    torso.position.z=.081+.016*pend
    const reachDown=clamp((actor.position.y-anchor+.719)*1.078,0,.214)
    torso.position.y-=.014+.022*load*lift+.024*pend+reachDown*(1-lift)
    head.rotation.x+=.327*look-.141*(1-lift)+.053*hello
    head.sight.watch(look>.48?basket:null)
    actor.performanceRig.carrying=true
    for(let i=0;i<2;i++){
      const d=i?1:-1
      basket.localToWorld(point.set(.245*d,.14,0))
      torso.worldToLocal(point)
      reachFor(arms[i],forearms[i],grip,point,1,d,true)
    }
  }
  return {hide,serve}
}

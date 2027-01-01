import {districtAt} from '../liaoning.js'
import {K} from '../hexi/grid.js'

// Optional experiments. Credit comes from the actual fracture result or
// player position, never from the button used or the selected spawn.
export const feats=[
  ['借树开路','砍倒一棵树，撞上院墙或房子'],
  ['破门入窖','打穿果窖的外墙或门，走进窖里'],
  ['履带开道','开推雪车撞掉一方锯木棚'],
  ['雪落山巅','拆掉瞭望哨的支撑，让上面塌下来'],
  ['连环响','在年集两头各贴一包，一起引爆'],
  ['破冰手','用锤或斧凿冰瀑，命中三次'],
  ['山风停了','让王八岭的大风机倒下来'],
  ['水上漂','拆出栈桥缺口，让木板落水'],
  ['星火燎原','点着木料，让火烧进柴棚'],
  ['雪崩','让河湾暖棚的屋顶雪塌下来']
]
export function challenges(g){
  const won=new Set()
  let ice=0,mill=0,cellar=false,broken=false
  let burst=[],record=0,count=0
  const playing=()=>g.practice==='county'||!!g.year?.started&&!g.trial
  if(g.year?.started&&!g.trial)for(let i=0;i<feats.length;i++)if(g.year.deeds&1<<i)won.add(i)
  function earn(i){
    if(!playing()||won.has(i))return
    won.add(i)
    if(g.holiday&&!g.trial){
      g.year.deeds|=1<<i
      g.year.stock[i%3]+=3;g.wallet+=68
      g.holiday.receipt(feats[i][0]+'　·　'+['木方','青砖','铁件'][i%3]+' +3　工钱 +68 元',4)
      g.fire('orderDone');g.fire('save')
    }else g.tip('◆ '+feats[i][0]+'　'+won.size+' / 10')
  }
  function hit(b,cut,loose,blow,rig){
    if(!playing())return
    const z=b.zone,kind=blow.kind
    if(loose.length>record)record=loose.length
    if(!won.has(0)&&kind==='tree'&&!z.area&&(z.house||z.fence||z.name==='院门砖垛'))earn(0)
    if(z.name==='大屁股沟果窖')cellar=true
    if(z.plan===0&&kind==='tractor'){
      mill+=cut.length+loose.length
      if(mill>=1000)earn(2)
    }
    if(z.cabin&&loose.length>=80)earn(3)
    if(z.cliff&&kind==='axe'&&cut.some(k=>b.initial[k]===K.ice)&&++ice>=3)earn(5)
    if(z.plan===2&&rig)earn(6)
    if(z.pier&&cut.some(k=>b.initial[k]===K.board))broken=true
    if(z.site===8&&kind==='fire')earn(8)
    if(z.site===9&&loose.some(k=>b.initial[k]===K.snow))earn(9)
  }
  function pulse(p,n,sequence,site){
    if(!playing())return
    if(sequence!==count){count=sequence;burst=[]}
    if(!n||districtAt(p.x,p.z)!==4)return
    const market=Math.hypot(p.x-18.6,p.z+120.94)<=6.1
    const fair=g.year?.started&&!g.trial&&Math.hypot(p.x-16.56,p.z+126.97)<4.55
    if(!market&&!fair)return
    if(g.year?.started&&!g.trial&&!(site?.vendor!=null||site?.toss||site?.festivalStand||site?.plan===1))return
    if(burst.some(q=>Math.abs(q.x-p.x)>3.07))earn(4)
    burst.push(p)
  }
  function update(){
    if(!playing()||g.driving)return
    if(cellar&&!won.has(1)&&Math.abs(g.x+45.33)<2.52&&Math.abs(g.z+13.792)<2.13)earn(1)
    if(broken&&!won.has(7))for(const body of g.physics.space.running){
      if(body.wet&&body.nodes.some(p=>p.tag?.from==='海岛栈桥'&&p.kind==='wood')){earn(7);break}
    }
  }
  function prompt(i){
    if(won.has(i))return '◆ '+feats[i][0]+'　·　已完成'
    return feats[i][1]+(i===5?' '+Math.min(3,ice)+'/3':'')
  }
  function reset(){
    // Rebuilding the village starts each experiment with a clean slate.
    // Trial rewards last for this visit. A returning resident keeps the stamps.
    ice=mill=count=0;cellar=broken=false
    burst=[]
    if(!playing()){won.clear();record=0}
  }
  return {won,hit,pulse,prompt,update,reset,get record(){return record},get icicles(){return ice}}
}

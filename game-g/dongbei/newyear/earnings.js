import {media} from '../hexi/grid.js'
import {areas} from '../liaoning.js'
import {goods,owners,stock,collectRent,bond,spend,bits,stalled} from './almanac.js'
import {stations,thanks} from './lanterns.js'
import {hangWishes,wish} from './wishes.js'
import {focus} from './geography.js'

// One number per source in the save. Low three digits store the highest
// paid amount of each material, so restoring a wall can't reroll the reward.
const weights=Int8Array.from(media,x=>!x?0:x.kind==='wood'?1:x.kind==='brick'?2:x.kind==='metal'||x.kind==='tin'?3:0)
const conversions=[1,10,100]
const thresholds=[28,47,15]
export const rates=[6,8,12]
export function shortage(y,need){
  const missing=need.map((v,j)=>Math.max(0,v-y.stock[j]))
  return {missing,total:missing.reduce((value,n,j)=>value+rates[j]*n,0)}
}
export const work=[
 [0,'赵叔要给老板凳接腿',0,2,48,0],
 [2,'林场锯台缺铁箍',2,2,78,4],
 [1,'果窖墙根儿漏风了',1,3,68,1],
 [4,'年集添几条长凳',0,4,96,1],
 [9,'钓鱼台要装把手',2,2,82,3],
 [3,'瞭望哨修个背风棚',0,5,116,4],
 [7,'码头灶台砌青砖',1,4,124,2],
 [8,'给护路班送些炉箅子',2,3,127,3],
 [5,'冰灯底下垒个台',1,5,139,0],
 [6,'风车脚下添张大桌',0,6,145,0]
]
// Each circuit changes both the trip and what the material is used for.
// Return visits remember the work previously done at this place.
const thaw=[
 [1,'给果窖钉个通风窗',0,3,60,1,'窗扇能支起来了，开春这窖苹果也捂不坏。'],
 [4,'给早点摊垒豆包蒸灶',1,4,84,2,'新灶能摞三屉。头一屉给赶早车的人留着。'],
 [9,'修河湾的排水沟',1,5,93,3,'化冻的水顺着沟流了，回头咱还在这儿钓鱼。'],
 [3,'给哨亭架副望远镜',2,3,107,4,'我搁这儿一瞅，你家院里挂的福签都能数过来。'],
 [7,'给摆渡船做一副跳板',0,5,115,3,'跳板换好了，拎着大筐上船也不打晃了。'],
 [8,'给护路工补条推车轴',2,4,129,3,'车轱辘不再往左跑偏了。今儿能早点收班。'],
 [2,'林场修补运木爬犁',0,6,136,4,'这回爬犁不硌腰了，装上两根原木也稳。'],
 [6,'风口的电箱要垫高',1,6,148,0,'上回化雪漫到箱子底。这回垫高一层，心就放下了。'],
 [0,'给老屋装一对门环',2,4,152,0,'来，试试这门环。你爷隔着一条街都听得见。'],
 [5,'冰瀑边添一段护栏',0,7,166,4,'搁这儿看冰挂，扶住这道新栏杆就稳当了。']
]
const reunion=[
 [8,'给歇脚的司机搭个茶棚',0,4,86,0,'茶棚里留了个暖壶。路过就进来，自己倒。'],
 [5,'冰灯会补一批挂钩',2,3,98,4,'风口的冰灯也挂住了，老远瞅像一串星星。'],
 [0,'帮赵叔补老灶的烟道',1,5,113,0,'这烟往上走了。你爷冬天就爱坐灶台边儿抽烟袋。'],
 [7,'给赶海人添个修网架',0,6,126,1,'网能摊开了。等春天开海，给你留条大鱼。'],
 [2,'给林场工友砌一铺炕',1,6,132,4,'这炕头往后一躺，浑身的乏都解了。'],
 [9,'给河湾备一排竿架',0,6,138,3,'竿子架住了，这回两只手都能揣兜里捂着了。'],
 [4,'给年集的秤添套秤砣',2,4,149,1,'来，称一斤冻梨。多出来那一颗算婶儿的。'],
 [1,'果窖门口铺条防滑道',1,7,152,1,'小推车不用俩人抬了，一个人就推得上来。'],
 [6,'给修风机的工人装绞盘',2,5,171,3,'手摇两圈儿就能把工具送上去，省劲儿！'],
 [3,'在哨亭底下搭个望乡台',0,8,192,0,'这儿正好能瞅见咱家的烟囱。走，收工回家。']
]
const circuits=[work,thaw,reunion]
export function supplyRun(g){
  const y=g.year
  return y.families===15&&new Set(y.lots).size===4&&!y.lots.includes(0)&&!y.lots.some((_,i)=>stalled(g,i))
}
export function orders(g){
  const y=g.year,idx=y.job,round=Math.floor(y.paidJobs/10)
  // Preserve a delivery already in progress when an older save is opened.
  // It keeps its address, quantity and agreed price, even on a later lap.
  const cycle=y.legacyRoute?0:round%circuits.length
  const [region,ask,type,count,list,who,response]=circuits[cycle][idx]
  const point=stations[region],near=Math.hypot(g.x-point.x,g.z-point.z)<3.64
  const extra=y.legacyRoute?Math.min(4,round):Math.min(3,Math.floor(round/3)),need=count+extra
  const ready=y.stock[type]>=need,units=Math.min(need,y.stock[type]-(y.purchased?.[type]||0))
  // Quote the actual take-home if missing units were bought. The supply
  // shop cannot sell the player a crate that pays its own salvage premium.
  const delivery=need*rates[type]+21
  const full=list+extra*12+(y.lamp===1023?32:0)
  const cash=y.legacyRoute?full:delivery+Math.round((full-delivery)*units/need)
  const bricks=!(y.medals&1<<region)&&supplyRun(g)?2:0
  return {idx,round,region,ask,type,cash,full,bricks,units,response:response||thanks[region],who,point,ready,near,need,
    area:areas[region].name,wish:wish(g,region),text:stock[type]+' '+y.stock[type]+' / '+need}
}

export function stores(g,story){
  const y=g.year
  const index=new Map()
  let caller=null
  let ratios=new WeakMap()
  let paid,extra=[0,0,0],last=-10
  function grant(id,totals){
    if(paid!==y.paid){
      paid=y.paid;index.clear()
      for(let j=0;j<paid.length;j++)index.set(Math.floor(paid[j]/1000),j)
    }
    let i=index.get(id)
    if(i==null){
      if(paid.length>=2048)return
      index.set(id,i=paid.length);paid.push(id*1000)
    }
    for(let n=0;n<3;n++){
      const q=conversions[n],prior=Math.floor(paid[i]/q)%10
      const help=n===0&&totals[n]>0&&bits(y.wishes)>=3?1:0
      const due=Math.min(9,totals[n]+help)-prior
      if(due<=0)continue
      y.stock[n]+=due;y.salvage[n]+=due;paid[i]+=q*due;extra[n]+=due
    }
  }
  function flush(){
    // Stay during the conversation and riddle, however long they take.
    // Once the player has left, returning to the post is a new visit.
    if(caller&&Math.hypot(caller.point.x-g.x,caller.point.z-g.z)>=16)caller=null
    const any=extra.find(n=>n>0)
    if(!any||g.time<last+.39)return
    last=g.time
    story.receipt(extra.map((n,i)=>n?stock[i]+' +'+n:'').filter(Boolean).join('　'))
    extra=[0,0,0]
    g.fire('save')
  }
  function annoyed(i){
    if(y.owed&1<<i)return
    y.owed|=1<<i;bond(y,i,-14)
    if(i<2)story.say(i,i?9:2,true)
    story.note(owners[i]+'惦记着被拆的'+['院墙','摊位','锅台'][i]+'　·　年历里能帮忙')
    g.fire('save')
  }
  function loss(b,cut,loose,blow){
    if(!y.started||!cut.length&&!loose.length)return
    const zone=b.zone
    const id=zone?.id??(1100+g.hexi.site.indexOf(b))
    // Sample the original material mix uniformly across a large falling roof,
    // never scan an entire building during a cascade. Small strikes are exact.
    const lost=b.ids.length-b.size
    if(!lost)return
    const count=[0,0,0]
    for(const a of [cut,loose]){
      const stride=Math.max(1,Math.ceil(a.length/96))
      for(let j=0;j<a.length;j+=stride){
        const n=weights[b.initial[a[j]]]
        if(n)count[n-1]+=Math.min(stride,a.length-j)
      }
    }
    // Do not price an entire fallen wall as metal when a subsequent
    // strike only dislodges its nails. Track the mixture across impacts.
    let total=ratios.get(b)
    if(!total||total.lost>lost){
      total={lost:0,material:[0,0,0]}
      const older=lost-cut.length-loose.length
      if(older>0){
        // A body may have streamed back from a saved mask. Sample the
        // pre-existing cut without charging again for the same material.
        const stride=Math.max(1,Math.ceil(b.ids.length/2048))
        const old=[0,0,0]
        let picked=0
        for(let j=0;j<b.ids.length;j+=stride){
          const cell=b.ids[j]
          if(b.data[cell])continue
          picked++
          const a=weights[b.initial[cell]]
          if(a)old[a-1]++
        }
        if(picked)total.material=old.map((v,j)=>Math.max(0,Math.round(v*lost/picked)-count[j]))
      }
      ratios.set(b,total)
    }
    total.lost=lost
    const tally=count.map((n,j)=>{
      total.material[j]+=n
      return Math.min(9,Math.floor(Math.sqrt(total.material[j]/thresholds[j])*1.65))
    })
    if(tally.some(Boolean))grant(id,tally)
    if(zone?.oldBarn){
      // Cutting away a board and dropping an entire roof both uncover the
      // keepsake. There is no destructible quest item beneath the wreckage.
      const was=y.shed
      y.shed=Math.max(was,Math.min(100,Math.round(100*lost/128)))
      if(y.shed>=100&&was<100)grant(id,[5,2,1])
    }
    const owner=zone?.relative??(zone?.cookpot&&g.aunt.ruined?2:null)
    if(owner!=null&&lost>=29)annoyed(owner)
  }
  function event(e){
    if(!y.started)return
    if(e.type==='save'){
      const note=hangWishes(g)
      if(note)story.receipt(note,5.1)
    }
    if(e.type==='crash'&&e.tree)grant(2000+e.tree.id,[3,0,0])
    if(e.type==='newDay'){index.clear();paid=null;ratios=new WeakMap()}
    if(e.type==='serve'&&g.aunt?.done)bond(y,2,3)
    if(e.type==='tea'||e.type==='save'){
      for(let i=0;i<3;i++)if(g.neighbors.finished[i]===g.day){
        const j=[3,4,1][i],key=1<<j
        if(y.helped&key)continue
        y.helped|=key;bond(y,j,34)
        story.receipt(owners[j]+'　·　好感 +34')
      }
    }
  }
  function payDebt(i){
    if(!owners[i]||!(y.owed&1<<i))return false
    const k=i===1?0:1
    if(y.stock[k]>=1)spend(y,k,1)
    else if(g.money>=12)g.wallet-=12
    else return false
    y.owed&=~(1<<i);bond(y,i,14)
    y.dues++;story.effect('cash');g.fire('save')
    return true
  }
  function supply(need){
    if(!y.started||!Array.isArray(need)||need.length!==3||
        !need.every(v=>Number.isInteger(v)&&v>=0&&v<=1000000))return false
    const {missing,total}=shortage(y,need)
    if(!total||g.money<total)return false
    g.wallet-=total
    for(let j=0;j<3;j++){
      y.stock[j]+=missing[j];y.trade+=missing[j];y.purchased[j]+=missing[j]
    }
    story.effect('cash');g.fire('save')
    return true
  }
  function trade(i){
    if(!Number.isInteger(i)||i<0||i>2)return false
    const target=[0,0,0]
    target[i]=y.stock[i]+1
    return supply(target)
  }
  function buy(i,won=false){
    if(!goods[i])return false
    const owned=!!(y.goods&1<<i),price=goods[i][2]
    if(!won&&(owned||g.money<price))return false
    if(!won)g.wallet-=price
    if(!owned){
      y.goods|=1<<i
      if(i===3)g.teaBuff=Math.max(g.teaBuff,220)
      if(i===5)story.sync()
      bond(y,1,3)
    }
    if(won){
      y.ring|=1<<i;y.wins++;y.streak++;y.best=Math.max(y.best,y.streak)
      if(owned){
        const bonus=Math.min(14,4+2*y.streak)
        g.wallet+=bonus
        story.receipt('套中'+goods[i][0]+'　·　回收 +'+bonus+' 元')
      }else story.receipt('套中了　·　'+goods[i][0]+' 入袋')
      bond(y,1,1)
    }
    story.effect('cash');g.fire('save')
    return true
  }
  function deliver(){
    const o=orders(g)
    if(!o.near||!o.ready||!y.started||g.driving)return false
    if(!y.progress)story.track?.(false,true)
    const first=!(y.medals&1<<o.region)
    spend(y,o.type,o.need,true);y.medals|=1<<o.region;y.paidJobs++
    y.stock[1]+=o.bricks
    caller={...o,received:true,receivedAt:g.time}
    y.progress=0;y.legacyRoute=false
    y.job=(y.job+1)%work.length;g.wallet+=o.cash;bond(y,o.who,7)
    const keepsake=hangWishes(g),bonus=collectRent(g)
    story.sync()
    story.receipt(o.area+'收货　+'+o.cash+' 元'+(o.bricks?'　·　回程捎砖 +2':'')+(bonus?'　·　'+bonus:''))
    if(keepsake)story.note(keepsake,5.5)
    story.talkTo(o.who,keepsake?o.wish.line:o.response,4.184)
    if(first||keepsake)g.fire('chime',{id:o.region%8})
    story.effect('cash');g.fire('save')
    return true
  }
  function way(walk=false){
    const o=orders(g),p=o.point
    story.track(false,true)
    y.progress=1;caller=null
    if(walk){
      story.note('去'+o.area+'找'+owners[o.who]+'　·　'+(story.touch?'点「带路」直接到':'按 X 直接到'),4)
      g.fire('save')
      return
    }
    focus(g,p.view.x,p.view.z,p,1.318,1)
    const supply=o.ready?'你这批'+stock[o.type]+'来得正是时候！':'还差 '+(o.need-y.stock[o.type])+' 份'+stock[o.type]+'，供销社也能补。'
    story.talkTo(o.who,supply+(o.wish.earned&&!o.wish.claimed?'「'+o.wish.word+'」字签也给你剪好啦。':''),3.363)
    g.fire('save')
  }
  function dismissClient(){caller=null}
  function client(){
    if(y.progress)return orders(g)
    return caller
  }
  return {loss,flush,buy,event,deliver,way,trade,supply,payDebt,client,dismissClient}
}

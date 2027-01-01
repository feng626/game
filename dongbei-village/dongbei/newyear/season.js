import {days,path,task,chapter,finished,ID,stock,plans,lots,owners,bond,bits,roomFor,collectRent,putUp} from './almanac.js'
import {gate,table,shed,tin,stall,booth,danceFloor,elder,house,dist,face,focus} from './geography.js'
import {experiment,trickGoal} from './tricks.js'
import {stations} from './lanterns.js'
import {stores,orders} from './earnings.js'
import {spend} from './almanac.js'
import {spoken} from './lines.js'
import {riverTrip} from '../icehole.js'
import {nearFishing} from '../fishing.js'
import {launchSled,trackAt} from '../sled.js'

// The marker stays on the door. Plan the route to its outside face,
// since the shed interior is sealed until the boards have been removed.
const points={snow:gate,shed:{...shed,approach:{x:shed.x,z:shed.z+3.08}},box:tin,join:table,fair:stall,stew:{x:11,z:-122},fish:{x:44,z:-74},
  bun:table,paste:house,wrap:table,dinner:table,ride:trackAt(0),dance:danceFloor,portrait:table}
const messages={
  snow:'朝门口按住左键或 F 吹雪　R 换边',shed:'瞄准红福字　R 重砍，或 1 换电镐',box:'走近铁盒，按 E 打开',
  join:'桌腿对准榫眼，再敲三下木钉',fair:'走到摊前按 E　也可以玩套圈',stew:'R 劈柴　E 对准下一墩或添柴',
  fish:'按住左键砍冰，E 下竿，咬钩再收线',bun:'回院揉面，包上红豆馅，摆满一屉',
  paste:'站到正房门口，贴好一副春联',wrap:'到桌边，按着饺子皮捏出褶儿',dinner:'回院点一挂鞭，叫大伙儿吃饭',
  ride:'上山借爬犁，按 W 蹬地，左右碰铃',dance:'跟着节拍点两边的鼓面',portrait:'回家照相，和旧照片放在一起'
}
const touchMessages={
  snow:'按住「使用」，朝院门口吹雪',shed:'点「重砍」劈开红福字处的门板',
  box:'走近铁盒，点「捧起旧铁盒」',fair:'点年货摊，也可以玩套圈',
  stew:'点「重砍」劈柴，点提示对准下一墩',fish:'按住「重砍」凿冰，点提示下竿',ride:'按住「蹬地」，推摇杆转弯'
}
const actions={box:'捧起旧铁盒',join:'给八仙桌接腿',fair:'逛年货摊',stew:'帮桂枝姐看锅',fish:'到河心凿冰',
  bun:'揉面做粘豆包',paste:'挑春联',wrap:'捏饺子',dinner:'点鞭炮，开席',ride:'借爬犁上山',dance:'跟着于婶扭秧歌',portrait:'照全家福'}
const relation={snow:3,shed:0,box:0,join:0,fair:1,stew:2,fish:4,bun:1,paste:0,wrap:1,dinner:2,ride:3,dance:1,portrait:0}
const targets={snow:5,shed:100,box:1,join:3,fair:3,stew:3,fish:1,bun:3,paste:3,wrap:4,dinner:1,ride:1,dance:12,portrait:1}
const near=(g,p,r=3.2)=>dist(g,p)<r
const dir=(g,p)=>((p.x-g.x)*g.sin-(p.z-g.z)*g.cos)/Math.max(.1,dist(p,g))
const exposed=z=>!!(z.opened||z.mask)
export function season(g,buildings){
  const y=g.year
  let ui,scene,input,tipUntil=0,tip='',loot='',lootUntil=-4,talk,queued,enter=-4
  let oldStep=-1,nearStall=-40
  const id=()=>task(y).id
  const last=()=>y.done&&y.step===path.length-1
  const playing=()=>y.tracking&&!last()
  const fishReady=()=>!!(y.goods&16||g.catch.fish)
  const busyHands=()=>g.driving||g.sled||g.fishing||g.physics?.held||g.finds.held>=0||g.county.camera.active
  const year={buildings,get touch(){return !!input?.touch},get story(){return playing()},get id(){return id()},get ended(){return last()},
    get byCounter(){
      if(!y.started||y.target||g.driving||g.pitch<-.79||g.triggerDown)return false
      return (near(g,stall,5.45)&&dir(g,stall)>.37)||(near(g,booth,5.34)&&dir(g,booth)>.37)
    },
    get hasFrame(){return !!framePaper()},
    get byFrame(){return byFrame()},
    get talking(){
      if(!y.started||g.tool===2||g.aim>.01||g.action>0||g.hold>0||g.triggerDown||g.sled||g.driving)return false
      if(byFrame())return true
      const visitor=store.client()
      const p=visitor?.point.host??(year.line?.who===0?elder:null)
      return p&&near(g,p,4.21)&&dir(g,p)>.644
    },get riddle(){return pendingLamp()},get activity(){return scene?.active},get stage(){return scene},
    get line(){return g.time<talk?.end?talk:null},get tip(){return g.time<tipUntil?tip:''},
    get loot(){return g.time<lootUntil?loot:''},
    say,clearVoice,talkTo,effect,note,receipt,point,action,use,guide,goal,atFair,advance,begin,complete,track,
    loss:(...a)=>store.loss(...a),experiment:i=>experiment(g,i),event,update,build,finishActivity,open,store:null,
    photo:()=>scene?.show('photo'),get exposed(){return exposed(buildings.desk)},sync,
    get date(){return days[chapter(y)]},get amount(){return amount()},
    get destination(){return point()},
    get taskName(){return id()==='fish'&&fishReady()?'给年夜饭留条鱼':task(y).name},
    get directions(){
      if(id()==='fish'&&fishReady())return (y.goods&16?'年货篮里有条鲜鲤鱼。':'鱼篓里有现成的鱼。')+
        (year.touch?'点「留一条鱼给年夜饭」就能收好。':'按 E 留一条，等除夕炖上。')
      return year.date[3]
    },
    get next(){return path[y.step+1]},
    attach(opts){ui=opts.ui;input=opts.input;scene=opts.scene},
    get status(){return oldStep===y.step?enter:-10}
  }
  const store=year.store=stores(g,year)

  function effect(name,extra){g.fire('spring',{name,...extra})}
  function note(s,d=3.6){tip=s;tipUntil=g.time+d}
  function receipt(s,d=2.7){loot=s;lootUntil=g.time+d}
  function say(who,line,interrupt=false){
    if(!spoken[who]?.[line])return
    if(!interrupt&&g.time<(talk?.end??-1)+.06){
      queued={who,line};return
    }
    const [a,b,text]=spoken[who][line]
    talk={who,line,text,start:g.time,end:g.time+Math.max(b-a,1.84)}
    queued=null
    effect('say',{who,line})
  }
  function talkTo(who,text,span){
    clearVoice();talk={who,text,start:g.time,end:g.time+span}
  }
  function clearVoice(){
    talk=queued=null;effect('quiet')
  }
  function sync(){
    buildings.sync()
    g.refreshObstacles()
  }
  function open(name='home'){
    g.fire('menu',{page:'year-'+name})
  }
  function dismiss(){
    tipUntil=lootUntil=-1
    ui?.clearToast?.()
  }
  function track(active=true,clearRoute=active){
    dismiss()
    y.tracking=active;y.progress=0;y.target=0;g.auto=false
    if(!active)clearVoice()
    store.dismissClient()
    if(clearRoute){
      g.tracking=g.neighbors.tracking=g.sweeps.tracked=-1
      g.sweeps.onWay=false;g.autoTrack=false;g.finds.goal=-1
      g.worksite=-1;g.winter.prep=0
    }
    g.fire('save')
  }
  function begin(){
    if(!y.started){
      y.started=true;g.wallet+=200
      sync()
      for(let j=0;j<g.neighbors.finished.length;j++){
        if(g.neighbors.finished[j]<0)continue
        const i=[3,4,1][j]
        bond(y,i,24);y.helped|=1<<i
      }
      track()
      effect('return')
      guide(true)
      receipt('回乡盘缠　+200 元',4.8)
    }else if(last())open()
    else{track();guide()}
  }
  function point(){return y.done?null:id()==='fish'&&fishReady()?table:points[id()]}
  function nextLabel(){return last()?'翻看过年纪念册':'去'+days[chapter(y)+1][0]+' · '+days[chapter(y)+1][1]}
  function dayEntry(){
    const b=task(y)
    enter=g.time;oldStep=y.step
    if(b.id==='stew'||b.id==='portrait'||b.id==='dance'||b.id==='dinner')return
    if(b.voice!=null)say(b.voice,b.line,true)
  }
  function advance(){
    if(!y.done)return guide()
    if(last())return open('album')
    y.step++;y.done=false
    track()
    const extra=collectRent(g)
    guide(true)
    if(extra)receipt('东场收成　'+extra,4.1)
    g.fire('save')
  }
  function pickPlank(){
    const b=buildings.barn.body
    const targets=[[-.584,1.101],[.598,1.07],[-1.314,1.238],[1.437,1.17],[.321,.552],[-1.179,1.816],[1.033,1.822],[-1.658,.641],[1.766,.632],[-2.04,1.693],[2.04,1.693]]
    const floor=buildings.barn.floor
    for(const [u,h] of targets){
      const x=shed.x+u,z=shed.z+1.577
      if(!b||b.intersects(x-.051,floor+h-.051,z-.177,x+.051,floor+h+.051,z+.146))
        return {x,z,y:floor,h}
    }
    return {x:shed.x,z:shed.z+1.56,y:floor,h:2.344}
  }
  function guide(announce=false){
    if(!y.started)return begin()
    if(y.done)return advance()
    if(!y.tracking)track()
    dismiss()
    if(announce||id()==='shed'&&year.line?.line===0)clearVoice()
    if(id()==='ride'){
      launchSled(g)
      if(announce)dayEntry()
      return
    }
    const q=id(),p=points[q]
    if(q==='snow')focus(g,10.55,10.34,year.touch?{...gate,z:10.82}:gate,.79,2)
    else if(q==='shed'){
      const target=pickPlank()
      focus(g,target.x,shed.z+3.51,target,target.h,1)
      g.county.pool.update()
    }else if(q==='box')focus(g,tin.x+.44,tin.z+1.89,tin,.183,1)
    else if(q==='fair')focus(g,stall.x-.334,stall.z-3.062,stall,1.286,1)
    else if(q==='stew'){
      g.aunt.visit()
      // If someone wrecked the stove beforehand, the fallback is a
      // neighbourhood potluck. Do not reset the player's entire map.
      if(g.aunt.ruined)note('锅台倒了　·　去借邻居的蒸锅',5)
      else if(!g.aunt.done&&!g.aunt.cooking)g.aunt.use()
    }else if(q==='fish'){
      if(fishReady()){
        focus(g,14.2,12.8,table,.67)
      }else riverTrip(g)
    }else if(q==='paste')focus(g,14.03,6.283,p,1.611,1)
    else if(q==='dance')focus(g,p.x,p.z+4.461,p,1.136,1)
    else focus(g,table.x+.364,table.z+2.659,table,.794,1)
    if(announce)dayEntry()
    if(!announce&&q==='shed'&&!year.line)say(0,3)
    g.fire('save')
  }
  function amount(){
    const q=id()
    if(y.done)return targets[q]
    if(q==='snow')return Math.min(targets.snow,g.neighbors.snow)
    if(q==='shed')return y.shed
    if(q==='fair')return bits(y.goods&7)
    if(q==='stew')return g.aunt.done?3:Math.min(3,g.aunt.split.size)
    if(q==='fish')return +fishReady()
    if(q==='join')return y.table
    if(q==='bun')return y.buns
    if(q==='wrap')return y.dumplings
    if(q==='paste')return y.stuck
    return 0
  }
  // The guest hangs a lantern as soon as the order changes hands. Use the
  // same reach and sight line for the prompt and for the objective panel.
  function occupied(){
    return playing()||y.progress||y.target||scene?.active||g.tracking>=0||g.neighbors.tracking>=0||
      g.sweeps.tracked>=0||g.worksite>=0||g.finds.goal>=0||busyHands()
  }
  function framePaper(){
    if(!last()||!y.photo||!buildings.frame)return
    const {material,site}=buildings.frame
    return site.hang.find(r=>r.mesh.material===material&&(!r.removed||r.tear?.mesh))
  }
  function byFrame(){
    const p=buildings.frame
    return !!(last()&&p&&g.z>p.z&&near(g,p,4.8)&&dir(g,p)>.849&&!occupied()&&framePaper())
  }
  function pendingLamp(){
    if(!y.started||y.medals===y.lamp||occupied())return
    for(const p of stations)if((y.medals&1<<p.i)&&!(y.lamp&1<<p.i)&&near(g,p.post,4.1)&&dir(g,p.post)>.55)return p
  }
  function atFair(){
    if(!y.started||!near(g,stall,14)&&!near(g,booth,10))return
    const count=bits(y.goods&7),full=count===3
    const rings=dist(g,booth)<dist(g,stall)
    return {chapter:'阴魂镇　·　赶大集',name:full?'年货备齐了':'逛年货摊',
      detail:full?'还能去套圈，给家里添点彩':'冻梨、黄米面、大红纸　'+count+' / 3',
      point:rings?booth:stall,progress:count/3,
      key:rings?'套圈摊前按 E　·　套着啥拿啥':'摊前按 E 买年货　·　也能去套圈'}
  }
  function goal(){
    if(byFrame())return {name:'墙上的两张全家福',chapter:'老牛圈村　·　正月十五',detail:'一九八八年和今年，都在这儿了',
      key:year.touch?'点「翻看全家福」':'E 翻看全家福　·　8 回村纪念册',progress:1,year:true}
    const lamp=pendingLamp()
    if(lamp)return {name:'灯下猜谜 · '+lamp.title,chapter:'十区年灯　'+bits(y.medals)+' / 10',
      detail:'猜中给年灯系金穗　'+bits(y.lamp)+' / 10',key:year.touch?'点「猜一盏灯谜」':'E 猜灯谜　·　M 看年灯地图',
      progress:bits(y.lamp)/10,point:lamp.post,year:true}
    if(y.target&&!g.driving)return trickGoal(g)
    if(!y.progress&&!playing()||g.driving)return
    if(y.progress){
      const o=orders(g)
      return {name:o.ask,chapter:'捎个活儿 · '+o.area,detail:o.text+'　+'+o.cash+' 元',
        key:o.ready?year.touch?'走到跟前，点交货提示':'走近交货，按 E 结账':year.touch?'拆旧房取料，也能在年历里买料':'破拆取料　8 买料',progress:Math.min(1,y.stock[o.type]/o.need),point:o.near?o.point:o.point.view,year:true}
    }
    const name=year.taskName,d=days[chapter(y)][0]
    if(y.done)return {chapter:d+'　·　办妥了',name:days[chapter(y)][1],detail:nextLabel(),
      key:input?.touch?'点「下一页」过下一天':'X 下一页　·　8 去东场盖房',year:true,progress:1}
    const q=id(),p=point(),n=amount(),v=targets[q]
    if(q==='fish'&&n)return {name,chapter:d+'　·　'+days[chapter(y)][1],
      detail:y.goods&16?'年货篮里有条鲜鲤鱼':'鱼篓里有 '+g.catch.fish+' 条鱼',
      key:year.touch?'点「留一条鱼给年夜饭」':'E 留一条鱼给年夜饭',year:true,progress:1}
    const meters=Math.round(dist(g,p))
    let key=year.touch&&touchMessages[q]||messages[q]
    let detail=q==='snow'?'门前积雪　'+n+' / 5 平米':q==='shed'?'掀开仓门　'+n+'%':
      q==='fair'?'年货 '+n+' / 3　·　摊前买或套圈赢':q==='stew'?g.aunt.cooking?'酸菜炖肉　·　等锅开':'桦木柴　'+n+' / 3':
      q==='fish'?'凿冰钓鱼，也能去赶集':actions[q]
    if(q==='fish'&&nearFishing(g)){
      detail='冰眼通了，水底有动静'
      key=''
    }
    if(q==='shed'&&y.shed>0)key=input?.touch?'点「对准下一块」再重砍':'E 对准下一块门板　R 重砍'
    const away=meters>(q==='snow'||q==='stew'?6:4)
    if(away)key=year.touch?'点「带路」直接过去':'X 直接过去　·　也可以跟着路标走'
    else if(q==='stew'){
      if(g.aunt.ruined){
        detail='锅砸了，去邻居家借一口'
        key=year.touch?'点「借邻居家锅台」':'E 借邻居家锅台'
      }else if(g.aunt.cooking)key='等锅开，再把炖肉端回家'
      else if(g.aunt.done||n>=3)key=year.touch?'点提示帮桂枝姐看锅':'走近锅台按 E，帮桂枝姐看锅'
    }
    return {name,chapter:d+'　·　'+days[chapter(y)][1],detail,key,year:true,travel:away,progress:n/v,point:p}
  }
  function action(){
    if(!y.started||busyHands())return
    const a=(mode,label)=>({id:'year',mode,label})
    if(byFrame())return a('print','翻看全家福')
    if(y.progress){
      const o=orders(g)
      if(o.near)return o.ready?a('deliver','给'+owners[o.who]+'送'+o.need+'份'+stock[o.type]):a('work','缺材料　·　去备货')
    }
    const q=id(),tracked=playing(),p=point()
    if(tracked&&y.done&&g.time-enter>.58&&!g.aunt?.action()&&
      (near(g,points[q],5.26)||q==='fish'&&near(g,table,4.5)))return a('next',nextLabel())
    if(tracked&&!y.done&&q==='fish'){
      if(fishReady())return a('takeFish','留一条鱼给年夜饭')
      if(nearFishing(g))return
    }
    if(near(g,booth,3.92)&&dir(g,booth)>.18)return a('ring','套圈儿　·　套着啥拿啥')
    if(near(g,stall,3.525)&&dir(g,stall)>.18||y.tracking&&q==='fair'&&near(g,stall,2))return a('shop','于婶的年货摊')
    if(tracked&&!y.done){
      if(q==='stew'&&g.aunt.local){
        if(g.aunt.ruined)return a('borrow','借邻居家锅台　·　帮忙烧火')
        if(g.aunt.done)return a('ready','把炖肉端回家')
        return
      }
      if(q==='shed'&&y.stock[0]>=4&&y.shed<100&&!near(g,shed,4.1))return a('wood','拿 4 根现成木方换榆木')
      if(q==='shed'&&near(g,shed,4.2)&&g.tool===1&&g.time-enter>.7)return a('go',y.shed?'对准下一块门板':'对准仓门红福字')
      if(q!=='snow'&&q!=='shed'&&q!=='fish'&&q!=='stew'&&near(g,p,q==='dance'?6:3.775))return a(q==='fair'?'shop':'do',actions[q])
      if(!near(g,p,q==='stew'?5:q==='snow'?6:4)&&!g.inHouse&&!g.hexi?.local()&&!g.aunt?.local){
        if(dir(g,p)>.43||near(g,table,4.12)||near(g,shed,5.57)||near(g,gate,6.55)||near(g,stall,6.1))return {...a('go','前往 · '+task(y).name),travel:true}
      }
    }
    if(y.target)return
    const lamp=pendingLamp()
    if(lamp)return a('lamp'+lamp.i,'猜一盏灯谜 · '+lamp.title)
    const customer=store.client()
    if(customer?.received&&near(g,customer.point.host,3.66)&&dir(g,customer.point.host)>.65)
      return a('work','问'+owners[customer.who]+'下一单去哪儿')
    if(customer?.who!==0&&near(g,elder,2.7)&&dir(g,elder)>.731)return a('elder','跟赵叔唠两句')
    if(near(g,table,2.22)&&dir(g,table)>.49)return a('home','看看年历')
  }
  function use(a){
    switch(a.mode){
      case 'do':return scene.show(id()==='box'?'photo':id())
      case 'next':return advance()
      case 'go':return guide()
      case 'wood':if(y.stock[0]>=4){spend(y,0,4);y.shed=100;complete('shed')}return
      case 'takeFish':
        if(y.goods&16)y.fish=2
        else if(g.catch.fish){
          g.catch.cash-=Math.ceil(g.catch.cash/g.catch.fish);g.catch.fish--;g.catch.cooked++
          y.fish=1;bond(y,4,14)
        }
        if(y.fish)complete('fish')
        return
      case 'ready':return complete('stew')
      case 'borrow':return scene.show('borrow')
      case 'shop':return scene.show('shop')
      case 'ring':return scene.show('ring')
      case 'deliver':if(store.deliver())y.progress=0;return
      case 'elder':say(0,y.owed&1?2:finished(y,'join')?7:1,true);return
      default:open(a.mode)
    }
  }
  function complete(q){
    if(!y.started||y.done||q!==id())return false
    const prev=task(y),next=path[y.step+1]
    const cash=prev.cash
    g.wallet+=cash;g.auto=false
    if(q==='shed'){y.stock[0]=Math.max(1,y.stock[0]);g.wood+=3;say(0,4,true)}
    if(q==='join'){say(0,6,true);receipt('赵叔把平安结系到了斧柄上',4.7)}
    if(q==='fair')say(1,6,true)
    if(q==='stew'&&!g.aunt.caption)say(0,8)
    if(q==='bun')say(1,8,true)
    if(q==='fish')g.teaBuff=Math.max(g.teaBuff,125)
    if(q==='ride')y.stars|=1<<8
    if(q==='dinner'||q==='dance')g.temperature=100
    bond(y,relation[q],q==='stew'?38:q==='fish'?20:16)
    if(next?.day===prev.day)y.step++
    else y.done=true
    if(q==='portrait')y.tracking=false
    g.fire('orderDone')
    sync()
    enter=g.time;oldStep=y.step
    if(q==='snow')lootUntil=-1
    note(prev.name+'　✓'+(cash?'　+'+cash+' 元':''),2.6)
    g.fire('save')
    return true
  }
  function finishActivity(q){
    if(q==='photo')q='box'
    if(q==='shop'||q==='ring'){
      if(id()==='fair'&&roomFor(y))complete('fair')
      if(id()==='fish'&&y.goods&16){y.fish=2;complete('fish')}
      return
    }
    if(q==='borrow')q='stew'
    complete(q)
  }
  function build(i,n){
    if(!putUp(y,i,n))return false
    track(false)
    sync()
    const p=lots[i]
    focus(g,p.x+.446,p.z+4.747,p,1.5,1)
    g.fire('build');g.fire('save');effect('peg')
    say(0,n===1?7:3,true)
    receipt(plans[n].name+'落成　·　'+plans[n].effect,4.5)
    return true
  }
  function event(e){
    store.event(e)
    if(!y.started)return
    g.marketNoise?.(e)
    g.gateNoise?.(e)
    if(e.type==='newDay'||e.type==='mend')sync()
    if(e.type==='serve'&&playing()&&id()==='stew'&&g.aunt.done)complete('stew')
    if(e.type==='aunt'&&talk)clearVoice()
  }
  function update(dt){
    if(!y.started)return
    if(queued&&g.time>=(talk?.end??0)+.11)say(queued.who,queued.line,true)
    store.flush()
    if(playing()&&!y.done&&!scene?.active){
      const q=id()
      if(q==='snow'&&g.neighbors.snow>=targets.snow)complete(q)
      else if(q==='shed'&&y.shed>=100)complete(q)
      else if(q==='ride'&&g.sled?.finish)complete(q)
      else if(q==='fair'&&roomFor(y))complete(q)
    }
    if(!scene?.active&&!g.aunt.caption&&near(g,stall,7)&&g.time>nearStall+28){
      if(!year.line&&g.time-enter>4.9)say(1,1+Math.round(g.time)%2)
      nearStall=g.time
    }
  }
  return year
}

import {clamp} from '../../snow/ice.js'
import * as T from 'three'
import {pastry} from './pastry.js'
import {bellows} from './hearth.js'
import {workbench,carpentry} from './carpentry.js'
import {tableHand} from './workhands.js'
import {lines,bond} from './almanac.js'
import {focus,table,house} from './geography.js'
import {basket,steamer} from './steamer.js'
import {kitchenSteam} from './steam.js'
const {PI,sin,cos,abs,min,max,sqrt}=Math
const ease=t=>t*t*(3-2*t)

export function handwork(api){
  const {y,h,g,scene,c,wrap,cfg,nav,button,exit,camera,finish}=api,{m}=c
  const height=h.buildings.desk.floor+.865
  const board=c.kit(scene,table.x,height,table.z)
  const bench=workbench(c)
  board.box(0,.032,.052,1.151,.06,.795,bench.mat,0,0,0,.021)
  board.box(0,.024,.047,1.17,.022,.809,m.timber,0,0,0,.005)
  board.finish()
  const work=carpentry(c,board.root,h,table)
  const kitchen=c.kit(board.root)
  const {rows,rolls,lid,produce}=steamer(c,kitchen.root)
  const food=pastry(c,kitchen.root)
  const stove=bellows(c,board.root,h,table)
  const lump=c.kit(kitchen.root,-.087,.064,.069)
  produce.single(lump,1,0,0,0,.104,1.607)
  lump.finish()
  const tastes=[
    ['红豆沙','于婶好感 +5',0x8e2719],
    ['白芸豆','额外加 2 份玉米',0xf4db94],
    ['红枣泥','桂枝姐好感 +5',0xb74a18]
  ]
  const beans=tastes.map(([,,color])=>{
    const kit=c.kit(kitchen.root,-.087,.219,.066)
    for(let j=0;j<6;j++)kit.ball(.031*sin(j*2.4),.005,.034*cos(j*2.4),.019,.019,.017,color,10)
    return kit.finish()
  })
  const fingers=[-1,1].map(d=>tableHand(c,kitchen.root,d))
  const gripPoints=[new T.Vector3(),new T.Vector3()]
  let handed=0,correct=false
  const steam=kitchenSteam(scene)
  board.root.visible=false
  let name='',held=false,prog=0,hit=0,done=0,beat=0,mouse=0,offset=0,grab=false,lastX=0,lastY=0,grade='',quality=0,ideal=0
  let widget,fill,label,txt,stamp,caption
  const count=()=>name==='join'?y.table:name==='paste'?y.stuck:name==='bun'?y.buns:name==='borrow'?quality:y.dumplings
  const total=()=>name==='wrap'?4:3
  function start(q){
    name=q
    const paste=q==='paste',join=q==='join',bun=q==='bun',borrow=q==='borrow'
    held=grab=false;mouse=beat=hit=done=prog=offset=quality=ideal=0;grade=''
    if(paste){
      h.sync()
      focus(g,14,h.buildings.gate.present()?8.771:7.333,house,1.43,1)
    }
    else focus(g,table.x,table.z+1.731,table,.67,1)
    board.root.visible=!paste;work.root.visible=join;kitchen.root.visible=!join&&!borrow
    stove.root.visible=borrow
    stove.reset()
    lump.root.visible=bun;food.root.visible=!bun
    work.begin(y.table)
    correct=false;handed=0
    bench.pose(join?1:0)
    const t={join:['榆木榫卯','修八仙桌','铜钉对上金线时，点一下落锤。','落锤'],
      bun:['大黄米 · '+tastes[y.filling][0],'蒸粘豆包','按住揉面，进了金色这一段再松手。','揉面'],
      wrap:['酸菜 · 猪肉','捏元宝饺子','从一头划到另一头，或按住捏紧饺子边。','捏合'],
      borrow:['借邻居的锅','帮忙看火','按住拉风箱，火候到金线就松手。','拉风箱'],
      paste:['红纸 · 金墨','贴春联','拖着红纸对齐金线，再松手。也能等它摆正时点一下。','贴好']}[q]
    if(paste&&h.buildings.gate.present())t[0]='正房受损 · 先贴在迎春架上'
    wrap.innerHTML=exit('先放下')+nav(t[0],t[1])+
      (paste?'<div class="ys-paper"><strong id="yVerse"></strong></div>':'')+
      '<div class="ys-do"><div class="ys-points"><strong></strong><b></b></div><small>'+t[2]+'</small>'+
      '<div class="ys-gauge"><i></i><em></em></div><div class="ys-choices">'+
      (bun?button('filling','换馅 <kbd>Q</kbd>','ys-secondary',!!y.buns):'')+
      (paste?button('choice','换一副 <kbd>Q</kbd>','ys-secondary',!!y.stuck):'')+
      '<div class="ys-main" id="yForce">'+t[3]+' <kbd>F</kbd></div></div></div>'
    widget=wrap.querySelector('.ys-gauge');fill=widget.lastElementChild
    label=wrap.querySelector('.ys-points strong');txt=wrap.querySelector('.ys-points b')
    stamp=wrap.querySelector('#yVerse');caption=wrap.querySelector('.ys-do small')
    if(bun)flavour()
    if(q==='wrap')h.say(1,7,true)
    if(paste)paper()
    sync()
  }
  function flavour(){
    const option=tastes[y.filling]
    txt.textContent=option[1]
    wrap.querySelector('.ys-heading small').textContent='大黄米 · '+option[0]
  }
  function paper(){
    const v=min(2,y.stuck)
    stamp.innerText=lines[y.paper][v]
    stamp.parentNode.dataset.n=v
    label.innerText=['上联　右侧','下联　左侧','横批'][v]
  }
  function sync(){
    if(name!=='paste')label.textContent=['手艺　','包好了　','蒸屉　','添柴　'][['join','wrap','bun','borrow'].indexOf(name)] +count()+' / '+total()
    else paper()
    for(let j=0;j<4;j++){
      rolls[j].visible=j<count()&&name!=='wrap'
      rows[j].visible=j<count()&&name==='wrap'
    }
    lid.root.visible=!!done
    const press=['bun','wrap','borrow'].includes(name)
    widget.style.setProperty('--at',press?'78%':'50%')
    widget.style.setProperty('--win',press?'30%':'28%')
    if(count()>=total()&&!done)success()
  }
  function success(){
    done=1.554
    txt.textContent=['bun','borrow'].includes(name)?'开锅喽！':name==='wrap'?'饺子出锅！':name==='paste'?'福到家了！':'这下稳当了！'
    caption.textContent='漂亮　·　'+count()+' / '+total()
    held=false;lid.root.visible=true
    if(name==='wrap'||name==='bun'||name==='borrow')h.effect('steam')
    else if(name==='paste')h.say(0,9,true)
  }
  function attach(){
    if(done||hit>.09)return
    const q=name,work=q==='join',paste=q==='paste'
    const gap=abs(prog-(work||paste?.5:.78))
    if(!work&&!paste&&prog<.16)return
    const perfect=gap<.136
    if(!perfect&&paste&&abs(prog-.5)>.239&&ideal===0){
      ideal=1;txt.textContent=prog<.5?'再往右些':'往左挪挪';return
    }
    if(perfect){
      y.perfect++;g.wallet+=4
    }
    const n=count()+1
    grade=perfect?'正合适　+4 元':paste?'赵叔帮你扶正了':work?'钉住了':'成了！'
    txt.textContent=grade;ideal=0
    handed=prog;correct=perfect
    hit=.31;held=false;prog=0
    if(!work&&name!=='borrow')h.effect(paste?'paper':'dough',{rate:.93+.044*n})
    if(work)y.table=n
    else if(paste){
      y.stuck=n
      const b=wrap.querySelector('[data-y=choice]')
      if(b)b.disabled=true
    }else if(q==='wrap')y.dumplings=n
    else if(q==='bun'){
      y.buns=n
      wrap.querySelector('[data-y=filling]').disabled=true
      if(n===3){
        if(y.filling===1)g.grain+=2
        else bond(y,y.filling===2?2:1,5)
      }
    }
    else quality=n
    h.sync();g.fire('save')
    sync()
  }
  function down(e){
    if(done||hit>.09||held)return
    if(name==='join')return attach()
    held=true;grab=!!e;offset=prog;lastX=e?.clientX||0;lastY=e?.clientY||0
    mouse=0
  }
  function move(e){
    if(!held||!grab)return
    const x=e.clientX,z=e.clientY
    if(name==='paste')offset=clamp(offset+(x-lastX)/min(420,innerWidth*.561))
    else mouse+=Math.hypot(x-lastX,z-lastY)/min(389,innerWidth*.59)
    lastX=x;lastY=z
  }
  function up(k){
    if(!held||!['KeyF','KeyE','Space','Enter','KeyR','pointer'].includes(k))return
    held=false;grab=false
    attach()
  }
  function key(k){
    if(k==='KeyQ')return press(name==='bun'?'filling':'choice')
    if(['KeyF','KeyE','Space','Enter','KeyR'].includes(k))down()
  }
  function press(id){
    if(id==='filling'&&name==='bun'&&!y.buns){
      y.filling=(y.filling+1)%3;flavour();h.effect('bowl');g.fire('save')
    }
    if(id==='choice'&&!y.stuck&&name==='paste'){
      y.paper=(y.paper+1)%lines.length;paper();h.effect('paper')
    }
  }
  function draw(dt,cam){
    const t=api.age
    beat+=dt;hit=max(0,hit-dt)
    const paste=name==='paste',join=name==='join',n=count()
    if(done){
      const was=done
      done-=dt
      if(was>.842&&done<=.842&&['wrap','bun'].includes(name))h.effect('lid',{gain:.558,x:table.x+basket.x,z:table.z+basket.z})
      if(done<=0){finish();return}
    }
    if(join||paste){
      prog=(held&&grab)?offset:.5+sin(beat*(join?2.993:2.193)+n*1.7)*.435
    }else if(held&&!done){
      prog=min(1,prog+dt*(name==='wrap'?1.252:.873)+mouse)
      mouse=0
      if(prog>=1)attach()
    }
    fill.style.left=(prog*100).toFixed(1)+'%'
    if(paste){
      if(y.stuck>=3)stamp.parentNode.hidden=true
      stamp.style.transform='translateX('+((prog-.5)*113).toFixed(1)+'px) rotate('+((prog-.5)*18).toFixed(2)+'deg)'
      const offset=h.buildings.gate.present()?1.488:0
      camera(cam,[14,1.848,7.427+offset],[14,1.448,3.61+offset],54)
      return
    }
    const x=table.x,z=table.z
    camera(cam,[x+.036,height+(join?1.098:1.076),z+(join?.918:.993)],[x,height+(join?.164:.081),z+.164],join?43.8:43.2)
    if(join){
      const kick=work.update(t,n,hit,correct,cfg.motion)
      if(kick){cam.position.y+=kick;cam.updateMatrixWorld()}
      return
    }
    if(name==='borrow'){
      const moved=hit?handed+(1-handed)*ease(clamp((.31-hit)/.213)):prog
      camera(cam,[x+.062,height+.804,z+1.365],[x,height+.238,z+.065],44)
      stove.update(t,moved,n,cam)
      return
    }
    const wrap=name==='wrap',since=.31-hit
    const finishing=!!hit
    const closed=finishing?handed+(1-handed)*ease(clamp(since/.097)):prog
    const grip=wrap?ease(clamp(closed*1.31)):held?.642+.358*cos(beat*16):finishing?.994:.078
    const pass=finishing?ease(clamp((since-.055)/.239)):0
    const pressed=grip*(1-pass)
    if(wrap)food.fold(closed)
    const making=(!done||finishing)&&pass<.314
    food.root.visible=wrap&&making
    lump.root.visible=!wrap&&making
    if(!wrap){
      lump.root.scale.y=1-.292*pressed
      lump.root.scale.x=1+.186*pressed
      lump.root.rotation.y=t*.376
    }
    let destX=0,destZ=0
    for(let j=0;j<4;j++){
      const row=wrap?rows[j]:rolls[j]
      const a=j*PI*.5,x=.091*sin(a),z=.091*cos(a)
      const placing=finishing&&n===j+1
      const v=placing?pass:1
      if(placing){destX=x+basket.x;destZ=z+basket.z}
      row.position.set((-.087-basket.x)*(1-v)+x*v,
        .011+.105*v+.227*sin(PI*v),(.064-basket.z)*(1-v)+z*v)
      row.scale.setScalar(1+.301*(1-v))
      row.visible=j<n&&(!placing||v>=.314)
    }
    for(let i=0;i<2;i++){
      const d=i?1:-1,point=gripPoints[i]
      if(done&&!finishing){fingers[i]();point.set(4,0,4);continue}
      const ripple=cfg.motion?sin(t*8.643+i*1.63):0
      if(wrap){
        const u=d*(.867-.431*grip)+.091*sin(closed*PI*3.51)*grip
        const f=ease(clamp(closed*1.49-(u+1)*.237))
        point.set(-.087+u*(.153-.023*f),.093+.087*f*sqrt(1-u*u)+.011*(1-grip),
          .064-.034*f*u*u+.008*ripple)
      }else point.set(-.087+d*(.114-.045*grip),
        .196-.06*grip+.004*ripple,.066+d*.027*ripple)
      const take=i===1?pass:0
      point.x+=(destX-point.x)*take
      point.y+=.052*take+.209*sin(PI*take)+.031*pass
      point.z+=(destZ-point.z)*take
      if(i===0)point.x-=.082*pass
      fingers[i](point,grip*(1-.68*take),wrap?1.243:1.081,
        -.096-.049*grip,.071+.176*grip)
    }
    bench.pose(2,...gripPoints,making?(wrap?1.13-.35*grip:.874+.129*grip):.001)
    for(let i=0;i<beans.length;i++){
      beans[i].visible=making&&!wrap&&i===y.filling&&closed<.601
      beans[i].position.y=.224-.059*grip-.071*closed
    }
    if(done){
      lid.root.position.y=.141+Math.max(0,done-.842)*.37+.005*cos(t*16)
      steam.tick(x+basket.x,height+.212,z+basket.z,t,.899)
    }
  }
  function close(){held=false;board.root.visible=false;steam.root.visible=false}
  return {start,draw,down,move,up,key,press,close,cancelInput(){held=grab=false}}
}

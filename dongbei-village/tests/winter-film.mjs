// Additional shots for rural-trailer.mjs --winter. All motion and sound
// inside each shot run through the same game tick, renderer and WebAudio bus.
export const winterShots=[
  [96,'老牛圈村 · 灶坑备柴','照着木纹，一斧劈开',0,17],
  [107,'老院门前','推开雪，找到了爷爷的冰尜',1,64],
  [127,'院边松树','换个高度，木头上再添一道口子',2,46],
  [59,'院边松树','绕到侧面，把倒木截成两段',3,24],
  [84,'老院门口','一记重斧，震下三挂冰溜子',12,25],
  [91,'吊死鬼沟 · 冰瀑','凿开河冰，取一块冰芯',4,39],
  [96,'大屁股沟 · 果窖','拆开木箱，冻苹果落进筐里',5,64],
  [93,'老屋西墙','河湾里找回来的小爬犁',6,64],
  [219,'老秃顶子','蹬一下，听着铃声下山',7,127],
  [62,'老母猪河 · 河湾','挑块冰面，凿出自己的冰眼',10,39],
  [230,'老母猪河 · 冰钓','漂沉了，收线！',11,164],
  [109,'老院火塘','冻苹果配上井水，煮壶果茶',8,66],
  [126,'老院火塘 · 晚饭','铁锅炖鱼，贴一圈玉米饼',13,84],
  [121,'老牛圈村 · 过大年','十盏冰灯都亮了',9,81]
]
export function winterTake(){
  const {g,draw,events,ui,env}=game
  const menu=(key,a)=>{
    ui.show(key)
    const btn=document.querySelector('#menu [data-a="'+a+'"]')
    if(!btn)throw Error('missing action '+a)
    btn.click()
    if(ui.page)throw Error('failed to take action '+a)
  }
  const requirePlay=(ok,why)=>{if(!ok)throw Error(why)}
  let roofAim=0
  window.winterFrame=(id,j,t,u,ease)=>{
    const cmd={turn:0,gas:0,use:false}
    const tree=g.trees[0]
    if(j===0){
      if(id===0){
        g.clock=15.372
        menu('winter','bench0')
      }else if(id===1){
        requirePlay(g.winter.lit===1,'wood delivery')
        g.chooseSweep(0);g.swapped=0
      }else if(id===2){
        requirePlay(g.winter.found&1,'ice top not found')
        const r=1.736,yaw=-1.949
        g.to({x:tree.x-r*Math.sin(yaw),z:tree.z+r*Math.cos(yaw),yaw})
        g.tool=1;g.swapped=0;g.fire('vehicle')
      }else if(id===3){
        requirePlay(g.felled===1,'failed to fell first tree')
        draw(.001,true)
        let log
        env.scene.traverseVisible(o=>{if(o.userData.log===tree.id)log=o})
        if(!log)throw Error('no log')
        const q=log.position,r=1.568,yaw=tree.dir+Math.PI/2
        g.to({x:q.x-r*Math.sin(yaw),z:q.z+r*Math.cos(yaw),yaw})
        g.pitch=Math.atan2(q.y-g.eye,r);g.fire('vehicle')
      }else if(id===12){
        requirePlay(tree.bucked,'log not split')
        g.eaves.next()
        roofAim=g.pitch
        g.clock=13.65;g.fire('vehicle')
      }else if(id===4){
        requirePlay(g.eaveHits.size===3,'missed a hanging icicle')
        g.clock=14.636
        menu('winter','bench5')
      }else if(id===5){
        requirePlay(g.winter.cores>0,'ice missing')
        g.clock=15.398
        menu('winter','bench1')
      }else if(id===6){
        requirePlay(g.winter.apples>0,'fruit missing')
        g.winter.found=1023
        menu('keepsakes','cabinet')
      }else if(id===7){
        g.clock=15.69
        menu('keepsakes','sled')
        requirePlay(g.sled,'no sled')
      }else if(id===10){
        requirePlay(g.sled?.next>=4,'too few chimes')
        g.clock=14.52
        menu('bag','river')
      }else if(id===11){
        requirePlay(g.river.holes.length===1&&g.findAction()?.id==='fish','missing fishing hole')
        g.use()
        requirePlay(g.fishing?.i>=3,'no new fishing spot')
        for(let i=0;i<55;i++)g.tick(1/30,{turn:0,gas:0,use:false})
      }else if(id===8){
        requirePlay(g.catch.fish,'missed catch')
        g.use()
        g.clock=17.896
        g.water=1
        menu('winter','fruitTea')
        requirePlay(g.cooking?.fruit,'fruit tea not started')
        g.cooking.left=1.98
      }else if(id===13){
        requirePlay(g.winter.fruitTea&&g.catch.fish,'tea or fish missing')
        g.clock=17.846
        menu('bag','supper')
        if(!g.pit)g.use()
        g.use()
        requirePlay(g.cooking?.fish,'no fish in the pot')
        g.cooking.left=1.688
      }else if(id===9){
        requirePlay(g.catch.cooked,'missed the meal')
        g.winter.lit=1023
        g.level=5;g.stove=120
        menu('winter','litHome')
      }
      events()
    }
    if(id===0){
      cmd.use=t>.228&&t<2.473
    }else if(id===1){
      g.pitch=-.139-.428*ease(t*2.2)-.14*ease((t-2.22)*1.71)+.454*ease((t-2.86)*1.51)
      g.yaw=.097+.247*ease((t-2.759)*1.248)
      cmd.use=t>.377&&t<2.643
      cmd.gas=t>.385&&t<2.773?.97:0
    }else if(id===2){
      g.pitch=-.041-.408*ease((t-.657)*2.743)+.264*ease((t-2.135)*1.74)-.613*ease((t-2.927)*1.18)
      cmd.use=(t>.233&&t<.431)||(t>1.021&&t<1.24)||(t>1.747&&t<2)
      cmd.heavy=t>1.63
    }else if(id===3){
      cmd.heavy=true;cmd.use=t>.36&&t<.508
    }else if(id===12){
      cmd.heavy=true;cmd.use=t>.24&&t<.40
      g.pitch=roofAim-1.67*ease((t-.731)*1.226)+.213*ease((t-2.047)*1.17)
    }else if(id===4){
      cmd.use=t>.241&&t<2.457;cmd.heavy=t>1.848
    }else if(id===5){
      cmd.use=t>.215&&t<2.236
      cmd.heavy=t>.76
      g.yaw=2.358-.472*ease((t-2.31)*1.366)
      g.pitch=-.247-.188*ease((t-2.29)*1.46)
    }else if(id===6){
      if(j===27)menu('keepsakes','reveal9')
      g.finds.spin=-.371+2.78*ease((t-1)*.486)
      g.finds.tilt=.16+.263*Math.sin(2.7*t)
      g.finds.zoom=1.142
    }else if(id===7){
      cmd.turn=[0,1,-1,1,0,-1,1,-1][g.sled.next]||0
      cmd.gas=t>.27?1:0
    }else if(id===10){
      cmd.use=t>.23&&t<1.328
      cmd.heavy=t>.749
    }else if(id===11){
      const f=g.fishing
      cmd.use=f.phase==='strike'||f.phase==='reel'&&f.strain<.681
    }else if(id===8){
      g.pitch=-.327-.194*ease(u*2.1)+.085*ease((t-2.533)*1.115)
      g.yaw=.09+.169*ease(u)
      if(j===78)g.use()
    }else if(id===13){
      g.pitch=-.61-.038*ease(u*1.7)+.134*ease((t-2.41)*.787)
      if(j===59)g.use()
    }else{
      g.yaw=.103+.314*ease(u)
      g.pitch=.004+.276*ease((t-.379)*.332)
    }
    return cmd
  }
}

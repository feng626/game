// Run the distributed offline build. Direct only the camera, placement,
// and controls. All breakage, moving fragments, shadows and
// sounds are produced by the same simulation as ordinary play.
export const countyShots=[
  [167,'阴魂镇    /    2  ·  斧头     R  ·  劈柴     E  ·  添火','桂枝姐的锅台，今儿炖酸菜',17,77],
  [183,'阴魂镇    /    5  ·  八磅锤     R  ·  重砸','手一滑，锅也能拆？',19,85],
  [78,'阴魂镇    /    5  ·  八磅锤     R  ·  重砸','从年集的一根棚柱开始',1,31],
  [136,'阴魂镇    /    6  ·  贴包     7  ·  依次引爆','这回，两头各来一下',2,89],
  [99,'大屁股沟    /    2  ·  斧头     R  ·  重砍','劈开果窖的门，进去瞧瞧',3,48],
  [139,'老牛圈村    /    6  ·  贴包     G  ·  拿起     R  ·  扔','把震荡包贴在压缸砖上，扔向窗户',4,69],
  [104,'老牛圈村    /    7  ·  引爆','再往后退两步，看看整面墙',14,48],
  [93,'老牛圈村    /    1  ·  冲击电镐     长按左键','从砖墙上凿出一条缝',18,49],
  [110,'吊死鬼沟    /    按住 R  ·  连续重砸','沿着冰帘凿一排',5,65],
  [105,'大裤裆沟    /    E  ·  点火','火顺着柴棚的木柱往上爬',6,83],
  [113,'老母猪河    /    6  ·  贴包     7  ·  引爆','拆了暖棚一角，积雪跟着掉',7,70],
  [157,'擦屁股岭    /    V  ·  上车     W  ·  前进     G  ·  镜头','开推雪车冲进锯木棚',8,77],
  [123,'海鸭子拉屎    /    海岛栈桥','桥板落了水，还能浮起来',10,81],
  [149,'海鸭子拉屎    /    0  ·  全景     7  ·  引爆','沿塔脚贴一圈，按 0 看全景',16,92],
  [111,'老秃顶子    /    6  ·  贴包     7  ·  引爆','山顶的哨亭，拆哪一侧好？',11,69],
  [73,'王八岭    /    6  ·  贴包','在塔门留下一只震荡包',12,35],
  [193,'王八岭    /    7  ·  引爆     9  ·  慢放','抬头看，风车倒了',9,115],
  [80,'王八岭    /    O  ·  全图复原','再来一遍，换个地方下手',15,53]
]
export function countyTake(){
  const {g,events,draw,rig,cfg}=game
  cfg.radio=false
  const c=g.county,tools=c.tools,phys=g.physics
  const check=(condition,s)=>{if(!condition)throw Error('辽宁全境 / '+s)}
  function aim(x,y,z){
    g.yaw=Math.atan2(x-g.x,g.z-z)
    g.pitch=Math.atan2(y-g.eye,Math.hypot(g.x-x,z-g.z))
  }
  function point(x,z,tx,ty,tz,maul=true){
    g.to({x,z});g.tool=1;g.maul=maul
    g.swapped=g.contact=g.rebound=g.aim=g.hold=g.action=0
    g.releaseAxe=false;g.strike=null;g.target=null;g.slowTime=false
    g.fire('vehicle');events();aim(tx,ty,tz)
    draw(.001,true)
  }
  const reset=()=>phys.reset(true)
  function pin(){check(tools.plant(),'落点没有可贴表面')}
  function pulse(){check(tools.detonate(),'没有震荡包')}
  let anchor
  window.countyFrame=(id,j,t,u,ease)=>{
    const cmd={gas:0,turn:0,use:false,heavy:false}
    const blend=(a,b)=>ease((j-a)/(b-a))
    if(!j){
      if(id===17){
        g.aunt.visit();events()
        draw(.001,true)
      }else if(id===19){
        check(g.aunt.split.size===3&&g.aunt.cooking>0,'柴和灶火未就绪')
        g.equip(1,true)
        aim(g.aunt.kettle.x,g.aunt.kiln.y+.842,g.aunt.kettle.z)
      }else if(id===1){
        check(g.aunt.ruined&&g.aunt.clip===5,'锅台未砸中或回应未播完')
        reset()
        point(16.53,-124.76,15.41,3.5,-122.54)
      }else if(id===2){
        check(c.totals.hits>0,'棚柱未命中')
        reset();point(18.42,-128.25,15.408,3.27,-122.54)
      }else if(id===3){
        check(tools.count===2&&c.totals.lost>8300,'两包未起效')
        reset();point(-46.69,-18.74,-45.79,3.08,-16.46,false)
      }else if(id===4){
        check(c.totals.hits>0,'窖门完好')
        reset();point(18.81,5.767,18.89,1.224,4.26)
      }else if(id===14){
        check(phys.stats.thrown&&tools.active.length,'砖还没扔出去')
        point(18.4,9.68,17.69,2.12,3.57)
      }else if(id===18){
        check(c.totals.blast&&tools.count,'墙面完好')
        reset();point(21.366,1.492,19.56,1.814,1.933,false)
        g.equip(0);g.swapped=0
      }else if(id===5){
        check(c.totals.hits>=5&&c.totals.lost>85,'电镐没有连续击中砖墙')
        reset();point(69,-177.83,69,5.12,-179.49)
      }else if(id===6){
        check(c.totals.hits>=2,'冰瀑没有破损')
        reset();point(65.57,53.03,67.08,4.32,51.29,false)
      }else if(id===7){
        check(c.totals.fire>0,'没有引燃木柱')
        reset();point(38.26,-63.3,39.03,2.24,-65.38)
      }else if(id===8){
        check(c.totals.blast>0,'暖棚没有受损')
        reset();point(7.05,-68.87,8.96,2.89,-69.86)
        const r=g.truck
        r.place(5)
        Object.assign(r,{x:-.56,z:-66.53,yaw:Math.PI/2,sin:1,cos:0,assist:false,cruise:false,lowered:true,lift:0})
        r.near=g.road.nearest(r.x,r.z);r.depth=r.probe()
        g.toggleCar();events();rig.select(0)
        check(g.driving,'没上车')
      }else if(id===10){
        check(c.totals.motor>0,'没有撞上林场')
        reset();point(117.32,-22,121.36,1.23,-21.97)
      }else if(id===16){
        check(c.pierFloor(121.36,-22)<.3&&c.goals.won.has(7),'木板还在栈桥上')
        for(let i=0;i<4;i++){
          const a=i*Math.PI/2,x=Math.cos(a),z=Math.sin(a)
          point(147.07+4.35*x,-22+4.35*z,147.07+2.4*x,2.11,-22+2.4*z)
          pin()
        }
        c.camera.toggle()
        check(c.camera.active,'全景没有开启')
      }else if(id===11){
        check(c.totals.fallen>47000&&c.broken.has('beacon'),'灯塔没有断开')
        reset();point(-38.84,-162.89,-38.34,26.65,-164.77)
      }else if(id===12){
        check(c.totals.blast,'没有砸开哨亭')
        reset();point(89.19,-87.36,91.26,4.875,-87.36)
      }else if(id===9){
        check(tools.active[0]?.b?.zone.plan===2,'未贴到风机')
        point(80.16,-73.07,88.14,10.3,-87.44)
      }else if(id===15){
        check(c.goals.won.has(6)&&c.totals.fallen>20000,'塔身还在原位')
        g.slowTime=false
      }
      anchor={yaw:g.yaw,pitch:g.pitch}
    }
    if(id===17){
      const a=g.aunt
      if(j<59){
        const glance=1-blend(28,58)
        g.pitch=anchor.pitch+.252*glance;g.yaw=anchor.yaw-.125*glance
      }
      if(j===57||j===90||j===121)cmd.heavy=cmd.use=true
      if(j===83||j===115||j===151||j===163)g.use()
    }else if(id===19){
      cmd.heavy=cmd.use=j===9
      const a=g.aunt,v=blend(28,84)-.54*blend(141,181)
      aim(a.kettle.x-.93*v,a.kiln.y+.842+.66*v,a.kettle.z+.45*v)
    }else if(id===18){
      cmd.use=j>5&&j<80
      aim(19.56,1.814-.774*blend(18,71),1.933-1.024*blend(14,60))
    }else if(id===1){
      cmd.heavy=cmd.use=j===10
      if(j>=27){
        cmd.gas=j<49?-.73:0
        g.pitch=anchor.pitch-.239*blend(27,64)
        g.yaw=anchor.yaw-.334*blend(29,72)
      }
    }else if(id===2){
      const x=15.408+6.385*blend(16,42)-3.203*blend(52,72)
      aim(x,3.27,-122.54)
      if(j===13||j===48)pin()
      if(j===76)pulse()
      if(j>84){
        g.pitch=anchor.pitch-.088*blend(84,132)
        cmd.gas=j>101?.426:0
      }
    }else if(id===3){
      const a=blend(24,54)
      aim(-45.79+.442*a,3.08-.961*a,-16.46)
      cmd.use=cmd.heavy=j===9||j===43
      if(j>59){
        g.yaw=anchor.yaw+.071
        cmd.gas=j<88?.756:0
        g.pitch=-.127+.235*blend(61,93)
      }
    }else if(id===4){
      if(j===11)pin()
      if(j===19)phys.grab()
      if(j===33)check(phys.held&&tools.active[0]?.host===phys.held,'没有拿到压缸砖')
      const a=blend(39,77)
      aim(18.89-1.429*a,1.224+.627*a,4.26-.654*a)
      if(j===85)phys.launch(true)
      if(j>91)cmd.gas=j<126?-.524:0
    }else if(id===14){
      if(j===10)pulse()
      cmd.gas=j>=35&&j<86?.584:0
      g.pitch=anchor.pitch-.151*blend(17,64)+.193*blend(64,100)
    }else if(id===5){
      cmd.turn=j>15?-.23:0
      cmd.use=cmd.heavy=j>=4&&j<93
    }else if(id===6){
      if(j===7)g.use()
      if(j>21){
        cmd.gas=j<44?-.441:0
        aim(67.08,4.32+.511*blend(23,79),51.29)
      }
    }else if(id===7){
      if(j===8)pin()
      cmd.gas=j>12&&j<43?-.931:0
      aim(39.03+1.182*blend(16,57),2.24,-65.38)
      if(j===56)pulse()
      if(j>75)g.pitch-=.231*blend(75,110)
    }else if(id===8){
      cmd.gas=j>5&&j<139?1:0
    }else if(id===10){
      if(j===8)pin()
      if(j===24)pulse()
      g.pitch=anchor.pitch-.328*blend(23,90)
      cmd.gas=j>60&&j<86?.266:0
    }else if(id===16){
      if(j===17)pulse()
      if(j>33&&j<105)c.camera.turn(-.57,.034)
    }else if(id===11){
      if(j===10)pin()
      if(j>11&&j<24)cmd.gas=-.55
      if(j===42)pulse()
      g.pitch=anchor.pitch+.161*blend(11,39)-.179*blend(59,103)
      g.yaw=anchor.yaw+.218*blend(15,44)
    }else if(id===12){
      if(j===9)pin()
      cmd.gas=j>17?-.956:0
      g.pitch=anchor.pitch+.694*blend(19,68)
    }else if(id===9){
      if(j===13)pulse()
      g.slowTime=j>56&&j<121
      g.pitch=anchor.pitch+.12*blend(0,38)-.462*blend(42,156)
      g.yaw=anchor.yaw+.191*blend(42,151)
    }else if(id===15){
      if(j===23){reset();g.fire('mend')}
      g.pitch=anchor.pitch+.59*blend(18,71)
      g.yaw=anchor.yaw-.181*blend(18,68)
      if(j===51)check(!c.totals.lost&&!c.tools.count,'复原不完整')
    }
    return cmd
  }
}

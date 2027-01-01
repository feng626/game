// Camera placement and input cues only. Each cut uses the playable scene,
// live surface queries, game clock, rigid bodies and the actual audio graph.
export const hexiShots=[
  [75,'河西老宅    /    3  ·  吹雪机','雪停了，先把小院扫出来',0,55],
  [89,'东柴棚    /    R  ·  重砍','一斧下去，棚角撑不住了',1,32],
  [122,'东砖墙    /    5  ·  八磅锤     R  ·  重砸','膝盖高来一锤，敲掉上沿就能过',11,61],
  [57,'正房    /    左键  ·  挥斧','隔着窗户，看看屋里有啥',2,20],
  [117,'正房    /    R  ·  重砍','中间、下沿、上沿，三斧开路',3,81],
  [84,'正房    /    G  ·  拿起     E  ·  收好','把老收音机抱到院子里',4,35],
  [82,'东柴棚    /    E  ·  点火     G  ·  攥雪球','趁着火小，扔个雪球灭了它',5,36],
  [103,'柴垛旁    /    G  ·  拿起     E  ·  点火     R  ·  扔出','烧着的桦木柴，碰到木柱会引火',10,33],
  [121,'白桦树    /    按住 R  ·  重砍','放倒白桦树，砸穿院墙和棚顶',6,82],
  [76,'冰河    /    R  ·  凿冰','给自己凿个冰眼钓鱼',7,54],
  [181,'南院门    /    V  ·  驾驶     W  ·  前进','坐进驾驶室，一路推到后院',8,43],
  [93,'河西老宅    /    O  ·  复原','想换条路？再来一趟',9,66]
]
export function hexiTake(){
  const {g,events,draw,rig}=game
  const h=g.hexi
  const check=(value,msg)=>{if(!value)throw Error('河西老宅 / '+msg)}
  function aim(x,y,z){
    g.yaw=Math.atan2(x-g.x,g.z-z)
    g.pitch=Math.atan2(y-g.eye,Math.hypot(g.x-x,z-g.z))
  }
  function point(x,z,tx,ty,tz,hour=14.78,tool=1){
    g.to({x,z});g.tool=tool;g.clock=hour;g.maul=false
    g.swapped=0;g.contact=g.rebound=g.aim=g.hold=g.action=0
    g.releaseAxe=false;g.strike=null;g.target=null
    aim(tx,ty,tz)
    g.fire('vehicle');events()
    draw(.001,true)
  }
  const reset=()=>g.physics.reset(true)
  let saved=0
  const s=()=>({stats:h.stats,z:g.z})
  window.hexiFrame=(id,j,t,u,ease)=>{
    const cmd={gas:0,turn:0,use:false,heavy:false}
    const blend=(a,b)=>ease((j-a)/(b-a))
    function strike(...times){
      if(times.includes(j))cmd.use=cmd.heavy=true
    }
    if(!j){
      if(id===0){
        point(6.615,-76.631,5.55,3.62,-87.67,14.922,2)
      }else if(id===1){
        check(g.handArea>0,'no snow moved')
        point(9.782,-79.094,10.164,3.343,-81.54)
      }else if(id===11){
        check(h.stats.fallen>500,'post still supporting roof')
        point(11.124,-73.71,11.124,2.34,-75.39,14.816)
        g.equip(1,true)
        events()
      }else if(id===2){
        check(g.z< -76.28&&!g.blocked(11.124,-75.54),'hammer opening blocked '+JSON.stringify(s()))
        point(2.493,-85.72,2.514,3.13,-87.61)
      }else if(id===3){
        check(h.stats.glass,'missed pane')
        point(5.071,-85.485,5.071,3.01,-87.6)
      }else if(id===4){
        check(!g.blocked(5.071,-87.658)&&g.z< -88.03,'door still solid '+JSON.stringify(s()))
        const v=h.locate(0)
        point(5.055,-88.537,v.x,v.y,v.z,14.97)
      }else if(id===5){
        check(h.collected.has(0),'radio left indoors')
        reset()
        point(9.539,-79.865,10.15,2.65,-81.54,16.843)
      }else if(id===10){
        check(!h.fire.roots.length&&g.physics.stats.melted,'missed fire')
        reset()
        point(13.873,-80.39,14.049,2.851,-82.776,16.764)
      }else if(id===6){
        check(h.stats.fire||h.fire.roots.length,'missed wooden post')
        reset()
        point(13.258,-71.891,12.599,3.054,-73.94,15.157)
      }else if(id===7){
        check(h.stats.trees&&h.site[1].size<h.site[1].ids.length,'no tree contact')
        point(28.917,-75.83,30.11,1.051,-76.084,14.217)
      }else if(id===8){
        check(g.river.holes.length,'ice intact')
        reset()
        point(6.413,-73.5,6.3,3.17,-75.43,14.71)
        g.toggleCar();events();rig.select(1)
      }else if(id===9){
        check(h.stats.motor>=5&&g.truck.z< -93,'drive stopped at '+g.truck.z)
        point(6.265,-74.88,4.619,3.43,-89.7,15.13)
      }
    }
    if(id===0){
      const sweep=blend(3,19),turn=blend(42,66)
      g.pitch=.024-.563*sweep+.598*turn
      g.yaw=-.033-.179*sweep+.467*turn
      cmd.use=j>=14&&j<49
      cmd.gas=j>9&&j<53?.774:0
    }else if(id===1){
      strike(9)
      if(j>24){
        g.pitch=-.071+.249*blend(24,43)-.433*blend(43,80)
        g.yaw=.155+.352*blend(23,64)
        cmd.gas=j<46?-.752:0
      }
    }else if(id===11){
      if(j<69)aim(11.124,2.34+.77*blend(24,40),-75.39)
      strike(9,45)
      if(j>67){
        g.pitch=-.278+.312*blend(67,116)
        if(j<107)cmd.gas=.893
        if(j>94)g.yaw=-.374*blend(94,121)
      }
    }else if(id===2){
      cmd.use=j===9
      if(j>23){
        g.yaw=.011+.187*blend(23,56)
        g.pitch=-.221+.182*blend(23,53)
      }
    }else if(id===3){
      const y=3.01-.669*blend(18,29)+1.384*blend(45,56)-.645*blend(74,94)
      aim(5.071,y,-87.6)
      strike(5,31,57)
      if(j>=81&&j<104)cmd.gas=.955
      if(g.z< -87.45){g.yaw=.037;g.pitch=-.142-.195*blend(98,113)}
    }else if(id===4){
      if(j===9)g.physics.grab()
      if(j===15)check(h.heirloom()?.heirloom===0,'failed to grasp radio')
      g.yaw=.069-.069*blend(9,19)
      g.pitch=-.352+.24*blend(9,22)
      if(j>15&&j<62)cmd.gas=-.95
      if(!saved&&j>=54&&h.retrieval()){g.use();saved=1}
    }else if(id===5){
      const down=blend(18,24)-blend(28,35)
      aim(10.15-.364*down,2.65-.67*down,-81.54+.826*down)
      if(j===14)g.use()
      if(j===18)check(h.fire.roots.length,'wood did not light')
      if(j===26)g.physics.grab()
      if(j===33)check(g.physics.held?.ball,'failed to pack snow')
      strike(38)
      if(j>=52)g.pitch+=.465*blend(52,79)
    }else if(id===10){
      if(j===5)g.physics.grab()
      if(j===15)g.use()
      if(j===23)check(h.fire.embers.length,'cold billet')
      const a=blend(23,53)
      g.yaw=.074-1.345*a
      g.pitch=-.33+.27*a
      if(j>56)aim(10.163,3.44,-81.538)
      strike(64)
      if(j>81)g.pitch+=.177*blend(81,100)
    }else if(id===6){
      strike(8,36)
      g.pitch=-.258+.487*blend(53,71)-.354*blend(73,107)
      if(j>78&&j<97)cmd.turn=.574
    }else if(id===7){
      strike(6,33)
      if(j>44)g.pitch=-.953-.215*blend(44,66)
    }else if(id===8){
      cmd.gas=j>9?1:0
    }else if(id===9){
      if(j===46){reset();g.fire('mend')}
      if(j===67)check(!h.stats.lost&&!h.stats.motor,'yard did not recover')
      g.pitch=-.29+.427*blend(1,68)
      g.yaw=-.105-.086*blend(0,54)+.193*blend(52,91)
      cmd.gas=j<57?.803:0
    }
    return cmd
  }
}

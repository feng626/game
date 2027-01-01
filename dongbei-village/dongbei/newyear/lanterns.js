import {areas} from '../liaoning.js'
import {bond,owners,bits} from './almanac.js'

// A person, a lantern and the spot from which a visitor can see both.
// These are separate from the original fast-travel points. Some of the
// latter live on the surface of a wall or right inside a notice board.
const places=[
  [9.38,5.79,.314,1],[-43.97,-17.326,2.199,1],[7.953,-66.49,1.571,1],
  [-39.31,-163.5,4.712,1],[19.468,-123.157,.628,-1],[68.81,-176.459,5.655,-1],
  [86.456,-86.233,5.341,-1],[143.37,-22,4.712,1],[62.46,53.574,5.027,1],[41,-66.27,0,1]
]
export const stations=places.map(([x,z,a,sign],i)=>{
  const u=Math.sin(a),v=Math.cos(a)
  return {x,z,a,i,title:areas[i].name,sign,post:{x:x+.965*sign*v,z:z-.965*sign*u},
    view:{x:x+2.9*u,z:z+2.9*v},host:{x:x-.116*sign*v,z:z+.116*sign*u}}
})
export const riddles=[
 ['没脚也不满地跑，半间屋子它占了。灶膛一添柴，褥子也热了。',['热水袋','火炕','灶坑'],1,'小时候睡炕头，你爷总怕烫着你，给你再垫一床褥子。'],
 ['秋天穿黄袄，入冬换黑袄。清水里头缓一缓，敲了冰壳吸甜汁。',['冻梨','冻柿子','山里红'],0,'刚缓好的梨轻轻咬个小口，甜水可别顺着袖口淌了。'],
 ['一个白身子，满身黑眼睛。扎根山坡上，冬天也认得清。',['落叶松','雪人','白桦'],2,'林师傅说，春天再上来，白桦树底下就能看见小野花。'],
 ['两条铁腿脚底弯，坐着也能下雪山。',['爬犁','扁担','冰尜'],0,'老马说你小时候一坐上爬犁就不肯下来，大人只好绕村再走一圈。'],
 ['红脸排成一长队，穿件透亮脆衣裳。咬一口，先甜后酸。',['粘豆包','冰糖葫芦','糖瓜'],1,'于婶把最上头那颗最大的山里红留给了你。'],
 ['屋檐底下倒挂刀，太阳一来直掉泪。',['窗花','油灯','冰溜子'],2,'屋檐底下别站着，赶明儿开化，咱从院子当间走。'],
 ['越刮风越有劲，三只大手转不停。山上转一转，山下灯就明。',['风力机','石磨','拨浪鼓'],0,'王八岭上的风大，村里第一串彩灯就是用这儿送来的电点亮的。'],
 ['身子立在礁石边，独眼照得老远。船在海上找不着家，抬眼先把它看。',['炕头灯','灯塔','孔明灯'],1,'打鱼的回来再晚，海边总得有一盏灯等人。'],
 ['一棵白菜睡进缸，一块石头压身上。醒来切成细银丝，遇上白肉就喷香。',['酸菜','大葱','冻豆腐'],0,'桂枝姐说，炖的时候搁点儿粉条，最后蘸一筷子蒜酱。'],
 ['没腿也能走，没手会摆尾。冬天河上扣玻璃，底下还在游。',['河冰','冰车','鲤鱼'],2,'正房墙上贴的胖娃娃抱大鱼，就图个年年有余。']
]
export function answer(y,g,i,j){
  if(!Number.isInteger(i)||!Number.isInteger(j)||!riddles[i]||!y.started||!(y.medals&1<<i)||y.lamp&1<<i)return false
  if(riddles[i][2]!==j)return false
  y.lamp|=1<<i
  y.stock[(i+1)%3]+=2
  for(let k=0;k<owners.length;k++)bond(y,k,1)
  if(y.lamp===1023){
    g.wallet+=288
    g.showtime=21;g.lampShow=false
    g.fire('fireworks')
  }
  g.fire('orderDone');g.fire('save')
  return true
}
export function lanternBook(y,btn,row,n,wrong){
  const nav=()=>row(btn('nav-work','回到送货单'),btn('map','年灯地图'),btn('nav-yard','去东场'))
  if(n!=null&&riddles[n]&&y.medals&1<<n){
    const [clue,opts,correct,reply]=riddles[n]
    const lit=!!(y.lamp&1<<n)
    const r=lit?
      '<strong>'+opts[correct]+'</strong><p>'+reply+'</p><small>灯穗已系好　·　'+['青砖','铁件','木方'][n%3]+' +2　·　乡亲好感 +1</small>':
      '<h3>'+clue+'</h3>'+row(...opts.map((t,i)=>btn('guess-'+n+'-'+i,t)))+
      '<p class="yr-result">'+(wrong?'再琢磨琢磨，猜错了也不扣东西。':'猜中灯谜，给这盏灯系上金穗儿。')+'</p>'
    return '<div class="yr-riddle"><small>灯下猜谜　·　'+areas[n].name+'</small>'+r+'</div>'+
      row(btn('nav-lamps','回到十区年灯'),btn('nav-work','接着送货','warm'))
  }
  const hints=stations.map((p,i)=>{
    const status=y.lamp&1<<i?2:y.medals&1<<i?1:0
    return btn('nav-lamp'+i,'<i>灯 '+(i+1)+'</i><b>'+p.title+'</b><small>'+['等你来送货','猜灯谜','已系金穗'][status]+'</small>','yr-light l'+status,!status)
  }).join('')
  return '<h3>十区年灯　·　'+bits(y.lamp)+' / 10</h3><p>'+
    (y.lamp===1023?'十盏灯都系好金穗了。乡亲们给你凑了 288 元红包，自备材料送货每单最多多得 32 元。':'跑到哪儿，大伙儿就在哪儿挂盏灯。猜完十个灯谜，拿 288 元团圆红包，自备材料每单还能加价，最高 32 元。')+
    '</p><div class="yr-lights">'+hints+'</div>'+nav()
}

export const thanks=[
 '这两条腿儿一接上，你爷那张桌子旁边又能多坐仨人。',
 '窖门边这趟墙总透风。砌好了，给你留一筐脆苹果。',
 '铁箍卡住锯台，再硬的桦木也不打晃了。',
 '棚子搭到哨所后头。咱巡完山，回来烤烤火。',
 '赶明儿大集，来多少人都有板凳坐了。',
 '等冰灯搁上这台子，正好能照亮沟口的路。',
 '这回桌子做长点儿。护风机的哥几个，坐一溜！',
 '码头这口灶砌好了，等船靠岸咱就炖鱼。',
 '炉箅子换上就不堵灰了。来，烤烤手再走。',
 '门把手套层棉布，零下二十来度也不粘手。'
]

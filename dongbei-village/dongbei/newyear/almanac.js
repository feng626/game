// A story date is advanced by the player. A normal sleep rebuilds snow and
// damaged props, but never skips a story beat. Costs are paid in the game's
// existing wallet. Gifts and purchases survive switching to free play.
export const days=[
  ['腊月廿三','小年回家','七年没回村了。门口的雪齐膝盖深，赵叔还给门墩儿留着一串红灯笼。','把大门前的雪吹开，再去老仓房找爷爷留下的榆木料。'],
  ['腊月廿四','给桌子接条腿','爷爷当年做的榆木桌，谁家办事都来借。还差一条腿儿，年饭就能摆上了。','下好榫，钉牢桌腿。拆来的砖和木方还能拿去东场盖房。'],
  ['腊月廿五','赶年集','于婶在镇口给你留了一筐冻梨。她摊上还有个老规矩，套着啥，就拿啥。','赶趟阴魂镇大集，买齐三样年货。套圈赢的也算。'],
  ['腊月廿六','酸菜白肉','桂枝姐的酸菜缸开了。她说这锅炖肉得用桦木柴，火候足，粉条儿才入味。','帮桂枝姐劈柴、点火，端一碗热腾腾的酸菜炖肉。'],
  ['腊月廿七','年年有鱼','河面上立了几支小红旗。爷爷以前就爱坐那儿，一坐就是半天。','冰上凿个眼，钓条鲜鱼。赶时间也能回集上买一条。'],
  ['腊月廿八','豆包出锅','于婶天没亮就把大黄米泡上了。锅盖一掀，豆沙馅的香味飘了半条街。','在院里做一屉粘豆包，挑好馅，揉匀了再上锅。'],
  ['腊月廿九','贴春联','爷爷写的字一直压在炕席底下，没舍得用。今年，把它们贴到大门上吧。','挑一副春联，把上联、下联和横批贴到正房门边。'],
  ['除夕','这一桌团圆饭','多添双筷子吧。七年前送你走的那几个人，今年一个都不能少。','捏元宝饺子，点鞭炮，围着修好的桌子吃一顿团圆饭。'],
  ['正月初一','上山拜年','天一亮，赵叔就把旧爬犁擦得锃亮。山道上的铜铃响一次，年就近一分。','上老秃顶子滑爬犁，顺着雪道冲过终点。'],
  ['正月十五','锣鼓响满屯','赶年集的乡亲又聚齐了。锣一响，花扇子就该甩起来了。','跟着锣鼓扭一段秧歌，再给大伙儿照张相。']
]
export const path=[
  ['snow',0,'吹开院门前的雪',0,0,16],
  ['shed',0,'拆老仓房，取榆木',0,3,20],
  ['box',0,'找出饼干铁盒',0,5,0],
  ['join',1,'修好爷爷的八仙桌',0,1,42],
  ['fair',2,'冻梨、黄米面、红纸',1,0,24],
  ['stew',3,'给桂枝姐劈柴添火',0,8,36],
  ['fish',4,'备一条过年鱼',null,null,35],
  ['bun',5,'蒸一屉粘豆包',1,2,24],
  ['paste',6,'给正房贴春联',null,null,32],
  ['wrap',7,'包酸菜馅饺子',0,10,0],
  ['dinner',7,'放鞭炮，开饭啦',0,11,88],
  ['ride',8,'滑爬犁拜年去',0,12,38],
  ['dance',9,'扭一段大秧歌',0,13,38],
  ['portrait',9,'再照一张全家福',1,11,88]
].map(([id,day,name,voice,line,cash],index)=>({id,day,name,voice,line,cash,index}))
export const ID=Object.fromEntries(path.map(({id,index})=>[id,index]))
export const task=y=>path[Math.min(y.step,path.length-1)]
export const finished=(y,id)=>y.step>ID[id]||y.step===ID[id]&&y.done
export const chapter=y=>task(y).day
export const goods=[
 ['冻秋梨','浸凉水，敲开冰壳',16,'梨'],['黄米面','豆包要用黏黄米',22,'米'],['春联纸','裁成三幅，另送窗花',12,'福'],
 ['冰糖葫芦','回温，给乡亲带一串',9,'糖'],['鲜鲤鱼','铁锅里炖上，年年有余',36,'鱼'],['红绸','给院里添条灯笼串',24,'绸']
]
export const lines=[
 ['春回大地千山秀','福到人间万户欢','喜气盈门'],
 ['瑞雪敲窗迎远客','红灯照院接亲人','岁岁团圆'],
 ['一院红梅开盛世','满屯瑞雪兆丰年','五谷丰登']
]
export const owners=['赵叔','于婶','桂枝姐','老马','林师傅']
export const lots=[
 {name:'西头',x:23,z:26},{name:'场心',x:27.8,z:26},
 {name:'东头',x:32.6,z:26},{name:'白桦旁',x:37.4,z:26}
]
export const plans=[
 {name:'玉米楼子',cost:[4,1,0],effect:'添一份玉米',desc:'透风的木格子，晒干了好碾碴子。'},
 {name:'木匠棚',cost:[5,0,1],effect:'出两根木方',desc:'一把刨子，半天就能刨出两根方子。'},
 {name:'烤地瓜炉',cost:[1,4,1],effect:'进账 26 元',desc:'大铁桶底下烧的是劈好的干柴。'},
 {name:'八角花灯',cost:[2,1,2],effect:'收两份铁件',desc:'灯会一开，铁匠就送来打好的灯钩。'}
]
export const stock=['木方','青砖','铁件']
export const people=[
 ['住隔壁的木匠','他把院门钥匙挂在老地方，一挂就是七年。','去老仓房找回铁盒，补好他的院墙。'],
 ['年集摊主','你小时候欠她一串糖葫芦钱，她说早忘了。','买年货、套圈，给她送一回井水。'],
 ['掌勺的大姐','她家的酸菜缸比你岁数还大。','劈好三墩桦木，帮她看锅。'],
 ['农机手','每年头一场大雪，准能听见他家的柴油机。','清出老院门前的雪道，再找他交差。'],
 ['护林员','腰里总别着把斧子。他说树根也得留给明年。','给白桦林场送一捆干柴。']
]
export function newYear(){
  return {
    version:2,photo:'',started:false,tracking:false,step:0,done:false,
    purchased:[0,0,0],wishes:0,legacyRoute:false,
    stock:[0,0,0],salvage:[0,0,0],paid:[],goods:0,ring:0,throws:0,wins:0,streak:0,best:0,
    bond:owners.map(()=>0),owed:0,helped:0,table:0,paper:1,stuck:0,
    buns:0,dumplings:0,filling:0,fish:0,guests:0,shared:0,
    lots:lots.map(()=>0),ranks:lots.map(()=>0),income:0,trade:0,job:0,progress:0,paidJobs:0,
    medals:0,deeds:0,target:0,perfect:0,dance:0,families:0,lamp:0,turn:0,dues:0,stars:0,shed:0
  }
}
const limit={version:2,wishes:1023,progress:1,target:10,deeds:1023,step:path.length-1,goods:63,ring:63,owed:31,helped:31,table:3,
 paper:2,stuck:3,buns:3,dumplings:4,filling:2,fish:2,guests:31,shared:31,job:9,medals:1023,
 dance:24,families:15,lamp:1023,shed:100,stars:1023}
const int=(x,max=1e9)=>Number.isSafeInteger(x)&&x>=0&&x<=max
// The first calendar did not record which goods belonged to the shop. Do
// not discount supplies in an existing player's barn or rewrite their save.
export function currentYear(y){
  if(y?.version===2&&!Object.hasOwn(y,'legacyRoute'))return {...y,legacyRoute:false}
  if(y?.version!==1||Object.hasOwn(y,'purchased')||Object.hasOwn(y,'wishes')||Object.hasOwn(y,'legacyRoute'))return y
  const legacyRoute=y.progress===1&&y.paidJobs>=10
  return {...y,version:2,purchased:[0,0,0],wishes:0,legacyRoute}
}
export function validYear(value){
  const y=currentYear(value)
  const base=newYear()
  if(!y||typeof y!=='object'||Array.isArray(y)||y.version!==2||Object.keys(y).length!==Object.keys(base).length)return false
  for(const [k,v] of Object.entries(base)){
    const a=y[k]
    if(typeof v==='boolean'){if(typeof a!=='boolean')return false}
    else if(k==='photo'){
      if(typeof a!=='string'||a.length>210000||a&&(!a.startsWith('data:image/jpeg;base64,/9j/')||!/^[a-zA-Z0-9+/]+={0,2}$/.test(a.slice(23))))return false
    }else if(k==='paid'){
      if(!Array.isArray(a)||a.length>2048||!a.every(n=>int(n,1e7))||new Set(a.map(n=>Math.floor(n/1000))).size!==a.length)return false
    }else if(Array.isArray(v)){
      if(!Array.isArray(a)||a.length!==v.length||!a.every(n=>int(n,k==='bond'?100:k==='lots'?plans.length:k==='ranks'?3:1e9)))return false
    }else if(!int(a,limit[k]))return false
  }
  if(y.done&&path[y.step+1]?.day===path[y.step].day)return false
  if(y.legacyRoute&&y.paidJobs<10)return false
  if(y.wishes&~y.medals||y.purchased.some((n,i)=>n>y.stock[i])||y.purchased.reduce((a,b)=>a+b)>y.trade)return false
  if(Number(y.tracking)+y.progress+Number(!!y.target)>1||y.wins>y.throws||y.best>y.wins||y.streak>y.best||y.job!==y.paidJobs%10)return false
  if(!y.started)return Object.entries(base).every(([k,v])=>Array.isArray(v)?y[k].every((a,i)=>a===v[i]):y[k]===v)
  if(y.lamp&~y.medals||y.ranks.some((n,i)=>!!n!==!!y.lots[i]))return false
  if(y.ring&~y.goods||y.owed>7||y.shared&&y.step<ID.dinner||y.guests&&y.step<ID.dinner)return false
  if(y.photo&&y.step<ID.portrait||y.lots.some(i=>i&&!(y.families&1<<(i-1))))return false
  if(y.step>ID.join&&y.table<3||y.step>ID.bun&&y.buns<3||y.step>ID.wrap&&y.dumplings<4)return false
  if(y.step>ID.paste&&y.stuck<3||y.step>ID.shed&&y.shed<100)return false
  return true
}
export function bond(y,i,n){y.bond[i]=Math.max(0,Math.min(100,y.bond[i]+n))}
export const placed=(y,i)=>y.lots.filter(n=>n===i+1).length
export const bits=n=>{let v=0;while(n){v+=n&1;n>>>=1}return v}
export const fireTime=y=>bits(y?.wishes)>=6?480:360
export function spend(y,type,n,delivery=false){
  // Build with shop goods first. Reserve the craftsperson's best stock for
  // deliveries. Neither construction nor split purchases can launder a lot.
  y.stock[type]-=n
  y.purchased[type]=delivery?Math.min(y.purchased[type],y.stock[type]):Math.max(0,y.purchased[type]-n)
}
export const roomFor=y=>(y.goods&7)===7
export const production=(y,i)=>y.ranks[i]+Number(!!y.lots[i]&&y.wishes===1023)
export function collectRent(g,times=1){
  const y=g.year
  if(!y.started)return ''
  const amounts=[0,0,0,0]
  for(let i=0;i<lots.length;i++){
    const plan=y.lots[i]-1
    if(plan<0||stalled(g,i))continue
    amounts[plan]+=[1,2,26,2][plan]*production(y,i)*times
  }
  if(!amounts.some(n=>n))return ''
  g.grain+=amounts[0];y.stock[0]+=amounts[1];g.wallet+=amounts[2];y.stock[2]+=amounts[3]
  y.income+=amounts[2];y.turn+=times
  return amounts.map((n,i)=>n?['玉米','木方','工钱','铁件'][i]+' +'+n:'').filter(Boolean).join('　')
}
export const canBuild=(y,i,n)=>!!lots[i]&&!!plans[n]&&!y.lots[i]&&plans[n].cost.every((v,j)=>v<=y.stock[j])
export function putUp(y,i,n){
  if(!lots[i]||!canBuild(y,i,n))return false
  plans[n].cost.forEach((v,j)=>spend(y,j,v))
  y.lots[i]=n+1;y.ranks[i]=1
  y.families|=1<<n
  return true
}

export const rankName=['空地','起步','扩建','老字号']
export function stalled(g,i){
  const j=g.year.lots[i]-1,z=g.holiday?.buildings.plotSites?.[i]?.[j]
  if(!z)return false
  if(z.body)return z.body.size<z.body.ids.length*.72
  if(!z.mask)return false
  const raw=atob(z.mask[2])
  let count=0
  for(let i=0;i<raw.length;i++)count+=bits(raw.charCodeAt(i))
  return count>z.mask[1]*.28
}
export function expense(y,i){
  const p=plans[y.lots[i]-1],rank=y.ranks[i]
  if(!p||rank>=3)return null
  return p.cost.map((v,j)=>v+rank*(j===2?1:2))
}
export function improve(g,i){
  const y=g.year,cost=expense(y,i)
  if(!cost||stalled(g,i)||cost.some((n,j)=>y.stock[j]<n))return false
  cost.forEach((n,j)=>spend(y,j,n))
  y.ranks[i]++
  return true
}

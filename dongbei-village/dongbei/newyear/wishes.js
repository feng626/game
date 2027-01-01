import {bits,finished} from './almanac.js'

// Earn each paper charm once. A useful deed still counts if it happened
// before the delivery, or after the driver has left the post.
export const wishes=[
  ['福','把院门口清出 5 平方米','老邻居腿脚慢，雪一清，今年也能过来串门啦。',
    g=>g.neighbors?.snow>=5||finished(g.year,'snow')],
  ['甜','在果窖开一箱苹果','你爷搁窗台冻的苹果，开春儿都没舍得吃完。',
    g=>g.winter?.done?.[1]>0||g.winter?.apples>0||g.winter?.fruitTea>0],
  ['旺','亲手放倒一棵树','树梢归灶坑，直溜的那截留着，给你打个炕桌。',
    g=>g.felled>0],
  ['安','从旧墙拆回 3 份砖','哨亭的窗台垫高了。风再大也灌不进脖领子。',
    g=>g.year.salvage[1]>=3],
  ['乐','在年集套中一回','瞅你这准头，跟小时候站在板凳上扔圈一个样。',
    g=>g.year.wins>0],
  ['亮','亲手凿出一块冰芯','这冰透亮，里头搁盏灯，隔着河都认得家门。',
    g=>g.winter?.cores>0],
  ['顺','滑爬犁一趟碰响三只铃','铃声传到岭上了，风车底下那帮人都给你数着呢。',
    g=>g.winter?.highest>=3],
  ['暖','在桂枝姐那儿盛一碗炖肉','岛上的人惦记这口酸菜，趁船没走，给捎去一锅。',
    g=>g.feastDay>0||finished(g.year,'stew')],
  ['春','往火塘或炉灶里添一次柴','火头旺了。等护路的回屋，手就不用捂在袖筒里啦。',
    g=>!!g.onceWarm],
  ['余','在河湾亲手钓一尾鱼','这鱼得囫囵个儿端上来，咱图个年年有余。',
    g=>g.catch?.fish>0||g.catch?.sold>0||g.catch?.cooked>0]
]
export const benefits=[
  [3,'老木匠搭把手，每处拆下木方时多收一份'],
  [6,'护路班送来干柴，添一次柴能多烧两分钟'],
  [10,'乡亲们来帮工，东场每块在产的地多收一档']
]
export function wish(g,i){
  const [word,job,line,check]=wishes[i]
  const claimed=!!(g.year.wishes&1<<i),lit=!!(g.year.medals&1<<i)
  const earned=claimed||!!check(g)
  return {word,job,line,earned,lit,claimed}
}
export function hangWishes(g){
  const y=g.year
  if(!y.started||y.medals===y.wishes)return ''
  const old=bits(y.wishes)
  let words=''
  for(let i=0;i<wishes.length;i++){
    const bit=1<<i
    if(!(y.medals&bit)||y.wishes&bit||!wishes[i][3](g))continue
    y.wishes|=bit;words+=wishes[i][0]
  }
  if(!words)return ''
  const count=bits(y.wishes)
  const reward=benefits.find(([n])=>n>old&&n<=count)
  return '院里挂上「'+words+'」　'+count+' / 10'+(reward?'　·　'+reward[1]:'')
}
export function progressHint(y){
  const count=bits(y.wishes),next=benefits.find(([n])=>count<n)
  return next?'还差 '+(next[0]-count)+' 张。'+next[1]+'。':'十张福签都齐了，东场每块在产的地多收一档。'
}

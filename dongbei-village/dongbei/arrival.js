// A short, input-specific tip for the loading screen. The same list also
// decides which trial URLs are isolated from the main game.
const scenes={
  county:['辽宁十区 · 自由破拆','R 抡锤，6 贴震荡包，7 连锁引爆。V 上车，X 换区，8 选地点。','点重砸打穿墙面。点「贴包」再「引爆」。暂停里可以任选十个起点。'],
  hexi:['河西老宅','2 拿斧头，5 换大锤，R 重击。V 上推雪车，X 换位置，O 复原。','点「重砍」劈开木柱。点锤子换工具，点车辆上车。暂停里可换位置、复原。'],
  physics:['老院后场','左键挥斧，G 拿起，R 重砍或扔出。按 X 换个地方试，O 复原。','按「使用」劈开木凳。点「拿起」抓住物件，再按「扔出」。暂停里能复原。'],
  yard:['老院门前','按住 W 和左键吹到红白杆，X 换出风方向。','左摇杆向前推，按住「使用」吹雪，点「换边」调方向。'],
  hill:['老秃顶子','沿红白雪杆和黄线往上走，按住左键吹开积雪。'],
  axe:['林边试斧','瞄准树皮，左键快砍，R 重砍。树落稳后按 E 走到侧面，再挥斧截木。','瞄准树皮，点「使用」或「重砍」。树倒后能去侧面截木。'],
  map:['辽宁十景','点一处地名。选「追踪」沿红线走，选「前往」直接到。'],
  split:['灶坑备柴','准星对上木纹，按住左键连劈。按 X 换料。','准星对上木纹，按住「使用」连劈。点「换料」换个手感。'],
  frost:['吊死鬼沟','瞄着冰面上的纹路砍。偏一点试试，看裂缝怎么走。'],
  crate:['大屁股沟','对准木箱接缝劈开，留心滚进筐里的冻苹果。'],
  fire:['老院火塘','按 E 点火，再按 E 放水壶。等壶口冒热气，喝一碗。','点火塘上的提示点火、烧水，再喝一碗热的。'],
  album:['雪里寻宝','选一条路。推开雪找到的旧物，会摆进老屋西墙的木柜。'],
  sled:['老秃顶子','按 W 蹬地，A 和 D 靠向铜铃，空格刹车。','点「蹬地」下山，往左右拨摇杆去碰铜铃。'],
  river:['老母猪河','按住 F 凿冰，E 下竿。鱼漂一沉，按住 F 收线。','按住「使用」凿冰，点冰眼上的提示下竿。鱼漂一沉就收线。'],
  eaves:['门前冰挂','轻点左键敲下一挂，按 R 震落旁边的冰，E 对准下一挂。','点「使用」敲下一挂，点「重砍」震落旁边的冰。'],
  supper:['张罗晚饭','先按住 W 和 F 吹到红白杆。按 E 去劈柴、钓鱼，回家开饭。','先按住「使用」向前吹雪。跟着画面上的提示去劈柴、钓鱼，回家开饭。']
}
export const modes=Object.keys(scenes)
// Keep old firepit links in their own trial without changing campaign progress.
export function trialMode(params){
  const mode=params.get('try')
  if(mode==='night')return 'fire'
  return modes.includes(mode)?mode:null
}
const drive=['村路试驾','按 W 起步，C 沿环线巡航，G 切驾驶室视角。','点「巡航」沿环线清雪，点「镜头」切换视角。']
const home=['老牛圈村','按住 W 和左键扫开门前雪。想连着做一顿晚饭，按 I 打开背包。','左摇杆走路，右侧滑动转头。按住「使用」向前吹雪。']
export function arrival(sample,trial){
  const local=sample==='county'&&new URLSearchParams(location.search).get('spot')==='guizhi'
  const scene=local?['桂枝姐的锅台','按 R 劈柴，E 对准下一墩或添火。也可以按 1，拿电镐试试锅台。','点「重砍」劈柴，点画面上的提示对准下一墩，劈好就能去添火。']:sample?scenes[sample]:trial?drive:home
  document.getElementById('villageName').textContent=(trial?'自由试玩':'辽宁乡村')+'　/　'+scene[0]
  document.getElementById('bootTip').textContent=matchMedia('(pointer:coarse)').matches&&scene[2]||scene[1]
}
export function loading(text,phase){
  const label=document.getElementById('boot')
  label.textContent=text
  document.querySelector('.loader').style.setProperty('--done',phase+'%')
  // Let the browser paint during long mesh creation and shader setup.
  return new Promise(done=>document.hidden?setTimeout(done,0):requestAnimationFrame(()=>setTimeout(done,0)))
}

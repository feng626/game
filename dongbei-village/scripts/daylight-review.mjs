// Local, self-contained comparison of two real builds, captured by winter-lens.mjs.
// Encode each untouched render once. Both sides use the original game viewport.
import {execFileSync} from 'node:child_process'
import {readFile,writeFile} from 'node:fs/promises'
const before=process.argv[2]||'ln0',after=process.argv[3]||'day'
const items=[
  ['ice100','吊死鬼沟','冰瀑','在同一处重砸一锤。看冰洞的轮廓、里面的石壁和锤头沾上的霜。','ice'],
  ['yard','老牛圈村','自家小院','晴天的树影落在雪地上。留意左边的松枝、屋檐下的冰挂和窗玻璃里的天光。','village'],
  ['door100','大屁股沟','果窖木门','两次都朝门板正中劈下去。看掉漆的木板、崩开的木茬和露出来的内墙。','cellar'],
  ['f24','阴魂镇','年集破拆','同一根棚柱引爆后约 0.4 秒。看看招牌从哪儿撕开，灯笼又往哪儿飞。','market'],
  ['aunt','阴魂镇','摊前的于婶','靠近年货摊，看看眼镜、毛帽和围巾的织纹。附近有响动时，乡亲会转头或抬手护脸。','market'],
  ['hut','老秃顶子','山顶哨亭','站在哨亭的屋檐下，看看锤面和窗子上的倒影，再沿山脊看向远处的林带。','lookout'],
  ['eaves','老牛圈村','背光的树梢','隔着火塘往山上看。太阳固定在西南方向，细树枝在亮背景下也能分辨。','village']
]
const encode=async file=>{
  const img=await readFile('test-results/'+file+'.png')
  if(img.readUInt32BE(16)!==1280||img.readUInt32BE(20)!==766)throw Error('Viewport '+file)
  const bytes=execFileSync('ffmpeg',['-loglevel','error','-i','pipe:0','-c:v','libwebp','-quality','95','-frames:v','1','-f','webp','pipe:1'],{input:img,maxBuffer:2**24})
  return 'data:image/webp;base64,'+bytes.toString('base64')
}
const photos=[]
for(const [name,where,title,caption,spot] of items){
  const a=await encode(before+'-'+name),b=await encode(after+'-'+name)
  if(a===b)throw Error(name+' has identical views')
  photos.push({name,where,title,caption,spot,a,b})
}
const template=await readFile(new URL('daylight-review.html',import.meta.url),'utf8')
const out=template.replace('/* pictures */[]',()=>JSON.stringify(photos))
if(out===template)throw Error('Review template marker not found')
await writeFile('东北人家-晴天实机对比.html',out)
console.log(photos.length+' pairs · '+(Buffer.byteLength(out)/1048576).toFixed(2)+' MiB')


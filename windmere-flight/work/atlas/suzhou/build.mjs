import fs from 'node:fs'
import {build} from 'esbuild'
const test=!process.argv.includes('--play')
const bundle=await build({
 entryPoints:['src/main.js'],define:{TEST:String(test)},bundle:true,
 format:'iife',platform:'browser',minify:!test,write:false,
 loader:{'.bin':'binary','.jpg':'dataurl','.webp':'dataurl','.mp3':'dataurl'},target:'es2020',legalComments:'none'
})
const html=fs.readFileSync('src/screen.html','utf8')
const license=[
  '风栖学院 · 苏州水巷　原创三维场景，艺术化取景。全部资源随页面加载。',
  '取景参考',
  'https://english.suzhou.gov.cn/szsenglish/szoldtown/202411/053d9780504b40b49ef016963baab237.shtml',
  'https://dfzb.suzhou.gov.cn/dfzb/fzxh/200912/172b306a013345eda47bec40af6fd85b.shtml',
  '材质、树冠图集与天空取自 Poly Haven 的 CC0 素材，经过转换与重采样',
  'https://polyhaven.com/license',
  fs.readFileSync('assets/sources.txt','utf8'),
  ...['kloppenheim_05_puresky','island_tree_02','tree_small_02','island_tree_01','quiver_tree_02'].map(k=>'https://polyhaven.com/a/'+k),
  '水声、风声及环境声由 Sound 为原游戏生成，按场景实时混音。',
  fs.readFileSync('../THREE-LICENSE.txt','utf8')
].join('\n')
const code=bundle.outputFiles[0].text.replaceAll('</script','<\\/script')
const file=test?'stills/sz-dev.html':'local/苏州水巷·实机试玩.html'
fs.mkdirSync(test?'stills':'local',{recursive:true})
fs.writeFileSync(file,html.replace('/*CODE*/',()=>`/*!\n${license}\n*/\n${code}`))
console.log(file,Math.round(code.length/1048576*10)/10,'MiB')


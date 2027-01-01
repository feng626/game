// Build a static, same-origin deployment. Keep the offline HTML and the
// other prototypes out of the site, even when the build runs from this repo.
import {build} from 'esbuild'
import {readFile, mkdir, writeFile} from 'node:fs/promises'
import {createHash} from 'node:crypto'
import {relative} from 'node:path'

const dist='dist/pages'
const options={bundle:true,minify:true,write:false,target:'es2020'}
const {outputFiles:[worker]}=await build({...options,entryPoints:['dongbei/county/baker.js'],format:'iife'})
const site=await build({
  ...options,format:'esm',splitting:true,metafile:true,legalComments:'inline',
  entryPoints:{start:'dongbei/online.js'},outdir:dist,publicPath:'/',
  entryNames:'assets/[name]-[hash]',chunkNames:'assets/[name]-[hash]',assetNames:'assets/[name]-[hash]',
  define:{__CLOUD_GAME__:'true',__COUNTY_WORKER__:JSON.stringify(worker.text)},
  loader:{'.jpg':'file','.png':'file','.pcm':'binary','.mp3':'binary'}
})
const files=new Map()
for(const f of site.outputFiles)files.set(relative(dist,f.path),f.contents)
const entry=name=>{
  const target=Object.entries(site.metafile.outputs).find(([,m])=>m.entryPoint==='dongbei/'+name+'.js')
  if(!target)throw new Error('Missing '+name)
  return '/'+relative(dist,target[0])
}
const digest=b=>createHash('sha256').update(b).digest('hex')
const photo=await readFile('dongbei/assets/old-courtyard.webp')
const cover='assets/courtyard-'+digest(photo).slice(0,12)+'.webp'
files.set(cover,photo)
const css=await readFile('dongbei/style.css','utf8')+'\n'+await readFile('dongbei/newyear/year.css','utf8')
const images=[...files.keys()].filter(p=>/\.(png|jpg)$/.test(p))
// Start preloading while the cover is visible. Match Three's anonymous
// texture requests so they reuse the exact response on Chrome and Safari.
const hints=[
  '<meta name="description" content="东北人家 · 辽宁乡村。在雪后的村庄除雪、砍树、生火，或在十个区域自由破拆。">',
  '<link rel="license" href="/credits.txt">',
  '<link rel="preload" href="/'+cover+'" as="image" fetchpriority="high">',
  '<link rel="modulepreload" href="'+entry('online')+'">',
  '<link rel="modulepreload" id="villageCode" href="'+entry('main')+'">',
  ...images.map(p=>'<link rel="preload" as="image" crossorigin="anonymous" href="/'+p+'">')
]
const html=(await readFile('dongbei/index.html','utf8'))
  .replace('assets/old-courtyard.webp','/'+cover)
  .replace('<style>/* style */</style>',()=>hints.join('\n')+'\n<style>'+css+
    '\n#retry{margin-top:12px;padding:8px 16px;border:1px solid #ffe3ab;border-radius:4px;background:#162d40;color:#ffe3ab}</style>')
  .replace('正在准备村庄…','正在下载游戏…')
  .replace('<div class="loader"></div>','<div class="loader"></div><button type="button" id="retry" hidden>重新加载</button><noscript>请开启 JavaScript 后再刷新。</noscript>')
  .replace('<script>/* game */</script>','<script type="module" src="'+entry('online')+'"></script>')
if(!html.includes('id="retry"')||!html.includes('src="'+entry('online')+'"')||images.length<18)
  throw new Error('Game shell or textures incomplete')
files.set('index.html',html)
files.set('404.html','<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>东北人家</title><body style="background:#162d40;color:#fff;font:18px/1.8 sans-serif;padding:10vw"><p>没找到这条村路。</p><a style="color:#ffe3ab" href="/">回老牛圈村</a>　<a style="color:#ffe3ab" href="/?try=county">去十区自由破拆</a></body></html>')
const sources=(await readFile('dongbei/assets/README.md','utf8'))
  .replace(/\[([^\]]+)\]\((?!https?:\/\/)[^)]+\)/g,'$1')
files.set('credits.txt',sources+'\n\nThree.js\n'+await readFile('node_modules/three/LICENSE','utf8')
  +'\nRapier 3D by the Dimforge contributors\n'+await readFile('node_modules/@dimforge/rapier3d-compat/LICENSE','utf8'))
files.set('_headers',`/*
  X-Content-Type-Options: nosniff
  Referrer-Policy: no-referrer
  X-Robots-Tag: noindex
  Content-Security-Policy: default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; worker-src 'self' blob:; img-src 'self' data: blob:; style-src 'self' 'unsafe-inline'; connect-src 'self' data:; object-src 'none'; base-uri 'none'
/assets/*
  Cache-Control: public, max-age=31536000, immutable
`)
await mkdir(dist+'/assets',{recursive:true})
const manifest={}
for(const [name,raw] of files){
  const data=Buffer.from(raw)
  if(data.length>25*1024*1024||!data.length)throw new Error('Invalid Pages size for '+name)
  if(!/^(?:(?:index|404)\.html|credits\.txt|_headers|assets\/[\w.-]+\.(?:webp|png|jpg|js))$/.test(name))
    throw new Error('Unexpected public file '+name)
  if(name.endsWith('.js'))for(const token of ['/Users/','localhost:','127.0.0.1:','sourceMappingURL=','window.game=']){
    if(data.includes(token))throw new Error('Found '+token+' in '+name)
  }
  await writeFile(dist+'/'+name,data)
  manifest[name]={bytes:data.length,sha256:digest(data)}
}
await writeFile('dist/pages-files.json',JSON.stringify(manifest,null,2)+'\n')
const biggest=Object.entries(manifest).sort((a,b)=>b[1].bytes-a[1].bytes)[0]
console.log('Built '+files.size+' files. Largest is '+biggest[0]+' ('+(biggest[1].bytes/1048576).toFixed(2)+' MiB)')

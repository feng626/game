import fs from 'node:fs'
import path from 'node:path'
import {fileURLToPath} from 'node:url'
import {execFileSync} from 'node:child_process'
const hub=path.dirname(fileURLToPath(import.meta.url))
const root=path.resolve(hub,'../..')
const fromHub=file=>fs.readFileSync(path.join(hub,file),'utf8')
const site=path.join(root,'outputs','双地图')
const out=(name,content)=>fs.writeFileSync(path.join(site,name),content)
const maps=[
  ['suzhou','work/atlas/suzhou','local/苏州水巷·实机试玩.html',['--play']],
  ['academy','work/sky','dist/风栖学院·逐风之境.html',[]]
]
fs.mkdirSync(path.join(site,'art'),{recursive:true})
for(const [key,src,entry,args] of maps){
  const cwd=path.join(root,src)
  if(!process.argv.includes('--reuse'))execFileSync(process.execPath,['build.mjs',...args],{cwd,stdio:'inherit'})
  const original=fs.readFileSync(path.join(cwd,entry),'utf8')
  if(!original.includes('<script>')||!original.includes('</head>')||!original.includes(key==='suzhou'?'id="loading"':'id="splash"'))throw Error('Unexpected game template: '+key)
  const page=original.replace('</head>',()=>'<style>'+fromHub('bridge.css')+'</style></head>')
      .replace('<script>',()=>'<script>'+fromHub('bridge.js')+'</script>\n<script>')
  out(key+'.html',page)
  fs.copyFileSync(path.join(hub,'art',key+'.webp'),path.join(site,'art',key+'.webp'))
}
const index=fromHub('index.html')
  .replace('/*STYLES*/',()=>fromHub('style.css'))
  .replace('/*LAUNCH*/',()=>fromHub('choose.js'))
out('index.html',index)
fs.writeFileSync(path.join(root,'开始飞行.html'),index.replaceAll('src="art/','src="outputs/双地图/art/').replace("frame.src='./'","frame.src='./outputs/双地图/'"))
out('_redirects','/atlas / 302\n/atlas/ / 302\n')
out('_headers',`/*
  X-Content-Type-Options: nosniff
  Referrer-Policy: strict-origin-when-cross-origin
  Permissions-Policy: camera=(), microphone=(), geolocation=()
  Cache-Control: public, max-age=0, must-revalidate
/art/*
  Cache-Control: public, max-age=3600
`)
out('404.html','<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>风栖学院</title><body style="margin:0;background:#081922;display:grid;place-items:center;min-height:100dvh"><a style="color:#f3d497;font-size:20px" href="/">返回风栖学院 · 选择地图</a></body></html>')
const files=['index.html','404.html','_headers','_redirects',...maps.flatMap(([key])=>[key+'.html','art/'+key+'.webp'])]
const zip=path.join(root,'outputs','windmere-flight.zip')
const bytes=execFileSync('/usr/bin/zip',['-q','-X','-7','-',...files],{cwd:site,maxBuffer:32*1024*1024})
fs.writeFileSync(zip,bytes)
console.log('Cloudflare Pages:',zip,bytes.length)

import http from 'node:http'
import {readFile} from 'node:fs/promises'
const server=http.createServer(async(req,res)=>{
  if (!['/', '/index.html'].includes(req.url.split('?')[0])) return res.writeHead(404).end()
  try {
    const file=await readFile(new URL(village?'../dongbei.html':snow?'../snow.html':polar?'../antarctica.html':'../index.html',import.meta.url))
    res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-cache'})
    res.end(file)
  }catch{res.writeHead(503).end('Run npm run build first.')}
})
const village=process.argv[2]==='dongbei'
const snow=process.argv[2]==='snow'
const polar=process.argv[2]==='antarctica'
let port=Number(process.env.PORT)||(village?4176:snow?4175:polar?4174:4173)
server.on('error',e=>{if(e.code==='EADDRINUSE' && !process.env.PORT) server.listen(++port,'127.0.0.1'); else throw e})
server.listen(port,'127.0.0.1',()=>console.log('http://127.0.0.1:'+port+'/'))

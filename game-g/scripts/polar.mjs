import {build} from 'esbuild'
import {readFile,writeFile} from 'node:fs/promises'
const {outputFiles:[bundle]}=await build({entryPoints:['polar/main.js'],bundle:true,write:false,format:'iife',minify:true,target:'es2020',legalComments:'inline',loader:{'.jpg':'dataurl','.png':'dataurl'}})
const html=await readFile('polar/index.html','utf8')
const css=await readFile('polar/style.css','utf8')
const license=await readFile('node_modules/three/LICENSE','utf8')
const out=html.replace('/* style */',()=>css).replace('/* game */',()=>bundle.text).replace('</head>',()=>('<!-- Three.js\n'+license+'-->\n</head>'))
await writeFile('antarctica.html',out)
console.log('Built antarctica.html ('+Math.round(Buffer.byteLength(out)/1024)+' KiB)')

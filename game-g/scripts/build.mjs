import {build} from 'esbuild'
import {readFile,writeFile} from 'node:fs/promises'
const {outputFiles:[bundle]}=await build({entryPoints:['src/game.js'], bundle:true, write:false, format:'iife', minify:true, target:'es2020', legalComments:'inline'})
const html=await readFile('src/index.html','utf8')
const css=await readFile('src/style.css','utf8')
const license=await readFile('node_modules/three/LICENSE','utf8')
const out=html.replace('/* style */',()=>css).replace('/* game */',()=>bundle.text).replace('</head>',()=>('<!-- Three.js\n'+license+'-->\n</head>'))
await writeFile('index.html',out)
console.log('Built standalone index.html ('+Math.round(Buffer.byteLength(out)/1024)+' KiB)')

import {build} from 'esbuild'
import {readFile,writeFile} from 'node:fs/promises'
const {outputFiles:[bundle]}=await build({entryPoints:['snow/main.js'],bundle:true,write:false,format:'iife',minify:true,target:'es2020',legalComments:'inline',loader:{'.jpg':'dataurl','.png':'dataurl'}})
const html=await readFile('snow/index.html','utf8')
const css=await readFile('snow/style.css','utf8')
const license=await readFile('node_modules/three/LICENSE','utf8')
const out=html.replace('/* style */',()=>css).replace('/* game */',()=>bundle.text).replace('</head>',()=>('<!-- Three.js\n'+license+'-->\n</head>'))
await writeFile('snow.html',out)
console.log('Built snow.html ('+Math.round(Buffer.byteLength(out)/1024)+' KiB)')

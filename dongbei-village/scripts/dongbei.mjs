import {build} from 'esbuild'
import {readFile,writeFile,mkdir,rename} from 'node:fs/promises'
const {outputFiles:[worker]}=await build({entryPoints:['dongbei/county/baker.js'],bundle:true,write:false,format:'iife',minify:true,target:'es2020'})
const {outputFiles:[bundle]}=await build({define:{__COUNTY_WORKER__:JSON.stringify(worker.text)},entryPoints:['dongbei/main.js'],bundle:true,write:false,format:'iife',minify:true,target:'es2020',legalComments:'inline',loader:{'.jpg':'dataurl','.png':'dataurl','.pcm':'binary','.mp3':'binary'}})
const photo=(await readFile('dongbei/assets/old-courtyard.webp')).toString('base64')
const html=(await readFile('dongbei/index.html','utf8')).replace('assets/old-courtyard.webp','data:image/webp;base64,'+photo)
const css=await readFile('dongbei/style.css','utf8')+'\n'+await readFile('dongbei/newyear/year.css','utf8')
const license=await readFile('node_modules/three/LICENSE','utf8')+
  '\nRapier 3D by the Dimforge contributors, Apache License 2.0\n'+
  await readFile('node_modules/@dimforge/rapier3d-compat/LICENSE','utf8')
const out=html.replace('/* style */',()=>css).replace('/* game */',()=>bundle.text).replace('</head>',()=>('<!-- Three.js\n'+license+'-->\n<!-- Terrain Tiles by Mapzen via AWS. Global GMTED2010 and SRTM terrain data courtesy of the U.S. Geological Survey.\nCC0 recordings from Freesound by JesterWhoo, Islabonita, xkeril, crowcountingman, XiiiSamples, Kinoton, RyanKingArt, snds_good, ReflektWave, Kreastricon62, Bertsz. See dongbei/assets/README.md for sources. -->\n</head>'))
const preview=process.argv.includes('--preview')
const target=preview?'test-results/dongbei-preview.html':'dongbei.html'
if(preview)await mkdir('test-results',{recursive:true})
const temporary=target+'.'+process.pid+'.tmp'
await writeFile(temporary,out)
await rename(temporary,target)
console.log('Built '+target+' ('+Math.round(Buffer.byteLength(out)/1024)+' KiB)')

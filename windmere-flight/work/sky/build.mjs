import {readFileSync,writeFileSync,mkdirSync} from 'node:fs'
import {build} from 'esbuild'
const test=process.argv.includes('--test')
const bundle=await build({
  entryPoints:['main.js'],define:{TESTING:String(test)},bundle:true,
  format:'iife',platform:'browser',minify:true,write:false,
  loader:{'.jpg':'dataurl','.webp':'dataurl','.mp3':'dataurl'},target:'es2020',legalComments:'none'
})
const license=readFileSync('THREE-LICENSE.txt','utf8')
const template=readFileSync('index.html','utf8')
const game=bundle.outputFiles[0].text.replaceAll('</script','<\\/script')
mkdirSync('dist',{recursive:true})
const target=test?'dist/test.html':'dist/风栖学院·逐风之境.html'
writeFileSync(target,template.replace('/*GAME*/',()=>`/*!\n${license}\n*/\n${game}`))
console.log(target,(game.length/1048576).toFixed(1)+' MiB')

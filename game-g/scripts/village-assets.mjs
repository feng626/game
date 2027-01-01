// Fetch only the specified CC0 maps used at build time. Gameplay works offline.
import {execFile} from 'node:child_process'
import {promisify} from 'node:util'
import {existsSync,readFileSync} from 'node:fs'
const execute=promisify(execFile)
const sources={
  red_brick:['1k','Diffuse','nor_gl'],
  weathered_planks:['1k','Diffuse','nor_gl'],
  rough_plaster_03:['1k','Diffuse'],
  bark_willow:['1k','Diffuse','nor_gl'],
  wood_table_001:['1k','Diffuse'],
  grass_path_3:['1k','Diffuse','nor_gl']
}
let index=0
async function next(){
  while(index<Object.keys(sources).length){
    const id=Object.keys(sources)[index++]
    try{
      const path='/private/tmp/dig-'+id+'.json'
      await execute('curl',['-fsSL','--retry','1','--retry-all-errors','https://api.polyhaven.com/files/'+id,'-o',path])
      const data=JSON.parse(readFileSync(path,'utf8'))
      const [size,...keys]=sources[id]
      for(const type of keys){
        const url=data[type]?.[size]?.jpg?.url
        if(!url?.startsWith('https://dl.polyhaven.org/file/ph-assets/')){console.log(id,type,Object.keys(data));continue}
        const dest='dongbei/assets/'+id+'_'+type+'.jpg'
        if(!existsSync(dest))await execute('curl',['-fsSL','--retry','1','--retry-all-errors',url,'-o',dest])
        console.log('OK',dest)
      }
    }catch(e){console.error(id,e.message)}
  }
}
await next()

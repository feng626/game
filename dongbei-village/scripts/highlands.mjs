// Convert a local raw Terrarium RGB24 data grid to compact, metre-quantised
// elevation samples. Origin is the NW corner of tile z12/x3472/y1531.
import {readFile,writeFile} from 'node:fs/promises'
const raw=await readFile(process.argv[2]||'/private/tmp/ln-huanren-1531.rgb')
if(raw.length!==256*256*3)throw Error('Need the 256 × 256 RGB24 Terrain Tiles grid')
const samples=Buffer.alloc(256*256)
let low=65536,high=-65536
for(let i=0;i<samples.length;i++){
  const h=raw[3*i]*256+raw[3*i+1]+raw[3*i+2]/256-32768
  low=Math.min(low,h);high=Math.max(high,h)
  if(h<400||h>1420)throw Error('Unexpected elevation for tile 12/3472/1531')
  samples[i]=Math.round((h-400)*.25)
}
const meta={provider:'Terrain Tiles by Mapzen via AWS. SRTM data courtesy of the U.S. Geological Survey.',tile:[12,3472,1531],
  origin:400,step:4,data:samples.toString('base64')}
await writeFile('dongbei/assets/huanren.json',JSON.stringify(meta)+'\n')
console.log({low,high,bytes:samples.length})

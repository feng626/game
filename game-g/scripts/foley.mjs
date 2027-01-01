// Offline sound preparation. Supply a directory containing the CC0 MP3 previews
// named by their Freesound IDs. The finished game only needs the packed clips.
import {writeFileSync} from 'node:fs'
import {execFileSync} from 'node:child_process'
import {join} from 'node:path'
const cuts={
  axe:[706978,[.891,.29],[4.45,.28],[6.621,.32],[9.17,.29],[11.321,.27],[14.05,.307]],
  body:[220951,[1.008,.27],[8.615,.285],[12.28,.267]],
  step:[611277,[.093,.34],[.762,.37],[2.103,.39],[2.866,.38],[3.546,.39],[4.437,.408]],
  bite:[615841,[.312,.36],[3.018,.296],[4.481,.361],[8.19,.283]],
  sand:[615841,[.74,.46],[3.415,.471],[8.702,.463],[9.07,.48]],
  fling:[615841,[1.308,.483],[3.845,.48],[10.589,.552]],
  scrape:[382270,[5.086,.348],[8.815,.253],[9.17,.376],[11.756,.256]],
  crack:[494071,[.577,1.13],[1.269,1.096]],
  drop:[494071,[4.397,1.77]],
  frost:[554856,[.997,.309],[1.226,.338],[3.321,.343],[3.72,.358],[8.273,.414]],
  ice:[843071,[.291,.623],[2.293,.542],[4.902,.498],[7.144,.611]],
  break:[241601,[.153,.657],[.416,.592],[.626,.714]],
  clatter:[500900,[.001,.479],[.484,.715]],
  flame:[717579,[2.901,7.634]]
}
const wav=new Map(),clips={},chunks=[],hz=24000
let size=0
for(const [name,[id,...slices]] of Object.entries(cuts)){
  if(!wav.has(id)){
    const file=join(process.argv[2]||'test-results/recordings',id+'.mp3')
    const pcm=execFileSync('ffmpeg',['-v','error','-t','16','-i',file,'-af','highpass=f=42,lowpass=f=10900','-ac','1','-ar',String(hz),'-f','f32le','-'],{maxBuffer:2400000})
    wav.set(id,new Float32Array(pcm.buffer,pcm.byteOffset,pcm.byteLength/4))
  }
  const source=wav.get(id)
  clips[name]=[]
  for(const [start,duration] of slices){
    let s=source.slice(Math.round(start*hz),Math.round((start+duration)*hz))
    if(s.length<duration*hz-1)throw Error('Incomplete source '+id)
    if(name==='flame'){
      const n=Math.round(.52*hz)
      for(let i=0;i<n;i++)s[s.length-n+i]=s[s.length-n+i]*Math.cos(i*Math.PI*.5/n)+s[i]*Math.sin(i*Math.PI*.5/n)
      s=s.subarray(n)
    }
    let peak=0
    const attack=.003*hz,release=Math.min(.071*hz,s.length*.27)
    for(let i=0;i<s.length;i++){
      if(name!=='flame')s[i]*=Math.min(1,i/attack,(s.length-1-i)/release)
      peak=Math.max(peak,Math.abs(s[i]))
    }
    if(peak<.0001)throw Error('Empty cut '+name)
    const buf=Buffer.alloc(s.length*2)
    for(let i=0;i<s.length;i++)buf.writeInt16LE(Math.round(s[i]/peak*31457),2*i)
    clips[name].push([size,s.length]);size+=s.length;chunks.push(buf)
  }
}
writeFileSync('dongbei/assets/winter.pcm',Buffer.concat(chunks))
writeFileSync('dongbei/assets/foley.json',JSON.stringify({hz,clips},null,2)+'\n')
console.log(hz,size,'samples',size/hz,'seconds')

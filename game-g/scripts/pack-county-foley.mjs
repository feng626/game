// Trim the leading silence from the four original Sound takes. Keep
// stereo, including the late echoes, for binaural positioning in-game.
import {execFileSync} from 'node:child_process'
import {writeFile} from 'node:fs/promises'
const hz=24000,base='dongbei/assets/foley/'
const clips={},sources=[],parts=[['boom',.206,2.13],['rubble',.136,2.73],['timber',.587,2.63],['ice',.15,1.86]]
let next=0
for(const [name,start,duration] of parts){
  const input=base+name+'.wav'
  const data=execFileSync('ffmpeg',['-v','error','-ss',String(start),'-i',input,'-t',String(duration),'-af','afade=t=out:st='+(duration-.25)+':d=0.24','-ar',String(hz),'-ac','2','-f','s16le','-'])
  sources.push(data)
  clips[name]=[next,data.length/4]
  next+=data.length/4
}
await writeFile(base+'impact.pcm',Buffer.concat(sources))
await writeFile(base+'index.json',JSON.stringify({hz,clips},null,2)+'\n')

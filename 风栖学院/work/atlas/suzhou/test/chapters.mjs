import {spawnSync} from 'node:child_process'
import assert from 'node:assert/strict'
import path from 'node:path'
import {Flight,duration} from '../src/flying.js'
// Reuse the in-game jump points. The final section starts when the HUD
// switches from the market to the return leg. No picture or audio re-encode.
const [source,output]=process.argv.slice(2)
assert(source&&output,'Provide an input and an output file')
assert.notEqual(path.resolve(source),path.resolve(output))
const run=(cmd,args,input)=>{
   const p=spawnSync(cmd,args,{encoding:'utf8',input,maxBuffer:1048576})
   assert.equal(p.status,0,p.stderr)
   return p.stdout
}
const entries=[...Flight.chapters,['回望水巷',64]]
const probe=file=>JSON.parse(run('ffprobe',['-v','error','-show_chapters','-show_streams','-of','json',file]))
const input=probe(source)
const len=Number(input.streams.find(x=>x.codec_type==='video').duration)
assert(Math.abs(duration-len)<.02)
const track=entries.map(([title,t],j)=>{
  const t1=entries[j+1]?.[1]??len
  return ['[CHAPTER]','TIMEBASE=1/1000','START='+Math.round(t*1000),'END='+Math.round(t1*1000),'title='+title].join('\n')
})
run('ffmpeg',['-v','error','-y','-i',source,'-f','ffmetadata','-i','pipe:0',
    '-map','0:v:0','-map','0:a:0','-map_metadata','0','-map_chapters','1','-c','copy','-movflags','+faststart',output],
    [';FFMETADATA1',...track,''].join('\n'))
const result=probe(output)
const got=result.chapters.map(c=>[c.tags.title,+c.start_time])
assert.deepEqual(got,entries)
const packets=file=>run('ffmpeg',['-v','error','-i',file,'-map','0:v:0','-map','0:a:0','-c','copy','-f','streamhash','pipe:1'])
assert.equal(packets(output),packets(source))
console.log('Verified chapters and identical video and audio packets',got)

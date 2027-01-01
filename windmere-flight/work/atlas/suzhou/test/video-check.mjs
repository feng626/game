import {spawnSync} from 'node:child_process'
import assert from 'node:assert/strict'
import fs from 'node:fs'
const path=process.argv[2]
const run=(name,opts)=>{
  const r=spawnSync(name,opts,{encoding:'utf8',maxBuffer:24*1024*1024})
  if(r.status!==0)throw Error(r.stderr)
  return r
}
const {streams}=JSON.parse(run('ffprobe',['-v','error','-show_streams','-of','json',path]).stdout)
const [v,a]=['video','audio'].map(k=>streams.find(z=>z.codec_type===k))
assert.equal(v.width,1920)
assert.equal(v.height,1080)
assert.equal(v.codec_name,'h264')
assert.equal(v.avg_frame_rate,'60/1')
assert.equal(+v.nb_frames,5216)
assert.equal(a.codec_name,'aac')
assert.equal(a.channels,2)
assert(Math.abs(+a.duration-(+v.duration))<.025)
const log=run('ffmpeg',['-hide_banner','-nostats','-xerror','-i',path,'-vf','blackdetect=d=0.04:pix_th=0.028,freezedetect=n=-50dB:d=0.35','-af','ebur128=peak=true','-f','null','-']).stderr
assert.doesNotMatch(log,/black_start:|freeze_start:/)
console.log(v.nb_frames+' frames, '+v.duration+'s, audio '+a.duration+'s. '+(fs.statSync(path).size/1048576).toFixed(1)+' MiB. No black or frozen sections.')
console.log(log.split('Summary:').at(-1).slice(0,290))

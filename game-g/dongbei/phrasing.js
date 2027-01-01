import frames from './phrases.json' with {type:'json'}
import {spoken} from './newyear/lines.js'
import {lines} from './yard-sound.js'

const chars='0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-_'
const data=frames.map(line=>Uint8Array.from(line,c=>chars.indexOf(c)))
const voices=[...spoken,lines]
const rest={jaw:0,round:0}

// The mouth leads the vowel by roughly one frame. Smooth over 95 ms so a hard
// consonant closes the lips without the whole face vibrating at audio rate.
export function mouthAt(who,line,age){
  const cue=voices[who]?.[line]
  if(!cue||!(age>=0&&age<cue[1]-cue[0]))return rest
  const sheet=data[who],f=(cue[0]+age)*30+.37,i=Math.floor(f),t=f-i
  let jaw=0,round=0
  for(let j=-1;j<=2;j++){
    const s=sheet[i+j]||0
    const weight=[.22*(1-t),.56-.34*t,.22+.34*t,.22*t][j+1]
    jaw+=(s&15)*weight
    round+=(s>>4)*weight
  }
  return {jaw:jaw/15,round:round/3}
}

import fs from 'node:fs'
import {game} from './engine.mjs'
const e=await game()
const p=e.packet
e.m._sceneKey()
let path='.work/weblab/'
const fd=fs.openSync(path+'world.dat','w')
fs.writeSync(fd,new Uint32Array([p[1],p[3],p[5]]))
for(const [i,len] of [[0,40],[2,4],[4,12]])fs.writeSync(fd,e.m.HEAPU8,p[i],len*p[i+1])
fs.closeSync(fd)
console.log('scene',p[37].toString(16),p[38].toString(16))

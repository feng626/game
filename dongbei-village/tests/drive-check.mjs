import {Road} from '../snow/road.js'
import {Drive} from '../snow/drive.js'
let r=new Road()
for(let mode of [0,1,2]){
 let g=new Drive(r);g.blower=mode===2;g.plow=mode===1?1:0
 let error=0,c=0,t=0
 for(;t<165&&!g.completed;t+=1/30){
   g.tick(1/30,{gas:1,turn:0,brake:false})
   error=Math.max(error,Math.abs(g.near.side));c+=g.blocked
   if(g.distance>r.length+7)break
 }
 console.log({mode,t,c,error,area:g.snow.area,coverage:g.snow.coverage,progress:g.progress,dist:g.distance,jobs:g.events,vol:g.snow.volume,saved:g.save().length})
}

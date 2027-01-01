// The navigation map uses one coarse footprint per distant farmhouse. Only
// a breach expands it into individual walls, piers and a door opening.
export function dwelling(g,x,y,z,angle,home){
  const co=Math.cos(angle),si=Math.sin(angle),turn=Math.abs(si)>.7
  const row={panels:[],floor:y+.339}
  if(home){
    row.boxes=[g.box(8.6,0,.35,6.93),g.box(19.4,0,.35,6.93),g.box(14,-3.33,10.9,.31)]
    for(const d of [-1,1])row.boxes.push(g.box(14+d*3.144,3.425,4.74,.436))
    row.box=row.boxes[0]
    g.box(14,3.35,1.623,.14,1,10,'door')
  }else{
    row.box=g.box(x,z,turn?7:11,turn?11:7)
    row.box.floor=row.floor
    if(!g.roomFloors)g.roomFloors=[]
    g.roomFloors.push(row.box)
  }
  function section(u,v,t,w,h,d,spec={}){
    const tag={mode:'panel',name:'房墙',partition:true,floor:row.floor,
      x:x+co*u+si*t,z:z+co*t-si*u,w:turn?d:w,d:turn?w:d,...spec}
    if(v+h*.5>.805&&v-h*.5<2.134){
      tag.row=row
      row.panels.push(tag)
    }
    return tag
  }
  function wall(k,u,v,t,w,h,d,mat,kind='brick'){
    const tag=section(u,v,t,w,h,d,{material:kind,name:kind==='wood'?'护墙板':'房墙'})
    k.mark(tag)
    k.box(home?x+u-k.root.position.x:u,v,t,w,h,d,mat)
    k.mark()
    return tag
  }
  return {wall,section,row}
}

// Split panes retain the original continuous frost coordinates.
export function glazing(k,m,x,y,z,w,h,lit=true){
  const cols=[-.495,-.252,0,.252,.495],rows=[-.495,-.31,.142,.495]
  const glass=[]
  for(let i=1;i<cols.length;i++){
    const a=cols[i-1],b=cols[i]
    for(let j=1;j<rows.length;j++){
      const lo=rows[j-1],hi=rows[j]
      const pane={mode:'panel',name:'窗玻璃',material:'pane',u:i,v:j}
      glass.push(pane)
      k.mark(pane,'glass')
      k.pane(x+w*(a+b)*.5,y+h*(lo+hi)*.5,z+.066,(b-a)*w-.057,(hi-lo)*h-(j===1?.075:.058),
        lit?m.glass:0x355469,a+.5,b+.5,lo+.5,hi+.5)
    }
  }
  k.mark()
  // Horizontal rails support the panes immediately above them.
  for(let j=0;j<rows.length-1;j++){
    const rail={mode:'panel',name:'横窗棂',material:'wood',bears:glass.filter(q=>q.v===j+1)}
    k.mark(rail,'rail')
    k.box(x,y+h*rows[j],z+.066,w+.025,j===0?.083:.047,.143,m.teal)
    k.mark()
  }
  for(const a of [-.252,0,.252]){
    k.mark({mode:'panel',name:'窗棂',material:'wood'})
    k.box(x+w*a,y,z+.068,.047,h,.137,m.teal)
    k.mark()
  }
}

// The other houses have a compact workroom. Furnishings are ordinary
// independent objects, shared art materials limit the extra draw calls.
export function workroom(k,m,variant,section){
  const x=variant===2?-2.68:2.68,z=-1.84
  const link={}
  const table=section(x,.725,z,1.823,.765,.964,{mode:'free',name:'旧案板',material:'wood',link,partition:false,density:321})
  k.mark(table,'seat')
  k.box(x,1.105,z,1.823,.081,.964,m.timber)
  k.mark(table,'leg')
  for(const a of [-1,1])for(const b of [-1,1])k.box(x+.763*a,.703,z+.354*b,.086,.724,.086,m.timber)
  for(const a of [-1,1]){
    const obj={mode:'free',name:'瓦罐',material:'china',density:159,layer:1,link}
    k.mark(obj,'vessel')
    k.cyl(x+.431*a,1.36,z+.041*a,.175,.418,a===1?0x73412b:0x335850,0,0,0,15,.14)
    k.mark(obj,'trim')
    k.cyl(x+.431*a,1.572,z+.041*a,.161,.034,m.timber)
  }
  const seat=section(x-.513,.587,z+.984,.424,.484,.417,{mode:'free',name:'方凳',material:'wood',density:411,partition:false})
  k.mark(seat,'seat')
  k.box(x-.513,.829,z+.984,.478,.081,.451,m.timber)
  k.mark(seat,'leg')
  for(const a of [-1,1])for(const b of [-1,1])k.box(x-.513+.173*a,.566,z+.984+.157*b,.054,.451,.054,m.timber)
  k.mark()
  const bed=section(-x,.824,-1.79,3.61,.929,2.24,{mode:'wall',name:'砖台',material:'brick'})
  k.mark(bed,'wall')
  k.box(-x,.808,-1.79,3.61,.934,2.24,m.darkbrick)
  k.mark()
  for(let j=-1;j<=1;j++){
    k.mark({mode:'free',name:'木板',material:'wood',density:207})
    k.box(-x+j*1.171,1.32,-1.79,1.165,.087,2.219,m.timber)
  }
  k.mark()
  for(let i=-2;i<=2;i++)k.box(2.01*i,3.348,0,.186,.205,6.576,m.timber)
  k.box(0,3.554,0,10.794,.137,6.671,m.timber)
}

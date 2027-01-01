import {newYear,validYear,currentYear} from './newyear/almanac.js'
// Transferring a world between the standalone file and localhost should not
// require sharing browser data. The file contains game state only.
import {readSoil} from './earth.js'
import {validCounty} from './county/archive.js'
import {validPlot} from './hexi/archive.js'
import {validEaves} from './eaves.js'
import {loadPools} from './icehole.js'
import {newWinter,stops} from './winter.js'
import {lowerHeight,taproot} from './sapwood.js'
import {grid,areas} from './liaoning.js'

function valid(ok){if(!ok)throw Error('不是完整的辽宁乡村存档，原进度没有改动。')}
const num=v=>Number.isFinite(v)&&Math.abs(v)<=Number.MAX_SAFE_INTEGER
const integer=(v,min,max)=>Number.isSafeInteger(v)&&v>=min&&v<=max
const record=v=>v!==null&&typeof v==='object'&&!Array.isArray(v)
const ints=(arr,n)=>Array.isArray(arr)&&arr.length===n&&arr.every(Number.isSafeInteger)

function fields(given,pattern,skip=[]){
  valid(record(given))
  for(const name in given)valid(Object.hasOwn(pattern,name))
  for(const [key,base] of Object.entries(pattern)){
    if(skip.includes(key))continue
    const v=given[key]
    valid(typeof base==='boolean'?typeof v==='boolean':num(v))
  }
}

export function parseArchive(raw,g){
  if(typeof raw!=='string'||raw.length>22*1024*1024)throw Error('存档过大，原进度没有改动。')
  let d
  try{d=JSON.parse(raw)}catch{valid(false)}
  valid(d?.version===2&&d.truck?.version===3)
  const template=JSON.parse(g.seedSave())
  if(!Object.hasOwn(d,'recovered'))d.recovered=0
  valid(integer(d.recovered,0,7))
  if(!Object.hasOwn(d,'pickedCobs'))d.pickedCobs=0
  valid(integer(d.pickedCobs,0,255))
  if(!Object.hasOwn(d,'motorDrill'))d.motorDrill=false
  valid(typeof d.motorDrill==='boolean')
  if(!Object.hasOwn(d,'feastDay'))d.feastDay=0
  valid(integer(d.feastDay,0,d.day+1))
  if(!Object.hasOwn(d,'soil'))d.soil=''
  valid(readSoil(g.snow,d.soil,true))
  if(!Object.hasOwn(d,'supperPot'))d.supperPot=0
  valid(d.supperPot===-1||num(d.supperPot)&&d.supperPot>=0&&d.supperPot<=5)
  if(!Object.hasOwn(d,'maul'))d.maul=false
  valid(typeof d.maul==='boolean'&&(!d.maul||d.recovered>0))
  d.county??=null
  valid(validCounty(d.county,g.county?.all,d.day))
  d.plot??=null
  valid(validPlot(d.plot,d.recovered,g.hexi?.site))
  if(!Object.hasOwn(d,'trailStars'))d.trailStars=0
  if(!Object.hasOwn(d,'order'))d.order=-1
  if(!Object.hasOwn(d,'onWay'))d.onWay=false
  valid(integer(d.order,-1,g.sweeps.jobs.length-1)&&(!d.onWay||d.order>=0))
  valid(integer(d.trailStars,0,4095))
  for(const name of ['kerfs','stubs']){
    if(!Object.hasOwn(d,name))d[name]=[]
    valid(Array.isArray(d[name])&&d[name].length<=g.trees.length)
    for(const row of d[name]){
      valid(Array.isArray(row)&&integer(row[0],0,g.trees.length-1))
      valid(name==='stubs'?(row.length===3||row.length===4&&integer(row[3],0,1))&&integer(row[2],0,1):row.length>=2&&row.length<=6)
      for(const h of row.slice(1,name==='stubs'?2:undefined))valid(num(h)&&h>(name==='stubs'?0:-taproot)&&h<lowerHeight)
    }
  }
  if(!Object.hasOwn(d,'winter'))d.winter=newWinter()
  const winter=d.winter
  valid(record(winter))
  for(const k of ['apples','fruitTea','found','runners','runs','bells','highest','prep','paidMeal'])if(!Object.hasOwn(winter,k))winter[k]=0
  fields(winter,newWinter(),['done','total'])
  valid(integer(winter.prep,0,4)&&integer(winter.paidMeal,0,d.day+1))
  valid(integer(winter.found,0,1023))
  valid(integer(winter.runners,0,1)&&integer(winter.runs,0,1e9)&&integer(winter.bells,0,255)&&integer(winter.highest,0,8))
  valid(integer(winter.lit,0,1023)&&ints(winter.done,10)&&ints(winter.total,3))
  valid(winter.done.every((v,i)=>integer(v,0,stops[i].need))&&winter.total.every(v=>integer(v,0,1e9)))
  for(const k of ['best','perfect','cores','encore','apples','fruitTea'])valid(integer(winter[k],0,1e10))
  if(!Object.hasOwn(d,'worksite'))d.worksite=-1
  valid(integer(d.worksite,-1,9))
  if(!Object.hasOwn(d,'pools'))d.pools=[]
  valid(loadPools(d.pools))
  if(!Object.hasOwn(d,'icicles'))d.icicles=[]
  valid(validEaves(d.icicles))
  if(!Object.hasOwn(d,'year'))d.year=newYear()
  valid(validYear(d.year))
  d.year=currentYear(d.year)
  fields(d,template,['year','soil','county','plot','icicles','pools','winter','kerfs','stubs','town','neighbors','catch','truck','paid','hits','fallen','drops','localDay','cooking'])
  fields(d.town,template.town);fields(d.catch,template.catch)
  fields(d.truck,template.truck,['data'])
  fields(d.neighbors,template.neighbors,['finished'])
  valid(ints(d.neighbors.finished,3))
  valid(integer(d.day,0,1000000)&&d.truck.day===d.day)
  valid(integer(d.tracking,-1,areas.length-1)&&integer(d.neighbors.tracking,-1,2))
  valid(integer(d.level,1,5)&&integer(d.tool,0,2)&&(!d.driving||d.level>=3))
  valid(integer(d.visits,0,1023)&&integer(d.souvenirs,0,1023))
  valid(integer(d.town.opened,0,15)&&integer(d.town.plots,0,7)&&integer(d.town.sites,0,1023))
  valid(d.clock>=0&&d.clock<24&&d.temperature>=0&&d.temperature<=100)
  valid(d.cooking===null||record(d.cooking)&&(Object.keys(d.cooking).length===2||Object.keys(d.cooking).length===3&&(d.cooking.fruit===true||d.cooking.fish===true))&&['pit','stove'].includes(d.cooking.id)&&num(d.cooking.left)&&d.cooking.left>=-1&&d.cooking.left<=7)
  valid(record(d.localDay)&&Object.entries(d.localDay).every(([id,n])=>/^[0-9]$/.test(id)&&integer(n,-1,d.day)))
  valid(Array.isArray(d.drops)&&!d.drops.length)
  for(const [kind,size] of [['fallen',4],['hits',2]]){
    const entries=d[kind]
    valid(Array.isArray(entries)&&entries.length<=g.trees.length)
    for(const a of entries)valid(Array.isArray(a)&&(kind==='hits'?integer(a[1],1,5)&&a.length>=2&&a.length<=2+a[1]:a.length===size)&&a.every(num)&&integer(a[0],0,g.trees.length-1))
  }
  const tr=d.truck
  valid(integer(tr.sector,0,3)&&integer(tr.plow,-1,1))
  for(const key of ['power','blade','impeller'])valid(integer(tr[key],0,2))
  const cells=grid.nx*grid.nz
  for(const a of [tr,d]){
    valid(a.x>=grid.x0&&a.x<=grid.x0+(grid.nx-1)*.25&&a.z>=grid.z0&&a.z<=grid.z0+(grid.nz-1)*.25)
  }
  valid(Array.isArray(d.paid)&&d.paid.length<=cells&&d.paid.every(k=>integer(k,0,cells-1)))
  valid(typeof tr.data==='string')
  let bytes
  try{bytes=atob(tr.data)}catch{valid(false)}
  valid(bytes.length%5===0&&bytes.length<=cells*5)
  for(let i=0;i<bytes.length;i+=5){
    const k=bytes.charCodeAt(i)+(bytes.charCodeAt(i+1)<<8)+(bytes.charCodeAt(i+2)<<16)
    valid(k<cells)
  }
  return d
}
export function downloadArchive(g){
  const file=new Blob([g.seedSave()],{type:'application/json'})
  const url=URL.createObjectURL(file),link=document.createElement('a')
  link.href=url
  link.download='辽宁乡村-第'+(g.day+1)+'天-领地'+g.level+'级.json'
  link.click()
  setTimeout(()=>URL.revokeObjectURL(url),30000)
}

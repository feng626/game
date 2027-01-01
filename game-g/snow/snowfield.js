import {noise,clamp} from './ice.js'
import {ROAD_HALF,mix} from './road.js'
export const TILE=32
export const CELL=.25
export const BLADE=3.88
export const wingDepth=(u,mode)=>mode===2?3.5:mode===0?BLADE-Math.abs(u)*.34:3.56-u*mode*.31
const smooth=t=>t<=0?0:t>=1?1:t*t*(3-2*t)
const flat=(s,v,w)=>Math.exp(-(((s-v)/w)**2))
export function elevation(x,z){
  const fall=smooth((z+143)/39)
  return fall*(.32*Math.sin(z*.085)*Math.sin(x*.082)+.28*Math.sin(x*.122+z*.032)+1.67*flat(x,-12,18)*flat(z,-82,30)+3.8*flat(x,74,42)*flat(z,-55,39))
}
function drift(s,day){
  return .31+.115*(1+Math.sin(s*.21+day))*.5+.48*flat(s,57,5)+.38*flat(s,91,10)+.75*flat(s,130,11)+.6*flat(s,193,8)+.4*flat(s,247,18)+.85*flat(s,320,12)+.7*flat(s,390,9)+.42*flat(s,422,6)+Math.min(.46,day*.11)
}
// A sparse log stores exact changed heights and track compression independently
// from the deterministic base. Road credit can be earned only once per sample.
export class Snowfield{
  constructor(road,day=0){
    this.road=road
    this.day=day
    this.x0=-40;this.z0=-144;this.cell=CELL
    this.nx=641;this.nz=769
    if(road.grid)Object.assign(this,road.grid)
    const n=this.nx*this.nz
    for(const key of ['base','depth','initial','side','arc'])this[key]=new Float32Array(n)
    this.tread=new Uint8Array(n)
    this.paid=new Uint8Array(n)
    this.changes=new Set()
    this.dirty=new Set()
    this.totals=new Uint32Array(4)
    this.passes=new Uint32Array(4)
    this.binTotal=new Uint16Array(road.bins)
    this.binClear=new Uint16Array(road.bins)
    this.coverage=new Float32Array(4)
    this.jobs=new Set()
    this.area=0;this.volume=0
    this.cols=(this.nx-1)/TILE
    this.rows=(this.nz-1)/TILE
    road.paint(this)
    this.build()
  }
  build(){
    const {nx,nz,road,day}=this
    for(let j=0;j<nz;j++)for(let i=0;i<nx;i++){
      const k=i+j*nx,x=this.x0+i*CELL,z=this.z0+j*CELL
      const s=this.arc[k],d=Math.abs(this.side[k])
      const edge=smooth((d-ROAD_HALF-.12)/1.65)
      const hills=noise(x*.066,day*.21,z*.066)
      const fleck=noise(x*1.56,day+4,z*1.71)
      const wind=noise(.52*x+.12*z,day+1,z*.23)
      const slope=elevation(x,z)
      // A persistent village has fixed foundations. Vary only the drifting
      // layer between days and keep day zero's ground under its buildings.
      const fixed=road.fixedSoil&&day!==0
      const earth=fixed?noise(x*.066,0,z*.066):hills
      const bed=fixed?noise(.52*x+.12*z,1,z*.23):wind
      this.base[k]=slope+edge*(.27+earth*.44+.077*bed)
      const snowOff=.62+hills*.23+wind*.097+fleck*.046
      const ridge=Math.exp(-(((d-4.55)/.95)**2))*(.48+.11*wind+.14*fleck)
      const onRoad=d<ROAD_HALF
      const start=s<3.95||s>=road.boundaries[4]
      const band=drift(s,day)
      let h=mix(band*(.98+hills*.15+wind*.15+fleck*.035),snowOff,edge)+ridge
      if(start && d<3.16) h=.01
      if(start && d>=3.16 && d<4.85)h+=.21
      if(onRoad&&!start){
        this.totals[road.sector(s)]++
        this.binTotal[(s*.5)|0]++
      }
      this.initial[k]=this.depth[k]=Math.max(.005,h)
    }
  }
  index(x,z){
    return clamp(Math.round((x-this.x0)/CELL),0,this.nx-1)+this.nx*clamp(Math.round((z-this.z0)/CELL),0,this.nz-1)
  }
  // Static foundations must sample the original pack even after a player
  // sweeps or blasts snow away. Otherwise reloading moves the structure.
  foundation(x,z,solid=1){return this.height(x,z,solid,this.initial)}
  height(x,z,solid=1,depth=this.depth){
    const a=clamp((x-this.x0)/CELL,0,this.nx-1.001),b=clamp((z-this.z0)/CELL,0,this.nz-1.001)
    const i=(a|0)+(b|0)*this.nx,u=a%1,v=b%1
    const {base,nx}=this
    const offsets=depth!==this.initial&&this.excavated
    const sample=k=>base[k]+depth[k]*solid-(offsets?offsets[k]*.01:0)
    return mix(mix(sample(i),sample(i+1),u),mix(sample(i+nx),sample(i+nx+1),u),v)
  }
  mark(i){
    this.changes.add(i)
    const x=i%this.nx,z=(i/this.nx)|0,a=x>>5,b=z>>5
    const sx=(x&31)<2?-1:(x&31)>30?1:0,sz=(z&31)<2?-1:(z&31)>30?1:0
    const k=a+b*this.cols
    this.dirty.add(k)
    if(sx)this.dirty.add(k+sx)
    if(sz)this.dirty.add(k+sz*this.cols)
    if(sx&&sz)this.dirty.add(k+sx+sz*this.cols)
  }
  earn(k){
    if(this.paid[k]||Math.abs(this.side[k])>=ROAD_HALF)return
    const s=this.arc[k]
    if(s<3.95||s>=this.road.boundaries[4])return
    this.paid[k]=1
    const sector=this.road.sector(s)
    this.passes[sector]++
    this.area+=CELL*CELL
    this.binClear[(s*.5)|0]++
  }
  // Measure continuous passable length, so repeated work on the same junction
  // cannot mask a large unploughed gap elsewhere on the route.
  measure(){
    const open=[0,0,0,0],count=[0,0,0,0],road=this.road
    for(let b=0;b<road.bins;b++){
      if(!this.binTotal[b])continue
      const sec=road.sector(b*2+1)
      count[sec]++
      open[sec]+=clamp(this.binClear[b]/(this.binTotal[b]*.648))
    }
    for(let sec=0;sec<4;sec++){
      this.coverage[sec]=clamp(open[sec]/(count[sec]*.985))
      if(this.coverage[sec]>=1)this.jobs.add(sec)
    }
  }
  nextGap(index){
    const r=this.road
    for(let b=0;b<r.bins;b++){
      if(r.sector(b*2+1)!==index || !this.binTotal[b])continue
      if(this.binClear[b]<this.binTotal[b]*.648)return Math.max(0,b*2-4.25)
    }
    return r.boundaries[index]
  }
  // Sweep overlapping strips at short intervals, shearing almost to pavement.
  // A little packed powder stays in the low spots between the steel teeth.
  scrape(car,ds){
    const {x,z,sin,cos,width,mode}=car
    const {depth,tread}=this
    let left=0,right=0,hl=0,hr=0
    const steps=Math.ceil(width/.115),hw=width*.5
    for(let f=0;f<=steps;f++){
      const u=width*f/steps-hw
      const d=wingDepth(u,mode)
      const sx=x+cos*u+sin*d,sz=z+sin*u-cos*d
      for(let l=-.185;l<=.161;l+=.114){
        const k=this.index(sx+sin*l,sz-cos*l)
        const h=depth[k]
        if(h<.039)continue
        const rem=.009+((k*37)%17)*.00091
        const take=h-rem
        if(mode===-1 || (mode===0&&u<0)){left+=take;hl=Math.max(hl,h)}
        else {right+=take;hr=Math.max(hr,h)}
        depth[k]=rem;tread[k]=0
        this.earn(k);this.mark(k)
      }
    }
    if(left+right){
      this.volume+=(left+right)*CELL*CELL
      // The bank is compacted and distributed unevenly beyond the cutting edge.
      // A powered impeller throws snow much farther and across a wider strip.
      for(let dir=-1;dir<=1;dir+=2){
        const amount=(dir<0?left:right)*(mode===2?.55:.67)
        if(!amount)continue
        const dist=mode===2?car.throwRange:hw+1.12
        const front=wingDepth(dir*hw,mode)-(mode===2?1.36:.39)
        const n=mode===2?23:12
        for(let a=0;a<n;a++){
          const v=(a+.5)/n*2-1
          const r=dist+v*(mode===2?2.23:.82)
          const off=front+.093*Math.sin(a*.54+z*.63+x*.57)
          const add=amount/n*(1.39-1.17*v*v)
          this.deposit(x+sin*off+cos*dir*r,z-cos*off+sin*dir*r,add)
        }
      }
    }
    return {left:left*CELL*CELL,right:right*CELL*CELL,hl,hr}
  }
  deposit(x,z,amount){
    const a=(x-this.x0)/CELL,b=(z-this.z0)/CELL
    if(a<1||a>=this.nx-2||b<1||b>=this.nz-2)return
    const k=(a|0)+(b|0)*this.nx,u=a%1,v=b%1
    // A compact quadratic kernel smooths sub-cell jumps in the mouldboard
    // trajectory without softening the actual cutting edge.
    for(let j=-1;j<=2;j++){
      const w=Math.abs(j-v),wk=w<=1?(4-6*w*w+3*w*w*w)/6:(2-w)**3/6
      for(let i=-1;i<=2;i++){
        const f=Math.abs(i-u),q=f<=1?(4-6*f*f+3*f*f*f)/6:(2-f)**3/6
        const id=k+j*this.nx+i
        const maxBank=this.bankLimit?.[id]??2.6
        if(wk*q<.0002||this.depth[id]>=maxBank)continue
        const h=amount*q*wk
        this.depth[id]=Math.min(maxBank,this.depth[id]+h)
        if(h>.007)this.tread[id]=0
        this.mark(id)
      }
    }
  }
  compress(car){
    const {x,z,sin,cos}=car
    for(const side of [-1,1])for(let b=-.37;b<=.381;b+=.149){
      const u=side*1.13+b
      for(const a of [-1.63,-.37,1.55]){
        const k=this.index(x+u*cos+a*sin,z+u*sin-a*cos)
        if(this.tread[k]===255)continue
        this.depth[k]*=this.depth[k]>.055?.64:.65
        this.tread[k]=255
        this.mark(k)
      }
    }
  }
  encode(){
    const n=this.changes.size,buf=new Uint8Array(n*5)
    let j=0
    for(const k of this.changes){
      const h=Math.round(this.depth[k]*1000)
      buf[j++]=k&255;buf[j++]=(k>>8)&255;buf[j++]=(k>>16)&255
      buf[j++]=h&255;buf[j++]=(h>>8)|(this.paid[k]?16:0)|(this.tread[k]?32:0)
    }
    let str=''
    for(let i=0;i<buf.length;i+=16384)str+=String.fromCharCode(...buf.subarray(i,i+16384))
    return btoa(str)
  }
  restore(str,volume){
    const a=atob(str)
    if(a.length%5)throw new Error('存档长度异常')
    for(let i=0;i<a.length;i+=5){
      const k=a.charCodeAt(i)+(a.charCodeAt(i+1)<<8)+(a.charCodeAt(i+2)<<16)
      const flag=a.charCodeAt(i+4)
      if(k>=this.depth.length)throw new Error('存档超出地图边界')
      this.depth[k]=(a.charCodeAt(i+3)+((flag&15)<<8))*.001
      this.tread[k]=flag&32?255:0
      if(flag&16)this.earn(k)
      this.changes.add(k)
    }
    this.volume=volume
    this.measure()
  }
}

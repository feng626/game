// Cells have integer IDs. A one-cell empty border keeps all face tests in bounds.
export const NX=56, NZ=46, NY=30, LAYER=NX*NZ, SIZE=LAYER*NY, UNIT=.68
export const offsets=[1,-1,LAYER,-LAYER,NX,-NX]
export const cx=i=>(i%NX-NX/2+.5)*UNIT, cy=i=>(Math.floor(i/LAYER)-.5)*UNIT
export const cz=i=>(Math.floor(i/NX)%NZ-NZ/2+.5)*UNIT
export const id=(x,y,z)=>Math.floor(x/UNIT+NX/2)+NX*Math.floor(z/UNIT+NZ/2)+LAYER*(1+Math.floor(y/UNIT))
export const clamp=(n,a,b)=>Math.max(a,Math.min(n,b))
export function hash(n) {
  n=Math.imul(n^(n>>>16),0x7feb352d)
  n=Math.imul(n^(n>>>15),0x846ca68b)
  return ((n^(n>>>16))>>>0)/4294967296
}
export function random(seed) {return ()=>hash(++seed)}
export const tools=[
  {name:'小勺子', price:0, interval:.29, radius:.71, power:1, desc:'一勺一勺，挖出第一桶金'},
  {name:'钢铁铲',price:28,interval:.26,radius:1.02,power:6,desc:'铲开岩层，一次带走一大片'},
  {name:'黄金镐',price:320,interval:.235,radius:1.55,power:21,desc:'凿出深坑，轻松打穿山体'},
  {name:'冲击钻',price:1850,interval:.116,radius:1.82,power:36,desc:'高速连击，快速掏空山脚'},
  {name:'等离子炮',price:4800,interval:.325,radius:3.75,power:320,desc:'一炮轰碎整片山脊'}
]
export const bonus=[0,1,8,16,30]
function elevation(x,z){
  // A stepped granite massif, a crooked spire and its ridges.
  let v=0
  const s=Math.sin(x*1.38+z*.8)*.28+Math.cos(z*1.65-x*.8)*.29+Math.cos(x*.63+z*1.93)*.19
  function peak(a,b,w,d,height,k,l,twist){
    const dx=(x-a+z*twist)/w,dz=(z-b)/d
    const r=Math.hypot(dx,dz)*.45+.55*Math.max(Math.abs(dx),Math.abs(dz),.76*(Math.abs(dx)+Math.abs(dz)))
    if(r>1.15)return
    const h=height*(1-Math.pow(r,k)) + s*(.55+k*.2)
    if(h>0) v=Math.max(v,h*.74+(Math.floor(h/l+.35)*l)*.26)
  }
  peak(0,-.4,15.9,12.2,13.6,1.07,2.75,.05)
  peak(-1.3,-1.8,7.35,7.9,16.7,1.48,2.4,-.18)
  peak(3.75,-3,6.2,7.2,13.2,1.72,3.2,.12)
  peak(-6.8,-1.6,5.4,6.35,10.9,1.95,2.65,-.31)
  peak(-8.8,.6,5.1,6,7.6,2.22,2.7,-.24)
  peak(8.25,-.5,6,6.7,8.9,2.07,2.75,.33)
  peak(10.5,-1.1,5.4,6.6,5.15,2.85,2.4,-.1)
  peak(-2.7,3.4,5.4,4.7,9.4,2.28,3.15,.12)
  peak(4.5,4.65,4.65,3.25,7.15,2.25,2.42,.02)
  peak(-7.1,5.7,5.35,3.75,4.4,3.35,2.7,.15)
  peak(7.8,5.3,4.45,3.9,4,3.44,2,.09)
  peak(1.65,7.3,4.9,3.55,5.02,3.0,2.2,.06)
  peak(-1.85,8.65,5.9,3.95,2.7,3.2,1.7,.085)
  return v
}
export class Mountain {
  constructor(){
    const cells=this.cells=new Uint8Array(SIZE)
    const order=[]
    this.queue=new Uint32Array(SIZE)
    this.visited=new Uint8Array(SIZE)
    for(let j=NX;j<LAYER-NX;j++){
      const h=elevation(cx(j),cz(j))
      for(let y=1;y<=Math.round(h/UNIT);y++){
        const i=y*LAYER+j
        order.push(i)
        cells[i]=1
      }
    }
    this.order=order
    this.left=this.total=order.length
    this.collapse([])
    this.order=order.filter(i=>cells[i])
    this.left=this.total=this.order.length
    for (const i of this.order){
      const r=hash(i+3930)
      if(r<.017){
        const type=r<.0013?4:r<.006?3:2
        cells[i]=type
        if(cells[i+1] && hash(i)<.4) cells[i+1]=type
      }
    }
    for (const [x,y,type] of [[-3,1.7,2],[-3.6,1.5,2],[4.4,2.4,3],[.8,4.2,2],[-6.6,5.1,3],[7.9,6.5,2],[-.8,8.5,3]]) {
      for(let i=id(x,y,14);cz(i)>-10;i-=NX) if(cells[i]){cells[i]=type;break}
    }
    this.initial=cells.slice()
    this.originalTop=this.tops()
  }
  tops(){
    const tops=new Int32Array(LAYER)
    for (const i of this.order) if(this.cells[i]) tops[i%LAYER]=i
    return tops
  }
  at(x,y,z){
    if(y<0||y>18.9||Math.abs(x)>18.9||Math.abs(z)>15.5)return 0
    return this.cells[id(x,y,z)]
  }
  collapse(removed){
    const {visited,cells,queue,order}=this
    visited.fill(0)
    let n=0
    for(let i=LAYER;i<LAYER*2;i++) if(cells[i]){
      visited[i]=1
      queue[n++]=i
    }
    for(let p=0;p<n;p++){
      const i=queue[p]
      for(let j=0;j<6;j++){
        const adj=i+offsets[j]
        if(cells[adj]&&!visited[adj]){queue[n++]=adj; visited[adj]=1}
      }
    }
    if(n<this.left){
      for(let j=0;j<order.length;j++){
        const i=order[j]
        if(cells[i]&&!visited[i]){removed.push(i);cells[i]=0}
      }
    }
    this.left=n
  }
  dig(i,tool){
    if(!this.cells[i]) return null
    const {radius,power}=tools[tool], extent=Math.floor(radius/UNIT)
    const options=[i]
    if(tool>0){
      for(let y=-extent;y<=extent;y++)for(let z=-extent;z<=extent;z++)for(let x=-extent;x<=extent;x++){
        const r2=x*x+y*y+z*z
        if(!r2||r2*UNIT*UNIT>radius*radius)continue
        const k=i+x+y*LAYER+z*NX
        if(this.cells[k] && Math.abs(cx(k)-cx(i))<=radius && Math.abs(cz(k)-cz(i))<=radius)options.push(k)
      }
      const dist=k=>(cx(k)-cx(i))**2+(cy(k)-cy(i))**2+(cz(k)-cz(i))**2+hash(k)*.04
      if(options.length>power){options.sort((a,b)=>dist(a)-dist(b));options.length=power}
    }
    const count=options.length
    for (const k of options)this.cells[k]=0
    this.left-=count
    this.collapse(options)
    const result={removed:options,collapse:options.length-count,coins:0,rare:0}
    for(const k of options){
      result.coins+=bonus[this.initial[k]]
      result.rare=Math.max(result.rare,this.initial[k])
    }
    return result
  }
  // Store a bit for each generated cell, not a whole 3D volume.
  pack(){
    const data=new Uint8Array(Math.ceil(this.total/8))
    this.order.forEach((k,j)=>{if(this.cells[k])data[j>>3]|=1<<(j%8)})
    return btoa(String.fromCharCode(...data))
  }
  restore(packed){
    const data=atob(packed)
    if(data.length!==Math.ceil(this.total/8))throw new Error('Incompatible save')
    this.left=0
    this.order.forEach((k,j)=>{
      this.cells[k]=(data.charCodeAt(j>>3)&1<<(j%8))?this.initial[k]:0
      if(this.cells[k])this.left++
    })
  }
}

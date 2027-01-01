// A local material grid per building. All lengths passed to the public
// queries are metres. Construction coordinates are integer cell faces.
// Padding keeps the six-neighbour stencil from crossing a row boundary.
export const scale=.1
export const K={brick:1,base:2,timber:3,teal:4,board:5,roof:6,tile:7,snow:8,glass:9,red:10,
  lath:11,black:12,post:13,ice:14,bark:15,plaster:19,rock:20,steel:21,sheet:22,cloth:23,amber:24,paint:25,beam:26,quilt:27,drift:28,cone:29}
export const media=[
  null,
  ['红砖','brick','stone',16,1.40],
  ['青砖','brick','stone',16,1.68],
  ['房梁','wood','wood',38,.82],
  ['窗棂','wood','wood',16,.53],
  ['木板','wood','wood',20,.61],
  ['椽板','wood','wood',53,.66],
  ['青瓦','brick','stone',0,.63],
  ['积雪','snow','powder',0,.19],
  ['窗玻璃','pane','frost',0,.16],
  ['红漆门板','wood','wood',18,.58],
  ['板条','wood','wood',14,.48],
  ['炉砖','brick','stone',16,1.52],
  ['承重柱','wood','wood',9,.86],
  ['冰','ice','frost',11,.48],
  ['树干','wood','wood',13,.94],
  null,null,null, // render-only skins for fresh and charred cuts
  ['灰墙','brick','stone',20,1.19],['岩石','brick','stone',28,1.94],
  ['钢柱','metal','metal',46,1.82],['铁皮','tin','metal',21,.81],
  ['篷布','cloth','wood',20,.43],['砖红漆面','brick','stone',25,1.18],
  ['绿漆门板','wood','wood',18,.58],['檩条','wood','wood',49,.78],
  ['垫子','cloth','wood',6,.33],['屋檐雪','snow','powder',0,.19],
  ['混凝土','brick','stone',26,1.62]
].map(v=>v&&({label:v[0],kind:v[1],surface:v[2],span:v[3],resist:v[4],fuel:v[1]==='wood'}))
const maxReach=56
const {min,max,abs,floor}=Math
export function hash(k){
  let v=Math.imul(k^0x56f8d4db,0x5297a4bd)
  v=Math.imul(v^(v>>>15),0x143e1277)
  return ((v^(v>>>16))>>>0)/4294967296
}
const maxLoad=Uint8Array.from(media,m=>m?.span||0)
const overlayLimit=Uint8Array.from(media,(_,id)=>id===K.glass?16:id===K.snow?5:3)

export class Building{
  constructor(name,x,y,z,w,h,d){
    this.name=name;this.x=x;this.y=y;this.z=z
    this.w=w;this.h=h;this.d=d
    this.sx=w+2;this.sz=(w+2)*(h+2)
    this.zero=1+this.sx+this.sz
    this.data=new Uint8Array((d+2)*this.sz)
    this.dim=[w,h,d];this.strides=[1,this.sx,this.sz]
    this.steps=[1,-1,this.sz,-this.sz,this.sx,-this.sx]
    this.changed=new Set();this.revision=0
    this.char=new Uint8Array(this.data.length)
    this.load=maxLoad.slice()
    this.distance=new Uint8Array(this.data.length)
    this.buckets=Array.from({length:maxReach+1},()=>[])
  }
  idx(i,j,k){return this.zero+i+j*this.sx+k*this.sz}
  coords(k){
    return [k%this.sx-1,floor(k/this.sx)%(this.h+2)-1,floor(k/this.sz)-1]
  }
  world(k){
    const [i,j,l]=this.coords(k)
    return {x:this.x+(i+.5)*scale,y:this.y+(j+.5)*scale,z:this.z+(l+.5)*scale}
  }
  lookup(x,y,z){
    const i=floor((x-this.x)*10),j=floor((y-this.y)*10),k=floor((z-this.z)*10)
    return i<0||i>=this.w||k<0||k>=this.d||j<0||j>=this.h?0:this.idx(i,j,k)
  }
  block(id,i,j,k,w,h,d){
    const xmax=i+w,ymax=j+h,zmax=k+d
    if(i<0||j<0||k<0||xmax>this.w||ymax>this.h||zmax>this.d||
       !(Number.isInteger(i+j+k+w+h+d)&&w>0&&h>0&&d>0))throw Error('Outside '+this.name+' '+[id,i,j,k,w,h,d])
    for(let z=k;z<zmax;z++)for(let y=j;y<ymax;y++){
      const p=this.idx(i,y,z)
      this.data.fill(id,p,p+w)
    }
    return this
  }
  build(){
    this.initial=this.data.slice()
    const occupied=[],anchors=[]
    for(let k=0;k<this.data.length;k++)if(this.data[k]){
      occupied.push(k)
      if((k%this.sz)<this.sx*2)anchors.push(k)
    }
    this.ids=Int32Array.from(occupied)
    this.sill=Int32Array.from(anchors)
    this.size=this.ids.length
    this.temporary=new Uint8Array(this.data.length)
    return this
  }
  restore(){
    this.data.set(this.initial);this.char.fill(0);this.size=this.ids.length
    this.changed.clear();this.revision++
  }
  // Flood from the foundations. Unbroken vertical bearing is free.
  // Spans consume a material-specific allowance. Hanging down from a
  // beam costs more than crossing one. The queue is bounded by the
  // longest possible span, independent of map area.
  unsupported(){
    const {data:a,steps,distance:d,buckets,ids,sill,load:maxLoad}=this
    d.fill(255)
    for(const q of buckets)q.length=0
    for(const k of sill)if(maxLoad[a[k]]){
      d[k]=0;buckets[0].push(k)
    }
    for(let r=0;r<=maxReach;r++){
      const queue=buckets[r]
      for(let q=0;q<queue.length;q++){
        const k=queue[q]
        if(d[k]!==r)continue
        const nails=this.joints?.get(k)
        if(nails)for(let j=0;j<nails.length;j+=2){
          const i=nails[j],s=r+nails[j+1]
          if(a[i]&&s<=maxLoad[a[i]]&&s<d[i]){
            d[i]=s;buckets[s].push(i)
          }
        }
        for(let n=0;n<6;n++){
          const i=k+steps[n],id=a[i]
          if(!maxLoad[id]||d[i]<=r)continue
          const s=r+(n===4?0:n===5?3:1)
          if(s<=maxLoad[id]&&s<d[i]){
            d[i]=s;buckets[s].push(i)
          }
        }
      }
    }
    // Glazing, tiles and snow may stick to a nearby surface, but cannot
    // bridge an opening, suspend the ridge or hold the other materials up.
    const skin=buckets[0];skin.length=0
    for(let n=0;n<ids.length;n++){
      const k=ids[n],v=a[k]
      if(!v||maxLoad[v])continue
      for(let i=0;i<6;i++){
        const t=k+steps[i]
        if(d[t]<=maxReach&&maxLoad[a[t]]){
          d[k]=1;skin.push(k);break
        }
      }
    }
    for(let q=0;q<skin.length;q++){
      const k=skin[q],v=a[k],depth=d[k]+1
      if(depth>(this.skinLimit||overlayLimit[v]))continue
      for(let i=0;i<6;i++){
        const j=k+steps[i]
        if(a[j]!==v&&!(v===K.tile&&a[j]===K.snow))continue
        if(d[j]===255){d[j]=depth;skin.push(j)}
      }
    }
    this.steady?.()
    const lost=[]
    for(let n=0;n<ids.length;n++){
      const k=ids[n]
      if(d[k]===255&&a[k])lost.push(k)
    }
    return lost
  }
  // Slab entry plus DDA. Returns the actual voxel face, not the cell centre.
  ray(r,limit,exposed=false){
    const a=[r.x-this.x,r.y-this.y,r.z-this.z],b=[r.u,r.v,r.w]
    let start=.025,end=limit,face=-1
    for(let n=0;n<3;n++){
      if(abs(b[n])<1e-10){
        if(a[n]<0||a[n]>=this.dim[n]*scale)return
      }else{
        const x=-a[n]/b[n],y=(this.dim[n]*scale-a[n])/b[n]
        const near=min(x,y)
        if(near>start){start=near;face=n}
        end=min(end,max(x,y))
        if(end<=start)return
      }
    }
    const index=[],step=[],next=[],stride=[]
    for(let n=0;n<3;n++){
      const i=index[n]=min(this.dim[n]-1,max(0,floor((a[n]+(start+1e-7)*b[n])*10)))
      const h=b[n]<0?-1:1
      step[n]=this.strides[n]*h
      next[n]=abs(b[n])<1e-10?Infinity:((i+(h>0?1:0))*scale-a[n])/b[n]
      stride[n]=abs(b[n])<1e-10?Infinity:scale/abs(b[n])
    }
    let id=this.idx(...index)
    while(start<end){
      const value=this.data[id]
      if(value&&(!exposed||this.exposed?.[id])){
        const normal=[0,0,0]
        if(face<0)face=abs(b[1])>abs(b[0])&&abs(b[1])>abs(b[2])?1:abs(b[0])>abs(b[2])?0:2
        normal[face]=b[face]<0?1:-1
        return {x:r.x+start*r.u,y:r.y+start*r.v,z:r.z+start*r.w,n:normal,d:start,kind:media[value].surface,
          volume:this,cell:id,value}
      }
      face=next[0]<next[1]?(next[0]<next[2]?0:2):(next[1]<next[2]?1:2)
      start=next[face];next[face]+=stride[face];id+=step[face]
    }
  }
  near(x,z,margin=0){
    return x>=this.x-margin&&x<this.x+this.w*scale+margin&&z>=this.z-margin&&z<this.z+this.d*scale+margin
  }
  // Only these fields participate in a floor query. Keep the original
  // byte grid without holding onto the rendered skin, colliders, damage
  // history, structural solver or scene graph of a streamed-out site.
  floorGrid(){
    const {x,y,z,w,h,d,sx,sz,zero,data,idx,intersects}=this
    return {x,y,z,w,h,d,sx,sz,zero,data,idx,intersects}
  }
  intersects(x0,y0,z0,x1,y1,z1){
    const i0=max(0,floor((x0-this.x)*10)),j0=max(0,floor((y0-this.y)*10)),k0=max(0,floor((z0-this.z)*10))
    const i1=min(this.w,Math.ceil((x1-this.x)*10)),j1=min(this.h,Math.ceil((y1-this.y)*10)),k1=min(this.d,Math.ceil((z1-this.z)*10))
    if(i1<=i0||j1<=j0||k1<=k0)return false
    for(let k=k0;k<k1;k++)for(let j=j0;j<j1;j++){
      let p=this.idx(i0,j,k)
      for(let i=i0;i<i1;i++)if(this.data[p++])return true
    }
    return false
  }
  // Compute a clipping brush in the strike frame. Hard brick resists
  // penetration more than the adjacent timber. Include the exact aimed
  // cell even for a grazing chop on a corner.
  strike(hit,force,mode='axe'){
    const k=hit.cell,m=media[this.data[k]]
    if(!m)return []
    if(m.kind==='pane'){
      const out=[k],seen=new Set(out)
      for(let i=0;i<out.length;i++)for(const step of this.steps){
        const p=out[i]+step
        if(!seen.has(p)&&this.data[p]===K.glass){out.push(p);seen.add(p)}
      }
      return out
    }
    const v=force/100,hard=m.resist,s=Math.sqrt(v)
    // A heavy cut across a thin door splits several planks sideways.
    const door=(this.data[k]===K.red||this.data[k]===K.paint)&&mode==='axe'&&force>=83
    const hammer=mode==='hammer',drill=mode==='drill'
    // The hammer crushes mortar over a broad, round footprint. A
    // square hit ejects the back of the brickwork more readily.
    const r=drill?min(2.33,(.74+.977*s)/Math.sqrt(hard)):hammer?min(6.31,(1.91+s*2.875)/Math.sqrt(hard)):door?6.38:mode==='fire'?1.68:mode==='impact'?min(5.4,1.2+s*1.38):
      min(4.8,(1.2+s*2.35)/Math.sqrt(hard))
    const bore=drill?min(7.14,(2.49+v*2.885)/hard):hammer?min(5.82,(1.37+v*2.67)/hard):door?2.51:mode==='fire'?1.68:min(7,(.46+v*3.62)/hard)
    const depth=door?.56:.52*bore,[dx,dy,dz]=hit.n
    const u=(hit.x-this.x)*10-depth*dx,b=(hit.y-this.y)*10-depth*dy,c=(hit.z-this.z)*10-depth*dz
    const reach=Math.ceil(max(r,bore*.69)+.4)
    const open=[k]
    for(let z=max(0,floor(c)-reach);z<min(this.d,floor(c)+reach+1);z++)
      for(let y=max(0,floor(b)-reach);y<min(this.h,floor(b)+reach+1);y++)
        for(let x=max(0,floor(u)-reach);x<min(this.w,floor(u)+reach+1);x++){
          const p=this.idx(x,y,z),id=this.data[p]
          if(!id||p===k)continue
          const material=media[id]
          if(mode==='fire'&&!material.fuel&&id!==K.snow)continue
          const a=x+.5-u,e=y+.5-b,f=z+.5-c
          const i=a*dx+e*dy+f*dz
          const tangent=max(0,a*a+e*e+f*f-i*i)
          const taper=mode==='axe'&&m.fuel?max(0,abs(a*dz-f*dx)*(door?.046:.155)):0
          const falloff=tangent/(r*r)+i*i/((bore*.604+.32)**2)+taper
          // The iron pulls come off with the planks. Cross-battens break
          // at their nails, even when the surface brush barely grazes them.
          const pulled=door&&(id===K.black||id===K.timber)&&tangent<r*r*.565&&abs(i)<1.66
          if(pulled||falloff<(.812+hash(p+this.revision*417)*.397)*min(1.19,hard/material.resist))open.push(p)
        }
    if(hammer&&force>=160&&m.kind==='brick'&&abs(dy)<1e-5&&max(abs(dx),abs(dz))>.9999&&this.size<this.ids.length){
      const crumbling=open.some(p=>this.steps.some(d=>!this.data[p+d]&&media[this.initial[p+d]]?.kind==='brick'))
      if(crumbling)this.shakeMortar(open,{...hit,n:[Math.round(dx),0,Math.round(dz)]},r)
    }
    return open
  }
  // A second blow that joins a broken course shakes brick fragments
  // off the two exposed edges. Work column by column across the face,
  // never through the neighbouring frame or into the opposite wall.
  shakeMortar(cuts,hit,r){
    const [i,j,l]=this.coords(hit.cell)
    const [nx,,nz]=hit.n
    const sideways=nx?this.sz:1,inside=-(nx||nz*this.sz)
    const span=nx?this.d:this.w,along=nx?l:i
    const thickness=nx?this.w:this.d,across=nx?i:l
    const width=min(5,floor(r*.91))
    const gone=new Set(cuts)
    const masonry=id=>id===K.brick||id===K.base
    for(let side=-width;side<=width;side++){
      if(along+side<0||along+side>=span)continue
      let center=-1,best=Infinity
      const rows=[]
      for(let row=max(0,j-15);row<=min(this.h-1,j+15);row++){
        const keys=[]
        let fractured=0
        for(let d=0;d<4;d++){
          const z=across-d*(nx||nz)
          if(z<0||z>=thickness)break
          const k=hit.cell+(row-j)*this.sx+side*sideways+d*inside
          const v=this.initial[k]
          if(!masonry(v)&&v!==K.snow)break
          if(gone.has(k)&&abs(row-j)<best){center=rows.length;best=abs(row-j)}
          if(!this.data[k]||gone.has(k))fractured++
          else keys.push(k)
        }
        rows.push({keys,fractured})
      }
      if(center<0)continue
      // Extend the fracture through one loose course at a time. An
      // intact course isolates a second, unrelated opening above it.
      cuts.push(...rows[center].keys)
      for(const step of [-1,1])for(let i=center+step;rows[i];i+=step){
        const q=rows[i]
        if(q.fractured||abs(side)<width)cuts.push(...q.keys)
        if(!q.fractured)break
      }
    }
  }
  // Batch multiple simultaneous contacts (a plough blade, or a line of
  // burning rafters) into one connectivity pass, avoiding order effects.
  remove(indices){
    const cut=[],a=this.data
    for(const k of indices)if(a[k]){cut.push(k);a[k]=0}
    if(!cut.length)return
    const loose=this.recheck?this.recheck(cut):this.unsupported()
    for(const k of loose)a[k]=0
    this.size-=cut.length+loose.length
    this.revision++
    return {cut,loose}
  }
}

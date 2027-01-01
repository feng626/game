import {K,hash,media} from './grid.js'

// Clip only broken edges. All patches sharing a lattice corner read the
// same displacement, including patches on opposite sides of a thin plank.
// Fronts far from the break are still merged into cheap, flat rectangles.
export function fray(b,ids){
  const a=b.data,init=b.initial,sy=b.sx,sz=b.sz
  const offsets=[0,1,sy,1+sy,sz,1+sz,sz+sy,sz+sy+1]
  const corners=new Map(),single=new Set()
  function add(k){
    if(corners.has(k))return
    let loss=0,count=0,dx=0,dy=0,dz=0,mx=0,my=0,mz=0,wood=0,metal=0,powder=0
    for(let i=0;i<8;i++){
      const t=k-offsets[i],id=a[t]
      if(!init[t])continue
      const x=(i&1)?-1:1,y=(i&2)?-1:1,z=(i&4)?-1:1
      if(id){
        if(b.exposed&&!b.exposed[t])return // pin at the seam to uncut scenery
        dx+=x;dy+=y;dz+=z;count++
        if(media[id].fuel)wood++
        if(id===K.steel||id===K.sheet)metal++
        if(id===K.snow)powder++
      }else{mx+=x;my+=y;mz+=z;loss++}
    }
    if(!count||!loss||count===4&&loss===4&&Math.max(Math.abs(dx),Math.abs(dy),Math.abs(dz))===4)return
    const u=hash(k+47731)-.5,v=hash(k+61321)-.5,w=hash(k+367)-.5
    const timber=wood>=count*.5
    const soft=powder>=count*.5
    const gain=metal?.59:1
    const grain=timber?.124:soft?.065:.22
    // Round convex course corners and cut in towards sound material at
    // concave roots. Keep deviations below half a cell to avoid inversion.
    const bend=(timber?.162:soft?.239:.223)*Math.sign(loss-count)
    const dx0=(dx/count-mx/loss)*bend,dy0=(dy/count-my/loss)*bend,dz0=(dz/count-mz/loss)*bend
    const clamp=n=>Math.max(-.326,Math.min(.326,n*gain))
    corners.set(k,[clamp(dx0+u*grain),clamp(dy0+v*(timber?.604:grain)),clamp(dz0+w*grain),timber])
    for(let i=0;i<8;i++)if(a[k-offsets[i]])single.add(k-offsets[i])
  }
  for(let i=0;i<ids.length;i++){
    const k=ids[i]
    if(!a[k]||b.exposed&&!b.exposed[k])continue
    for(let d=0;d<3;d++){
      const step=b.strides[d],u=b.strides[(d+1)%3],v=b.strides[(d+2)%3]
      for(let s=-1;s<=1;s+=2){
        const at=k+s*step
        if(a[at]||!init[at]||init[at]===K.glass&&a[k]!==K.glass)continue
        const j=s>0?k+step:k
        add(j);add(j+u);add(j+v);add(j+u+v)
      }
    }
  }
  return {corners,single}
}

// Area-weighted facet normal. Interpolating extremely sharp chipped
// corners across a whole wall would disturb its untouched silhouette.
export function facet(p,n,at,sign,amount){
  const j=at*3
  const ax=p[j+6]-p[j],ay=p[j+7]-p[j+1],az=p[j+8]-p[j+2]
  const bx=p[j+9]-p[j+3],by=p[j+10]-p[j+4],bz=p[j+11]-p[j+5]
  const x=ay*bz-az*by,y=az*bx-ax*bz,z=ax*by-ay*bx
  const f=sign*amount/(Math.sqrt(x*x+y*y+z*z)||1),d=1-amount
  for(let k=j;k<j+12;k+=3){
    const u=d*n[k]+f*x,v=d*n[k+1]+f*y,w=d*n[k+2]+f*z
    const a=1/(Math.sqrt(u*u+v*v+w*w)||1)
    n[k]=u*a;n[k+1]=v*a;n[k+2]=w*a
  }
}

// Fracture profiles on the four edges of one surface patch. The key is
// based on the lower endpoint, so both patches touching it produce the
// same jagged seam even when their windings run in opposite directions.
export function shred(b,rim,xyz,u,v,p,sign,arrays,k,id){
  const {pos,normal,uvs,rgb,cells,index,wound}=arrays
  const G=b.idx(...xyz),U=b.strides[u],V=b.strides[v]
  const a=b.data,init=b.initial
  function edge(g,d){
    if(!rim.corners.has(g)||!rim.corners.has(g+b.strides[d]))return
    const x=(d+1)%3,y=(d+2)%3,A=b.strides[x],B=b.strides[y]
    let n=0,j=0,dx=0,dy=0,cutX=0,cutY=0,wood=false
    for(let i=0;i<4;i++){
      const t=g-((i&1)?A:0)-((i&2)?B:0),X=i&1?-1:1,Y=i&2?-1:1
      if(a[t]){
        dx+=X;dy+=Y;n++;wood||=media[a[t]].fuel
      }else if(init[t]){
        j++;cutX+=X;cutY+=Y
      }
    }
    if(!j||!n||n+j===4)return
    const X=(cutX/j-dx/n)*.5,Y=(cutY/j-dy/n)*.5
    const vertical=wood&&(x===1&&X||y===1&&Y)
    if(!vertical&&id!==K.paint&&id!==K.red)return
    const size=vertical?.033:wood?.015:.017
    const ps=[]
    for(let t=0;t<3;t++){
      const o=[0,0,0],f=size*(hash(g*121+d*17+t)*1.65-.642)
      o[x]=f*X;o[y]=f*Y
      ps.push(o)
    }
    return ps
  }
  const bottom=edge(G,u),top=edge(G+V,u),left=edge(G,v),right=edge(G+U,v)
  const w=bottom||top?4:1,h=left||right?4:1
  if(w*h===1)return
  const P=pos.splice(p*3),N=normal.splice(p*3),T=uvs.splice(p*2),C=rgb.splice(p*3),F=wound.splice(p)
  index.length-=6;cells.pop()
  // Bilinear interpolation keeps the rest of the patch continuous. Only
  // edge splinters protrude. The new triangles retain the original cell.
  for(let j=0;j<h;j++)for(let i=0;i<w;i++){
    const r=pos.length/3
    cells.push(k)
    if(sign>0)index.push(r,r+1,r+2,r,r+2,r+3)
    else index.push(r,r+2,r+1,r,r+3,r+2)
    for(let s=0;s<4;s++){
      const x=i+(s===1||s===2?1:0),y=j+(s>=2?1:0),f=x/w,e=y/h
      const splinter=y===0?bottom?.[x-1]:y===h?top?.[x-1]:x===0?left?.[y-1]:x===w?right?.[y-1]:null
      const mix=(a,q,l)=>(1-e)*((1-f)*a[q]+f*a[q+l])+e*((1-f)*a[q+3*l]+f*a[q+2*l])
      for(let t=0;t<3;t++){
        const mv=splinter?splinter[t]:0
        pos.push(mix(P,t,3)+mv)
        normal.push(mix(N,t,3))
        rgb.push(mix(C,t,3))
      }
      uvs.push(mix(T,0,2),mix(T,1,2))
      wound.push(mix(F,0,1))
    }
    facet(pos,normal,r,sign,id===16||id===17?.96:.59)
  }
}

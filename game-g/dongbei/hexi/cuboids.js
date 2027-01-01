// Physics and winter ground shading share the same surviving boxes.
export function envelope(b){
  if(b.hullRevision!==b.revision){
    b.hull=cuboids(b,b.ids,b.data,Infinity,true)
    b.hullRevision=b.revision
  }
  return b.hull
}

// Greedy, disjoint collision boxes for the actual remaining material.
// Never wrap the wall in a convex hull; that would fill a new doorway.
export function cuboids(b,list=b.ids,source=b.data,limit=Infinity,merge=false){
  const a=b.temporary
  const rows=[]
  for(let i=0;i<list.length;i++){
    const k=list[i]
    a[k]=merge&&source[k]?1:source[k]
  }
  const sx=b.sx,sz=b.sz
  for(let u=0;u<list.length;u++){
    const k=list[u],v=a[k]
    if(!v)continue
    let w=1,h=1,d=1
    while(a[k+w]===v&&w<limit)w++
    expandY:while(h<limit){
      for(let x=0;x<w;x++)if(a[k+h*sx+x]!==v)break expandY
      h++
    }
    expandZ:while(d<limit){
      for(let y=0;y<h;y++)for(let x=0;x<w;x++)if(a[k+d*sz+y*sx+x]!==v)break expandZ
      d++
    }
    for(let z=0;z<d;z++)for(let y=0;y<h;y++){
      const start=k+y*sx+z*sz
      a.fill(0,start,start+w)
    }
    const [i,j,l]=b.coords(k)
    rows.push({id:v,i,j,l,w,h,d,count:w*h*d})
  }
  return rows
}

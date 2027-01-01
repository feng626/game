// The detail contours stay in the ray picker. For the rigid-body solver
// merge adjacent coplanar contact faces within one 16^3 patch. Only the
// outer skin is needed, with no triangles inside or across a fresh hole.
export function crust(b,keys){
  const {temporary:mask,data,strides}=b
  const points=[],indices=[],todo=[],corners=new Map()
  function index(k){
    let id=corners.get(k)
    if(id!==undefined)return id
    id=points.length/3
    const [x,y,z]=b.coords(k)
    points.push(x*.1,y*.1,z*.1)
    corners.set(k,id)
    return id
  }
  for(let d=0;d<3;d++){
    const a=strides[d],u=strides[(d+1)%3],v=strides[(d+2)%3]
    for(let sign=-1;sign<=1;sign+=2){
      todo.length=0
      for(let i=0;i<keys.length;i++){
        const k=keys[i]
        if(data[k]&&!data[k+sign*a]){todo.push(k);mask[k]=1}
      }
      for(let i=0;i<todo.length;i++){
        const k=todo[i]
        if(!mask[k])continue
        let w=1,h=1
        while(mask[k+w*u])w++
        next:while(true){
          for(let j=0;j<w;j++)if(!mask[k+j*u+h*v])break next
          h++
        }
        for(let j=0;j<w;j++)for(let l=0;l<h;l++)mask[k+j*u+l*v]=0
        const p=k+(sign>0?a:0)
        const A=index(p),B=index(p+w*u),C=index(p+w*u+h*v),D=index(p+h*v)
        if(sign>0)indices.push(A,B,C,A,C,D)
        else indices.push(A,C,B,A,D,C)
      }
    }
  }
  return {points:Float32Array.from(points),indices:Uint32Array.from(indices)}
}

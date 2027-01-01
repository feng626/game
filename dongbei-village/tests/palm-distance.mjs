export function installPalmProbe(){
  const v=()=>game.cam.position.clone().setScalar(0)
  const a=v(),b=v(),c=v(),cross=v(),delta=v()
  // An independent point-to-triangle projection using the visible
  // glove and cut surface. Do not read the solver's stored grip.
  window.palmDistance=(point,nodes)=>{
    let gap=Infinity
    for(const node of nodes){
      if(!node.co)continue
      const eye=node.mesh.worldToLocal(point.clone())
      const pos=node.geo.attributes.position
      for(let i=0;i<pos.count;i+=3){
        a.fromBufferAttribute(pos,i)
        b.fromBufferAttribute(pos,i+1).sub(a)
        c.fromBufferAttribute(pos,i+2).sub(a)
        cross.crossVectors(b,c)
        const d=cross.lengthSq()
        if(d<1e-16)continue
        delta.copy(eye).sub(a)
        const height=Math.abs(delta.dot(cross))/Math.sqrt(d)
        if(height>=gap)continue
        const u=a.crossVectors(delta,c).dot(cross)/d
        const w=a.crossVectors(b,delta).dot(cross)/d
        if(u>=-1e-4&&w>=-1e-4&&u+w<=1.0001)gap=height
      }
    }
    return gap
  }
}

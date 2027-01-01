import * as T from 'three'
import {clamp} from '../snow/ice.js'

// A sewn finger follows the centre line through the knuckles. Carry the
// facing direction around the bend so the seam stays on the back of the
// finger, even on a thumb that curls between two planes.
export function sewnFinger(k,points,width,out,material,side=1,flat=.9){
  const curve=new T.CatmullRomCurve3(points.map(p=>new T.Vector3(...p)))
  const count=24,n=14
  const geo=new T.PlaneGeometry(1,1,n,count)
  const {position,uv,normal}=geo.attributes
  const up=new T.Vector3(...out),t=curve.getTangentAt(0)
  up.addScaledVector(t,-t.dot(up)).normalize()
  const across=new T.Vector3(),normalFix=new T.Vector3(),p=new T.Vector3()
  const dir=new T.Vector3(),q=new T.Quaternion(),seam=[],thread=[]
  const bell=(u,m,r)=>Math.exp(-(((u-m)/r)**2))
  for(let i=0;i<=count;i++){
    const f=i/count,next=curve.getTangentAt(f)
    up.applyQuaternion(q.setFromUnitVectors(t,next));t.copy(next)
    across.crossVectors(up,t)
    curve.getPointAt(f,p)
    const tip=clamp((f-.86)/.14)
    const taper=Math.sqrt(1-tip*tip)*Math.sqrt(1-clamp(1-f/.132)**2)
    const raised=.079*bell(f,.365,.078)+.073*bell(f,.66,.067)
    const fold=.046*bell(f,.464,.026)+.041*bell(f,.766,.022)
    const r=width*taper*(1.069-.157*f+raised-fold)
    for(let j=0;j<=n;j++){
      const a=(j/n-.5)*Math.PI*2,b=Math.cos(a),c=Math.sin(a)
      const s=b*r*(1+fold*b+.031*Math.cos(a*4+f*5.7))
      const h=c*r*flat*(1+.047*Math.abs(b))
      const l=i*(n+1)+j
      dir.copy(p).addScaledVector(up,s).addScaledVector(across,h)
      position.setXYZ(l,dir.x,dir.y,dir.z)
      uv.setXY(l,f*.81,j/n*.47)
      if(j===n/2-side&&i>=5&&i<=21){
        seam.push(dir.clone().addScaledVector(up,.00023).toArray())
        thread.push(dir.clone().addScaledVector(up,.000779).addScaledVector(across,.00116*side).toArray())
      }
    }
  }
  geo.computeVertexNormals()
  for(let i=0;i<=count;i++){
    const f=i*(n+1)
    if(!i||i===count){
      curve.getTangentAt(i/count,normalFix).multiplyScalar(i?1:-1)
      for(let j=0;j<=n;j++)normal.setXYZ(f+j,normalFix.x,normalFix.y,normalFix.z)
      continue
    }
    normalFix.fromBufferAttribute(normal,f).add(dir.fromBufferAttribute(normal,f+n)).normalize()
    normal.setXYZ(f,normalFix.x,normalFix.y,normalFix.z)
    normal.setXYZ(f+n,normalFix.x,normalFix.y,normalFix.z)
  }
  k.add(geo,material,0,0,0)
  k.pipe(seam,.00084,0x38271f,15)
  for(let i=1;i<thread.length-1;i+=2)k.beam(thread[i-1],thread[i],.00042,0xa8916c,5)
}

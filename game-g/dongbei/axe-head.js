import * as T from 'three'
import {clamp} from '../snow/ice.js'

export function axeHead(){
  const shape=new T.Shape()
  shape.moveTo(.078,.041);shape.lineTo(-.059,.039)
  shape.quadraticCurveTo(-.117,.06,-.148,.072)
  shape.quadraticCurveTo(-.173,-.006,-.148,-.105)
  shape.quadraticCurveTo(-.104,-.037,-.048,-.043)
  shape.lineTo(.078,-.043);shape.closePath()
  const blade=new T.ExtrudeGeometry(shape,{depth:.046,bevelThickness:.0044,bevelSize:.0044,bevelSegments:3,curveSegments:14})
  const v=blade.attributes.position
  for(let i=0;i<v.count;i++)v.setZ(i,(v.getZ(i)-.023)*(.16+.88*clamp((v.getX(i)+.157)/.134)))
  blade.computeVertexNormals()
  return blade
}

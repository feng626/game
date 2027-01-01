import {Matrix4,PerspectiveCamera,Plane,Vector3,Vector4,WebGLRenderTarget} from 'three'

// The lake lies at world y=0. Its camera reflects both the view and the local
// up axis, so the virtual camera keeps a right-handed frame even while banking.
export function lakeReflection(water, scene) {
  const target=new WebGLRenderTarget(896,504,{samples:0})
  const mirror=new PerspectiveCamera(), clip=new Plane(), normal=new Vector3(0,1,0)
  const vp=new Matrix4(), plane=new Vector4(), corner=new Vector4()
  const mat=water.material
  mat.uniforms.lakeVP.value=vp
  mat.uniforms.lakeColor.value=target.texture
  let framePeriod=1/32
  let previous=-Infinity, rendering=false
  const lastPosition=new Vector3(), lastOrientation=mirror.quaternion.clone()
  water.onBeforeRender=(renderer,world,camera)=>{
    if(rendering || camera===mirror || world!==scene) return
    const t=mat.uniforms.t.value
    // Reuse the texture on intervening frames, reprojecting each surface
    // point in the shader. A sharp turn forces an immediate refresh.
    if(t>=previous && t-previous<framePeriod &&
        lastPosition.distanceToSquared(camera.position)<25 &&
        Math.abs(lastOrientation.dot(camera.quaternion))>.99965) return
    const m=mirror.matrix.copy(camera.matrixWorld), a=m.elements
    if(a[13]<=.01){mat.uniforms.mirrorValid.value=0; previous=-Infinity; return}
    for(const i of [1,4,6,9,13])a[i]=-a[i]
    m.decompose(mirror.position,mirror.quaternion,mirror.scale)
    mirror.updateMatrixWorld(true)
    mirror.near=camera.near;mirror.far=camera.far
    const p=mirror.projectionMatrix.copy(camera.projectionMatrix)
    // Overscan the reflection so the thin band of rippled water at each
    // screen edge can sample beyond the main view without fading to blue.
    p.elements[0]*=.88;p.elements[5]*=.88
    mirror.projectionMatrixInverse.copy(p).invert()
    // Replace the near clip plane with the reflected waterline. This removes
    // submerged ground before it can hide the shore from the mirror camera.
    clip.set(normal,0).applyMatrix4(mirror.matrixWorldInverse)
    plane.set(...clip.normal.toArray(),clip.constant)
    corner.set(Math.sign(plane.x),Math.sign(plane.y),1,1).applyMatrix4(mirror.projectionMatrixInverse)
    const side=plane.dot(corner)
    if(side<.0001){mat.uniforms.mirrorValid.value=0;previous=-Infinity;return}
    plane.multiplyScalar(2/side)
    const e=p.elements
    e[2]=plane.x; e[6]=plane.y; e[10]=plane.z+1; e[14]=plane.w
    mirror.projectionMatrixInverse.copy(p).invert()
    vp.multiplyMatrices(p,mirror.matrixWorldInverse)

    const current=renderer.getRenderTarget(), auto=renderer.shadowMap.autoUpdate, xr=renderer.xr.enabled
    rendering=true
    water.visible=false
    try{
      renderer.xr.enabled=false
      renderer.shadowMap.autoUpdate=false
      renderer.setRenderTarget(target)
      renderer.state.buffers.depth.setMask(true)
      if(!renderer.autoClear)renderer.clear()
      renderer.render(scene,mirror)
      previous=t
      lastPosition.copy(camera.position);lastOrientation.copy(camera.quaternion)
      mat.uniforms.mirrorValid.value=1
    }finally{
      renderer.setRenderTarget(current)
      renderer.xr.enabled=xr;renderer.shadowMap.autoUpdate=auto
      water.visible=true;rendering=false
    }
  }
  mat.addEventListener('dispose',()=>target.dispose())
  return (quality=1)=>{
    const width=[496,884,1312][quality]
    target.setSize(width,Math.round(width*.5625))
    previous=-Infinity;framePeriod=1/[18,32,60][quality]
  }
}

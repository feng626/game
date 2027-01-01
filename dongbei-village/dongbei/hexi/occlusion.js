import {envelope} from './cuboids.js'
import {CELL,TILE} from '../../snow/snowfield.js'

const {floor,ceil,max,min,abs,sqrt}=Math
const x0=-8,z0=-99,nx=110,nz=110
// Short-range ambient occlusion from the footprint of surviving walls
// and the soft shadow of the eaves. Only rebuild nearby terrain chunks
// when a ground sample actually changes. Never touch the snow save mask.
export function plotShade(game){
  const a=new Uint8Array(nx*nz),prior=a.slice()
  let rev=-1,due=0
  function rectangle(x,z,w,d,width,value){
    const i0=max(0,floor((x-w-width-x0)/CELL)),i1=min(nx-1,ceil((x+w+width-x0)/CELL))
    const j0=max(0,floor((z-d-width-z0)/CELL)),j1=min(nz-1,ceil((z+d+width-z0)/CELL))
    for(let j=j0;j<=j1;j++)for(let i=i0;i<=i1;i++){
      const k=i+j*nx
      if(a[k]>=value)continue
      const u=max(0,abs(x0+i*CELL-x)-w),v=max(0,abs(z0+j*CELL-z)-d)
      if(u*u+v*v>=width*width)continue
      const t=1-sqrt(u*u+v*v)/width
      a[k]=max(a[k],value*t*t*(3-2*t))
    }
  }
  function update(f){
    const site=game?.hexi?.site
    if(!site)return
    let version=0
    for(const b of site)version+=b.revision
    if(rev===version||game.time<due&&game.driving)return
    const had=rev>=0
    rev=version;due=game.time+.102
    prior.set(a);a.fill(0)
    for(const b of site)for(const {i,j,l,w,h,d} of envelope(b)){
      if(j>0&&w*d<5)continue
      const floorLevel=j<4
      const weight=floorLevel?Math.min(156,97+h*5):j<16?62:54
      const spread=floorLevel?min(1.08,.61+h*.015):j>16?1.37:.882
      rectangle(b.x+(i+w*.5)*.1,b.z+(l+d*.5)*.1,w*.05,d*.05,spread,weight)
    }
    if(!had)return
    const x=(x0-f.x0)/CELL,z=(z0-f.z0)/CELL
    for(let k=0;k<a.length;k++){
      if(a[k]===prior[k])continue
      const i=x+k%nx,j=z+floor(k/nx)
      for(let q=floor((j-1)/TILE);q<=floor((j+1)/TILE);q++)
        for(let p=floor((i-1)/TILE);p<=floor((i+1)/TILE);p++)f.dirty.add(p+q*f.cols)
    }
  }
  function at(x,z){
    const u=(x-x0)/CELL,v=(z-z0)/CELL
    if(u<0||v<0||u>=nx||v>=nz)return 0
    return a[(u|0)+(v|0)*nx]
  }
  return {at,update}
}

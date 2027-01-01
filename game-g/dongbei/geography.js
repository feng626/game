import {CatmullRomCurve3,Vector3} from 'three'
import {noise,clamp} from '../snow/ice.js'
import {CELL} from '../snow/snowfield.js'
import {lakeRadius,lake} from './fishing.js'
import {onPier,water,farmsteads} from './liaoning.js'

const smooth=x=>(x=clamp(x),x*x*(3-2*x))
// Widths are half-widths. A single centreline drives the field raster,
// physical wheel depressions, planting exclusions and the paper map.
// A graded switchback gives the watch post a climb without a sheer ramp.
export const ascent=[
  [-46.17,-144.15],[-41.72,-145.48],[-34.54,-145.93],[-30.31,-147.41],[-30.58,-150.18],
  [-35,-151.32],[-41.51,-152.17],[-45.24,-154.06],[-44.3,-156.87],[-39,-158.39],
  [-32,-159.14],[-29.31,-160.96],[-30.89,-163.44],[-36.08,-163.3]
]
export const appleLane=[[-52.31,-19.81],[-48.9,-20.12],[-46.65,-19.53],[-45.29,-17.22]]
export const lanes=[
  [1.79,[[-88,9],[-64,6],[-44,1],[-29,-3],[-26,2],[-13,2],[-4,4],[0,4]]],
  [1.57,[[-63,6],[-59,-5],[-53,-18],[-53,-26]]],
  [1.71,[[-53,-19],[-46,-21],[-30,-24],[-24,-32],[-13,-33],[1,-29],[5,-29]]],
  [1.13,[[-30,-24],[-28,-14],[-29,-3]]],
  [1.04,[[-21,-33],[-20,-22],[-25.9,-14],[-26.7,-6],[-26,2]]],
  [1.55,[[-63,-67],[-47,-72],[-36.8,-81],[-35,-103],[-42,-115],[-55,-116]]],
  [1.64,[[-35,-94],[-21,-94],[-13,-87],[-9,-76],[-5,-67]]],
  [1.23,[[-21,-94],[-13,-105],[-1,-117],[-2,-128]]],
  [1.41,[[-46.7,-140.2],...ascent]],[1.14,appleLane],
  [1.16,[[-48,-139],[-54,-153],[-67,-169],[-73,-199]]],
  [1.59,[[0,-128],[2,-121],[2,-110],[9,-109],[20,-107],[32,-99],[35,-95]]],
  [1.88,[[18.5,-132],[18.5,-126],[20,-123],[21.5,-112],[20,-107],[17,-91],[21,-79],[21,-65],[11,-55],[4,-53]]],
  [1.32,[[31,-131],[34,-122],[33.6,-113],[32,-99]]],
  [1.14,[[10,-69],[6,-66.5],[-1,-66.5],[-5,-67]]],
  [1.07,[[10,-69],[17,-70],[22,-73],[28,-74]]],
  [1.29,[[69,-166],[69,-170],[69,-176]]],
  [1.42,[[71,-108],[78,-109],[85,-113],[98,-112],[106,-108],[119,-122],[131,-138],[136,-165],[149,-200]]],
  [1.51,[[78,-89],[83,-87],[88,-87],[89,-98],[98,-112]]],
  [1.62,[[85,-72],[91,-71],[96,-68],[100.24,-68]]],
  [1.52,[[107,-22],[112,-22],[114,-22]]],
  [1.14,[[134,-22],[140,-22],[144,-22]]],
  [1.59,[[87,-1],[92,7],[98,20],[110,26],[134,31],[168,36]]],
  [1.63,[[89,0],[75,0],[60,-4],[50,-4],[45,-6],[40,-6],[37,1],[32,3],[26,3],[23,-4],[23,-17],[22,-31],[8,-33],[5,-33]]],
  [1.16,[[45,-6],[45,-18],[45,-28],[51,-34],[48,-45],[45.36,-51],[46,-56],[42,-60],[41,-64]]],
  [1.63,[[87,-54],[86,-37],[84,-31],[77,-29.6],[60,-34],[51,-34],[39,-32],[22,-31]]],
  [1.42,[[22,-17],[36,-17],[45,-18],[58,-15],[60,-4],[62,10],[71,18],[81,17]]],
  [1.46,[[40,-2],[44,1],[44,11],[42,20],[39,32],[42,42],[46,58]]],
  [1.42,[[14,35],[27,32],[39,32],[48,29],[58,26],[68,28],[85,35]]],
  [1.14,[[68,28],[65,35],[66,40],[63,45],[61,49],[56,49.8],[50,52],[46,58]]],
  [1.46,[[63,71],[62,64],[63,59],[64.2,53.6]]],
  [1.25,[[79,63],[77,72],[78,82],[78,96]]],
  [1.67,[[.1,24],[-11,24],[-25,29],[-44,27],[-58,16],[-64,6]]],
  [1.16,[[-25,29],[-19,47],[-30,62],[-32,74],[-22,95]]],
  [1.51,[[-11,12],[-6,11],[0,10],[4.7,10.19]]],
  [1.09,[[1,-21],[6,-21.6],[10,-21.6]]]
]
export const footways=[
  [.98,[[4.54,10.13],[9,10.16],[14.14,10.07],[14,5.18],[14,3.88]]],
  [1.01,[[10.37,14.3],[10.51,13.02],[11.16,6.12],[11.8,5.37],[14,5.17],[17.88,5.35],[19.63,6.85]]],
  [.99,[[13.48,10.09],[15.76,11.79],[18.27,11.27],[18.72,8.93],[20.21,8.51],[25.26,8.84]]]
]
export const creek=[
  [69,-178,1.48,2.97],[63,-173,1.6,1.69],[59.2,-169,1.7,1.28],[61.3,-164,1.77,1.16],
  [63.7,-158,1.65,1.14],[61.7,-148,2.3,1.11],[57,-137,2.26,1.075],[49,-129,2.68,1.045],
  [43,-125,1.81,1.039],[39,-116,2.33,1.032],[37,-102,2.63,1.026],[43,-94,2.68,lake.y],
  [47,-80,2.3,lake.y],[49,-67,2.8,lake.y],[57,-65,2.1,1.01],[65,-68,3.17,.962],
  [72,-65,2.41,.882],[78,-56,2.12,.773],[86,-51,2.91,.628],[94,-49,2.74,.53],
  [104,-54,3.11,.34],[117,-55,3.43,.138]
]
// Rotated, slightly tapering strips of former maize and beans, with
// unploughed headlands along the edge. Angles in radians.
export const farms=[
  [-43,14,12.3,7.42,.217],[-28,16,6.94,8.3,-.14],[-38,41,12,8.3,-.31],[-7,41,8.4,10.92,.18],
  [-40,-92,7.1,11.2,.15],[-25,-112,9.31,6.1,-.26],[6,-91,10.1,11.4,-.21],
  [31,-49,9.32,8.65,.26],[35,-39,7.6,4.74,.14],[53,-23,4.36,7.46,.154],
  [55,5,6.85,6.41,-.023],[54,35,6.62,4.15,-.138],[27,24,7.28,5.48,-.071],
  [116,47,16.36,9.6,.165],[129,-163,13.68,12.33,.22]
]
export const bridgeStops=[427.09,566.03]
export const deck=[2.548,3.688]
export const streams=[1.16,.604]
export function points(path,step){
  const curve=new CatmullRomCurve3(path.map(([x,z])=>new Vector3(x,0,z)))
  const n=Math.ceil(curve.getLength()/step)
  const result=[]
  for(let i=0;i<=n;i++){
    const t=i/n,p=curve.getPoint(t),j=t*(path.length-1),v=j%1
    const a=path[j|0],b=path[Math.min(path.length-1,(j|0)+1)]
    const dir=curve.getTangent(t)
    result.push({x:p.x,z:p.z,nx:dir.z,nz:-dir.x,r:a[2]===undefined?0:a[2]+(b[2]-a[2])*v,h:a[3]===undefined?0:a[3]+(b[3]-a[3])*v})
  }
  return result
}
function patch(f,x,z,w,d,visit){
  const i0=Math.max(0,Math.ceil((x-w-f.x0)/CELL)),i1=Math.min(f.nx-1,Math.floor((x+w-f.x0)/CELL))
  const j0=Math.max(0,Math.ceil((z-d-f.z0)/CELL)),j1=Math.min(f.nz-1,Math.floor((z+d-f.z0)/CELL))
  for(let j=j0;j<=j1;j++){
    const b=f.z0+j*CELL-z
    for(let i=i0;i<=i1;i++)visit(i+j*f.nx,f.x0+i*CELL-x,b)
  }
}
// Distance along a segment, not a trail of round brush stamps: furrow and
// tyre spacing must be continuous even when a path turns sharply.
function corridors(f,list,margin,doCell){
  const reach=new Float32Array(f.depth.length).fill(Infinity)
  for(const [radius,path] of list){
    const line=points(path,.445)
    for(let j=1;j<line.length;j++){
      const a=line[j-1],b=line[j],u=b.x-a.x,v=b.z-a.z,inv=1/(u*u+v*v)
      const r=radius||Math.max(a.r,b.r),extent=r+margin+.72
      patch(f,a.x,a.z,extent,extent,(k,dx,dz)=>{
        const t=clamp((dx*u+dz*v)*inv)
        const x=dx-u*t,z=dz-v*t
        const width=radius||a.r+(b.r-a.r)*t
        const q=x*x+z*z
        if(q>(width+margin)**2||q>=reach[k])return
        reach[k]=q
        doCell(k,Math.sqrt(q),width,a.h+(b.h-a.h)*t)
      })
    }
  }
}
function terrainBands(f,survey){
  const width=new Float32Array(f.depth.length)
  const at=new Float32Array(width.length)
  const level=new Float32Array(width.length)
  const keep=new Set()
  corridors(f,[[0,creek]],3.8,(k,q,r,h)=>{width[k]=r;at[k]=q;level[k]=h;keep.add(k)})
  for(const k of keep){
    const x=f.x0+(k%f.nx)*CELL,z=f.z0+((k/f.nx)|0)*CELL
    const road=Math.abs(f.side[k])
    if(road<3.6||x>111&&water(x,z))continue
    const q=at[k]-width[k]+.38*noise(x*.428,16,z*.35)+.12*noise(x*1.47,23,z*1.42)
    const w=smooth((road-3.6)/1.64),a=w*smooth((3.81-q)/3.68)
    const ice=w*smooth((.34-q)/.73)
    const y=level[k]
    const relief=survey?0:clamp((f.base[k]-y-.88)*.31)
    const bank=smooth((q+.32)/(1.88+1.48*relief))
    const lip=.47+.21*noise(x*.41,5,z*.39)
    const v=Math.max(y+lip,f.base[k]*.86+y*.14)
    const section=y+(v-y)*bank
    // The creek expands into a flat frozen basin. Fade the two banks out
    // before the basin or an underwater berm hides the eastern bobber.
    const edge=lakeRadius(x,z)
    f.base[k]+=a*smooth((edge-.9)/.146)*(section-f.base[k])
    if(edge<.922)continue
    const dust=clamp(.027+.077*noise(x*.42,1,z*.52),.006,.121)
    f.depth[k]+=(dust-f.depth[k])*ice
    f.depth[k]+=.128*bank*a
    f.stream[k]=Math.round(255*ice)
    if(ice>.79)f.bankLimit[k]=.164
  }
  for(let j=-100;j<=100;j++)for(let i=-100;i<=100;i++){
    const x=41+i*CELL,z=-78+j*CELL,r=lakeRadius(x,z)
    if(r>1.06)continue
    const k=f.index(x,z)
    f.stream[k]=Math.max(f.stream[k],Math.round(smooth((1.02-r)*16)*255))
  }
}
function soften(f,cells,steps){
  const b=f.base,n=f.nx
  for(let i=0;i<steps;i++){
    for(const t of cells){
      const k=t.k
      t.after=b[k]+t.rate*(b[k+1]+b[k-1]+b[k+n]+b[k-n]-4*b[k])
    }
    for(const t of cells)b[t.k]=t.after
  }
}
function gradeCauseways(f,survey){
  for(let n=0;n<bridgeStops.length;n++){
    const s=bridgeStops[n],p=f.road.at(s),banks=[]
    patch(f,p.x,p.z,15,15,(k)=>{
      const chain=Math.abs(f.arc[k]-s),side=Math.abs(f.side[k])
      if(chain>=11||side>=(survey?7.1:9.62))return
      const surface=smooth((11-chain)/6.2)*smooth((6.3-side)/2.29)
      f.base[k]+=(deck[n]-f.base[k])*surface
      if(side>3.67&&chain<6.28){
        const fade=survey?1:smooth((9.62-side)/3.48)
        const rim=smooth((6.28-chain)/1.37)*smooth((side-3.67)/.43)*fade
        const bank=smooth((side-4.23)/1.38)*smooth((4.07-chain)/1.73)*fade
        const ice=streams[n]-f.base[k]
        f.base[k]+=ice*bank
        f.depth[k]+=(Math.min(f.depth[k],.152)-f.depth[k])*rim
        f.depth[k]+=(.029-f.depth[k])*bank
        f.stream[k]=Math.floor(f.stream[k]*(1-rim)+255*bank)
        f.bankLimit[k]=Math.min(f.bankLimit[k],.22+1.12*(1-rim))
      }
      // Use a short transition for the banks. The deck and the centre
      // of the frozen channel retain their surveyed heights.
      if(!survey&&side>4.1&&chain<8.7&&f.stream[k]<240)
        banks.push({k,rate:.213*smooth((side-4.1)/.65)*smooth((240-f.stream[k])/59),after:0})
    })
    soften(f,banks,9)
  }
}
function sideRoads(f){
  corridors(f,lanes,.93,(k,q,w)=>{
    f.branch[k]=Math.round(255*smooth((w+.48-q)*1.48))
    f.rut[k]=Math.round(255*smooth(1-Math.abs(q-w*.487)*3.44))
  })
  for(let k=0;k<f.branch.length;k++){
    if(!f.branch[k])continue
    const x=f.x0+(k%f.nx)*CELL,z=f.z0+((k/f.nx)|0)*CELL
    const a=smooth((Math.abs(f.side[k])-3.35)*1.316)
    const w=f.branch[k]/255*a*(1-f.stream[k]/255)
    if(w<.001||onPier(x,z)||water(x,z)){f.branch[k]=f.rut[k]=0;continue}
    const track=f.rut[k]/255
    const h=Math.max(.039,.273+noise(x*.46,4,z*.37)*.082+.05*noise(x*1.87,7,z*1.84)-track*.116)
    f.depth[k]+=w*(Math.min(f.depth[k],h)-f.depth[k])
    f.base[k]-=.033*track*w
    f.rut[k]*=w;f.branch[k]=Math.round(w*255)
  }
  corridors(f,footways,.36,(k,q,w)=>{f.pavers[k]=Math.round(255*smooth((w+.168-q)*3.23))})
}
function gradePath(f,path,start,end,radius,survey){
  let total=0
  const route=path.map(([x,z],i)=>{
    if(i)total+=Math.hypot(x-path[i-1][0],z-path[i-1][1])
    return [x,z,radius,total]
  })
  const mask=new Map()
  corridors(f,[[0,route]],1.88,(k,q,r,s)=>{
    const blend=smooth((r+1.887-q)/2.13)*smooth((Math.abs(f.side[k])-3.35)/1.37)
    mask.set(k,[blend,start+(end-start)*(s/total),q])
  })
  const talus=[]
  for(const [k,[a,y,q]] of mask){
    f.base[k]+=a*(y-f.base[k])
    f.depth[k]+=a*(Math.min(f.depth[k],.37)-f.depth[k])
    if(!survey&&q>.59&&a>.002)talus.push({k,rate:.214*smooth((q-.59)/.826),after:0})
  }
  // At a hairpin, the closest piece of road changes midway between the
  // upper and lower paths. Relax this strip while holding the tread fixed.
  soften(f,talus,16)
}
function farmland(f){
  for(const [x,z,w,d,r] of farms){
    const a=Math.cos(r),b=Math.sin(r)
    patch(f,x,z,w+d+1,w+d+1,(k,dx,dz)=>{
      if(Math.abs(f.side[k])<4.56||f.branch[k]||f.stream[k]||f.pavers[k])return
      const u=dx*a+dz*b,v=dz*a-dx*b
      const border=Math.min(w-Math.abs(u)+v*.1,d-Math.abs(v)+u*.055)
      if(border<-.83)return
      const X=x+dx,Z=z+dz
      if(farmsteads.some(([cx,cz,rot])=>Math.abs(X-cx)<(rot?4.3:6.3)&&Math.abs(Z-cz)<(rot?6.3:4.3)))return
      const mask=smooth(border+.76),head=1-smooth(Math.abs(border+.18)*1.7)
      const furrow=.5+.5*Math.cos((u+v*.021)*6.28/.942)
      f.furrow[k]=Math.round(mask*255)
      f.base[k]+=.147*head+mask*(.084*furrow-.035)
      f.depth[k]=Math.max(.018,f.depth[k]+.122*head-mask*(.058+.042*furrow))
    })
  }
}
export function shapeLand(f,survey=false){
  for(const key of ['stream','branch','rut','furrow','pavers'])f[key]=new Uint8Array(f.depth.length)
  terrainBands(f,survey)
  gradeCauseways(f,survey)
  sideRoads(f)
  farmland(f)
  gradePath(f,ascent,3.091,24.18,1.49,survey)
  gradePath(f,appleLane,f.height(-52.31,-19.81,0),f.height(-45.29,-17.22,0),1.24,survey)
  f.initial.set(f.depth)
}
export function openLand(f,x,z){
  const k=f.index(x,z)
  return f.stream[k]>3||f.branch[k]>21||f.furrow[k]>33||f.pavers[k]>122
}

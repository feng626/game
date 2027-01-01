import * as T from 'three'
import {random} from '../../snow/ice.js'
import {cornFinish} from './produce.js'

const {PI,cos,sin}=Math

// Attach to the existing fascia. Loose loads are independent of the
// structural sampling order, including when loading an old damaged house.
export function hungHarvest(scene,c){
  const home=c.zones.find(z=>z.own)
  const {m}=c,k=c.kit(scene,14,home.root.position.y,0)
  k.site(home)
  const rand=random(8713)
  function hang(name,x,y,z,density){
    const hook={x:14+x,y:home.root.position.y+3.625,z:3.668}
    const tag={mode:'free',name,material:'cloth',hook,density}
    k.mark(tag,'tie','cloth')
    k.beam([x,3.612,3.68],[x,y,z],.0081,m.cord,7)
    k.mark(tag,'trim','cloth')
    for(let j=-1;j<=1;j++)k.cyl(x,y+j*.009,z,.021,.009,0x96662b,0,.1,.038*j,11)
    return tag
  }
  let nextEar=0
  function ear(x,h,z,a){
    const length=.263+.078*rand(),r=.04+.01*rand()
    const top=h+length
    const tag=hang('檐下的苞米',x,top+.128,z,242)
    tag.harvest=1<<nextEar++
    tag.material='fruit'
    const place=(u,y,d)=>[x+cos(a)*u-(y-top)*sin(a),top+u*sin(a)+(y-top)*cos(a),z+d]
    const cob=new T.CylinderGeometry(r,r*.781,length,22,12)
    const p=cob.attributes.position
    for(let j=0;j<p.count;j++){
      const t=p.getY(j)/length+.5
      const size=.693+.313*(1-(1-t)**7)-.064*t**9+.022*Math.sin(t*8)
      p.setX(j,p.getX(j)*size);p.setZ(j,p.getZ(j)*size)
    }
    cob.computeVertexNormals()
    k.mark(tag,'ear')
    k.add(cob,cornFinish(c),...place(0,h+length*.5,0),0,0,a)
    k.mark(tag,'trim')
    k.ball(...place(0,h+.012,0),r*.554,.03,r*.556,0xc58739,10,a)
    k.beam([x,top+.126,z],[x,top-.016,z],.012,0xccad71,7,.028)
    for(let n=0;n<7;n++){
      // Torn papery husks curl away from the cob and back to the knot.
      const theta=n*2.4,a1=cos(theta),a2=sin(theta),fan=.048+rand()*.019
      const high=top+.052+rand()*.104,side=(rand()-.5)*.058
      const shell=new T.PlaneGeometry(1,1,2,6),p=shell.attributes.position
      for(let i=0;i<p.count;i++){
        const v=p.getY(i)+.5,u=p.getX(i)*(.042-.022*v)
        const len=.009+fan*(1-v)**.443+.008*sin(v*PI*2+n)+.196*Math.abs(u)
        const dx=a1*len+a2*u+v*.026*sin(n)
        const y=(1-v)*(top-.012+side)+high*v
        p.setXYZ(i,...place(dx,y,a2*len-a1*u))
      }
      shell.computeVertexNormals()
      k.add(shell,n%3===1?0xb68640:n%3?0xd2ac6b:0xe5c685,0,0,0)
    }
  }
  function garland(x,h,z){
    const tag=hang('迎春挂鞭',x,h+.648,z,113)
    tag.garland=true
    k.mark(tag,'trim','cloth',0)
    k.sign('春',x,h+.505,z+.056,.174,.174,'#ffe091','#b11308',true,0,PI/4)
    for(let j=0;j<12;j++){
      const side=j%2?1:-1,y=h+.343-j*.059,roll=side*(.566+rand()*.273)
      const twist=(rand()-.5)*.794
      const X=x+side*(.058+rand()*.012),Z=z+.041*sin(2.66*j)
      const axis=new T.Vector3(0,1,0).applyEuler(new T.Euler(0,twist,roll,'YZX'))
      const at=distance=>[X+axis.x*distance,y+axis.y*distance,Z+axis.z*distance]
      k.mark(tag,'roll','cloth',j)
      k.cyl(...at(0),.027,.18,j%3?0xcd1809:0x9f0904,0,twist,roll,11)
      k.mark(tag,'trim','cloth',j)
      for(const s of [-1,1])k.cyl(...at(.073*s),.0278,.013,0xe8ac49,0,twist,roll,11)
      k.cyl(...at(-.09),.024,.002,0x9a6840,0,twist,roll,10)
      k.beam([x,y+.11,z],[x,y+.046,z],.009,m.cord,6)
      k.beam([x,y+.078,z],at(.067),.006,0x945832,5)
    }
    k.mark(tag,'trim','cloth',0)
    k.cyl(x,h+.514,z,.008,.271,m.cord,0,0,0,7)
  }
  for(const d of [-1,1]){
    const x=d*4.923
    for(let i=0;i<4;i++)ear(x+.139*(i-1.5),1.884+sin(i*1.498+d*.431)*.117,
      3.849+.053*(i%2)+.034*rand(),i*.126-.195+.081*(rand()-.5))
    garland(x-d*.684,2.193,3.879)
  }
  k.mark()
  k.finish()
}

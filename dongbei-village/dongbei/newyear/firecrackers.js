import * as T from 'three'
import {clamp,random} from '../../snow/ice.js'
import {gold,red} from './props.js'
import {kitchenSteam} from './steam.js'

const {sin,cos,PI,exp,abs,floor}=Math
// Keep the pieces in height order. Changing the instance count exposes the
// burnt end of the fuse without rebuilding meshes during the close-up.
export function firecrackers({g,c,scene,cfg,camera}){
  const x=15.858,z=12.744,base=g.snow.height(x,z)-.045
  const k=c.kit(scene,x,base,z)
  k.cyl(.531,1.16,-.04,.035,2.552,c.m.bark)
  k.beam([.564,2.37,-.046],[-.113,2.368,.006],.025,c.m.timber)
  k.cyl(.014,2.266,0,.006,.2,c.m.cord)
  k.sign('春',.016,2.169,.031,.204,.204,'#fbd68d','#bd0f06',true,0,PI*.25)
  const total=38,o=new T.Object3D()
  const shells=new T.InstancedMesh(new T.CylinderGeometry(.025,.025,.2,12),new T.MeshStandardMaterial({roughness:.58}),total*2)
  for(let j=0;j<total;j++){
    const d=j%2?1:-1
    o.position.set(d*.066,2.045-.047*j,.012+.01*sin(j))
    o.scale.set(1,1,1);o.rotation.set(.14*cos(j),.16*sin(j),d*.838);o.updateMatrix()
    shells.setMatrixAt(j*2,o.matrix);shells.setColorAt(j*2,new T.Color(d>0?0xe73416:red))
    o.scale.set(1.049,.14,1.049);o.translateY(-.063);o.updateMatrix()
    shells.setMatrixAt(j*2+1,o.matrix);shells.setColorAt(j*2+1,new T.Color(gold))
  }
  const cord=new T.Mesh(new T.CylinderGeometry(.007,.007,1,6),new T.MeshStandardMaterial({color:0xa36d43}))
  k.root.add(shells,cord)
  const root=k.finish(),smoke=kitchenSteam(root)
  root.visible=false
  // A short spray of incandescent paper from each pop. The same small
  // dynamic buffer is reused, even at the most rapid part of the burst.
  const rand=random(198802)
  const marks=Array.from({length:total},(_,i)=>.72+3.32*(i/(total-1))**1.118+.069*rand())
  const sparks=new T.InstancedMesh(new T.IcosahedronGeometry(1,0),new T.MeshBasicMaterial({toneMapped:false}),200)
  sparks.instanceMatrix.setUsage(T.DynamicDrawUsage);sparks.frustumCulled=false
  const chips=Array.from({length:total*18},(_,i)=>{
    const az=2*PI*rand(),v=1.3+rand()*4.435
    return {j:floor(i/18),vx:cos(az)*v,vz:sin(az)*v,vy:rand()*6.2-1.55,size:.007+rand()*.013,ttl:.105+rand()*.448}
  })
  for(let i=0;i<200;i++)sparks.setColorAt(i,new T.Color(i%4?0xffc975:0xff5624))
  const ember=new T.Mesh(new T.SphereGeometry(.023,10,6),new T.MeshBasicMaterial({color:0xfff6d6}))
  root.add(sparks,ember)
  function update(t,cam,light,paper){
    root.visible=true
    const portrait=cam.aspect<.94
    let count=0
    while(count<total&&marks[count]<=t)count++
    shells.count=(total-count)*2
    const height=.256+count*.047-.166*(1-clamp(t/.76))
    cord.scale.y=Math.max(.001,2.173-height)
    cord.position.y=(2.173+height)*.5
    ember.position.set(0,height,.02)
    ember.visible=count<total
    const since=count?t-marks[count-1]:t+1
    let n=0
    for(let i=Math.max(0,count-11)*18;i<count*18;i++){
      const e=chips[i],b=t-marks[e.j]
      if(b>=e.ttl)continue
      const u=(1-exp(-2.1*b))/2.1
      o.position.set(u*e.vx,.303+e.j*.047+u*e.vy-4.903*b*b,u*e.vz)
      if(o.position.y<0)continue
      const v=e.size*(1-b/e.ttl)
      o.scale.set(v*.7,v*2.4,v*.7);o.rotation.set(b*5,e.j,Math.atan2(-e.vx,e.vy-9.81*b))
      o.updateMatrix();sparks.setMatrixAt(n++,o.matrix)
    }
    sparks.count=n;sparks.instanceMatrix.needsUpdate=true
    const intensity=cfg.motion?Math.max(0,1-15*since):0
    light.position.set(x-.016,base+height,z+.144)
    light.intensity=t<4.36?.61+intensity*8.4:0
    const wind=clamp((t-.67)/2)
    smoke.tick(-.275*wind,Math.max(.101,height-.63*wind),-.057,t,t<.45?0:.427+wind*.924)
    if(t>.68)paper.update(t-.68,x,base,z,false)
    const v=cfg.motion?clamp((t-.58)/3.8):.55
    const q=v*v*(3-2*v)
    // Include the full string in portrait mode and enough of the doorway
    // to orient the player. The camera backs away as the flame climbs.
    camera(cam,[x-.52-q*.79,base+1.06+q*.747,z+2.283+q*1.277],
      [x-.055-q*1.614,base+1.166+q*.878,z-q*2.024],portrait?54:58-q*12)
  }
  return {update,hide(){root.visible=false}}
}

import * as T from 'three'
import {curio,finishes} from './relics.js'
import {keepsakes,inFront,shelf,slot,owned,findCount} from './keepsakes.js'
import {clamp} from '../snow/ice.js'
const ease=n=>{n=clamp(n);return n*n*(3-2*n)}
const V=(...p)=>new T.Vector3(...p)
export function showcase(scene,c,tex,g){
  const m=finishes(c,tex),k=c.kit(scene,shelf.x,0,shelf.z,Math.PI*.5)
  c.recordParts(true)
  const bound=g.box(shelf.x,shelf.z,.562,2.784,1,10,'display')
  const site=k.site('旧物柜',{extra:true,display:true,boxes:[bound],floor:.342})
  g.displayCase=site
  const w=2.78
  k.box(0,.773,0,w,.846,.546,m.timber,0,0,0,.021)
  k.box(0,1.928,-.228,w,1.594,.049,m.teal)
  for(const side of [-1,1])k.box(side*1.366,1.925,0,.066,1.623,.531,m.oak)
  for(const h of [1.275,1.925,2.578])k.box(0,h,0,w+.068,.107,.58,m.oak,0,0,0,.012)
  for(let j=0;j<5;j++){
    const x=(j-2)*.534
    k.box(x,.799,.281,.503,.756,.028,m.oak,0,0,0,.012)
    k.cyl(x,.928,.312,.039,.061,m.brass,Math.PI*.5,0,0,14)
    for(const h of [1.275,1.925])k.box(x,h,.296,.229,.051,.011,0x35281c)
    if(j<4)k.box(x+.267,1.942,0,.04,1.266,.517,m.timber)
  }
  k.box(0,2.724,-.056,1.412,.242,.066,m.timber)
  k.sign('老 牛 圈　·　冬 日 旧 物',0,2.73,-.016,1.372,.204,'#e4bd77','#472719',true)
  const root=k.finish()
  c.recordParts(false)
  const lamps=[0,1].map(row=>{
    const s=c.kit(root)
    s.box(0,2.51-row*.65,.174,2.64,.026,.025,m.lamp)
    const o=s.finish(false)
    return o
  })
  const all=keepsakes.map(({id,name})=>{
    const item=curio(scene,c,m,id)
    const [x,y,z]=slot(id)
    const tag=c.kit(root,-(z-shelf.z),y-.053,.306)
    tag.sign(name,0,0,0,.216,.061,'#48251a','#efc58b',true)
    item.tag=tag.finish(false)
    item.point=V(x,y,z)
    item.cell=g.finds.spots[id].k
    item.home=Math.PI*.5+.167
    return item
  })
  const quat=new T.Quaternion(),pos=V(),angle=new T.Euler(),shift=V(),up=V()
  const cap=c.kit(root)
  cap.sign('十 景 长 相 忆',0,2.889,.008,.829,.119,'#ffc471','#8d291b',true)
  const full=cap.finish()
  function close(o,camera,t,held,wide,move,zoom){
    const d=held?.814:.983
    const height=Math.tan(camera.fov*Math.PI/360)*d,width=height*camera.aspect
    const size=held?Math.min(.883*height,1.235*width)*zoom:Math.min(.381*height,.546*width)
    const scale=size/Math.max(o.height,o.width)
    const y=held?.121:.013
    pos.set(held?0:width*(wide?-.61:-.563),y*height,-d).applyMatrix4(camera.matrixWorld)
    angle.set(held?g.finds.tilt:.21,held?g.finds.spin:-.437+Math.min(1,t/2.61)*1.266,0,'XYZ')
    quat.setFromEuler(angle).premultiply(camera.quaternion)
    shift.set(0,o.height*scale*.5,0).applyQuaternion(quat)
    pos.sub(shift)
    const node=o.base
    node.position.lerp(pos,move)
    node.quaternion.slerp(quat,move)
    node.scale.setScalar(node.scale.x*(1-move)+scale*move)
    if(!held)node.rotateY(Math.sin(Math.min(1,t/.647)*Math.PI)*.842)
  }
  function update(g,cam,motion){
    const room=g.inHouse||Math.hypot(g.viewer.x-shelf.x,g.viewer.z-shelf.z)<17
    const {held,last}=g.finds
    const n=findCount(g)
    root.visible=room
    full.visible=n===keepsakes.length&&!site.opened
    for(const o of lamps)o.visible=n>0&&!site.opened
    for(const [i,o] of all.entries()){
      const a=g.finds.spots[i],node=o.base
      const awake=owned(g,i),age=last?.id===i?g.time-last.at:90
      const stored=!!(site.gaps&(1<<i))
      o.tag.visible=awake&&!stored
      const atHand=i===held
      const found=awake&&age<3.741&&!g.driving&&!g.inHouse&&!g.fishing
      if(awake){
        node.visible=room&&!stored||found||atHand
        if(!node.visible)continue
        node.position.copy(o.point)
        node.rotation.set(0,o.home,0);node.scale.setScalar(.96)
      }else{
        const d=Math.hypot(g.viewer.x-a.x,g.viewer.z-a.z)
        node.visible=d<11&&g.snow.depth[o.cell]<.23&&!g.inHouse
        if(!node.visible)continue
      }
      if(found||!awake){
        const size=Math.min(.935,.16/o.height,.228/o.width)
        node.position.set(a.x,g.snow.base[o.cell]+.017,a.z)
        node.rotation.set(.016,-g.sweeps.jobs[a.job].yaw+.115,.053)
        node.scale.setScalar(size)
      }
      if(o.rotor)o.rotor.rotation.z=motion?g.time*1.21:0
      if(found){
        const show=motion?ease((age-.173)/.436):1
        node.position.y+=.338*ease(age/.201)
        close(o,cam,age,false,cam.aspect>1.16,show,1)
        if(age>3.35){
          node.scale.multiplyScalar(ease((3.741-age)/.391))
          node.position.addScaledVector(up.set(0,1,0).applyQuaternion(cam.quaternion),-.209*ease((age-3.35)/.39))
        }
      }else if(atHand)close(o,cam,0,true,true,motion?ease((g.time-g.finds.since)/.247):1,g.finds.zoom)
    }
  }
  return {update,clearHands:g=>inFront(g)&&g.action<=0}
}

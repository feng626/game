import {Group,Quaternion,Vector3} from 'three'
import {bits,finished} from './almanac.js'

// A gift tied to the rebuilt table's tools. All rewards come from existing
// flags. Reloading, sleeping, switching tracks or a retake can't award twice.
export function knotState(y){
  if(!y?.started)return 0
  return (finished(y,'join')?1:0)|(bits(y.deeds)>=3?2:0)|(y.deeds===1023?4:0)|(y.lamp?8:0)|(y.lamp===1023?16:0)
}
const down=new Vector3(0,-1,0)
export function pendulum(length){
  const tip=new Vector3(),anchor=new Vector3(),v=new Vector3()
  const delta=new Vector3(),pt=new Vector3(),before=new Vector3(),dir=new Vector3()
  let ready=false
  // Project a free-falling bob back onto a taut string. Interpolate the
  // suspension point over fixed-size substeps. A fast-travel cut or opening
  // a menu has no physical impulse, so reset the string at discontinuities.
  function move(to,dt,animate=true){
    if(!ready||!animate||dt<=0||dt>.105||anchor.distanceToSquared(to)>.276){
      ready=true
      anchor.copy(to);v.set(0,0,0)
      tip.copy(anchor).addScaledVector(down,length)
      return dir.copy(down)
    }
    const steps=Math.ceil(dt*162),h=dt/steps,drag=Math.exp(-4.7*h)
    delta.subVectors(to,anchor)
    for(let i=1;i<=steps;i++){
      pt.copy(anchor).addScaledVector(delta,i/steps)
      before.copy(tip)
      v.multiplyScalar(drag)
      v.y-=9.81*h
      tip.addScaledVector(v,h)
      dir.subVectors(tip,pt)
      if(dir.lengthSq()<1e-10)dir.copy(down)
      dir.normalize()
      tip.copy(pt).addScaledVector(dir,length)
      v.subVectors(tip,before).multiplyScalar(1/h).clampLength(0,6.2)
    }
    anchor.copy(to)
    return dir
  }
  return {move,reset(){ready=false}}
}
function weave(c,scene,tool){
  const red=0xde1a0e,shadow=0x8b1007,bright=0xfa3523,brass=c.m.gilt
  const eye=c.kit(tool,.267,.026,-.639)
  const ring=[]
  for(let i=0;i<=28;i++){
    const a=i*Math.PI/14
    ring.push([.0325*Math.cos(a),-.011*Math.sin(a),.034*Math.sin(a)])
  }
  eye.pipe(ring,.0027,red,28)
  eye.pipe([[-.03,0,.009],[-.05,-.001,.029],[-.046,-.007,.044],[-.026,-.009,.025]],.0021,shadow)
  eye.ball(-.046,-.007,.044,.006,.005,.006,brass,9)
  const tie=eye.finish(false)
  const root=new Group()
  root.name='赵叔的平安结'
  scene.add(root)
  const twine=c.kit(root)
  for(let d of [-1,1]){
    twine.pipe([[0,0,0],[.005*d,-.015,0],[.012*d,-.034,.002],[0,-.048,0]],.00168,red)
    twine.pipe([[.005*d,-.031,-.001],[.011*d,-.027,.001],[.018*d,-.038,.001],[.015*d,-.044,0],[.003*d,-.051,-.002],[0,-.064,0]],.00206,bright)
  }
  twine.box(0,-.041,0,.022,.022,.008,shadow,0,0,Math.PI/4,.002)
  twine.cyl(0,-.067,0,.006,.016,red)
  for(let i=0;i<13;i++){
    const a=i*2.39996
    twine.beam([.002*Math.cos(a),-.069,.003*Math.sin(a)],
      [.011*Math.cos(a),-.115+.004*Math.sin(i*61),.009*Math.sin(a)],.00154,[shadow,bright,red][i%3],5,.0025)
  }
  twine.finish(false)
  const coin=c.kit(root)
  coin.cyl(0,-.041,.004,.0128,.004,brass,Math.PI/2,0,0,18)
  coin.box(0,-.041,.0065,.007,.007,.001,shadow)
  coin.cyl(0,-.069,0,.0064,.004,brass)
  const copper=coin.finish(false)
  const tag=c.kit(root)
  tag.box(0,-.041,.007,.021,.021,.004,red,0,0,Math.PI*.25,.001)
  tag.sign('福',0,-.041,.0092,.02,.02,'#ffde6a',null)
  const seal=tag.finish(false)
  const tassel=c.kit(root)
  for(const d of [-1,1])tassel.beam([d*.004,-.069,.002],[d*.01,-.125,.004],.00155,brass,5,.001)
  const gold=tassel.finish(false)
  const crown=c.kit(root)
  for(let i=0;i<3;i++)crown.ball(0,-.009-i*.007,.001,.004,.004,.004,brass,9)
  const beads=crown.finish(false)
  return {tie,root,copper,seal,gold,beads}
}
export function axeKnot(scene,c,tool){
  const gravity=pendulum(.064),point=new Vector3(),origin=new Vector3()
  const inv=new Quaternion(),local=new Vector3()
  let model
  return (g,cam,dt,motion,held)=>{
    const state=held?knotState(g.year):0
    if(!state){
      if(model){model.root.visible=model.tie.visible=false;gravity.reset()}
      return
    }
    model??=weave(c,scene,tool)
    const {tie,root,copper,seal,gold,beads}=model
    root.visible=tie.visible=true
    copper.visible=!!(state&2)
    seal.visible=!!(state&4)
    gold.visible=!!(state&8)
    beads.visible=!!(state&16)
    point.set(.221,.019,-.595).applyMatrix4(tool.matrixWorld)
    root.position.copy(point)
    origin.copy(point).applyMatrix4(cam.matrixWorld)
    inv.copy(cam.quaternion).invert()
    local.copy(gravity.move(origin,dt,motion)).applyQuaternion(inv)
    root.quaternion.setFromUnitVectors(down,local)
  }
}

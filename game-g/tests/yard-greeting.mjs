import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
const dir='test-results/real-yard/gate'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const image=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:94})
  await p.evaluate(()=>{
    const {g,draw,frames}=ev,actor=g.residents.find(r=>r.role===3),rig=actor.performanceRig
    const {env,cam,r}=game
    window.greetTest=(n,portrait=false)=>{
      for(let i=0;i<n;i++){
        frames(2);draw(1/30,true)
      }
      const offset=actor.position.clone().set(0,-.334,.024)
      const target=offset.clone().set(6.6,actor.position.y+1.26,10.38)
      const arm=rig.arms[1].getWorldPosition(offset.clone())
      const hand=rig.forearms[1].localToWorld(offset.clone())
      const look=rig.head.getWorldPosition(offset.clone())
      const dot=hand.clone().sub(arm).normalize().dot(target.sub(arm).normalize())
      if(portrait){
        const c=cam.clone()
        c.position.set(g.x,g.eye-.083,g.z)
        look.y-=.241
        c.lookAt(look)
        c.fov=25;c.updateProjectionMatrix();c.updateMatrixWorld()
        document.getElementById('hud').style.visibility='hidden'
        r.clear();r.render(env.scene,c)
      }else document.getElementById('hud').style.visibility=''
      return {height:hand.y-arm.y,dot,voice:rig.voice,turn:actor.rotation.y,
        gaze:rig.head.rotation.y,guard:rig.torso.position.z,at:g.time-g.holiday.line?.start,
        stance:g.findAction()?.id,face:rig.head.rotation.x}
    }
    draw(.02,true)
  })
  const at=async(name,n,portrait=true)=>{
    const status=await p.evaluate(([n,portrait])=>greetTest(n,portrait),[n,portrait])
    console.log(name,JSON.stringify(status))
    await image(name)
    return status
  }
  await at('porch',37,false)
  await press('e')
  const first=await at('gate',16,false)
  const wave=await at('greet',9)
  assert.ok(Math.max(first.height,wave.height)>.128)
  await at('middle',31)
  const point=await at('door',40)
  assert.ok(point.dot>.77,'arm indicates the actual direction of the gate')
  const normal=await at('neutral',61)
  assert.ok(normal.height<-.104)
  await p.evaluate(()=>{
    const {g,events}=game
    g.fire('shock',{x:9.1,y:g.eye-.7,z:12.41,power:2,force:3})
    events()
  })
  const guard=await at('shock',6)
  assert.ok(guard.guard<-.04)
  const clear=await at('recover',94)
  assert.ok(Math.abs(clear.guard)<.02)
  await p.evaluate(()=>{
    const {g}=ev
    g.to({x:9.09,z:12.02,yaw:-1.11,pitch:-.134})
    greetTest(31)
  })
  await press('e')
  await at('story',31)
  assert.deepEqual(errors,[])
},'year')

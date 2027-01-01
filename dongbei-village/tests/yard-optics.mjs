// An untextured sloped snowfield is a stringent check for visible screen
// lines in the lower resolution target used for large collapses.
import {build} from 'esbuild'
import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
const src=await build({
  stdin:{contents:"export * as T from 'three'; export {optics} from './dongbei/optics.js'",resolveDir:process.cwd()},
  bundle:true,write:false,format:'iife',globalName:'studio'
})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check','--no-first-run']})
try{
  const p=await browser.newPage()
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,400))})
  await p.addScriptTag({content:src.outputFiles[0].text})
  const values=await p.evaluate(()=>{
    const {T,optics}=studio
    const r=new T.WebGLRenderer({antialias:true})
    const lens=optics(r,{sun:{shadow:{map:null}}})
    const scene=new T.Scene(),cam=new T.PerspectiveCamera(59,1,.054,1800)
    const ground=new T.Mesh(new T.PlaneGeometry(500,500),new T.MeshBasicMaterial({color:0x94b0cd}))
    ground.rotation.x=-Math.PI*.5
    scene.add(ground)
    const gl=r.getContext(),reports=[]
    for(const [w,h] of [[1280,766],[1440,900],[1800,1152],[873,586],[946,1301]]){
      r.setSize(w,h);cam.aspect=w/h;cam.updateProjectionMatrix()
      for(const side of [false,true]){
        cam.position.set(3,6,11);cam.lookAt(0,0,0);cam.rotateZ(side?Math.PI*.5:0)
        lens.render(scene,cam,true,true)
        const a=new Uint8Array(4*w*h)
        gl.readPixels(0,0,w,h,gl.RGBA,gl.UNSIGNED_BYTE,a)
        const pitch=side?4:4*w
        let jumps=0,worst=0,n=0
        for(let y=Math.ceil(.31*h);y<.69*h;y++)for(let x=Math.ceil(.355*w);x<.645*w;x++){
          const k=(y*w+x)*4+1
          const high=Math.abs(2*a[k]-a[k-pitch]-a[k+pitch])
          if(high>4)jumps++
          n++
          worst=Math.max(high,worst)
        }
        reports.push({w,h,side,jumps:+(jumps/n).toFixed(5),worst,error:gl.getError()})
      }
    }
    r.dispose()
    return reports
  })
  console.table(values)
  assert.deepEqual(errors,[])
  for(const r of values){
    assert.equal(r.error,0)
    assert.ok(r.jumps<.002,'depth discontinuities on a smooth slope '+r.w+' x '+r.h)
  }
}finally{await browser.close()}

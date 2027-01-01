import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {iceOutline} from '../dongbei/winter.js'
import {volumeOf,bisect} from '../dongbei/cleave.js'
import {iceMesh,fractureIce,iceDensity} from '../dongbei/ice-stock.js'
import {largeSlabs} from '../dongbei/bench-debris.js'

const V=(...args)=>new Vector3(...args)
const near=(a,b,tol=1e-8)=>assert.ok(Math.abs(a-b)<tol,a+' / '+b)
function piece(number){
  const rx=.295+.021*Math.sin(number*5.531),rz=.26,height=.466
  return {rx,rz,height,number,outline:iceOutline(rx,rz,number)}
}
function check(faces,other,hit){
  const face=faces.find(f=>f.other===other)
  assert.ok(face)
  near(face.n.dot(face.pts[0]),face.n.dot(hit))
  // The contact is on the common polygon, not merely the infinite plane.
  for(const [i,a] of face.pts.entries()){
    const b=face.pts[(i+1)%face.pts.length]
    assert.ok(V().subVectors(b,a).cross(V().subVectors(hit,a)).dot(face.n)>-1e-8)
  }
}
test('The crack crosses the blade at the centre, every bevel, either cap and all side faces',()=>{
  for(let n=0;n<16;n++){
    const p=piece(n),q=p.outline
    const hits=[[0,p.height,0],[0,0,0]]
    for(const [i,[x,z]] of q.entries()){
      const [u,v]=q[(i+1)%q.length]
      hits.push([x,p.height,z],[(x+u)/2,p.height*(.07+.12*i),(z+v)/2])
    }
    for(const [j,at] of hits.entries()){
      const [a,b,...rest]=fractureIce(p,at,Math.cos(j),Math.sin(j),true)
      assert.equal(rest.length,24)
      check(a.faces,b.id,V(...at))
      check(b.faces,a.id,V(...at))
    }
  }
})
test('Opposing facets, mass and energy agree after a split through a bevelled block',()=>{
  for(let i=0;i<38;i++){
    const p=piece(i+139),q=p.outline
    const at=[Math.sin(i)*.221,p.height,.204*Math.cos(i*2.155)]
    const parts=fractureIce(p,at,Math.cos(i),Math.sin(i),i%2)
    const solid=largeSlabs(parts)
    assert.equal(solid.size,6)
    const sorted=parts.map(o=>o.volume).sort((a,b)=>b-a)
    const momentum=V(),centre=V()
    let energy=0,volume=0,angled=0
    for(const o of parts){
      assert.equal(solid.has(o),o.volume>=sorted[5])
      assert.ok(o.volume>1e-5&&o.spin.length()<40)
      energy+=o.mass*o.velocity.lengthSq()*.5
      momentum.addScaledVector(o.velocity,o.mass)
      centre.addScaledVector(o.centre,o.volume)
      volume+=o.volume
      near(o.volume*iceDensity,o.mass)
      for(const f of o.faces)if(f.other>=0){
        const across=parts[f.other].faces.find(b=>b.other===o.id)
        assert.ok(across)
        near(f.n.dot(across.n),-1)
        assert.equal(f.pts.length,across.pts.length)
        for(const x of f.pts)assert.ok(across.pts.some(q=>q.distanceTo(x)<1e-7))
        if(Math.abs(f.n.y)>.14&&Math.abs(f.n.y)<.91)angled++
      }
    }
    assert.ok(angled>50)
    const area=q.reduce((s,[x,z],i)=>s+(x*q[(i+1)%8][1]-z*q[(i+1)%8][0])*.5,0)
    near(volume,p.height*area)
    near(centre.y/volume,p.height*.5)
    near(momentum.x,0)
    near(momentum.z,0)
    near(energy,i%2?171:107)
  }
})
test('Rendered facets and secondary cuts retain both surface types and the measured volume',()=>{
  for(const i of [0,205,369,371]){
    const p=piece(i)
    const parts=fractureIce(p,[.079,p.height,.09],1,0,true)
    for(const o of parts){
      const geo=iceMesh(o,{}).geometry
      near(volumeOf(geo),o.volume,1e-7)
      for(const group of geo.groups)group.materialIndex=Number(group.materialIndex===2)
      geo.userData.cutFaces=true
      const normal=V(.72,1,.13).normalize()
      const pieces=bisect(geo,normal,o.centre.dot(normal))
      assert.equal(pieces?.length,2)
      near(pieces.reduce((s,g)=>s+volumeOf(g),0),o.volume,1e-7)
      for(const g of pieces){
        assert.ok(g.groups.some(k=>k.materialIndex===1))
        assert.ok(g.attributes.uv.array.every(Number.isFinite))
        g.dispose()
      }
      geo.dispose()
    }
  }
})

import * as THREE from 'three'
import {grandstand,woodwork,lawn} from './festival.js'

const TAU = 2 * Math.PI, sin = Math.sin, cos = Math.cos
const X = -315, Y = 12, Z = -85
const cream = 0xffedbd, gold = 0xf7b442, light = 0xffda70, chalk = 0xfff5d4
const dark = 0x39272b, wood = 0x815034, timber = 0xb07b4a, shade = 0x674333
const houses = [
  [0xb52643,0x7d1638,0xef4546], [0x2363ae,0x16366d,0x38a6cd],
  [0xeaa027,0x914527,0xffca3e], [0x118681,0x0a4e5b,0x2eb9a1]
]

// A single UV-mapped field keeps all the markings on the same surface.
function pitch(group) {
  const canvas = document.createElement('canvas')
  const w = canvas.width = 1536, h = canvas.height = 2048
  const g = canvas.getContext('2d')
  g.save()
  g.scale(w/154, h/220)
  g.translate(77,110)
  for(let i=-11; i<11; i++) {
    g.fillStyle = i%2 ? '#7aad50' : '#589342'
    g.fillRect(-78,i*10,156,10.05)
  }
  const gradient = g.createRadialGradient(0,0,25,0,0,117)
  gradient.addColorStop(0,'rgba(222,239,126,.07)')
  gradient.addColorStop(1,'rgba(0,63,35,.42)')
  g.fillStyle = gradient; g.fillRect(-78,-111,156,222)
  g.strokeStyle = '#f8f9d6'
  function oval(x,z,rx,rz,line) {
    g.lineWidth = line; g.beginPath(); g.ellipse(x,z,rx,rz,0,0,TAU); g.stroke()
  }
  function stroke(x,z,a,b,width) {
    g.lineWidth=width; g.beginPath(); g.moveTo(x,z); g.lineTo(a,b); g.stroke()
  }
  oval(0,0,53,86,.44); oval(0,0,51.9,84.9,.16)
  stroke(-53,0,53,0,.4); oval(0,0,16,16,.45); oval(0,0,14.8,14.8,.17)
  for (const s of [-1,1]) {
    stroke(-38,58.5*s,38,58.5*s,.35)
    oval(0,58.5*s,11,11,.35)
    for (const sign of [-1,1]) {
      oval(sign*15,s*65,4.8,4.8,.32); oval(sign*31,s*59,3.65,3.65,.24)
    }
  }
  g.fillStyle='#fff5ce'; g.beginPath()
  for(let i=0;i<16;i++){
    const r=i%2 ? 2.4 : i%4 ? 5.5 : 10
    g.lineTo(r*sin(i*TAU/16),r*cos(i*TAU/16))
  }
  g.fill(); g.restore()
  // Deterministic light and dark blades of grass.
  let seed=9273
  function random() { seed=(seed*16807)%2147483647; return seed/2147483647 }
  for(let i=0;i<182000;i++){
    g.fillStyle = i%2 ? 'rgba(253,244,154,.096)' : 'rgba(0,47,17,.078)'
    g.fillRect(random()*w,random()*h,1+random()*4,1+random()*3)
  }
  const map = new THREE.CanvasTexture(canvas)
  map.colorSpace=THREE.SRGBColorSpace; map.anisotropy=4
  const geometry=new THREE.CircleGeometry(1,128)
  geometry.rotateX(-Math.PI/2); geometry.scale(77,1,110)
  const field=new THREE.Mesh(geometry,lawn(map))
  field.position.y=.18; field.receiveShadow=true; group.add(field)
}

export function buildArena(scene, addBox, addCylinder) {
  const group = new THREE.Group()
  group.name='Aerie Stadium'
  group.position.set(X,Y,Z)
  scene.add(group)
  pitch(group)
  const people=grandstand(group)

  // Batch the faceted timber, painted masonry and gilding together.
  const pos=[], rgb=[], colors = new Map()
  function tint(c) {
    if(!colors.has(c)) colors.set(c,new THREE.Color(c).toArray())
    return colors.get(c)
  }
  function tri(a,b,c,color) {
    pos.push(...a,...b,...c)
    const col=tint(color)
    rgb.push(...col,...col,...col)
  }
  function quad(a,b,c,d,color) {
    tri(a,b,c,color);tri(c,d,a,color)
  }
  function bar(a,b,r,color,n=5,r2=r) {
    const va=new THREE.Vector3(...a), vb=new THREE.Vector3(...b)
    const axis=vb.clone().sub(va).normalize()
    const u = new THREE.Vector3(Math.abs(axis.y)>.93 ? 1 : 0,Math.abs(axis.y)>.93 ? 0 : 1,0).cross(axis).normalize()
    const v = new THREE.Vector3().crossVectors(axis,u)
    let start,end
    for(let i=0;i<=n;i++) {
      const dx=cos(i*TAU/n), dy=sin(i*TAU/n)
      const a1=va.clone().addScaledVector(u,r*dx).addScaledVector(v,r*dy).toArray()
      const a2=vb.clone().addScaledVector(u,r2*dx).addScaledVector(v,r2*dy).toArray()
      if(i) quad(start,a1,a2,end,color)
      start=a1;end=a2
    }
  }
  function solid(x,z,r,y0,y1) {
    addCylinder(X+x,Z+z,r,Y+y0,Y+y1)
  }
  const flags=[]
  const oval = (a,d,y) => [(77-d)*sin(a),y,(110-d)*cos(a)]
  function stand(a,b,colors) {
    const [primary,secondary,bold]=colors
    const at=(s,d,y)=>oval(a+(b-a)*s/8,d,y)
    for(let k=0;k<8;k++){
      function strip(d,y,e,h,c) {
        quad(at(k,d,y),at(k+1,d,y),at(k+1,e,h),at(k,e,h),c)
      }
      strip(18,0,18,3.55,k%2?primary:secondary)
      strip(18.04,2.92,18.04,3.25,cream)
      strip(18.1,3.45,18.1,3.76,gold); strip(18.1,3.76,16.7,3.76,wood)
      const f=k+.5
      tri(at(f-.31,18.08,2.86),at(f+.31,18.08,2.86),at(f,18.08,.58),k%2?bold:cream)
      // Fourteen ascending rows, with narrow stair aisles between stands.
      for(let i=0;i<14;i++){
        const d=16.7-i*1.17, y=3.53+i*.83
        const aisle = k===3
        if(!aisle&&i%6!==5&&!(i>6&&(k===0||k===7))){
          people.row((s,off)=>at(k+s,d-.57,y+.87+off),houses.indexOf(colors))
        }
        if(i===5||i===11){
          strip(d+.16,y,d+.16,y+.66,primary)
          strip(d+.17,y+.66,d+.17,y+.83,cream)
        }
        strip(d,y,d,y+.83,aisle ? shade : i%5===4 ? secondary : wood)
        strip(d,y+.83,d-1.17,y+.83,aisle ? timber : i%5===4 ? primary : i%2?0xc38b53:0xd3a166)
      }
      if(k!==0&&k!==7){
        const edge=t=>at(k+t,5.24,21.86-.39*sin(t*Math.PI))
        const hang=t=>at(k+t,5.26,21.16-.73*sin(t*Math.PI))
        strip(-1.26,20.18,5.21,21.94,k%2?cream:primary)
        bar(at(k,-.28,15.19),at(k,-.28,20.55),.16,timber,4)
        bar(at(k,-.28,20.49),edge(0),.125,shade,4)
        bar(at(k,-.28,18.7),at(k,2.8,21.26),.12,timber,4)
        for(let j=0;j<4;j++){
           const a=j/4,b=a+.25
           quad(edge(a),edge(b),hang(b),hang(a),k%2?primary:cream)
           bar(hang(a),hang(b),.069,gold,4)
        }
        if(k===6){
          bar(at(k+1,-.28,15.14),at(k+1,-.28,20.55),.16,timber,4)
          bar(at(k+1,-.28,20.49),edge(1),.125,wood,4)
        }
      }
      if(k===3||k===4){
        bar(at(k,17.5,3.95),at(k,.45,16.31),.13,light,4)
        for(const step of [2,7,12]){
          const d=16.7-step*1.17,y=3.51+step*.83
          bar(at(k,d,y),at(k,d,y+1.37),.12,wood,4)
        }
      }
      strip(.32,15.15,.32,16.6,primary)
      strip(.43,16.47,-.22,16.62,light)
      strip(-.22,16.62,-.22,11.3,k%2?primary:bold)
      strip(-.25,11.3,-.25,10.85,cream)
      strip(0,11,0,0,dark)
      const lo = at(k,-.1,0), hi = at(k+1,-.1,10.8)
      bar(lo,hi,.21,wood,4); bar(at(k+1,-.1,0),at(k,-.1,10.8),.21,timber,4)
      bar(lo,at(k,-.1,11),.31,shade,4)
      if (k%2===0) {
        const [x,,z]=at(k+1,9,0)
        solid(x,z,8.9,0,13.7)
      }
    }
    for(const k of [0,8]) {
      quad(at(k,18,0),at(k,18,3.75),at(k,0,16),at(k,0,0),wood)
      bar(at(k,18,3.75),at(k,0,16),.35,cream,4)
    }
  }

  function tower(a,index,colors) {
    const [primary,secondary,bold]=colors
    const [tx,,tz]=oval(a,4,0)
    const yaw = Math.atan2(sin(a)/77,cos(a)/110)
    const h = [34,39,33,46,33,39,34][index]
    const width = index===3 ? 6.95:5.8
    solid(tx,tz,width*1.18,0,h+1)
    solid(tx,tz,width*.74,h+1,h+8)
    const local=(x,y,z)=>[tx+x*cos(yaw)+z*sin(yaw),y,tz-x*sin(yaw)+z*cos(yaw)]
    // Four faces, extended box seating and a swept pyramidal canopy.
    for (const [y, extent, color] of [[11.76,width+.5,wood],[h-4.8,width+.83,wood],[h-3.37,width+.74,shade],[h-.75,width+.75,dark]]) {
      quad(local(-extent,y,-extent),local(extent,y,-extent),
           local(extent,y,extent),local(-extent,y,extent),color)
    }
    for(let j=0;j<4;j++){
      const dx=[1,0,-1,0][j], dz=[0,1,0,-1][j]
      const p=(x,y,z=width)=>local(x*dx+z*dz,y,z*dx-x*dz)
      function panel(x0,x1,y0,y1,z,c) {
        quad(p(x0,y0,z),p(x1,y0,z),p(x1,y1,z),p(x0,y1,z),c)
      }
      function lip(y0,y1,w0,w1,c) {
        quad(p(-w0,y0,w0),p(w0,y0,w0),p(w1,y1,w1),p(-w1,y1,w1),c)
      }
      const w=width
      panel(-w,w,0,11,w,dark)
      bar(p(-w,0),p(w,11),.28,timber,4);bar(p(-w,11),p(w,0),.28,timber,4)
      bar(p(w,0),p(w,h-5.5),.31,wood,4)
      lip(0,1.25,w+.25,w+.25,shade)
      lip(10.5,11.4,w,w+.5,wood);lip(11.4,11.76,w+.5,w+.5,gold)
      const top=h-5.9
      const check = (index+j)%3===0
      panel(-w,w,11.76,top,w,primary)
      // Alternating checkered cloth and large embroidered compass emblems.
      const cols=6, rows=check ? 10 : 4
      for(let row=0;row<rows;row++){
        const dy = check ? (top-11.76)/rows : 1.76
        const y=check ? 11.76+row*dy : row<2 ? 11.76+row*dy : top+(row-4)*dy
        for(let i=0;i<cols;i++){
          if((row+i)%2===0) panel(w*(i/3-1),w*((i+1)/3-1),y,y+dy,w+.036,cream)
        }
      }
      if(!check) {
        for (const sign of [-1,1]){
          const x=sign*(w-1.08)
          panel(x-.49,x+.49,15.28,top-3.52,w+.035,secondary)
          panel(x-.11,x+.11,15.28,top-3.52,w+.08,gold)
        }
        const mid=(11.76+top)*.5
        const r=Math.min(3.8,(top-11.76-7.04)*.45)
        function star(i) {
          const radius=i%2 ? r*.29 : i%4 ? r*.6 : r
          return p(sin(i*TAU/16)*radius,mid+cos(i*TAU/16)*radius,w+.07)
        }
        for(let i=0;i<16;i++) tri(p(0,mid,w+.5),star(i),star(i+1),i%2?gold:chalk)
      }
      lip(top-.23,top+.65,w,w+.83,wood)
      lip(top+.65,top+1.1,w+.83,w+.83,light)
      lip(top+1.1,top+2.3,w+.62,w+.62,secondary)
      lip(top+2.3,top+2.53,w+.74,w+.74,cream)
      for(let i=-1;i<=1;i++){
        const x=i*(w+.38)
        bar(p(x,top+2.33,w+.38),p(x,h,w+.38),.26,wood,5)
        for(const sign of [-1,1]){
          if(Math.abs(i+sign)>1) continue
          bar(p(x,h-1.8,w+.38),p(x+sign*1.48,h-.34,w+.38),.18,timber,4)
        }
      }
      lip(h-.76,h-.2,w+.75,w+1.23,shade)
      lip(h-.2,h,w+1.23,w+1.23,light)
      lip(h,h+1.95,w+1.23,w*.62,secondary)
      lip(h+1.95,h+8.2,w*.62,.19,primary)
      bar(p(w+1.23,h,w+1.23),p(w*.62,h+1.95,w*.62),.1,gold,4)
      bar(p(w*.62,h+1.95,w*.62),p(.19,h+8.2,.19),.1,gold,4)
    }
    bar(local(0,h+7.8,0),local(0,h+14,0),.14,gold,6,.08)
    bar(local(0,h+8,0),local(0,h+9,0),.58,light,8,.1)
    flags.push({x:tx,y:h+13.9,z:tz,color:bold})
  }

  for(let side=0;side<2;side++){
    const angle=i=>side*Math.PI+.37+(Math.PI-.74)*i/6
    for(let i=0;i<6;i++) stand(angle(i),angle(i+1),houses[(i+side*2)%4])
    for(let i=0;i<=6;i++) tower(angle(i),i,houses[(i+side*2)%4])
  }

  function goal(x,z,y,r,color) {
    solid(x,z,.55,0,y-r)
    bar([x,0,z],[x,y-r,z],.56,shade,10,.23)
    bar([x,0,z],[x,2,z],1.1,gold,10,.62)
    bar([x,y-r-2,z],[x,y-r+.1,z],.29,light,10,.65)
    for(let i=0;i<6;i++) bar([x,2+i*1.3,z],[x,2.39+i*1.3,z],.57-i*.022,gold,8)
    const p=(i,dr,dz)=>[x+(r+dr)*sin(TAU*i/48),y+(r+dr)*cos(TAU*i/48),z+dz]
    for(let i=0;i<48;i++){
      for(const s of [-1,1]){
        quad(p(i,-.22,0),p(i+1,-.22,0),p(i+1,0,.24*s),p(i,0,.24*s),chalk)
        quad(p(i,0,.24*s),p(i+1,0,.24*s),p(i+1,.22,0),p(i,.22,0),gold)
      }
      if(i%12===0){
        for(const s of [-1,1]) tri(p(i-1,.12,0),p(i+1,.12,0),p(i,1.14,.08*s),light)
      }
    }
    const base=y-r-1.1
    for(const s of [-1,1]){
      tri([x+s*.19,base,z],[x+s*2.19,base,z],[x+s*.32,base-3.4,z],color)
      bar([x,base,z],[x+s*2.4,base,z],.105,light,5)
    }
  }
  for(const s of [-1,1]) for(const sign of [-1,1]){
    const c=houses[s===1 ? 0 : 1][0]
    goal(15*s,65*sign,s===sign?23:19,5.5,c)
    goal(31*s,59*sign,13.5,3.86,c)
  }

  people.assemble()
  const geometry = new THREE.BufferGeometry()
  geometry.setAttribute('position',new THREE.Float32BufferAttribute(pos,3))
  geometry.setAttribute('color',new THREE.Float32BufferAttribute(rgb,3))
  geometry.computeVertexNormals()
  const mesh = new THREE.Mesh(geometry,woodwork())
  mesh.castShadow = mesh.receiveShadow = true; group.add(mesh)

  const flagGeometry=new THREE.BufferGeometry()
  const count=10, flagColors=[], indices=[]
  for(const [i,f] of flags.entries()) {
    for(let j=0;j<=count;j++){
      const k=2*(i*(count+1)+j)
      const c=tint(j===1 || j===2 ? cream : f.color)
      flagColors.push(...c,...c)
      if(j!==count) indices.push(k,k+1,k+2,k+2,k+1,k+3)
    }
  }
  const verts=new THREE.BufferAttribute(new Float32Array(flagColors.length),3).setUsage(THREE.DynamicDrawUsage)
  flagGeometry.setAttribute('position',verts)
  flagGeometry.setAttribute('color',new THREE.Float32BufferAttribute(flagColors,3))
  flagGeometry.setIndex(indices)
  const flagMesh=new THREE.Mesh(flagGeometry,new THREE.MeshBasicMaterial({vertexColors:true,side:THREE.DoubleSide}))
  group.add(flagMesh)
  function update(t){
    let k=0
    for(const f of flags){
      for(let j=0;j<=count;j++){
        const u=j/count
        const a=t*4.1-u*7+f.x*.1
        const x=f.x+u*6.6, y=f.y+u*.53*sin(a)-u*.61, z=f.z+u*(1.55+.96*cos(a))
        verts.setXYZ(k++,x,y,z); verts.setXYZ(k++,x,y-2.64*(1-u),z)
      }
    }
    verts.needsUpdate=true
  }
  update(0)
  return update
}

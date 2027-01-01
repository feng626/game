import * as T from 'three'
import {lightState,maps,paint,materialTexture,random} from './materials.js'
// A painted atlas gives a crowd more variety than repeated low-poly heads.
// The long rows are combined in one cutout mesh to avoid individual draws.
export function grandstand(group){
 const rnd=random(9043),g=paint(1024,512),chance=x=>rnd()<x
 const tones=['#eab179','#df9954','#9b5c3d','#f9c8a2','#8c593b','#5d372d','#e8ba9b']
 const hair=['#191416','#724127','#a5642c','#261f17','#211f20','#c98938','#e0c89c']
 const fabric=['#39334a','#534245','#2e373f','#372728','#963b29','#b9652e','#4d6961','#b2915a','#734332']
 const colors=[['#9f2632','#f0bd63'],['#294271','#e0cea7'],['#dba049','#543326'],['#22716f','#d5cca9']]
 const pick=a=>a[Math.floor(rnd()*a.length)]
 function spot(x,y,w,h,c){
   g.beginPath();g.ellipse(x,y,w,h,0,0,6.283);g.fillStyle=c;g.fill()
 }
 function area(c,...p){
   g.beginPath()
   for(let i=0;i<p.length;i+=2)g.lineTo(p[i],p[i+1])
   g.closePath();g.fillStyle=c;g.fill()
 }
 for(let i=0;i<64;i++){
   const face=pick(tones),coat=chance(.64)?pick(fabric):colors[i>>4][0],lock=pick(hair)
   const [team,trim]=colors[i>>4]
   g.save();g.translate(64*(i%16)+32,128*Math.floor(i/16)+8)
   const dx=rnd()*8-4
   g.scale(.92+.13*rnd(),.885+.126*rnd())
   spot(0,107,22,10,'#302128')
   area(coat,-24,96,-22,54,-8,44,11,44,20,53,25,96)
   spot(0,99,20,9,coat)
   spot(dx,37,14,17,lock)
   spot(dx+.3,39,11,12,face)
   spot(dx-1,28,12,6,lock)
   area('#261a212f',0,41,9,50,14,94,-2,102)
   if(chance(.42)){
     const cap=chance(.55)?team:'#1a2032'
     spot(dx,27,18,4,cap)
     area(cap,dx-12,26,dx+11,26,dx-2,6,dx-7,13)
     area(trim,dx-9,20,dx-10,23,dx+8,23,dx+6,20)
   }
   if(chance(.8)){
     area(team,-14,45,2,51,12,46,15,55,0,59,-15,53)
     area(trim,-14,49,1,54,14,50,13,52,1,56,-14,51)
     area(team,7,52,12,84,7,88,0,54)
   }
   for(const s of [-1,1]){
     if(chance(.18)){
       area(coat,13*s,55,25*s,39,25*s,16,30*s,16,28*s,49,19*s,64)
       spot(27*s,15,3,7,face)
     }else{
       area(coat,14*s,49,23*s,55,26*s,76,17*s,86,9*s,83,17*s,73)
       spot(13*s,83,5,4,face)
     }
   }
   g.restore()
 }
 const points=[],coords=[],idx=[],weights=[]
 function row(P,house){
   const n=4+Math.floor(rnd()*3)
   for(let i=0;i<n;i++){
     if(rnd()<.17)continue
     const h=1.09+rnd()*.46,w=.68+rnd()*.28,f=(i+.45+.18*rnd())/n
     const k=f+w/9.4,l=f-w/9.4
     let id=house*16+Math.floor(rnd()*16)
     const u=(id%16)/16,v=.75-Math.floor(id/16)*.25
     const start=points.length/3
     points.push(...P(l,-.21),...P(k,-.21),...P(k,h),...P(l,h))
     coords.push(u,v,u+.0625,v,u+.0625,v+.25,u,v+.25)
     const phase=rnd()*9
     weights.push(0,phase,0,phase,1,phase,1,phase)
     idx.push(start,start+1,start+2,start+2,start+3,start)
   }
 }
 function assemble(){
   const geo=new T.BufferGeometry()
   geo.setAttribute('position',new T.Float32BufferAttribute(points,3))
   geo.setAttribute('uv',new T.Float32BufferAttribute(coords,2))
   geo.setAttribute('sway',new T.Float32BufferAttribute(weights,2))
   geo.setIndex(idx);geo.computeVertexNormals()
   const mat=new T.MeshLambertMaterial({map:materialTexture(g),alphaTest:.54,side:T.DoubleSide,emissive:0x120d09})
   mat.onBeforeCompile=s=>{
      s.uniforms.clock=lightState.t
      s.vertexShader='attribute vec2 sway; uniform float clock;\n'+s.vertexShader.replace('#include <begin_vertex>',`
      #include <begin_vertex>
      float angle=clock*2.14+sway.y;
      transformed.y+=sway.x*.065*sin(angle);
      transformed.z+=sway.x*.088*cos(angle*.69);`)
   }
   mat.customProgramCacheKey=()=> 'spectators'
   const people=new T.Mesh(geo,mat)
   people.userData.decorative=true
   people.receiveShadow=true;people.layers.set(1)
   group.add(people)
 }
 return {row,assemble}
}
export function woodwork(){
 const mat=new T.MeshStandardMaterial({vertexColors:true,side:T.DoubleSide,roughness:.73})
 mat.onBeforeCompile=s=>{
   s.uniforms.grain={value:maps.rock}
   s.uniforms.night=lightState.night
   const vary='varying vec3 fieldPt;\n'
   s.vertexShader=vary+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nfieldPt=position;')
   s.fragmentShader=vary+'uniform float night; uniform sampler2D grain;\n'+s.fragmentShader.replace('#include <color_fragment>',`
    #include <color_fragment>
    vec2 broad=vec2(dot(fieldPt.xz,vec2(.065,.094)),fieldPt.y*.13);
    vec2 wood=vec2(dot(fieldPt.xz,vec2(.21,.17)),fieldPt.y*.51+fieldPt.z*.13);
    float chips=texture2D(grain,wood).g;
    float stain=texture2D(grain,broad).r;
    float strip=dot(fieldPt.xz,vec2(1.31,-1.73));
    float folds=.046*sin(strip)+.045*sin(2.3*strip+sin(fieldPt.y*.22))+.035*sin(strip*5.38);
    float albedo=clamp(.98+(chips-.17)*1.18+(stain-.18)*1.32+folds,.6,1.46);
    float base=.49+.51*smoothstep(0.,11.,fieldPt.y);
    diffuseColor.rgb*=base*albedo;
    totalEmissiveRadiance+=diffuseColor.rgb*(.022+.145*night);`)
 }
 mat.customProgramCacheKey=()=> 'bleachers'
 return mat
}
export function lawn(texture){
 const mat=new T.MeshLambertMaterial({map:texture})
 mat.onBeforeCompile=s=>{
  s.uniforms.leaf={value:maps.meadows}
  s.uniforms.night=lightState.night
  s.fragmentShader='uniform sampler2D leaf;uniform float night;\n'+s.fragmentShader.replace('#include <map_fragment>',`
    #include <map_fragment>
    float leafTint=texture2D(leaf,vMapUv*vec2(.79,1.23)).g;
    float finer=texture2D(leaf,vMapUv*vec2(8.,14.)).g;
    diffuseColor.rgb*=clamp(.928+(finer-.165)*.42+(leafTint-.165)*.81,.77,1.165);
    totalEmissiveRadiance+=diffuseColor.rgb*night*.258;`)
 }
 mat.customProgramCacheKey=()=> 'arenaGrass'
 return mat
}

import * as T from 'three'
import {random,clamp} from '../snow/ice.js'
const hues=[0xff6035,0xfbc958,0x60b0ff,0xffacba,0xfcdf9a,0x8bf7a5]
// Each burst follows a ballistic arc with exponential drag, then sheds ember trails.
export function festival(scene,canvas){
  const n=760,capacity=6,rand=random(1999),clock={value:0},scale={value:1}
  const v=[],start=[],base=[],tint=[],c=new T.Color()
  for(let i=0;i<capacity;i++){
    const origin=[-13-rand()*11,13+rand()*9,1+rand()*21]
    const hue=hues[i],speed=4+rand()*7
    for(let j=0;j<n/4;j++){
      const y=rand()*2-1,r=Math.sqrt(1-y*y),a=rand()*Math.PI*2,s=speed*(.45+rand()*.87)
      c.setHex(j%7?hue:0xfff5b8)
      const life=1.47+rand()*.91
      for(let f=0;f<4;f++){
        v.push(s*r*Math.cos(a),s*y,s*r*Math.sin(a))
        start.push(i*1.548+rand()*.006,f*.028,life)
        base.push(...origin)
        tint.push(c.r,c.g,c.b)
      }
    }
  }
  const geo=new T.BufferGeometry()
  for(const [name,data] of Object.entries({position:v,birth:start,origin:base,tint}))geo.setAttribute(name,new T.Float32BufferAttribute(data,3))
  const mat=new T.ShaderMaterial({
    uniforms:{clock,scale},transparent:true,depthWrite:false,blending:T.AdditiveBlending,
    vertexShader:`uniform float clock,scale;attribute vec3 birth,origin,tint;
      varying vec3 col; varying float bright;
      void main(){
        float t=mod(clock-birth.x,9.288)-birth.y;
        vec3 p=origin;
        bright=0.;
        if(t<birth.z&&t>0.){
          p+=position*(1.-exp(-1.03*t))*.971;
          p.y-=2.52*t*t;
          bright=(1.-smoothstep(.04,birth.z,t))*(1.-birth.y*9.)*(.79+.21*sin(p.x*192.+t*4.));
        }else if(t>8.08&&birth.y==0.&&abs(position.y)<.6){
          p.y-=pow((9.288-t)*.83,1.45)*(origin.y-2.);
          p.x+=position.x*.006;
          bright=.29;
        }
        col=mix(vec3(1.,.81,.53),tint,smoothstep(0.,.41,t));
        vec4 mv=modelViewMatrix*vec4(p,1.);
        gl_Position=projectionMatrix*mv;
        gl_PointSize=clamp(scale*(2.+bright*5.)*34./max(1.,-mv.z),1.,10.);
      }`,
    fragmentShader:`varying vec3 col;varying float bright;
      void main(){
        if(bright<.014)discard;
        float r=length(gl_PointCoord-.5)*2.;
        gl_FragColor=vec4(col*(1.12+bright*.62),bright*(1.-smoothstep(.02,1.,r)));
        #include <colorspace_fragment>
      }`
  })
  const mesh=new T.Points(geo,mat)
  mesh.visible=false;mesh.frustumCulled=false;mesh.renderOrder=14;scene.add(mesh)
  let last=-1
  return (g,motion)=>{
    mesh.visible=g.showtime>0
    if(!mesh.visible){last=-1;return}
    if(g.lampShow)mesh.position.set(37,1,-41)
    else mesh.position.set(0,0,0)
    clock.value=((g.lampShow?32:50)-g.showtime)*.891
    scale.value=clamp(canvas.height/845,.48,1.72)*(motion?1:.72)
    const id=Math.floor((clock.value-.12)/1.548)
    if(id>last)g.fire('burst')
    last=id
  }
}

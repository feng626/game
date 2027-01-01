import * as T from 'three'
import {basin} from './highlands.js'
import {clamp,noise,random} from '../snow/ice.js'

const smooth=t=>(t=clamp(t),t*t*(3-2*t))
const outer=(x,z)=>Math.max(-88-x,x-168,-200-z,z-96)
const fade=`
  uniform vec3 uRay;
  uniform vec3 haze;
  varying vec3 geo;
  vec3 air(vec3 albedo){
    float dist=distance(cameraPosition,geo);
    float sand=1.-exp(-dist*.00156);
    float mist=smoothstep(324.,735.,dist);
    float f=mix(sand,.946,mist*.83);
    return mix(albedo,haze,f);
  }`
const close=(x,z)=>smooth((x-154)/33)*smooth((121+Math.max(0,x-169)*.471-Math.abs(z+22))/79)
export function mountainProfile(f,x,z){
  const d=outer(x,z)
  const edge=f.height(x,z,0)+.26
  const fringe=.78*noise(.072*x,41,z*.062)+.194*noise(x*.23,24,z*.19)
  const main=Math.max(0,basin(x,z)-739)
  const swell=2.6+3.8*noise(x*.024,33,z*.021)+.75*fringe
  const mountain=main*.124+Math.max(0,noise(x*.015,50,z*.016))*11+swell
  const t=smooth((d+1)/132)
  const forest=edge+(mountain-edge)*t+swell*smooth(d/35)*(1-t)
  const coastal=close(x,z)*smooth(d/31)
  return forest*(1-coastal)**2-coastal*3.78-.35*(1-smooth(d/1.24))
}
function slopes(env,f,texture){
  // Concentric rings with equal vertex counts on neighbouring sides. Near the
  // walkable region use one metre sampling and taper to broad distant facets.
  const position=[],index=[]
  const count=196,n=4*count,rows=94
  for(let j=0;j<=rows;j++){
    const d=j*.793+487*(j/rows)**2.36
    const rect=[[-88-d,-200-d],[168+d,-200-d],[168+d,96+d],[-88-d,96+d]]
    for(let k=0;k<4;k++){
      const [x,z]=rect[k],[u,v]=rect[(k+1)%4]
      for(let m=0;m<count;m++){
        const a=x+(u-x)*m/count,b=z+(v-z)*m/count
        position.push(a,mountainProfile(f,a,b),b)
        if(j){
          const i=k*count+m,p=i+j*n,q=(i+1)%n+j*n
          index.push(p-n,q-n,p,q-n,q,p)
        }
      }
    }
  }
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(position,3))
  geo.setIndex(index);geo.computeVertexNormals()
  const m=new T.ShaderMaterial({
    uniforms:{...env.uniforms,haze:{value:env.scene.fog.color},powder:{value:texture}},
    side:T.DoubleSide,
    vertexShader:`varying vec3 geo,N;void main(){N=normal;geo=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
    fragmentShader:`uniform sampler2D powder;varying vec3 N;
      ${fade}
      void main(){
        vec3 n=normalize(N)*sign(N.y);
        float slope=1.-n.y;
        float sun=clamp(dot(n,uRay),0.,1.);
        float high=texture2D(powder,geo.xz*.033).r;
        float fragments=texture2D(powder,geo.xz*.238+geo.yy*.062).r;
        float cover=smoothstep(.16,.65,high*.72+fragments*.41+.82*slope);
        float near=1.-smoothstep(1.,35.,max(abs(geo.x-40.)-128.,abs(geo.z+52.)-148.));
        vec3 frost=vec3(.352,.446,.579)*(.44+fragments*.54)+vec3(.351,.293,.229)*sun;
        vec3 woods=vec3(.017,.042,.066)+vec3(.176,.182,.193)*sun*fragments;
        vec3 albedo=mix(frost,woods,cover*(.976-.751*near));
        gl_FragColor=vec4(air(albedo),1.);
        #include <colorspace_fragment>
      }`
  })
  const mesh=new T.Mesh(geo,m)
  mesh.renderOrder=18;env.scene.add(mesh)
}
// The ridges lie beyond the playable grid. Eight small cutouts keep a
// whole valley in one call. Shape the outline in tiers so haze does not
// turn overlapping distant crowns into a row of solid cones.
function pineAtlas(){
  const canvas=document.createElement('canvas')
  canvas.width=1536;canvas.height=384
  const c=canvas.getContext('2d'),rng=random(1616)
  c.lineCap='round'
  const twig=(ax,ay,bx,by,width,color)=>{
    c.lineWidth=width;c.strokeStyle=color
    c.beginPath();c.moveTo(ax,ay);c.lineTo(bx,by);c.stroke()
  }
  for(let j=0;j<8;j++){
    c.save()
    c.translate(192*j+96,0)
    c.beginPath();c.rect(-94,3,188,381);c.clip()
    const bare=j>4,open=j===2||j===4
    const lean=17*rng()-8
    const centre=y=>lean*(1-y/384)+2.1*Math.cos(.034*y+j)
    const bark=bare?(j===7?'#a7a398':'#796e62'):'#493e36'
    for(let k=0;k<16;k++){
      const y=384-k*23.3
      twig(centre(y),y,centre(y-23.3),y-23.3,1.1+(bare?4.42:6.1)*y/384,bark)
    }
    if(bare){
      const limb=(x,y,u,v,t,r,n)=>{
        const a=x+u*.48,b=y+v*.61
        twig(x,y,a,b,r,'#61574c')
        twig(a,b,x+u,y+v,r*.774,t)
        if(r>1.71)twig(x,y-1,a,b,r*.428,'#c4c9c7')
        if(!n)return
        for(const d of [-1,1]){
          const f=.55+rng()*.563
          limb(x+u*f,y+v*f,u*(.37+.22*rng())+d*(5+n*2.8),v*(.54+.31*rng())-2,t,r*.696,n-1)
        }
      }
      for(let i=0;i<34;i++){
        const y=65+rng()*(j===6?243:186),d=i%2?1:-1
        const wide=(.57+rng()*.52)*(j===6?67:57)
        limb(centre(y),y,d*wide*Math.min(1,(y-6)/115),-37-rng()*40,'#65594d',2.47,3)
      }
    }else{
      const tiers=[14,16,11,13,8][j],green=['#334b48','#283d3a','#263e35','#2c433f','#253931'][j]
      for(let k=tiers;k>=0;k--){
        const f=k/tiers
        const y=21+f*(open?194:298)+(rng()-.46)*8
        const start=centre(y)
        for(let n=0;n<5;n++){
          const sign=(k+n)%2?-1:1
          const span=open?27+43*Math.sin(Math.PI*(.077+.68*f)):9+67*f**.689
          const reach=sign*span*(.38+.7*rng())
          const bend=(open?-12:4+f*12)+rng()*22-13
          const h=y+14*rng()
          const low=8*(.2+f)
          twig(start,h,start+reach,h+bend,2.87,bark)
          for(let i=0;i<13;i++){
            const a=i/13,px=start+reach*a,py=h+bend*a+low*Math.sin(a*3.14)
            const thick=1.7+(1-a*.48)*(open?9:6)*(.23+rng())
            const end=py+(open?-1:1)*(5+rng()*12)
            const dx=sign*(3+rng()*8)
            twig(px,py,px+dx,end,thick+2,n<2?'#182c2c':green)
            if(n>0)twig(px,py,px+dx*1.46,end+2,thick*.7,rng()>.45?'#3c524b':'#253b38')
            if(n>1&&rng()<.68-j*.086)
              twig(px-1,py-3,px+dx,py-2+Math.min(0,end-py),1.86+thick*.62,rng()>.5?'#a5b6bd':'#748c97')
          }
        }
      }
    }
    c.restore()
  }
  const tex=new T.CanvasTexture(canvas);tex.colorSpace=T.SRGBColorSpace
  return tex
}
function backForest(env,f){
  const rng=random(83241)
  const p=[],uv=[],shape=[],index=[]
  const trees=(x,z)=>{
    const d=outer(x,z)
    if(d<1.82||close(x,z)>.67||x>165&&Math.abs(z+22)<64)return
    const n=noise(x*.026,22,z*.031)
    if(n<-.44&&rng()>.05)return
    const y=mountainProfile(f,x,z)
    if(y<-.17)return
    const stand=noise(x*.041,53,z*.054),age=clamp(.54+stand*.472+n*.283)
    const leafless=rng()<.474+.358*stand-smooth(d/176)*.182
    const id=leafless?5+Math.floor(rng()*3):Math.floor(rng()*5)
    const h=(4.95+6.41*age)*(1+(rng()-.53)*.435)*(id===6?.743:1)
    const w=h*(leafless?.63:.495)*(1+(rng()-.5)*.42)*(rng()>.5?1:-1)
    const a=p.length/3
    for(const [u,v] of [[0,0],[1,0],[1,1],[0,1]]){
      p.push(x,y-.67,z);uv.push((id+u*.98+.01)*.125,.005+v*.99)
      const side=w>0?u:1-u
      shape.push((u-.5)*w,v*h,(.697+n*.23+stand*.081)*(.833+.338*side))
    }
    if(w<0)index.push(a,a+2,a+1,a,a+3,a+2)
    else index.push(a,a+1,a+2,a,a+2,a+3)
  }
  // Dense silhouettes on close slopes, then larger pockets and snow meadows.
  for(let j=0;j<12500;j++){
    const d=rng()**1.53*302
    const p=rng()*4
    if(p<2)trees(40+(rng()*2-1)*(128+d),-52+(p<1?1:-1)*(148+d))
    else trees(40+(p<3?1:-1)*(128+d),-52+(rng()*2-1)*(148+d))
  }
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(p,3))
  geo.setAttribute('shape',new T.Float32BufferAttribute(shape,3))
  geo.setAttribute('uv',new T.Float32BufferAttribute(uv,2));geo.setIndex(index)
  const mat=new T.ShaderMaterial({
    uniforms:{...env.uniforms,haze:{value:env.scene.fog.color},stands:{value:pineAtlas()}},
    vertexShader:`attribute vec3 shape;varying vec3 geo,tex;
    void main(){
      vec3 right=vec3(viewMatrix[0].x,0.,viewMatrix[2].x);
      geo=position+right*shape.x+vec3(0.,shape.y,0.);
      tex=vec3(uv,shape.z*(.63+.45*uv.y));
      gl_Position=projectionMatrix*modelViewMatrix*vec4(geo,1.);
    }`,
    fragmentShader:`uniform sampler2D stands;varying vec3 tex;
      ${fade}
      void main(){
        vec4 tree=texture2D(stands,tex.xy);
        if(tree.a<.267)discard;
        float rim=.48*(1.-smoothstep(.23,.64,tree.a));
        vec3 albedo=tree.rgb*tex.z*vec3(.873,.937,1.);
        gl_FragColor=vec4(air(mix(albedo,haze,rim)),1.);
        #include <colorspace_fragment>
      }`
  })
  const mesh=new T.Mesh(geo,mat);mesh.renderOrder=19
  env.scene.add(mesh)
}
export function mountains(env,f,tex){
  slopes(env,f,tex.height);backForest(env,f)
}

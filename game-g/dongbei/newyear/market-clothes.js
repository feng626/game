import * as T from 'three'
import {clamp} from '../../snow/ice.js'

const {sin,cos,PI}=Math

// One skinned garment per shopper. The cloth category travels as a byte
// per vertex. Sample the fabric in the bind pose so seams follow the limb.
export function marketCloth(c){
  const mat=c.std({vertexColors:true,normalMap:c.tex.wear,normalScale:new T.Vector2(.201,.201),roughness:.898})
  mat.onBeforeCompile=s=>{
    s.uniforms.threads={value:c.tex.height}
    const vary='varying vec4 garment;\n'
    s.vertexShader=vary+'attribute float fabric;\n'+s.vertexShader.replace('#include <begin_vertex>',
      '#include <begin_vertex>\ngarment=vec4(position,fabric);')
    s.fragmentShader=vary+'uniform sampler2D threads;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec3 p=garment.xyz;
      float grade=garment.w;
      vec2 q=p.xy+p.zy*vec2(.517,.13);
      float lint=texture2D(threads,q*11.876).r;
      float dye=texture2D(threads,q*2.174).r;
      float closeUp=1.-smoothstep(.001,.005,fwidth(q.x)+fwidth(q.y));
      float wear=.876+.132*lint+.11*dye;
      if(grade>.5&&grade<1.5){
        float hem=p.y+.009*sin(19.*p.x+8.*p.z)+.013*p.z;
        float stitch=abs(fract(hem*8.491+.492)-.5);
        float pressed=1.-smoothstep(.015,.106+fwidth(hem)*2.,stitch);
        float thread=1.-smoothstep(.001,.019+.5*fwidth(stitch),abs(stitch-.059));
        float seam=.143*thread*step(.36,fract(q.x*178.))*closeUp;
        float dirt=1.-smoothstep(.744,.914,p.y);
        diffuseColor.rgb*=wear*(.948+.139*dye-.328*pressed+seam-.143*dirt);
      }else if(grade>1.5&&grade<2.5){
        float thread=abs(fract(198.*q.x+lint*.135)-.5);
        float course=abs(fract(q.y*168.+thread*.81)-.5);
        float weave=closeUp*(.207*smoothstep(.21,.47,thread)+.247*smoothstep(.16,.45,course)-.118);
        float t=abs(p.y-1.748-.009*p.x);
        vec2 k=vec2(q.x*19.9,(p.y-1.737)*19.9);
        float border=abs(fract(k.x)-.5)+abs(fract(k.y)-.5);
        float trim=(1.-smoothstep(.021,.027,t))*(1.-smoothstep(.042,.085+fwidth(q.y)*4.,abs(border-.431)));
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.718,.532,.328),trim*.823)*wear*(1.+weave);
      }else if(grade>2.5&&grade<3.5){
        diffuseColor.rgb*=.64+.58*lint+.24*dye;
        diffuseColor.rgb+=.038*lint*vec3(.95,.764,.65);
      }else if(grade>3.5&&grade<4.5){
        float edge=1.-smoothstep(.019,.046,abs(p.y-.071));
        diffuseColor.rgb*=wear*(.678+.531*dye);
        diffuseColor.rgb+=edge*vec3(.022,.027,.032)*lint;
      }else{
        diffuseColor.rgb*=wear;
      }
    `)
  }
  mat.customProgramCacheKey=()=>'market-winter-cloth-1'
  return mat
}

function lookup(colors){
  const keys=new Map()
  for(const [tone,id] of colors){
    const v=new T.Color(tone)
    keys.set(Math.fround(v.r)*251+Math.fround(v.g)*17+Math.fround(v.b),id)
  }
  return (r,g,b)=>keys.get(r*251+g*17+b)||0
}
export function tailoring(coat,hat,scarf,cap){
  const key=lookup([[coat,1],[0x282c33,1],[scarf,2],[hat,cap===1?3:2],
    [0xb49163,3],[0xb2926a,3],[0x211f1e,4],[0x342c24,4]])
  return geo=>{
    const p=geo.attributes.color,kind=new Uint8Array(p.count)
    for(let j=0;j<p.count;j++)kind[j]=key(p.getX(j),p.getY(j),p.getZ(j))
    geo.setAttribute('fabric',new T.BufferAttribute(kind,1))
  }
}

// Rolled sleeve cuffs and down-filled sections are real geometry, even
// when the sleeve rotates into silhouette in front of the sun.
export function sleeve(k,color,d,fore=false){
  const w=fore?.079:.091,len=fore?.244:.291
  const rings=17,cols=15,g=new T.CylinderGeometry(1,1,1,cols,rings,true)
  const v=g.attributes.position
  for(let j=0;j<v.count;j++){
    const x=v.getX(j),z=v.getZ(j),f=.5-v.getY(j)
    const a=PI*2*(j%(cols+1))/cols,bend=.057*cos(a*2+f*8)
    const r=w*(1-.121*f-.084*cos(3*2*PI*f)-.024*sin(23*z+6*x+f*4))
    const y=-f*len+(fore?.003:.027)+.007*z*sin(5*f)+.004*x*d
    v.setXYZ(j,x*r*(1+bend),y,z*r*(1-bend)+.006*sin(PI*f))
  }
  g.computeVertexNormals()
  k.add(g,color,0,0,0)
}
export function hood(k,width,shell,edge){
  const points=[]
  for(let i=0;i<=16;i++){
    const r=i/16,a=PI*r
    points.push([(2*r-1)*width*.73,.536-.126*sin(a),-.157-.049*sin(a)])
  }
  k.pipe(points,.023,shell,22)
  k.pipe(points.map(([x,y,z])=>[x,y+.008,z-.022]),.004,edge,22)
  for(const d of [-1,1]){
    k.beam([.124*d,.546,.099],[.123*d,.432,.144],.0031,edge,7)
    k.cyl(.123*d,.433,.146,.006,.021,0xb58a55,0,0,0,8)
  }
}

export function feltCap(k,shade,scarf,cap){
  const g=new T.CylinderGeometry(1,1,1,22,11,true),p=g.attributes.position
  for(let i=0;i<p.count;i++){
    const q=0.5+p.getY(i),x=p.getX(i),z=p.getZ(i)
    const r=Math.sqrt(clamp(1-q**(cap===1?5.7:2.63)))*(1+.019*cos(26*x+18*z+q*5))
    p.setXYZ(i,x*r*.117,.057+q*(cap===1?.124:.145)+.014*z*(1-q),z*r*.133-.009-.027*q*q)
  }
  g.computeVertexNormals()
  k.add(g,shade,0,0,0)
  k.cyl(0,.078,-.004,.123,.054,cap===1?0xb49163:shade,-.052,0,.032,24,.119)
  k.cyl(0,.058,-.004,.124,.007,cap===1?0xb2926a:shade,-.052,0,.032,24)
  if(cap===2){
    k.ball(0,.199,-.043,.041,.044,.043,scarf,13)
    for(let i=0;i<11;i++){
      const a=i*2.398
      k.ball(.036*cos(a),.202+.01*cos(a*3),-.043+.036*sin(a),.013,.016,.012,scarf,6)
    }
  }
  if(cap===1){
    k.box(0,.103,.097,.196,.075,.087,0xb2926a,.018,0,.027,.017)
    k.cyl(0,.109,.144,.012,.006,0x74573b,PI/2,0,0,12)
  }
}

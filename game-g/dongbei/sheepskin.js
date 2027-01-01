import * as T from 'three'
import {noise,random} from '../snow/ice.js'
const {abs,cos,sin,pow,sign}=Math
const shape=v=>sign(v)*pow(abs(v),.704)

// Packed felt under the surface, short tufts following its grain and
// longer, sparser fibres across the outline. All three panels and their
// guard hairs stay in one indexed draw on the head.
export function fleece(c,who,tex){
  const mat=c.std({color:who===5?0xac8e70:0x735541,roughness:.931,vertexColors:true})
  mat.onBeforeCompile=s=>{
    s.uniforms.nap={value:tex.height}
    s.vertexShader='varying vec3 felt;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nfelt=position;')
    s.fragmentShader='varying vec3 felt;uniform sampler2D nap;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 q=felt.xy+vec2(.39,.13)*felt.z;
      float ripple=texture2D(nap,q*6.4).r;
      q.x+=.157*q.y+.003*ripple+.00091*sin(217.*q.y+41.*q.x);
      float tuft=texture2D(nap,q*vec2(46.,10.)).r;
      float hair=texture2D(nap,vec2(q.x+.00077*tuft,q.y)*vec2(188.,15.)).r;
      float detail=1.-smoothstep(.00049,.0029,fwidth(q.x));
      diffuseColor.rgb*=.332+.656*tuft+.313*ripple+.486*hair+
        detail*(.15*sin(8157.*q.x+hair*9.5)+.087*cos(3251.*q.x));
    `).replace('#include <opaque_fragment>',`
      float edge=1.-max(0.,dot(normal,normalize(vViewPosition)));
      outgoingLight+=diffuseColor.rgb*(.053+.482*edge*edge);
      #include <opaque_fragment>`)
  }
  return mat
}

export function furBand(k,mat,i,x,y,z,w,h,d,angle){
  const rand=random(4117+31*i+13*sign(x)),front=w>h
  const geo=new T.SphereGeometry(1,48,31),p=geo.attributes.position
  const tint=new T.BufferAttribute(new Float32Array(p.count*3),3)
  for(let j=0;j<p.count;j++){
    const a=p.getX(j),b=p.getY(j),l=p.getZ(j)
    const f=1+.045*noise(a*14+i,b*11,l*9)+.015*sin(a*79.05+b*42.639)
    const fold=front?.007*sin(a*2.18+.5)-.004*a*a:.003*cos(b*4)
    p.setXYZ(j,w*shape(a)*f,h*shape(b)*f+fold,d*shape(l)*f-(front?.027*a*a:0))
    const dye=.884+.24*noise(a*16,b*23,l*18)+b*.126
    tint.setXYZ(j,dye,dye,dye)
  }
  geo.setAttribute('color',tint);geo.computeVertexNormals()
  k.add(geo,mat,x,y,z,0,0,angle)
  const n=geo.attributes.normal,ix=geo.index.array,count=front?1420:643
  const at=new T.Vector3(),normal=new T.Vector3(),tip=new T.Vector3()
  const v=new T.Vector3(),across=new T.Vector3(),hair=new T.BufferGeometry()
  const points=new Float32Array(count*9),normals=new Float32Array(count*9),color=new Float32Array(count*9)
  for(let j=0;j<count;j++){
    const first=3*Math.floor(rand()*(ix.length/3))
    const u=rand(),s=rand()*(1-u)
    at.set(0,0,0);normal.set(0,0,0)
    for(let a=0;a<3;a++){
      const id=ix[first+a],r=a===0?u:a===1?s:1-u-s
      at.addScaledVector(v.fromBufferAttribute(p,id),r)
      normal.addScaledVector(v.fromBufferAttribute(n,id),r)
    }
    normal.normalize()
    at.addScaledVector(normal,-.00094)
    const bend=sin(at.x*77+at.y*49)
    tip.set(.14+.377*bend+.464*(rand()-.5),-.778,.113+rand()*.34)
    tip.addScaledVector(normal,.62+.447*rand())
    across.crossVectors(tip,normal).normalize().multiplyScalar(.00034+.00076*rand())
    tip.multiplyScalar(.00255+.00572*rand()**2)
    const tone=.674+.718*rand()
    for(let a=0;a<3;a++){
      const idx=9*j+3*a
      v.copy(at)
      if(a===2)v.add(tip)
      else v.addScaledVector(across,a?1:-1)
      v.toArray(points,idx);normal.toArray(normals,idx)
      const shade=tone*(a===2?1.558:.68)
      color[idx]=shade;color[idx+1]=shade;color[idx+2]=shade
    }
  }
  for(const [name,data] of [['position',points],['normal',normals],['color',color]])
    hair.setAttribute(name,new T.BufferAttribute(data,3))
  hair.setAttribute('uv',new T.BufferAttribute(new Float32Array(count*6),2))
  // The surface is already in the cap coordinate system after kit.add.
  k.add(hair,mat,0,0,0)
}

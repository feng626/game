import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {stuffing} from './steamer.js'
const {sin,cos,abs,PI,max,sqrt}=Math

// Opposite sides of a round wrapper meet in a pleated seam. Closing the
// crescent from one end keeps the far side open while the hand is moving.
export function pastry(c,parent){
  const k=c.kit(parent,-.087,.063,.064)
  stuffing(k,0,.032,0,.063,.048,880)
  const root=k.finish()
  const nx=64,ny=36
  const g=new T.PlaneGeometry(1,1,nx,ny),p=g.attributes.position
  const colors=new T.Float32BufferAttribute(new Float32Array(p.count*3),3)
  g.setAttribute('color',colors)
  const cloth=new T.Mesh(g,c.std({vertexColors:true,roughness:.88,side:T.DoubleSide,
    normalMap:c.tex.wear,normalScale:new T.Vector2(.096,.113)}))
  cloth.name='dough wrapper'
  cloth.frustumCulled=false
  cloth.castShadow=cloth.receiveShadow=true
  root.add(cloth)
  p.setUsage(T.DynamicDrawUsage)
  let previous=-1
  function fold(progress){
    if(previous===progress)return
    previous=progress
    for(let i=0;i<=nx;i++){
      const u=2*i/nx-1,r=sqrt(max(0,1-u*u))
      const f=clamp(progress*1.49-(u+1)*.237)
      const t=f*f*(3-2*f)
      for(let j=0;j<=ny;j++){
        const v=j*2/ny-1,d=abs(v)
        const wave=sin(u*PI*6.23+.46*sin(d*7+u*2.241))
        const pleat=t*r*wave*d**4
        const x=u*(.153-.026*t)+.0038*pleat
        const h=.002+.111*t*r*(.5-.5*cos(PI*d))+.023*t*u*u+.0024*pleat
        const half=.0037*(1-v*v)
        const fold=Math.sign(v)*(.068*sin(PI*d)*(1+.264*sin(PI*2*d))+.0021*d)
        const z=r*(.14*v*(1-t)+fold*t)-.034*t*u*u+.007*pleat
        const ao=.946-.162*(1-d*d)*(1-u*u)-.147*pleat*pleat-.091*t+.049*wave*t*d
        colors.setXYZ(j*(nx+1)+i,ao,ao*.85,ao*.656)
        p.setXYZ(j*(nx+1)+i,x,h+half*(1-t),z)
      }
    }
    p.needsUpdate=colors.needsUpdate=true;g.computeVertexNormals()
  }
  fold(0)
  return {root,fold}
}

// The stitched channel follows the same phase as the compressed cotton.
// Texture coordinates stay fixed on the arm when it turns or reaches out.
const jackets=new WeakMap()
function jacket(c){
  if(jackets.has(c))return jackets.get(c)
  const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.88,
    normalMap:c.tex.wear,normalScale:new T.Vector2(.345,.294)})
  mat.onBeforeCompile=s=>{
    s.uniforms.weft={value:c.tex.height}
    s.fragmentShader='uniform sampler2D weft;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 q=vNormalMapUv;
      float angle=6.2831853*q.x;
      vec2 p=(.728+.272*q.y)*vec2(sin(angle),cos(angle));
      float y=q.y-.5;
      float band=(20.2*y+.228*cos(4.*p.y+2.*p.x)+.196*cos(12.*y*p.x+7.*p.y))/3.14159265;
      float joinDist=abs(fract(band)-.5);
      float pad=max(.004,.58*fwidth(band));
      float cuff=1.-smoothstep(.041,.056,q.y);
      float closeUp=1.-smoothstep(.015,.087,pad);
      float groove=1.-smoothstep(.016-pad,.016+pad,joinDist);
      float fell=1.-smoothstep(.011-pad,.011+pad,abs(joinDist-.046));
      float lengthways=abs(fract(q.x*4.+.067*sin(8.*y)+.167)-.5);
      float seam=1.-smoothstep(.007,.026,lengthways);
      float flannel=texture2D(weft,q*vec2(2.,3.2)).r-.47;
      float lint=texture2D(weft,q*vec2(6.,8.)).r-.48;
      vec2 yarn=q*vec2(164.,203.)+vec2(.12*flannel,.33*sin(6.283185*band));
      float across=6.2831853*(yarn.x+.5*yarn.y);
      float thread=(.61*cos(across)+.39*sin(yarn.y*6.283185))*
        (1.-smoothstep(.23,.72,max(fwidth(yarn.x),fwidth(yarn.y))));
      float rib=cos(q.x*452.389)*(1.-smoothstep(.28,.89,fwidth(q.x)*72.));
      float bite=.5-.5*cos(q.x*502.6548+.87*flannel);
      float tufts=smoothstep(.38,.48,lint)*.12;
      diffuseColor.rgb*=clamp(.981+.395*flannel+.39*lint+.192*thread+.219*rib*cuff,.55,1.49);
      diffuseColor.rgb*=1.-.444*groove-.26*seam+.125*fell;
      diffuseColor.rgb+=vec3(.081,.071,.044)*fell*closeUp*bite*(1.-cuff)+tufts*vec3(.4,.426,.393);
    `)
  }
  jackets.set(c,mat)
  return mat
}

// A tapered, quilted sleeve between two moving joints. A single geometry
// follows the segment, with no per-frame mesh allocation.
export function quiltedSleeve(parent,width,c){
  const g=new T.CylinderGeometry(1,.728,1,32,94)
  const pos=g.attributes.position,col=new T.Float32BufferAttribute(new Float32Array(pos.count*3),3)
  const fabric=new T.Color()
  for(let i=0;i<pos.count;i++){
    const y=pos.getY(i),x=pos.getX(i),z=pos.getZ(i)
    const seam=sin(y*20.2+.228*cos(4*z+2*x)+.196*cos(12*y*x+7*z))**12
    const t=Math.atan2(x,z)
    const crease=cos(7.83*t-18*y)+.4*cos(12*t+56*y)
    const s=1+.027*sin(y*43+x*3)+.027*crease-.102*seam
    pos.setXYZ(i,pos.getX(i)*s,y,pos.getZ(i)*s)
    fabric.setHex(y<-.449?0x332f26:0x49513d).multiplyScalar(.867-.386*seam+.082*crease)
    col.setXYZ(i,fabric.r,fabric.g,fabric.b)
  }
  g.setAttribute('color',col)
  g.computeVertexNormals()
  const sleeve=new T.Mesh(g,jacket(c))
  sleeve.receiveShadow=true
  const up=new T.Vector3(0,1,0),axis=new T.Vector3()
  parent.add(sleeve)
  return (a,b)=>{
    sleeve.visible=!!a
    if(!a)return
    axis.subVectors(b,a)
    sleeve.position.addVectors(a,b).multiplyScalar(.5)
    sleeve.scale.set(width,axis.length()+.047,width)
    sleeve.quaternion.setFromUnitVectors(up,axis.normalize())
  }
}

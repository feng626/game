import * as T from 'three'
import {clamp,noise} from '../snow/ice.js'
const {PI,sin,cos,abs,exp,sqrt}=Math
const V=(...p)=>new T.Vector3(...p)
const bell=(x,y=0)=>exp(-x*x-y*y)
const fade=(a,b,x)=>{const t=clamp((x-a)/(b-a));return t*t*(3-2*t)}
const russet=new T.Color(0x9e531f),saddle=new T.Color(0x482713),flax=new T.Color(0xf5d19c)
const gold=new T.Color(0xce8539),dark=new T.Color(0x271a17),black=new T.Color(0x150f0f)

export function coat(c,tex){
  const m=c.std({vertexColors:true,roughness:.907})
  m.onBeforeCompile=s=>{
    s.uniforms.coatGrain={value:tex.height}
    s.vertexShader='varying vec2 furUV;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nfurUV=uv;')
    s.fragmentShader='varying vec2 furUV;uniform sampler2D coatGrain;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 uvF=furUV*vec2(1.747,.758);
      float knot=texture2D(coatGrain,uvF*.483).r;
      float hair=texture2D(coatGrain,uvF*vec2(1.63,.371)+knot*.046).r;
      float fibre=texture2D(coatGrain,uvF*vec2(3.53,.773)+vec2(.034*hair,.03*knot)).r;
      float along=furUV.x*6.28318+.017*knot+.014*hair+.005*sin(furUV.y*37.+furUV.x*83.);
      float lines=.137*sin(638.*along)+.116*cos(217.*along+fibre*4.);
      lines*=1.-smoothstep(.004,.021,fwidth(along));
      diffuseColor.rgb*=.274+.77*hair+.52*fibre+.156*knot+lines;
    `).replace('#include <normal_fragment_maps>',`
      #include <normal_fragment_maps>
      vec2 relief=vec2(dFdx(fibre),dFdy(fibre))*.194+vec2(dFdx(hair),dFdy(hair))*.231;
      normal=normalize(normal+vec3(relief,0.));
    `).replace('#include <opaque_fragment>',`
      float edge=1.-abs(dot(normal,normalize(vViewPosition)));
      outgoingLight+=diffuseColor.rgb*.331*edge*edge;
      #include <opaque_fragment>`)
  }
  return m
}

// Cross sections in metres, along the spine (or the long axis of a limb).
// Smooth the changes in width and in the upper and lower silhouettes
// independently so the haunch and the breast belong to one surface.
function section(profile,s,values){
  const u=s*(profile.length-1),i=Math.min(profile.length-2,u|0),t=u-i
  const a=profile[Math.max(0,i-1)],b=profile[i],c=profile[i+1],d=profile[Math.min(i+2,profile.length-1)]
  for(let j=0;j<4;j++){
    const m=(c[j]-a[j])*.5,n=(d[j]-b[j])*.5
    values[j]=b[j]+(c[j]-b[j])*t*t*(3-2*t)+t*(1-t)*(m*(1-t)-n*t)
  }
}
function shape(k,fleece,profile,paint,columns,rows,limb=false){
  const mesh=new T.PlaneGeometry(1,1,columns,rows),p=mesh.attributes.position
  const c=new T.BufferAttribute(new Float32Array(p.count*3),3),tint=new T.Color()
  const sample=[]
  for(let j=0;j<=rows;j++){
    const u=j/rows
    section(profile,u,sample)
    const [z,width,low,high]=sample
    for(let i=0;i<=columns;i++){
      const a=i*2*PI/columns,b=cos(a),l=sin(a),index=j*(columns+1)+i
      const x=width*l,y=low+(1+b)*.5*(high-low)
      const d=noise(x*44,y*53,z*41)
      const hair=.00173*d+.00142*sin(13*a+23*u)+.00109*cos(27*a-15*u)
      const radius=clamp(width*63)
      const end=j===0||j===rows
      const X=end?0:x+l*hair*radius,Y=end?(high+low)*.5:y+b*hair*radius
      if(limb)p.setXYZ(index,X,-z,Y)
      else p.setXYZ(index,X,Y,z)
      paint(tint,x,y,z,b,l,d)
      tint.multiplyScalar(.927+.16*d+.057*sin(22*a+2.61*z))
      c.setXYZ(index,tint.r,tint.g,tint.b)
    }
  }
  mesh.setAttribute('color',c);mesh.computeVertexNormals()
  // Join the seam down the centre of the coat without welding its UVs.
  const n=mesh.attributes.normal,normal=V(),end=V()
  for(let j=0;j<=rows;j++){
    const a=j*(columns+1),b=a+columns
    normal.fromBufferAttribute(n,a).add(end.fromBufferAttribute(n,b)).normalize()
    n.setXYZ(a,normal.x,normal.y,normal.z);n.setXYZ(b,normal.x,normal.y,normal.z)
  }
  k.add(mesh,fleece,0,0,0)
}
export function chest(k,m){
  shape(k,m,[
    [-.422,.006,.048,.056],[-.39,.081,-.051,.127],[-.345,.122,-.108,.16],
    [-.292,.146,-.137,.176],[-.221,.137,-.124,.17],[-.147,.126,-.11,.159],
    [-.085,.128,-.123,.161],[-.009,.135,-.157,.161],[.051,.148,-.185,.166],
    [.129,.16,-.22,.18],[.213,.165,-.229,.231],[.284,.163,-.201,.294],
    [.349,.145,-.134,.31],[.395,.117,-.059,.289],[.429,.084,.013,.259],
    [.453,.041,.072,.199],[.458,.003,.126,.133]
  ],(c,x,y,z,b,l,d)=>{
    const back=fade(.31,.974,b+d*.111)*fade(.271,-.035,z)
    const white=fade(.08,.52,-b+d*.14)*fade(-.018,.309,z)
    const breast=fade(.295,.421,z)*fade(.122,.052,abs(x)+y*.116)
    c.copy(gold).lerp(russet,.27+.21*sin(z*15)).lerp(saddle,.719*back)
    c.lerp(flax,.956*Math.max(white,breast)).multiplyScalar(.641+.289*b+.231*breast)
    c.multiplyScalar(1-.393*bell((y-.149)/.053,(z-.401)/.113))
  },55,61)
}
export function coatLeg(k,m,front,low){
  const tip=front?.027:-.079
  const shape1=front?[
    [-.125,.023,-.047,.032],[-.082,.068,-.084,.068],[-.021,.073,-.092,.079],
    [.066,.064,-.094,.047],[.137,.052,-.092,.016],[.207,.045,-.089,.002],[.239,.023,-.061,-.028]
  ]:[
    [-.111,.027,-.042,.04],[-.084,.066,-.093,.087],[-.016,.082,-.117,.117],
    [.06,.081,-.09,.154],[.142,.065,-.027,.145],[.209,.048,.022,.12],[.244,.021,.042,.086]
  ]
  const shape2=[
    [-.045,.027,-.026,.021],[.009,.046,-.05,.044],[.087,.038,tip*.6-.042,tip*.6+.037],
    [.143,.035,tip-.036,tip+.032],[.179,.033,tip-.031,tip+.038],[.212,.035,tip-.017,tip+.062],[.243,.021,tip+.001,tip+.064]
  ]
  shape(k,m,low?shape2:shape1,(c,x,y,z,b,l,d)=>{
    const sock=low?fade(front?.041:.113,front?.149:.196,z-.023*d):0
    c.copy(gold).lerp(russet,.279-.154*b).lerp(flax,sock)
    const shadow=low?fade(-.026,.077,z):fade(-.055,.163,z)
    c.multiplyScalar(.46+.311*shadow+.154*b)
  },18,18,true)
}
export function toes(k){
  k.ball(0,.004,-.004,.044,.034,.059,0xdca770,14)
  for(let j=-1;j<=1;j++){
    const z=.039-.011*abs(j)
    k.ball(.024*j,-.01,z,.018,.022,.029,0xcb9c65,11)
    k.ball(.025*j,-.019,z+.024,.006,.007,.009,0x533322,7)
    k.ball(.023*j,-.027,z-.007,.014,.005,.016,0x543429,8)
  }
}
export function brush(k,m){
  const curve=new T.CatmullRomCurve3([
    [0,0,0],[0,.063,-.117],[.019,.196,-.176],[.032,.293,-.138],
    [.073,.349,-.047],[.118,.324,.052],[.139,.268,.103],[.133,.203,.091]
  ].map(x=>V(...x)))
  const g=new T.TubeGeometry(curve,47,1,19)
  const p=g.attributes.position,colors=new T.BufferAttribute(new Float32Array(p.count*3),3)
  const tint=new T.Color()
  for(let j=0;j<48;j++){
    const u=j/47,src=curve.getPointAt(u)
    for(let i=0;i<20;i++){
      const index=j*20+i,a=i*2*PI/19
      const r=(.045+.021*sin(PI*u))*(1-.953*fade(.706,1,u))*(1+.082*sin(8*a+u*16))
      const v=V().fromBufferAttribute(p,index).sub(src).multiplyScalar(r).add(src)
      p.setXYZ(index,v.x,v.y,v.z)
      tint.copy(russet).lerp(gold,.73*u).lerp(flax,fade(.624,.832,u+.037*sin(a*7)))
      tint.multiplyScalar(.72+.16*cos(a))
      colors.setXYZ(index,tint.r,tint.g,tint.b)
    }
  }
  g.setAttribute('color',colors)
  g.computeVertexNormals();k.add(g,m,0,0,0)
}
const skull=[
  [-.142,.005,0,.013],[-.11,.079,-.059,.093],[-.061,.119,-.094,.143],
  [.002,.144,-.109,.163],[.061,.143,-.101,.148],[.101,.12,-.08,.119],
  [.132,.099,-.068,.088],[.157,.08,-.064,.049],[.178,.071,-.068,.031],
  [.206,.066,-.074,.026],[.246,.06,-.076,.02],[.277,.048,-.066,.014],
  [.295,.029,-.053,.006],[.303,.004,-.036,-.023]
]
const sample=[]
function surface(x,y){
  let low=.294,high=.881
  for(let j=0;j<12;j++){
    const v=(low+high)*.5
    section(skull,v,sample)
    const [,w,b,t]=sample
    if((x/w)**2+((2*y-b-t)/(t-b))**2<=1)low=v
    else high=v
  }
  return sample[0]
}
export function mask(k,m){
  shape(k,m,skull,(c,x,y,z,b,l,d)=>{
    const a=abs(x)
    c.copy(gold).lerp(russet,.74*fade(.137,.052,z))
    const beard=fade(-.004,-.062,y+.015*d)*fade(-.046,.071,z)
    const cheek=fade(.087,.135,a)*fade(.067,.026,y+.013*d)
    c.lerp(flax,.93*Math.max(beard,cheek))
    c.lerp(saddle,.635*bell((a-.049)/.025,(y+.012)/.018)*fade(.177,.241,z))
    c.lerp(russet,.53*bell(x/.042,(y-.016)/.019)*fade(.075,.196,z))
    const eye=bell((a-.06)/.035,(y-.047-.213*(a-.06))/.024)
    const brow=bell((a-.065)/.026,(y-.082)/.017)
    if(z>.073)c.lerp(dark,.938*eye).lerp(flax,.537*brow)
    c.lerp(black,.66*fade(.237,.299,z))
    c.multiplyScalar(.792+.224*b-.301*fade(.149,.02,z)*fade(.017,-.117,y))
  },61,66)
}
export function sockets(c,h){
  const root=c.kit(h,0,.045,0)
  const lens=c.std({color:0x422416,roughness:.218})
  for(const side of [-1,1]){
    // Follow the sloping eye socket across the brow, including both
    // corners. A dark wet rim remains when the lids almost close.
    const g=new T.PlaneGeometry(1,1,22,8),p=g.attributes.position
    for(let i=0;i<p.count;i++){
      const u=p.getX(i)*2,v=p.getY(i)*2
      const x=.059+.023*u,y=.045+u*.004+v*(1-u*u)*.013
      const z=surface(x,y)+.0037+(1-u*u)*(1-v*v)*.005
      p.setXYZ(i,x*side,y-.045,z)
    }
    g.computeVertexNormals()
    const eye=c.std({color:0x241612,roughness:.16,side:T.DoubleSide})
    root.add(g,eye,0,0,0)
    const z=surface(.059,.045)
    root.ball(.059*side,0,z+.007,.011,.011,.006,lens,15)
    root.ball(.058*side,.0002,z+.012,.007,.008,.004,0x120e0b,14)
    root.ball(.058*side-.004,.005,z+.016,.0024,.0026,.002,0xf9ffff,9)
  }
  return root.finish()
}
export function ears(k,m,side){
  const mesh=new T.PlaneGeometry(1,1,30,19)
  const p=mesh.attributes.position,col=new T.BufferAttribute(new Float32Array(p.count*3),3),tint=new T.Color()
  for(let i=0;i<p.count;i++){
    const a=p.getX(i)*2*PI,u=p.getY(i)+.5,x=sin(a),z=cos(a)
    const taper=1-u
    const width=.056*taper+.004+.006*sin(u*PI)
    const y=u*.156-.041
    p.setXYZ(i,width*x+side*(.009+.038*u),y,z*(.003+.021*taper)-.023*u+.017*x*x*taper)
    const inner=fade(.53,.931,z)*fade(.08,.439,u)*fade(.91,.821,u)
    tint.copy(russet).lerp(saddle,.26+.47*u).lerp(dark,.884*inner)
    tint.lerp(flax,.12*abs(x))
    col.setXYZ(i,tint.r,tint.g,tint.b)
  }
  mesh.setAttribute('color',col);mesh.computeVertexNormals()
  k.add(mesh,m,0,0,0)
}

import * as T from 'three'
import {skinDetail} from './complexion.js'
import {eyeline} from './eyeline.js'
import {clamp,noise} from '../snow/ice.js'

const {abs,sin,cos,PI,pow,exp,sqrt}=Math
const bell=(x,y)=>exp(-x*x-y*y)
const mix=(a,b,t)=>a+(b-a)*t
const mm=.001
const tones=[0xbe8360,0xb5795e,0xe0a780,0xc38a69,0xe5a781,0xe0a37b]
// Cross sections in millimetres, measured up from the cheekbones.
// Each section gives half width, front and back. The chin projects forward.
const sections=[
  [-112,1,64,62],[-109,19,84,49],[-102,34,93,18],[-90,51,96,-16],
  [-75,64,96,-41],[-53,72,104,-68],[-24,81,109,-89],[-4,84,110,-97],
  [19,85,110,-102],[38,84,112,-103],[63,85,110,-97],[82,82,103,-89],
  [107,69,86,-74],[126,44,60,-46],[136,1,8,7]
]
function profile(y,n){
  let i=0
  while(i<sections.length-2&&sections[i+1][0]<y)i++
  const a=sections[i],b=sections[i+1],l=sections[Math.max(0,i-1)],r=sections[Math.min(sections.length-1,i+2)]
  const len=b[0]-a[0],f=clamp((y-a[0])/len)
  const u=(b[n]-l[n])*len/(b[0]-l[0]),v=(r[n]-a[n])*len/(r[0]-a[0])
  return mix(a[n],b[n],f*f*(3-2*f))+f*(1-f)*((1-f)*u-f*v)
}
// At the top of the skull the two profiles meet. Continue the temples
// towards that midpoint as the sections close instead of extending the
// full jaw depth through the tips of the hair.
function centreAt(y,front,back){
  const t=clamp((y-64)/59)
  const base=front-100*clamp((y+124)/65)
  if(!t)return base
  return mix(base,(front+(back??profile(y,3)))*.5,t*t*(3-2*t))
}

function features(who){
  const woman=who===2||who===4
  const age=[.73,.4,.76,1,.35,.085][who]
  const broad=[.978,.945,1.037,1.01,.972,.931][who]
  const eye=[32,30.5,32.4,32.7,31,31.8][who]
  const jaw=[1.064,.961,.944,.997,.891,.909][who]
  const tip=[1.071,.962,.814,.951,.873,.868][who]
  const bridge=[1.08,.957,.85,.986,.838,.891][who]
  const wing=[.89,.921,.968,1.107,.918,.967][who]
  const chin=[9.8,13.4,17.25,14.57,16.41,11.72][who]
  const cheek=[.77,.946,1.24,1.086,1.29,1.04][who]
  const hollow=[3.2,1.84,.126,1.66,.447,.976][who]
  const slit=[.87,.982,.819,.861,1.042,1.014][who]
  const tilt=[.913,1.14,-.461,.532,1.735,1.33][who]
  const lip=[.981,.955,.941,1.056,1.026,.994][who]
  function width(y){
    const width=profile(y,1)*mix(broad,1,clamp((y+7)/62))
    return width*mix(1,jaw,clamp((-y-17)/73))
  }
  function depth(x,y,r=width(y),front=profile(y,2)){
    const t=clamp(x/r,-1,1),a=abs(x),u=a-eye
    const scale=clamp(1-t*t)
    // Rounded bridge, nostril wings, orbital sockets, fat pads and the
    // crease between cheek and upper lip belong to a single continuous skin.
    let dz=(8.37+1.73*woman)*cheek*bell((a-43)/26,(y+9)/21)
    dz+=2.46*cheek*bell((a-37)/16,(y+24)/14)-hollow*bell((a-54)/14,(y+37)/24)
    dz+=(7.7-woman*1.5)*bell(u/23,(y-33)/9)-8.55*bell(u/19,(y-15)/11)
    dz+=3.66*bell(u/15,(y-13)/5.4)+2.5*bell(u/16,(y-5.1)/3.9)
    dz+=bridge*14.2*bell((x+.774*sin(y*.074+who))/11.42,(y-3)/27)
    dz+=tip*(20.79*bell(a/12.74,(y+14.6)/11.27)+7.21*bell(a/4.4,(y+22.75)/5.42))
    dz+=14.36*bell((a-12.1*wing)/6.48,(y+18.43+.48*x/16)/6.48)
    dz-=3.79*bell((a-9.3*wing)/3.9,(y+22.3)/2.78)
    dz+=7.1*bell(a/26,(y+41)/15)-2.9*bell(a/3.7,(y+32)/6.6)
    dz+=(6.84+3.7*(jaw-.96))*bell(a/24,(y+83)/19)-2.1*bell(a/21,(y+63)/5.774)
    dz+=(1.43+1.92*age)*bell((a-39)/16,(y+55)/22)-1.2*bell(a/3.8,(y+88)/9)
    dz+=age*(1.22*bell(u/14,(y-2.12)/3.27)-2.34*bell((a-56)/14,(y+41)/23))
    dz-=2.01*bell((a-18)/3.7,(y+20.1)/5.82)+1.33*bell((a-25.1)/3.72,(y+46.3)/5.97)
    dz-=(.973+age*1.544)*bell((a-31+(y+42)*.366+.007*(y+42)**2)/4.29,(y+40)/20)
    dz+=1.6*sin(.044*x)*cos(.029*y+who)
    dz+=1.19*bell((x-26)/37,(y+25)/31)-.673*bell((x+44)/26,(y-15)/17)
    const centre=centreAt(y,front)
    return centre+(front-centre)*pow(scale,.434+.052*clamp((-y-14)/65))+dz*scale
  }
  return {age,eye,woman,width,depth,who,chin,slit,tilt,lip,wing}
}

function layer(parent,geo,mat,cast=true){
  const mesh=new T.Mesh(geo,mat)
  mesh.castShadow=cast;mesh.receiveShadow=true
  mesh.userData.visualOnly=true
  parent.add(mesh)
  return mesh
}

// Comb the hair along the same cross sections as the face. The swept
// hairline, part, grey temples and irregular ends survive a head turn.
export function crown(c,head,who){
  const {width,depth,age}=features(who)
  const {cos,sin}=Math,part=who===2?-.17:who===3?.12:.53
  const g=new T.PlaneGeometry(1,1,144,31),v=g.attributes.position,tint=triples(v.count)
  const root=new T.Color([0x3b312e,0x271e19,0x302524,0x52443b,0x251816,0x201a19][who])
  const grey=new T.Color(0x978e83),strand=new T.Color()
  for(let i=0;i<v.count;i++){
    const a=v.getX(i)*PI*2,u=.5+v.getY(i),z=cos(a),f=sin(a)
    const temples=bell((abs(a)-1.196)/.31,0)
    const start=-47+64*clamp(z+.682)+(48+23*age)*clamp(1.32*z-.042)-24*temples
      +6.13*bell((a-part)/.16,0)+3.28*sin(8*a+who)+.961*sin(47*a)
      +[5,-9,-3,7,1,-8][who]+8.7*age*bell((abs(a)-.72)/.33,0)
    const sweep=[-.24,.14,.39,-.28,.23,-.124][who]
    const phi=a+(sweep-.42*f)*sin(u*PI)
    const flow=.583*sin(44*a+1.2*u)+.353*cos(63*a-3*u)+.219*sin(12*a-6*u)
    const parting=bell((a-part)/.074,u*.71)
    const arc=sin(u*PI*.5)
    const y=start+(135.97-start)*arc,r=width(y),front=profile(y,2),back=profile(y,3)
    const rx=sin(phi),rz=cos(phi),x=rx*r
    const mid=centreAt(y,front,back)
    const base=rz>=0?depth(x,y,r,front):mid+(back-mid)*pow(-rz,.89)
    const w=1-pow(u,7),curve=sin(u*PI*.61),bulk=(who===2?16:8)*(1.23-.431*age)
    const lift=2.9+bulk*curve+1.346*flow-2.94*parting
    const l=clamp(.718*(age-.32)+.45*temples+.104*sin(65*a)-.56*u-.076)
    strand.copy(root).lerp(grey,l*l).multiplyScalar(.845+.382*flow+.241*curve-.38*parting)
    tint.setXYZ(i,strand.r,strand.g,strand.b)
    const height=arc*(3+bulk)+w*(2.3*flow-4.73*parting+4.6*curve)
    v.setXYZ(i,mm*(x+rx*lift*w+4*(1-w)),mm*(y+height),
      mm*(base+rz*lift*w-4*(1-w)))
  }
  g.computeVertexNormals();g.setAttribute('color',tint)
  const mat=c.std({vertexColors:true,roughness:.734,side:T.DoubleSide})
  mat.onBeforeCompile=s=>{
    s.vertexShader='varying vec2 comb;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncomb=uv;')
    s.fragmentShader='varying vec2 comb;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      float line=comb.x*6.283185+.004*sin(comb.y*7.+comb.x*50.);
      float strand=sin(line*267.)+.68*cos(line*467.+.71*sin(86.*line));
      float clump=cos(line*124.+sin(38.*line));
      float root=1.-smoothstep(.003,.067,comb.y);
      diffuseColor.rgb*=1.-root*(.364-.194*clump);
      diffuseColor.rgb*=1.+.097*clump*(1.-smoothstep(.011,.029,fwidth(line)))+
        .177*strand*(1.-smoothstep(.004,.01,fwidth(line))); `)
  }
  layer(head,g,mat)
}
function relief(geo,targets){
  geo.computeVertexNormals()
  geo.morphAttributes.position=targets
  geo.morphTargetsRelative=true
}
function triples(n){return new T.BufferAttribute(new Float32Array(n*3),3)}

function dermis(c,head,who,face,tex,compact,expression){
  const {age,woman,depth,width,eye}=face
  const nx=compact?68:132
  const geometry=new T.PlaneGeometry(1,1,nx,compact?51:99)
  const p=geometry.attributes.position,col=triples(p.count),jaw=triples(p.count),smile=triples(p.count)
  const tint=new T.Color(tones[who])
  const warm=new T.Color(0xc75642),color=new T.Color()
  let r,front,back
  for(let i=0;i<p.count;i++){
    const u=2*p.getX(i),theta=PI*(.467*u+.533*u*u*u),y=(p.getY(i)+.5)*248-112
    if(!(i%(nx+1))){r=width(y);front=profile(y,2);back=profile(y,3)}
    const x=r*sin(theta),a=abs(x),v=cos(theta),f=clamp(v*4.2)
    const middle=centreAt(y,front,back)
    const z=v>=0?depth(x,y,r,front):middle+(back-middle)*pow(-v,.89)
    const pad=bell(a/48,(y+73)/43)*clamp((-y-38)/26)*f
    const low=clamp((-y-57)/55)
    const jawline=y+face.chin*low*low*(1.78-.78*low)
    p.setXYZ(i,mm*x,mm*jawline,mm*z);jaw.setXYZ(i,x*-.000033*pad,-.0104*pad,-.0032*pad)
    const cheek=bell((a-47)/22,(y+11)/16),tip=bell(a/15,(y+16)/12)
    const corner=bell((a-28)/15,(y+44)/10)
    const gather=bell((a-37)/17,(y+23)/14)
    smile.setXYZ(i,mm*Math.sign(x)*2.17*corner*f,mm*f*(2.63*cheek+3.42*corner+1.55*gather),mm*f*(1.97*cheek-.79*corner+1.03*gather))
    const socket=bell((a-eye)/21,(y-15)/11)
    const underNose=bell(a/17,(y+23.6)/5.13)
    const nasalFold=bell((a-14.5+y*.116)/5.67,(y+8.61)/12.5)
    const fold=bell((a-31+(y+42)*.366+.007*(y+42)**2)/3.48,(y+40)/20)
    const brow=bell((a-34)/22,(y-34)/6.5)
    const bags=bell((a-eye)/16,(y-4)/3.7)
    const highlight=.187*cheek+.391*tip+.437*bell(a/7,(y-4)/24)+.146*brow
    const occlusion=.527*socket+.767*underNose+(.078+.145*age)*fold+.261*nasalFold+
      .226*bell((a-15.3)/7.89,(y-7.8)/18.12)+.169*bags+
      .29*bell(a/24,(y+59)/7)+.194*bell((a-26)/4.7,(y+45)/5.2)+.716*bell(a/55,(y+107)/17)
    const shade=(.351+.651*clamp(v+.063))*(1-.509*clamp((y-40)/30))
    const freckles=.045*noise(x*.14,y*.16,who+1)+.022*noise(x*.31,y*.32,who+2)
    color.copy(tint).lerp(warm,f*(.548*cheek+.396*tip+brow*.068+.191*bags))
    color.multiplyScalar(shade*Math.max(.111,1+freckles+f*(highlight-occlusion)))
    col.setXYZ(i,color.r,color.g,color.b)
  }
  geometry.setAttribute('color',col)
  relief(geometry,[jaw,smile])
  const skin=c.std({vertexColors:true,roughness:.591})
  skin.onBeforeCompile=s=>{
    s.uniforms.complexion={value:new T.Vector4(eye,age,woman?1:0,who===3?1:0)}
    s.uniforms.muscle={value:expression}
    s.uniforms.fleck={value:skinDetail()}
    s.uniforms.card={value:new T.Vector4(who*.3142,who*.1271,face.wing,[.973,1.114,.731,1.059,.693,.813][who])}
    s.vertexShader='varying vec3 cheek;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncheek=position*1000.;')
    s.fragmentShader=`varying vec3 cheek;
      uniform vec4 complexion,card;
      uniform vec3 muscle;
      uniform sampler2D fleck;
      float smudge(vec2 d){return exp(-dot(d,d));}
      float edgeLine(float d,float r){float df=clamp(fwidth(d)*.4,.16,3.);return 1.-smoothstep(r-df,r+df,abs(d));}
      `+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec3 skinBase=diffuseColor.rgb;
      float a=abs(cheek.x), y=cheek.y, v=a-complexion.x;
      float age=complexion.y, woman=complexion.z;
      vec2 st=card.xy+vec2(cheek.x+.34*sign(cheek.x)*(115.-cheek.z),y+.06*cheek.z)/216.;
      vec4 patchOfSkin=texture2D(fleck,st);
      float p=patchOfSkin.b,fine=patchOfSkin.r;
      float hair=texture2D(fleck,vec2(a-y*.51,y)*vec2(.012,.00273)+card.xy).r;
      // Eyebrows thicken at the nose, taper over the temple and have uneven tips.
      float x=(a-35.7)/26.;
      float lift=(cheek.x<0.?muscle.x:muscle.y)*(1.-.47*x);
      float brow=31.09+woman*1.16+(3.24+woman*1.97)*(1.-x*x)+1.23*x-2.31*max(0.,x-.335)+lift;
      brow+=.717*sin(12.*card.x+sign(cheek.x)+x*2.)-.745*age;
      float thickness=max(0.,(3.52-.41*woman)*card.w*(1.-.682*x*x-.242*x));
      float arch=edgeLine(y-brow+(hair-.5)*2.6+.42*sin(a*.67),thickness+fine-.4);
      arch*=smoothstep(8.,17.,a)*(1.-smoothstep(50.,64.,a));
      vec3 browColor=mix(vec3(.021,.012,.009),vec3(.094,.058,.043),age*hair);
      float hairline=sin(a*3.34-y*3.57+hair*8.+x*5.)*(1.-smoothstep(.36,1.01,fwidth(a)));
      float fuzz=smoothstep(.45,.73,fine)*edgeLine(y-brow,thickness+1.5)*(1.-smoothstep(.87,1.043,abs(x)));
      float thicknessFalloff=smoothstep(.18,.87,hair);
      diffuseColor.rgb=mix(diffuseColor.rgb,browColor,clamp(arch*(.969-.16*fine+.078*hairline-.058*thicknessFalloff)+.369*fuzz,0.,1.));
      float cut=15.8+v*.069-.026*v*v;
      float lid=edgeLine(y-cut-8.1+muscle.z*2.8,.487)*smudge(vec2(v/16.,0.));
      float crease=edgeLine(y-3.-.022*v*v-v*.074,.466)*smudge(vec2(v/17.,0.));
      float squint=smudge(vec2((v-21.)/7.,(y-14.)/9.))*(edgeLine(y-17.-.23*(v-15.),.43)+
        edgeLine(y-14.+.16*(v-15.),.38)+.7*edgeLine(y-13.+.49*(v-15.),.36));
      float fold=edgeLine(a-31.+(y+42.)*.366+.007*(y+42.)*(y+42.),.655)*smudge(vec2(0.,(y+41.)/18.));
      float line=lid*.413+crease*(.21+.18*age)+age*(.31*squint+.38*fold);
      float browLine=edgeLine(y-53.+.0017*a*a-sin(a*.23)*.57,.5)*smudge(vec2(a/35.,0.));
      float second=edgeLine(y-46.6+.0013*a*a+sin(a*.27)*.56,.43)*smudge(vec2(a/38.,0.));
      float frown=edgeLine(a-5.7-.11*(y-33.)-.54*p,.55)*smudge(vec2(0.,(y-36.)/6.83));
      diffuseColor.rgb*=1.-min(.68,line+age*(.236*browLine+.187*second+.349*frown));
      float hole=smudge(vec2((a-9.9*card.z)/4.41,(y+22.7-.372*(a-10.)) / 1.887));
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.071,.018,.01),smoothstep(.08,.73,hole)*.867);
      float beard=(1.-woman)*smoothstep(33.-.39*a,63.-.21*a,-y)*(1.-smudge(vec2(a/29.,(y+44.)/14.)));
      beard*=smoothstep(.04,.68,age+.16)*(1.-smoothstep(50.,79.,a));
      diffuseColor.rgb*=1.-beard*(vec3(.137,.076,.032)+.642*patchOfSkin.g);
      float stache=smudge(vec2((a-11.8)/12.87,(y+35.7+.242*(a-12.))/5.92));
      vec3 fibre=vec3(.022,.013,.011)+.138*pow(hair,2.);
      float roots=smoothstep(.08,.719,stache+.097*(p-.5)+.166*(hair-.5));
      diffuseColor.rgb=mix(diffuseColor.rgb,fibre,roots*(1.-woman)*(.167*age+.77*complexion.w));
      float sunspots=smudge(vec2((a-48.)/23.,(y+6.)/23.))*patchOfSkin.a*(.403+.243*age);
      diffuseColor.rgb*=.824+.273*p+.094*fine-(.291+.391*age)*sunspots;
      diffuseColor.rgb+=vec3(.105,-.038,-.032)*(p-.5);
      diffuseColor.rgb=max(vec3(.009),diffuseColor.rgb);
      float nearSkin=1.-smoothstep(.69,2.05,length(fwidth(cheek.xy)));
      float pores=fine-.5-.122*patchOfSkin.g;
      float winterFlush=smudge(vec2((a-49.)/25.,(y+14.)/16.))+.63*smudge(vec2(a/14.,(y+15.)/9.));
      diffuseColor.rgb*=vec3(1.04,.902,.887)*winterFlush+(1.-winterFlush);
      diffuseColor.rgb*=1.+nearSkin*(.137*pores-.253*sunspots);
      float philtrum=smudge(vec2(a/3.3,(y+31.9)/4.1));
      diffuseColor.rgb*=1.-.311*philtrum;
      diffuseColor.rgb=mix(skinBase,diffuseColor.rgb,smoothstep(45.,97.,cheek.z));
      `).replace('#include <normal_fragment_maps>',`
      #include <normal_fragment_maps>
      // Local relief in millimetres. At a distance keep the filtered
      // complexion and let the fine creases drop below one pixel.
      vec3 dxFace=dFdx(-vViewPosition)*1000.,dyFace=dFdy(-vViewPosition)*1000.;
      vec3 duFace=cross(dyFace,normal),dvFace=cross(normal,dxFace);
      float areaFace=dot(dxFace,duFace);
      float relief=.051*pores+.093*p-.166*line-.097*age*(browLine+second+frown);
      vec3 slope=duFace*dFdx(relief)+dvFace*dFdy(relief);
      normal=normalize(normal-slope*sign(areaFace)*nearSkin/max(.087,abs(areaFace)));
      `).replace('#include <roughnessmap_fragment>',`
      #include <roughnessmap_fragment>
      roughnessFactor=clamp(.668-.188*smudge(vec2(a/15.,y/27.))-.064*winterFlush+.061*pores,.418,.798);
      `).replace('#include <opaque_fragment>',`
      // Warm light scattered back from the blood-rich surface, most visible at grazing angles.
      float grazing=1.-clamp(dot(normal,normalize(vViewPosition)),0.,1.);
      float bounce=dot(normal,normalize(vec3(-.687,.764,.447)));
      outgoingLight*=.893+.374*bounce;
      outgoingLight+=vec3(.178,.078,.032)*diffuseColor.rgb*(.331+grazing);
      #include <opaque_fragment>`)
  }
  return layer(head,geometry,skin)
}

// Curved sclera and conjunctiva. The upper lid closes over the stationary
// iris. Both corners stay on the eye socket even at full closure.
function eyePatch(c,head,face,side,focus,muscle){
  const {eye,depth,woman,who}=face
  const g=new T.PlaneGeometry(1,1,32,20)
  const p=g.attributes.position,blink=triples(p.count)
  const sweep=new T.BufferAttribute(new Float32Array(p.count*2),2)
  for(let i=0;i<p.count;i++){
    const s=p.getX(i)*2*side,t=(p.getY(i)+.5)*2-.5,x=(eye+15.68*s)*side
    const lid=pow(clamp(1-s*s),.793)
    const y0=14.55+s*face.tilt+.501*s*s+side*.235
    const height=face.slit*lid*(1+.037*side*sin(who*4.73))
    const low=y0-(4.072-.338*s)*height,high=y0+(5.741+.341*woman+.422*s)*height
    const u=clamp(t),apron=t-u
    const y=mix(low,high,u)+apron*(8.19+2.72*lid)
    const off=t<0?0:1
    const shut=mix(low,y0,.264)+.607*lid*(u-.5)
    const close=apron?mix(shut,y,clamp(abs(apron)*2)):shut
    const pad=apron?(1.07+lid*(1.72+off*.646))*bell((abs(apron)-.062)/.219,0)-.981*abs(apron):0
    const z=depth(x,y)+.231+(apron?pad:3.221*lid*(1-1.014*(u-.5)**2))
    // The upper lid rides the iris, and the lower lid moves less. Pin
    // both corners and blend the crease back into the surrounding cheek.
    const travel=(.196+.452*u)*lid*clamp(1-2*abs(apron))
    sweep.setXY(i,travel*mm,mm*(depth(x,y+travel)-depth(x,y)))
    p.setXYZ(i,x*mm,y*mm,z*mm)
    blink.setXYZ(i,0,(close-y)*mm,mm*(depth(x,close)+.289+(apron?pad:1.463*lid)-z))
  }
  g.setAttribute('lidFollow',sweep)
  relief(g,[blink])
  const mat=c.std({roughness:.536,envMapIntensity:.363})
  mat.onBeforeCompile=s=>{
    s.uniforms.focus={value:focus}
    s.uniforms.eyeSpan={value:eye}
    s.uniforms.eyelid={value:new T.Color(tones[who])}
    s.uniforms.blink={value:muscle}
    s.vertexShader='attribute vec2 lidFollow;uniform vec2 focus;uniform vec3 blink;varying vec2 eyePoint;varying vec2 creaseUV;\n'+s.vertexShader.replace('#include <morphtarget_vertex>',
      '#include <morphtarget_vertex>\ntransformed.yz+=lidFollow*focus.y*(1.-blink.z);eyePoint=transformed.xy*1000.;creaseUV=uv;')
    s.fragmentShader='varying vec2 eyePoint;varying vec2 creaseUV;uniform float eyeSpan;uniform vec2 focus;uniform vec3 eyelid,blink;\n'+
      s.fragmentShader.replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 arc=eyePoint-vec2(sign(eyePoint.x)*eyeSpan,15.53)-focus;
        float radius=length(arc);
        float edge=clamp(fwidth(radius)*.45,.12,1.33);
        float t=creaseUV.y*2.-.5;
        float span=abs(creaseUV.x-.5)*2.;
        vec3 white=mix(vec3(.394,.336,.289),vec3(.26,.134,.112),pow(span,1.643));
        float fibre=cos(43.*atan(arc.y,arc.x)+radius*.74)*(1.-smoothstep(.3,1.54,edge));
        vec3 iris=vec3(.106,.047,.018)*(.937+.178*fibre-.585*arc.y/6.);
        iris=mix(iris,vec3(.012,.009,.007),smoothstep(4.14,5.67,radius));
        iris=mix(vec3(.003,.002,.002),iris,smoothstep(2.86-edge,2.86+edge,radius));
        vec3 eye=mix(iris,white,smoothstep(6.22-edge,6.22+edge,radius));
        eye*=.794+.206*(1.-span*span);
        eye*=.32+.697*smoothstep(.018,.496,1.-t);
        float edgeTint=smoothstep(.836,.99,t);
        eye=mix(eye,vec3(.047,.023,.017),edgeTint);
        eye=mix(vec3(.312,.121,.093),eye,smoothstep(-.02,.097,t));
        float inner=1.-smoothstep(-.97,-.784,(abs(eyePoint.x)-eyeSpan)/15.68);
        eye=mix(eye,vec3(.458,.129,.118),inner*.794);
        float glint=(1.-smoothstep(.17,.789+edge,length(arc-vec2(-1.642,1.16))))*(1.-edgeTint);
        glint+=.36*(1.-smoothstep(.12,.536+edge,length(arc-vec2(1.89,1.068))))*(1.-edgeTint);
        float apron=max(-t,t-1.);
        float rim=smoothstep(-.026,.021,apron);
        float top=step(.5,t);
        vec3 lid=eyelid*mix(vec3(.642,.528,.491),vec3(.861,.775,.713),smoothstep(.012,.264,apron));
        float shade=1.-smoothstep(.036,.116,apron);
        lid=mix(lid,vec3(.052,.019,.013),top*.685*shade);
        lid*=1.-.263*(1.-smoothstep(.106,.224,apron))*span;
        float waterline=1.-smoothstep(.005,.051,abs(t-.046));
        eye=mix(eye,vec3(.285,.105,.085),waterline*.432);
        float tear=.141*(1.-smoothstep(.006,.044,abs(t-.061)))*(1.-span);
        float lash=sin(eyePoint.x*4.47+eyePoint.y*1.73)*.5+.5;
        float fringe=(1.-smoothstep(.033,.159,abs(t-1.)))*
          (1.-smoothstep(.24,.693,edge))*smoothstep(.166,.526,span);
        lid*=1.-.623*fringe*lash;
        diffuseColor.rgb=mix(eye+vec3(.77,.784,.824)*glint+tear,lid,max(rim,smoothstep(.882,1.,blink.z)));
        totalEmissiveRadiance+=vec3(.302,.331,.365)*glint*(1.-rim)*(1.-blink.z);
      `)
  }
  return layer(head,g,mat,false)
}

// One connected surface from upper lip through teeth and mouth to lower lip.
// Jaw opening and pursing are independent expression channels.
function speechMesh(c,head,face){
  const {woman,depth,age}=face
  const g=new T.PlaneGeometry(1,1,44,14),p=g.attributes.position
  const open=triples(p.count),round=triples(p.count),col=triples(p.count),upturn=triples(p.count)
  const red=new T.Color(woman?0xc17160:0xaf6856),dark=new T.Color(0x542724)
  const teeth=new T.Color(0xd2b89e),color=new T.Color()
  for(let i=0;i<p.count;i++){
    const s=p.getX(i)*2,row=Math.floor(i/45),a=abs(s),l=clamp(1-s*s)
    const x=s*face.lip*(24.87+age*.83)
    const seam=-46.24+(woman?1.13:.054)*s*s+.487*cos(6.28*s)+.638*s
    const bow=(4.96+1.66*bell((a-.29)/.22,0))*l
    const lip=(woman?7.48:6.54)*l
    const dy=[bow,bow*.717,bow*.408,bow*.17,.69,.46,.29,.09,-.23,-.43,-.74,-lip*.32,-lip*.56,-lip*.78,-lip][row]
    const o=[1,1.6,2.02,2.65,2.42,2.17,1.92,-.62,-1.51,-9.5,-9.68,-10.58,-10.41,-9.82,-8.13][row]
    const plump=[.4,2.21,3.31,3.77,2.78,1.1,.83,.78,.73,1.03,2.44,3.84,4.13,2.76,.43][row]
    const y=seam+dy*l**.27,z=depth(x,y)+.55+plump*l
    const move=o*l**.81,shift=x*(1-.164*l**.56)
    p.setXYZ(i,x*mm,y*mm,z*mm)
    open.setXYZ(i,0,move*mm,(depth(x,y+move)-depth(x,y)+l*(row<6?.6:1.48))*mm)
    round.setXYZ(i,(shift-x)*mm,-dy*.000074,(depth(shift,y)-depth(x,y)+2.66*l)*mm)
    const spread=x+2.91*s,raise=4.77*s*s+.52*s-.76*a**8
    upturn.setXYZ(i,(spread-x)*mm,raise*mm,(depth(spread,y+raise)-depth(x,y)+.957*l)*mm)
    color.copy(red)
    if(row>=5&&row<=9){
      color.copy(row===6||row===7?teeth:dark).multiplyScalar(row===7?.523:.338)
      if(row===6||row===7)color.lerp(dark,clamp(.134+.958*a*a))
    }
    else color.multiplyScalar([.97,.82,.694,.589,.344,0,0,0,0,0,.384,.864,1.136,1.18,.91][row])
    color.multiplyScalar(.694+.305*l)
    col.setXYZ(i,color.r,color.g,color.b)
  }
  g.setAttribute('color',col);relief(g,[open,round,upturn])
  const mat=c.std({vertexColors:true,roughness:.568,envMapIntensity:.612})
  const visible={value:0}
  mat.onBeforeCompile=s=>{
    s.uniforms.vowel=visible
    s.vertexShader='varying vec2 mouthUV;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nmouthUV=uv;')
    s.fragmentShader='varying vec2 mouthUV;uniform float vowel;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      float p=abs(mouthUV.x-.5),mouthV=mouthUV.y;
      float tooth=abs(fract(p*(6.42+p*1.2)+.5)-.5);
      float reveal=smoothstep(.147,.669,vowel)*(1.-smoothstep(.22,.416,p));
      float separation=1.-smoothstep(.014,.048+.47*fwidth(tooth),tooth);
      float furrow=sin((mouthUV.x+.018*sin(mouthV*8.)+.008*cos(mouthUV.x*55.))*141.);
      diffuseColor.rgb*=1.-.083*furrow*(1.-smoothstep(.003,.029,fwidth(p)));
      diffuseColor.rgb*=.996-.118*smoothstep(.277,.426,p);
      if(mouthV>.31 && mouthV<.65)
        diffuseColor.rgb=mix(vec3(.043,.009,.006),diffuseColor.rgb*(1.-.426*separation),reveal);
    `)
  }
  const lips=layer(head,g,mat,false)
  return (jaw,purse,smile)=>{
    lips.morphTargetInfluences[0]=visible.value=jaw
    lips.morphTargetInfluences[1]=purse
    lips.morphTargetInfluences[2]=smile
  }
}

export function expression(c,head,who,tex,compact=false){
  const shape=features(who)
  const muscle=new T.Vector3()
  const skin=dermis(c,head,who,shape,tex,compact,muscle),mouth=speechMesh(c,head,shape)
  const sight=head.sight=eyeline(head,shape.eye,who)
  const lids=[-1,1].map((s,i)=>eyePatch(c,head,shape,s,sight.eyes[i],muscle))
  return (time,startle,jaw,purse,turn,pitch,smile=0,shutter=false)=>{
    const s=time+.482*who,phase=s%(6.38+who*.39)
    const blink=shutter?0:Math.max(exp(-((phase-1.37)**2)*282),exp(-((phase-4.71-who*.16)**2)*228))
    // Eyes make small saccades during a pause, the jaw moves the chin as well.
    const side=Math.tanh(8*sin(1.137*s+.02))*clamp(.54+.554*cos(.63*s))
    sight.rest(clamp(2.74*turn+.55*side,-3.6,3.6),clamp(-pitch*3.71+.11-.383*sin(1.52*s),-2.87,2.53))
    skin.morphTargetInfluences[0]=jaw
    skin.morphTargetInfluences[1]=smile
    mouth(jaw,purse,smile)
    const squint=clamp(Math.max(startle*.968,blink,shutter?0:head.squint||0,smile*.147+.036*shape.age))
    const lift=clamp(2.84*jaw+1.17*purse+.761*smile+3.42*startle-.79*blink,-1,4.26)
    muscle.set(lift+.64*side,lift-.36*side+.29*sin(s*2.416),squint)
    for(const lid of lids)lid.morphTargetInfluences[0]=squint
  }
}

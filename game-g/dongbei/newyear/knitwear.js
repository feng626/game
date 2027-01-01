import * as T from 'three'
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js'
import {clamp} from '../../snow/ice.js'

const {sin,cos,abs,PI}=Math
const tau=2*PI
// Work clothes are hung up in the warm room. The knit colours follow
// each person's outdoor palette so it is still easy to recognise them.
const wool=[0x263c54,0x414d3a,0x8d2431,0x763527,0xa11617]
const yarn=[0x95a6b2,0xc8b48a,0xf6d99f,0xd69765,0xffdfb9]
const accent=[0x70422e,0x63563a,0x603840,0x682e22,0x822622]
function fabric(c,tex,who){
  const m=c.std({color:wool[who],roughness:.923,vertexColors:true})
  m.onBeforeCompile=s=>{
    s.uniforms.knit={value:tex.height}
    s.uniforms.woolHigh={value:new T.Color(yarn[who])}
    s.uniforms.woolLow={value:new T.Color(accent[who])}
    s.uniforms.style={value:who}
    s.vertexShader='varying vec2 stitch;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nstitch=uv;')
    s.fragmentShader='varying vec2 stitch;uniform sampler2D knit;uniform vec3 woolHigh,woolLow;uniform float style;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        // One continuous course around the yoke and upper arms, falling at
        // the chest. The elbow and the cuff keep the original stitch count.
        float u=stitch.x;
        float h=stitch.y;
        float edge=abs(h-.443);
        float aa=clamp(fwidth(h)*.55,.001,.024);
        vec2 weave=vec2(u*185.,h*203.);
        float fluff=texture2D(knit,stitch*6.42).r-.5;
        float ply=abs(fract(weave.x+.07*fluff)-.5);
        float curl=abs(fract(weave.y+.926*ply+.16*fluff)-.5);
        float detail=1.-smoothstep(.44,1.64,max(fwidth(weave.x),fwidth(weave.y)));
        float rib=1.-smoothstep(.028,.035,h);
        float pile=detail*(.203-.29*ply-.52*curl+.146*rib*sin(weave.x*3.14159));
        float unit=abs(fract(u*10.+.5)-.5);
        float shortUnit=abs(fract(u*20.)-.5);
        float ring=unit+.009*fluff+edge*8.54;
        float jagged=1.-smoothstep(.075,.104+aa*6.,abs(ring-.357));
        float flake=1.-smoothstep(.042,.086+aa*5.,min(unit,edge*9.));
        flake*=1.-smoothstep(.12,.22,ring);
        float braid=1.-smoothstep(.002,.004+aa,abs(edge-.052-.01*shortUnit));
        float stripe=1.-smoothstep(.001,.0033+aa,min(abs(edge-.064),abs(edge-.072)));
        float band=1.-smoothstep(.038,.055,edge);
        vec3 shaded=diffuseColor.rgb;
        float border=0.;
        shaded=mix(shaded,vColor.rgb*woolLow,band*.78);
        float motif=max(max(flake,jagged),max(braid,stripe));
        if(style==0.){
          // Father's old two-tone crewneck.
          shaded=diffuseColor.rgb;
          motif=.52*(1.-smoothstep(.011,.012+aa,abs(edge-.041)));
          motif+=.88*(1.-smoothstep(.003,.005+aa,abs(edge-.066)));
        }else if(style==1.||style==3.){
          // Each raised cable forks over a darker recessed row.
          float line=fract(u*20.)-.5;
          float twist=sin(94.*h);
          float rope=abs(abs(line)-.132*abs(twist));
          float pick=1.-smoothstep(.036,.128+18.*aa,rope);
          float relief=(.793+.292*pick+.142*abs(twist))*(1.-.21*smoothstep(.34,.47,abs(line)));
          shaded=diffuseColor.rgb*mix(1.,relief,1.-smoothstep(.004,.019,aa));
          motif=style==3.?(.12+.13*fluff)*pick:0.;
        }else if(style==4.){
          // Embroidered plum blossom on the red cardigan.
          vec2 q=vec2(fract(u*10.)-.5,(h-.43)*12.);
          float a=atan(q.y,q.x);
          float petal=.167+.069*cos(5.*a);
          float r=length(q);
          float bud=1.-smoothstep(.024,.047+aa*8.,r);
          float flower=1.-smoothstep(.027,.047+aa*7.,abs(r-petal));
          float leaf=1.-smoothstep(.042,.067+aa*8.,length((abs(q)-vec2(.344,.187))*vec2(.56,1.28)));
          shaded=mix(diffuseColor.rgb,vColor.rgb*vec3(.071,.132,.044),leaf);
          motif=max(.829*flower,bud)*.87+stripe*.39;
        }
        border=(1.-smoothstep(.003,.005+aa,abs(h-.018)))*(style==4.?.69:.23);
        diffuseColor.rgb=mix(shaded,vColor.rgb*woolHigh,max(motif*.91,border));
        diffuseColor.rgb*=.982+.486*fluff+pile;
      `)
  }
  return m
}

// In bind space the y-axis is vertical and both arms point down. The
// existing shoulder, elbow and torso transforms can act directly as joints.
// Blend across the sleeve rather than rotating overlapping cylinders.
export function pullover(c,tex,who,torso,arms,forearms){
  const bones=[torso,...arms,...forearms],rest=[new T.Matrix4()]
  for(const a of arms)rest.push(new T.Matrix4().makeTranslation(-a.position.x,-a.position.y,0))
  for(const a of arms)rest.push(new T.Matrix4().makeTranslation(-a.position.x,-a.position.y-forearms[0].position.y,0))
  const skeleton=new T.Skeleton(bones,rest)
  function tube(rows,segments,side=0){
    const g=new T.CylinderGeometry(1,1,1,segments,rows.length-1,true)
    const {position,uv}=g.attributes,n=position.count
    const colors=new T.Float32BufferAttribute(new Float32Array(n*3),3)
    const ids=new T.Uint16BufferAttribute(new Uint16Array(n*4),4)
    const weights=new T.Float32BufferAttribute(new Float32Array(n*4),4)
    const arm=side>0?2:1
    for(let j=0;j<n;j++){
      const [y,w,d,front=0]=rows[Math.floor(j/(segments+1))]
      const f=uv.getX(j),a=tau*f,x=sin(a),z=cos(a)
      const t=side ? .518-y : .63-y
      const fold=sin(t*57+z*2.74+1.26*x)+.381*cos(26*a+1.817*t+who)+.51*sin(8*a+t*51)
      const pinch=side?Math.exp(-(((t-.269)*14)**2)):Math.exp(-(((t-.447)*7)**2))
      const size=1+.022*fold+.051*pinch*cos(t*119+2*x+.46*z)
      const sag=.005*fold+.0035*sin(a*7+who)*pinch
      let shade=1+.052*fold-.121*pinch+.046*sin(2*a)
      if(!side){
        const chest=1+[.011,.036,-.021,.031,-.061][who]
        position.setXYZ(j,x*w*chest*size,y+sag,z*d*size+front)
        ids.setXYZW(j,0,0,0,0);weights.setXYZW(j,1,0,0,0)
        shade*=1-.413*clamp((y-.514)/.111)-.139*abs(x)-.148*clamp((.34-y)/.134)
        uv.setXY(j,f*1.2,y+.046*z+.029*z*z)
      }else{
        // Collapse the end ring to one fully torso-bound point. Equal
        // positions with different bone weights split when the arm lifts.
        const cap=clamp((.014-w)*111)
        const shoulder=cap+(1-cap)*clamp((.058-t)*4.77)*clamp(.677-.58*x*side)
        const bend=clamp((t-.214)/.113)
        const blend=bend*bend*(3-2*bend)
        const bias=-.023*clamp(1-t*7)
        if(cap===1)position.setXYZ(j,side*.181,.587,.002)
        else position.setXYZ(j,side*(.214+bias)+x*w*size,y+sag,z*d*size+front)
        ids.setXYZW(j,0,arm,arm+2,0)
        weights.setXYZW(j,shoulder,1-shoulder-blend,blend,0)
        shade*=1-.386*clamp((-x*side-.11)*1.24)*clamp((.21-t)*7)-.085*clamp((t-.45)*10)
        uv.setXY(j,f*.4,.531-t)
      }
      colors.setXYZ(j,shade,shade,shade)
    }
    g.setAttribute('color',colors)
    g.setAttribute('skinIndex',ids);g.setAttribute('skinWeight',weights)
    g.computeVertexNormals()
    return g
  }
  const body=tube([
    [.637,.066,.062,.012],[.625,.107,.091,.013],[.608,.141,.101,.011],
    [.578,.183,.112,.006],[.547,.204,.124,.003],[.509,.202,.131],
    [.482,.2,.141],[.453,.2,.146,.005],[.419,.201,.151,.01],
    [.381,.196,.145,.008],[.327,.191,.142,.004],[.282,.186,.139,.005],
    [.238,.184,.136,.008],[.213,.191,.137,.008],[.199,.184,.134,.006],
    [.168,.192,.144],[.136,.202,.149],[.123,.196,.149],[.098,.202,.156],
    [.051,.202,.155],[.011,.199,.154],[-.011,.193,.149],[-.095,.196,.153]
  ],48)
  const sleeves=[-1,1].map(d=>tube([
    [.587,.001,.001],[.596,.026,.026],[.587,.045,.044],[.576,.059,.061],[.551,.072,.073],
    [.519,.076,.079],[.471,.073,.077],[.432,.071,.074],[.404,.071,.073],
    [.369,.068,.072],[.331,.069,.071],[.297,.067,.067],[.278,.069,.073],
    [.265,.064,.072],[.251,.073,.074],[.234,.065,.071],[.219,.069,.067],
    [.2,.066,.062],[.173,.061,.063],[.141,.059,.061],[.111,.056,.059],
    [.091,.058,.059],[.059,.055,.055],[.045,.059,.059],[.031,.048,.048],
    [.025,.049,.049],[-.021,.044,.043],[-.025,.03,.031]
  ],24,d))
  const cloth=new T.SkinnedMesh(mergeGeometries([body,...sleeves]),fabric(c,tex,who))
  cloth.bind(skeleton,new T.Matrix4())
  cloth.boundingSphere=new T.Sphere(new T.Vector3(0,.283,0),1.063)
  cloth.castShadow=cloth.receiveShadow=true
  cloth.visible=false;cloth.name='家常毛衣';cloth.userData.visualOnly=true
  torso.add(cloth)
  return cloth
}

import * as T from 'three'
import {coating,hammerSteel,binding} from './smithy.js'
import {TAU} from '../snow/road.js'
import {V} from './environment.js'

// A drop-forged head: scale in the recessed face, file marks on the
// sharpened edge and a warmer strip along the haft. All wear follows the
// metal as it swings, independent of camera orientation and resolution.
export function forged(c,tex,dust){
  const grade={value:0}
  const mat=c.std({color:0x858584,metalness:.735,roughness:.33,
    normalMap:tex.wear,normalScale:new T.Vector2(.14,.14),envMapIntensity:1.07})
  mat.onBeforeCompile=s=>{
    s.uniforms.ironOxide={value:tex.bark}
    s.uniforms.fileScale={value:tex.height}
    s.uniforms.temper=grade
    s.vertexShader='varying vec3 plate;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nplate=position;')
    s.fragmentShader='varying vec3 plate;uniform sampler2D ironOxide,fileScale;uniform float temper;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 xy=plate.xy+vec2(.07,-.1)*plate.z;
        float fleck=texture2D(fileScale,xy*7.34).r;
        float chip=texture2D(ironOxide,xy*vec2(2.8,5.23)).g;
        float pit=texture2D(ironOxide,xy*vec2(16.9,8.7)).r;
        float scrape=texture2D(fileScale,vec2(xy.x+.21*xy.y,xy.y)*vec2(1.23,57.)).r;
        float edge=xy.x+.1644-2.08*pow(abs(xy.y+.012),2.);
        float broad=1.-smoothstep(.019,.025,edge+.005*fleck+.003*chip);
        float hone=1.-smoothstep(.0008,.0046,edge);
        float blue=smoothstep(.99,2.,temper);
        float worn=smoothstep(.071,.119,chip+.51*pit+fleck*.082);
        float swirl=.151*cos(188.*xy.y-29.*xy.x+fleck*2.)+.08*scrape;
        float seam=smoothstep(.031,.042,abs(xy.y))*(1.-smoothstep(.044,.08,abs(xy.y)));
        vec3 patina=mix(vec3(.103,.112,.118),vec3(.057,.142,.21),blue);
        vec3 oxide=mix(vec3(.152,.085,.035),vec3(.04,.12,.15),blue);
        patina=mix(patina,oxide,smoothstep(.076,.23,chip)*.78);
        patina=patina*(.41+worn*.571+swirl+pit*.823+seam*.511);
        vec3 file=mix(vec3(.483,.46,.404),vec3(.632,.754,.833),blue);
        diffuseColor.rgb=mix(patina,file*(.78+.33*scrape+.19*fleck),broad);
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.812,.819,.808),hone);
      `)
      .replace('#include <roughnessmap_fragment>',`
        #include <roughnessmap_fragment>
        roughnessFactor=mix(.42+fleck*.235-.131*worn,.177+.144*scrape,broad);
      `)
      .replace('#include <metalnessmap_fragment>',`
        #include <metalnessmap_fragment>
        metalnessFactor=mix(.622+pit*.26,.883,broad);
      `)
      .replace('#include <opaque_fragment>',`
        float flash=pow(max(0.,dot(normalize(vViewPosition),normalize(vec3(-.13,.26,1.)))),38.);
        outgoingLight+=(hone*.218+broad*flash*.384)*vec3(.94,.932,.872);
        #include <opaque_fragment>
      `)
    coating(s,dust,true)
  }
  return {mat,grade}
}
export function fittings(c,head,k,handle,gear,cuff){
  const copper=c.std({color:0xb77643,metalness:.71,roughness:.45})
  const rivet=c.std({color:0xcdac65,metalness:.79,roughness:.27})
  const old=c.std({color:0x2b2723,metalness:.51,roughness:.514})
  const strap=binding(c,c.tex)
  const wire=c.std({color:0x8a230d,metalness:.025,roughness:.643})
  const at=t=>handle.getPoint(t).toArray()
  // The metal eye encloses the ash handle, showing the wedge at the top.
  head.box(.004,.004,0,.060,.093,.066,old,0,0,0,.008)
  head.box(.004,.051,0,.044,.005,.032,gear.wood,0,0,0,.002)
  head.box(.004,.054,0,.032,.003,.006,copper,0,0,.07,.001)
  head.box(.076,-.0005,0,.007,.08,.046,gear.steel,0,0,0,.002)
  for(const y of [-.024,.025]){
    head.cyl(.005,y,.033,.0061,.0064,copper,Math.PI/2,0,0,16)
    head.cyl(.005,y,.037,.0031,.0027,old,Math.PI/2,0,0,12)
  }
  cuff(k,at(.691),at(.862),.0263,.0298,strap)
  for(let j=0;j<10;j++){
    const n=.694+j*.015
    cuff(k,at(n),at(n+.012),.027+j*.00034,.0272+j*.00034,j%2?strap:gear.strap)
  }
  for(const t of [.678,.846])cuff(k,at(t),at(t+.017),.0304,.03,copper)
  for(let j=0;j<8;j++){
    const n=.702+j*.0178
    for(const d of [-1,1]){
      const a=at(n),b=at(n+.013)
      a[2]+=.0317;b[2]+=.0317;a[0]+=.0048*d;b[0]-=.0048*d
      k.beam(a,b,.00094,j%3===0?old:0xdbc390)
    }
  }
  // Embossed, dark maker's stamp with a raised lip.
  head.cyl(-.061,.003,.0212,.0164,.003,old,Math.PI/2,0,0,25)
  const line=c.kit(head.root)
  const dots=Array.from({length:33},(_,i)=>[-.061+.015*Math.cos(i*TAU/32),.003+.015*Math.sin(i*TAU/32),.0236])
  line.pipe(dots,.00098,copper,32)
  for(const s of [-1,1])line.beam([-.061+.009*s,-.003,.024],[-.061,.013,.024],.0013,copper)
  line.beam([-.068,.001,.024],[-.054,.001,.024],.0011,copper)
  line.finish(false)
  // Hardware earned during the winter routes remains visible on the axe.
  const cord=c.kit(k.root)
  for(let j=0;j<9;j++){
    const n=.598+j*.0091
    cuff(cord,at(n),at(n+.0083),.0262,.0268,j===1||j===7?rivet:wire)
  }
  const gold=c.kit(head.root)
  for(const y of [-.032,.032]){
    const pts=[]
    for(let j=0;j<=34;j++){
      const u=j/34
      pts.push([-.129+u*.099,y*(1+.15*(1-u))+.0021*Math.sin(u*32),.009+u*.0165])
    }
    gold.pipe(pts,.00126,rivet,38)
  }
  gold.cyl(.006,0,.034,.014,.003,rivet,Math.PI/2,0,0,18)
  gold.sign('辽',.006,0,.0366,.018,.018,'#46260f',null)
  gold.name='inlay'
  k.root.userData.medal=gold.finish(false)
  k.root.userData.cord=cord.finish(false)
}

// A second striking head shares the articulated hands and the arc of
// the haft. Its point of contact is the centre of the chamfered face.
export function sledge(c,gear,parent,tex){
  const h=c.kit(parent,.257,.092,-.676)
  h.root.rotation.set(-.497,-.42,.112)
  const metal=hammerSteel(c,tex,gear.residue.hammer,'iron')
  const blue=hammerSteel(c,tex,gear.residue.hammer,'paint')
  const brass=hammerSteel(c,tex,gear.residue.hammer,'bronze')
  const face=hammerSteel(c,tex,gear.residue.hammer,'face')
  // The large faces have a rolled rim, a bare shoulder and eight flats.
  function ring(x1,x2,r1,r2,mat){
    const g=new T.CylinderGeometry(r2,r1,x2-x1,8).toNonIndexed()
    g.rotateY(Math.PI/8);g.rotateZ(-Math.PI/2)
    const n=g.attributes.normal,soft=n.clone()
    g.computeVertexNormals()
    for(let i=0;i<n.count;i++){
      const q=V().fromBufferAttribute(n,i).lerp(V().fromBufferAttribute(soft,i),.154).normalize()
      n.setXYZ(i,q.x,q.y,q.z)
    }
    h.add(g,mat,(x2+x1)/2,0,0)
  }
  for(const sign of [-1,1]){
    const strip=(a,b,r,t,mat)=>sign>0?ring(a,b,r,t,mat):ring(-b,-a,t,r,mat)
    strip(.023,.079,.062,.051,blue)
    strip(.076,.083,.052,.052,brass)
    strip(.083,.091,.05,.049,metal)
    strip(.09,.112,.049,.058,metal)
    strip(.111,.113,.058,.058,metal)
    strip(.113,.13,.058,.057,face)
    strip(.13,.134,.057,.055,face)
    strip(.134,.136,.055,.049,face)
    for(let j=0;j<3;j++)h.box(sign*(.041+j*.011),0,.055-j*.00185,.0026,.05,.003,metal,0,sign*.174,0,.001)
  }
  h.box(0,0,0,.08,.128,.119,blue,0,0,0,.016)
  h.box(0,.065,0,.051,.009,.041,gear.wood,0,0,.036,.003)
  h.box(0,.071,0,.04,.004,.005,metal,0,0,.04)
  h.box(0,-.064,0,.068,.017,.065,metal,0,0,0,.007)
  h.box(0,-.073,0,.064,.008,.059,brass,0,0,0,.003)
  h.box(0,0,.0596,.048,.055,.004,metal,0,0,0,.003)
  h.sign('8',0,.004,.062,.037,.037,'#e6d6ab',null)
  h.sign('锻　钢',0,-.016,.062,.033,.0095,'#d0b693',null)
  for(const side of [-1,1]){
    h.box(side*.019,0,.0614,.001,.043,.0018,brass)
    h.box(0,side*.021,.0614,.038,.001,.0018,brass)
    h.cyl(0,side*.041,.0624,.003,.0022,metal,Math.PI/2,0,0,6)
  }
  for(const y of [-.041,.041])h.cyl(0,y,.059,.0054,.0052,brass,Math.PI/2,0,0,12)
  const root=h.finish(false)
  root.visible=false
  return root
}

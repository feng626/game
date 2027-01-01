import * as T from 'three'

// Residue belongs to the tool, not the camera. A new strike shakes off
// loose material. Frost melts quickly by a stove, dry dust takes longer.
export function toolPatina(){
  const axe={value:new T.Vector4(0,0,0,0)},hammer={value:new T.Vector4(0,0,0,0)}
  let last,clock=0,visit
  function advance(g,dt){
    if(g.time<clock||g.countyStop!==visit){
      last=null;axe.value.set(0,0,0,0);hammer.value.set(0,0,0,0)
      visit=g.countyStop
    }
    clock=g.time
    for(const {value:v} of [axe,hammer]){
      const melt=v.z>.6&&(g.warm||g.inHouse)
      v.w=Math.max(0,v.w-dt*(melt?.43:.047+.021*Math.min(6,g.velocity||0)))
    }
    if(!g.strike){last=null;return}
    if(g.tool!==1||g.strike===last)return
    last=g.strike
    const k=last.kind,amount=last.heavy?1:.773
    const dust=(g.hammer?hammer:axe).value
    if(['icicle','pond','snow','frost','powder'].includes(k))dust.set(.838,.936,1,amount)
    else if(['tree','wood','stump','log','timber','billet'].includes(k))dust.set(.739,.445,.176,amount*.793)
    else if(k==='stone'||k==='brick')dust.set(.62,.247,.117,amount*.885)
    else if(k==='water')dust.set(.052,.071,.089,.41)
    else dust.w*=.32
  }
  return {axe,hammer,advance}
}

// Shared by the striking faces. Scratches run around the perimeter of the
// rim, lodged powder is concentrated on the leading face and its chips.
export function coating(shader,dust,axe=false){
  shader.uniforms.contactTone=dust
  shader.fragmentShader='uniform vec4 contactTone;\n'+shader.fragmentShader
    .replace('#include <roughnessmap_fragment>',`
      float seat=${axe?'clamp(1.19-21.*edge,0.,1.)':'smoothstep(.058,.126,-plate.x)'};
      float trace=contactTone.w*(.13+.87*seat);
      float dusty=smoothstep(.518,.77,trace*.677+fleck*.579+pit*.69+scrape*.102-.087);
      float stain=dusty*(.23+.77*trace)*smoothstep(.01,.21,contactTone.w);
      diffuseColor.rgb=mix(diffuseColor.rgb,contactTone.rgb*(.56+fleck*.711),stain);
      #include <roughnessmap_fragment>`)
    .replace('#include <metalnessmap_fragment>',`
      roughnessFactor=mix(roughnessFactor,.858,stain);
      #include <metalnessmap_fragment>`)
    .replace('#include <normal_fragment_begin>',`
      metalnessFactor*=1.-stain;
      #include <normal_fragment_begin>`)
}

export function hammerSteel(c,tex,dust,type){
  const mat=c.std({metalness:.728,roughness:.422,normalMap:tex.wear,envMapIntensity:.923,
    normalScale:new T.Vector2(.075,.075)})
  mat.customProgramCacheKey=()=>'hammer-forge-'+type
  mat.onBeforeCompile=s=>{
    s.uniforms.scaleRust={value:tex.bark}
    s.uniforms.peenGrain={value:tex.height}
    s.vertexShader='varying vec3 plate;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nplate=position;')
    s.fragmentShader='uniform sampler2D scaleRust,peenGrain;varying vec3 plate;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        vec2 q=plate.xy+plate.z*vec2(.39,.66);
        float fleck=texture2D(peenGrain,q*7.319).r;
        float wear=texture2D(scaleRust,q*vec2(4.318,5.317)).g;
        float pit=texture2D(scaleRust,(q+.011*fleck)*vec2(16.15,11.32)).r;
        float scrap=texture2D(peenGrain,vec2(q.x+q.y*.46,q.y+q.x*.112)*vec2(6.13,37.51)).r;
        float scrape=smoothstep(.694,.917,scrap+.33*pit)*smoothstep(.26,.57,fleck);
        float corner=smoothstep(.051,.061,max(abs(plate.z),abs(plate.y))+.005*(fleck-.5));
        float ring=smoothstep(.71,.95,cos(8.*atan(plate.y,plate.z)+.048*fleck));
        float scar=texture2D(peenGrain,(q.yx+vec2(.033,.009))*vec2(18.21,9.76)).r;
        float rust=smoothstep(.568,.836,fleck*.532+1.473*wear+.173*pit+.242*scar);
        float loss=smoothstep(.52,.718,.731*fleck+.943*pit+.061*scrape+.081*ring+.116*corner+.149*scar);
        float face=smoothstep(.119,.136,abs(plate.x)+.008*(fleck-.443));
        vec3 steel=mix(vec3(.062,.078,.094),vec3(.257,.277,.279),.14+loss*.62+.242*corner+.147*ring);
        vec3 bare=vec3(.46,.47,.462)*(.66+.437*fleck+.31*scrape+.325*ring);
        vec3 enamel=vec3(.022,.111,.138)*(.46+1.06*fleck+.83*wear);
        vec3 brass=vec3(.416,.188,.047)*(.432+.616*fleck+.414*scar+.22*scrape);
        vec3 oxide=mix(vec3(.092,.041,.022),vec3(.312,.107,.036),fleck);
        vec3 iron=${type==='paint'?'mix(enamel,steel,loss)':type==='bronze'?'mix(brass,steel,loss*.59)':type==='face'?'mix(steel,bare,.28+.69*face)':'steel'};
        float polished=${type==='paint'?'loss':type==='face'?'.68+.27*face':'.47+.33*loss'};
        iron=mix(iron,oxide,rust*(.835-.63*polished));
        float ridge=smoothstep(.037,.041,abs(plate.x))*(1.-smoothstep(.043,.051,abs(plate.x)));
        float fading=1.-.52*ridge*(1.-face);
        diffuseColor.rgb=iron*fading*(.394+.529*fleck+.471*scar+.41*pit+.135*scrape)+.018*scrape;
      `)
      .replace('#include <roughnessmap_fragment>',`
        #include <roughnessmap_fragment>
        roughnessFactor=clamp(.539-.293*polished+.317*rust-.097*scrape+.264*(scar-.5)+.127*(fleck-.5),.194,.94);
      `)
      .replace('#include <metalnessmap_fragment>',`
        #include <metalnessmap_fragment>
        metalnessFactor=clamp(.312+.612*polished-.329*rust,.078,.91);
      `)
    coating(s,dust)
  }
  return mat
}

export function binding(c,tex){
  const mat=c.std({color:0x8a4930,normalMap:tex.wear,normalScale:new T.Vector2(.232,.232)})
  mat.onBeforeCompile=s=>{
    s.uniforms.hideFolds={value:tex.bark};s.uniforms.hideSpecks={value:tex.height}
    s.vertexShader='varying vec3 hidePos;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nhidePos=position;')
    s.fragmentShader='uniform sampler2D hideFolds,hideSpecks; varying vec3 hidePos;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 wrap=hidePos.xy+vec2(.713,.916)*hidePos.z;
        float fold=texture2D(hideFolds,wrap*vec2(14.32,4.87)).r;
        float dry=texture2D(hideSpecks,wrap*9.137).r;
        float grit=texture2D(hideSpecks,wrap*32.449).r;
        float lip=fract((hidePos.y-.69*hidePos.z+.15*hidePos.x)*68.9);
        float joint=1.-smoothstep(.018,.107,min(lip,1.-lip));
        float edge=smoothstep(.84,.94,lip);
        vec3 fox=vec3(.537,.303,.142);
        float scuff=smoothstep(.579,.819,.73*dry+1.22*fold+.263*grit);
        diffuseColor.rgb=mix(diffuseColor.rgb,fox,scuff*.76);
        diffuseColor.rgb*=(.233+.673*dry+.684*fold+.491*grit)*(1.-.73*joint+.319*edge);
      `)
      .replace('#include <roughnessmap_fragment>',`
        #include <roughnessmap_fragment>
        roughnessFactor=.692+.264*joint-.224*scuff;
      `)
  }
  return mat
}

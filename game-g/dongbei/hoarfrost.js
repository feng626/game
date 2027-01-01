// The same planar ice coordinates are projected on the authored falls,
// new cut faces and loose shards. Store them in UVs before rigid-body
// rotation or slicing. A secondary crack interpolates them on the cut.
export function iceGrain(uv,x,y,z){
  uv.push((x-.54*z)*.51,(y+.41*z)*.51)
}
export function glaze(mat,grain,veins,raw=false){
  mat.customProgramCacheKey=()=>raw?'waterfall-rime':'fracture-rime'
  mat.onBeforeCompile=s=>{
    s.uniforms.rimeNoise={value:grain}
    s.uniforms.rimeLines={value:veins}
    const rest=raw?
      'vec3 p=(modelMatrix*vec4(position,1.)).xyz;iceLayer=vec2(p.x-.54*p.z,p.y+.41*p.z);':
      'iceLayer=uv/.51;'
    s.vertexShader='varying vec2 iceLayer;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\n'+rest)
    s.fragmentShader='uniform sampler2D rimeNoise,rimeLines; varying vec2 iceLayer;\n'+s.fragmentShader
     .replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 shelf=iceLayer;
      float bend=texture2D(rimeNoise,shelf*.181).r-.5;
      vec2 channels=shelf+vec2(bend*.088+sin(shelf.y*6.+shelf.x)*.015,.013*bend);
      float vertical=texture2D(rimeLines,channels*vec2(.912,.083)).g;
      float streams=texture2D(rimeNoise,channels*vec2(2.82,.23)).r;
      float milk=texture2D(rimeNoise,shelf*vec2(.51,.19)).r;
      vec2 fine=texture2D(rimeLines,shelf*vec2(4.13,1.13)).rb;
      // Whiten a few facets as light scatters at air gaps and fine cracks.
      float frost=smoothstep(.414,.75,milk*.65+streams*.33+.28*vertical);
      vec2 fault=vec2(shelf.x*1.71-.632*shelf.y,shelf.y*2.39+.547*shelf.x)+.05*vec2(fine.x,streams);
      vec2 f0=floor(fault),f1=fract(fault);
      float first=7.,second=7.;
      for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
        vec2 tile=vec2(float(i),float(j));
        vec3 seed=fract((f0+tile).xyx*vec3(.1031,.1030,.0973));
        seed+=dot(seed,seed.yzx+33.33);
        vec2 cell=fract((seed.xx+seed.yz)*seed.zy);
        vec2 diff=tile+.14+.72*cell-f1;
        float dist=dot(diff,diff);
        second=min(second,max(first,dist));
        first=min(first,dist);
      }
      float vein=second-first;
      float thin=max(.003,fwidth(vein));
      float crack=(1.-smoothstep(.001,.011+.64*thin,vein))*smoothstep(.49,.802,milk+.056-.57*bend-.11*streams);
      crack*=1.-smoothstep(.021,.18,thin);
      float flake=smoothstep(.117,.32,fine.x+.108*fine.y)*(.12+.88*frost);
      float grain=clamp(.747+vertical*.92+streams*.37+.31*bend,.49,1.27);
      vec3 clearIce=vec3(.176,.421,.577)*grain;
      vec3 rime=vec3(.763,.86,.942);
      vec3 blueIce=mix(clearIce,rime,clamp(frost*.682+flake*.684+crack*.47,0.,1.));
      diffuseColor.rgb=blueIce*mix(vec3(.756),vec3(1.17),diffuseColor.rgb);
     `)
     .replace('#include <roughnessmap_fragment>',`
       #include <roughnessmap_fragment>
       roughnessFactor=clamp(.21+.196*frost+.062*streams+.183*flake-.106*vertical,.164,.65);
     `)
     .replace('#include <opaque_fragment>',`
       float rim=pow(1.-clamp(abs(dot(normal,normalize(vViewPosition))),0.,1.),3.);
       float lit=clamp(dot(outgoingLight,vec3(.51,.62,.31)),.0,1.);
       outgoingLight+=lit*vec3(.257,.453,.51)*(.367*rim+.11*crack+.088*flake);
       #include <opaque_fragment>
     `)
  }
  return mat
}

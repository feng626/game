import * as T from 'three'

// A cut log is a cross section, with an off-centre pith, slow-growing
// latewood and a small number of radial drying checks. Cylindrical caps
// carry a radial UV, independent of the orientation of the log.
export function endGrain(c,tex){
  const mat=c({color:0xd8ac72,map:tex.oak,roughness:.899,normalMap:tex.wear,normalScale:new T.Vector2(.147,.147)})
  mat.userData.surface='wood'
  mat.onBeforeCompile=s=>{
    s.uniforms.weathering={value:tex.height}
    s.vertexShader='varying vec3 cut;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncut=position;')
    s.fragmentShader='uniform sampler2D weathering;varying vec3 cut;\n'+s.fragmentShader
      .replace('#include <map_fragment>',`
        vec2 end=vMapUv-.5;
        float nearEnd=length(end)*2.;
        float organic=texture2D(weathering,vMapUv*.721+.183*cut.xy).r;
        float shake=texture2D(weathering,vMapUv*1.963).r;
        vec2 pith=.053*sin(cut.xy*4.392+vec2(5.4,2.2));
        vec2 ring=end+pith;
        float angle=atan(ring.y,ring.x);
        float r=length(ring)*2.+.067*(organic-.501)+.014*sin(4.*angle)+.007*sin(7.*angle+cut.x);
        float cell=r*15.68+.31*sin(r*18.);
        float gap=abs(fract(cell)-.5);
        float band=(1.-smoothstep(.021,.132+.24*fwidth(cell),gap))*(1.-smoothstep(.29,.861,fwidth(cell)));
        vec3 early=vec3(.741,.456,.203),late=vec3(.363,.172,.055);
        vec3 timber=mix(early,late,.19+.23*cos(cell*6.283)+.181*sin(4.*r+cut.y*1.43)+.217*band);
        float outer=smoothstep(.821,.999,nearEnd+.06*organic);
        float check=abs(sin(2.*angle+2.81*cut.z+.071*shake+.57*cut.x));
        float crack=(1.-smoothstep(.002,.028+min(.046,fwidth(check)),check))*smoothstep(.047,.246,r-.17*organic);
        timber*=.613+.417*organic+.259*shake;
        timber*=1.-.481*outer-.624*crack;
        diffuseColor.rgb=timber;
      `)
  }
  return mat
}
export function signalPaint(c,tex){
  const mat=c({color:0xb62e1c,map:tex.stucco,normalMap:tex.wear,normalScale:new T.Vector2(.27,.27)})
  mat.onBeforeCompile=s=>{
    s.uniforms.windWear={value:tex.height};s.uniforms.saltPits={value:tex.bark}
    s.vertexShader='varying vec3 coast;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncoast=position;')
    s.fragmentShader='uniform sampler2D windWear,saltPits;varying vec3 coast;\n'+s.fragmentShader
      .replace('#include <map_fragment>',`
        vec2 loc=vec2(coast.x-.55*coast.z,coast.y);
        float swell=texture2D(windWear,loc*vec2(.921,.133)).r;
        float runoff=texture2D(windWear,loc*vec2(1.547,.25)).r;
        float coarse=texture2D(windWear,loc*.283).r;
        float salt=texture2D(saltPits,loc*vec2(.81,.616)).r;
        float chips=texture2D(saltPits,loc*vec2(2.71,2.28)).g;
        float crumbling=smoothstep(.541,.737,coarse*.744+salt*.478+.617*chips);
        float streak=smoothstep(.444,.732,swell*.731+runoff*.39);
        vec3 rough=texture2D(map,loc*.522).rgb;
        vec3 coat=vec3(.471,.032,.018)*(.536+.768*swell+.41*rough.r);
        coat=mix(coat,vec3(.412,.178,.091),streak*.291);
        float join=abs(fract((loc.y+.066)*.879)-.5);
        float age=1.-.313*exp(-join*87.);
        diffuseColor.rgb=mix(coat,rough*.711+vec3(.157,.13,.103),crumbling)*age;
      `)
  }
  return mat
}

export function frostedFruit(c,tex){
  const mat=c({roughness:.451,normalMap:tex.wear,normalScale:new T.Vector2(.087,.087)})
  mat.onBeforeCompile=s=>{
    s.uniforms.frostSpecks={value:tex.height}
    s.vertexShader='varying vec3 core;varying vec2 fruitUv;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncore=position;fruitUv=uv;')
    s.fragmentShader='uniform sampler2D frostSpecks;varying vec3 core;varying vec2 fruitUv;\n'+s.fragmentShader
     .replace('#include <color_fragment>',`
       float stripe=texture2D(frostSpecks,fruitUv*vec2(3.54,.337)+core.xy*.791).r;
       float spot=texture2D(frostSpecks,fruitUv*.976+core.zx*.283).r;
       float f=smoothstep(.427,.779,stripe*.45+.431*spot+.153*fruitUv.y);
       float glint=texture2D(frostSpecks,fruitUv*vec2(3.31,1.57)).r;
       vec3 pulp=mix(vec3(.219,.008,.005),vec3(.853,.057,.011),f);
       float chill=smoothstep(.697,.848,glint*.717+.297*spot+.09*fruitUv.y);
       float apple=1.-smoothstep(.89,1.,fruitUv.y);
       pulp=mix(vec3(.136,.073,.013),pulp,apple);
       diffuseColor.rgb=mix(pulp,vec3(.937,.819,.654),chill*.669)*(.21+.816*smoothstep(.071,.718,fruitUv.y));
     `)
  }
  return mat
}

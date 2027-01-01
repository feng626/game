import * as T from 'three'
import {lakeReflection} from './reflection.js'
import {lightState} from './materials.js'
// Water and atmosphere are generated in scene-linear space for shared tone mapping.
export function vault(scene,noiseMap,shore,groundScale){
 const env={noiseMap:{value:noiseMap},...lightState}
 const vertex=`varying vec3 p;
 void main(){p=position;gl_Position=projectionMatrix*viewMatrix*vec4(position+cameraPosition,1.);}`
 const sky=new T.Mesh(new T.SphereGeometry(3590,48,32),new T.ShaderMaterial({
  uniforms:env,side:T.BackSide,depthWrite:false,vertexShader:vertex,
  fragmentShader:`
  varying vec3 p;
  uniform sampler2D noiseMap;
  uniform float t,dusk,night;uniform vec3 sun;
  float r(vec2 a){return fract(sin(dot(a,vec2(34.2,77.4)))*4556.25);}
  float cloudMap(vec2 a){
    vec3 x=texture2D(noiseMap,a).rgb;
    vec3 y=texture2D(noiseMap,a*3.418+vec2(.13,.35)).rgb;
    vec3 z=texture2D(noiseMap,a*11.67+vec2(.55,.07)).rgb;
    return dot(x,vec3(.53,.144,.033))+dot(y,vec3(.17,.064,.026))+dot(z,vec3(.055,.014,.005))-.5;
  }
  void main(){
    vec3 d=normalize(p);
    float y=max(.0,d.y);
    float s=clamp(dot(d,sun),.0,1.);
    float az=dot(normalize(sun.xz+.0001),normalize(d.xz+.0001))*.5+.5;
    vec3 magenta=mix(vec3(.86,.444,.275),vec3(1.15,.61,.295),az);
    vec3 mist=mix(vec3(.54,.733,.838),magenta,dusk);
    mist=mix(mist,vec3(.031,.075,.157),night);
    vec3 air=mix(vec3(.095,.48,.688),mix(vec3(.31,.36,.55),vec3(.71,.357,.245),az*az),dusk);
    air=mix(air,vec3(.010,.028,.087),night);
    vec3 zenith=mix(vec3(.017,.124,.375),vec3(.031,.082,.19),dusk);
    zenith=mix(zenith,vec3(.002,.005,.025),night);
    vec3 sky=mix(mist,air,1.-exp(-5.45*y));
    sky=mix(sky,zenith,smoothstep(.14,.92,y));
    vec2 uv=d.xz/(.12+y)*.112+vec2(-t*.00078,.085);
    float x=cloudMap(uv);
    float high=cloudMap(uv*1.6+vec2(.47,.63));
    float low=smoothstep(.106,.232,x)*smoothstep(.018,.185,y);
    float wisp=smoothstep(.13,.29,high)*smoothstep(.03,.35,y)*.5;
    float edge=clamp(.5+(x-cloudMap(uv+sun.xz*.011))*6.,.0,1.);
    vec3 clouds=mix(vec3(.52,.66,.73),vec3(1.07,1.036,.986),edge);
    clouds=mix(clouds,mix(vec3(.31,.223,.233),vec3(1.32,.746,.42),edge)*(.52+az*.61),dusk);
    clouds=mix(clouds,mix(vec3(.015,.033,.072),vec3(.075,.125,.20),edge),night);
    sky=mix(sky,clouds,clamp(low+wisp*.68,0.,1.));
    if(night>.1){
      vec2 star=vec2(atan(d.z,d.x),asin(d.y))*190.;
      float h=r(floor(star));
      float radius=length(fract(star)-.5);
      sky+=vec3(.83,.91,1.)*(1.-smoothstep(.0,.135,radius))*smoothstep(.96,.999,h)*smoothstep(.03,.3,y)*(1.-low);
    }
    vec3 halo=mix(vec3(1.,.893,.723),vec3(1.,.495,.213),dusk);
    halo=mix(halo,vec3(.51,.69,1.),night);
    float glow=(.129*pow(s,5.)+.22*pow(s,34.)+.45*pow(s,220.)+2.*pow(s,1800.))*(1.-.85*night);
    float disk=8.*smoothstep(.99976-.00019*night,.99981-.00019*night,s);
    sky+=halo*(glow+disk)*(1.-.87*low);
    gl_FragColor=vec4(sky,1.);
  }`
 }))
 sky.frustumCulled=false;sky.renderOrder=6;scene.add(sky)
 const water=new T.Mesh(new T.PlaneGeometry(4600,4600).rotateX(-Math.PI/2),new T.ShaderMaterial({
  uniforms:{...env,shore:{value:shore},scale:{value:groundScale},lakeColor:{value:null},lakeVP:{value:new T.Matrix4()},mirrorValid:{value:0}},
  vertexShader:`varying vec3 p;uniform mat4 lakeVP; varying vec4 mirrorPosition;
    void main(){p=position;mirrorPosition=lakeVP*vec4(p,1.);gl_Position=projectionMatrix*viewMatrix*vec4(p,1.);}`,
  fragmentShader:`
  varying vec3 p;uniform float t,dusk,night,scale;uniform sampler2D noiseMap,shore,lakeColor;uniform vec3 sun;
  uniform float mirrorValid;varying vec4 mirrorPosition;
  void main(){
   vec3 v=normalize(cameraPosition-p);
   float dist=distance(cameraPosition,p);
   vec4 n=texture2D(noiseMap,p.xz*vec2(.0021,.0045)+vec2(t*.0011,t*.00061));
   vec4 w=texture2D(noiseMap,p.xz*vec2(.016,.03)-t*.004);
   vec4 small=texture2D(noiseMap,p.xz*vec2(.045,.117)+t*.016);
   vec2 def=vec2(.53*n.g+.47*w.r-.5,n.b*.38+w.g*.62-.5)+.275*(small.gb-.5);
   vec3 norm=normalize(vec3(def.x,.87+smoothstep(12.,215.,dist)*1.86,def.y));
   float glance=1.-clamp(dot(v,norm),0.,1.);
   float f=glance*glance*glance;
   vec2 waterUV=(p.xz+vec2(80.,0.))/scale+.5;
   float hole=texture2D(shore,waterUV).x-.5;
   float shallow=smoothstep(-.14,.01,hole+def.y*.022);
   float foam=smoothstep(-.011,.007,hole+.015*(small.r-.5)+def.y*.007);
   vec2 uv0=mirrorPosition.xy/max(.001,mirrorPosition.w)*.5+.5;
   vec2 uv=uv0+def*vec2(.009,.024)*mix(1.,.06,smoothstep(50.,440.,dist));
   vec2 border=min(uv,1.-uv);
   float valid=mirrorValid*step(0.,mirrorPosition.w)*smoothstep(.0,.018,min(border.x,border.y));
   vec3 reflected=texture2D(lakeColor,clamp(uv,.001,.999)).rgb;
   vec3 azure=mix(vec3(.28,.576,.76),vec3(.57,.41,.32),dusk)*(1.-.889*night);
   vec3 lake=mix(vec3(.018,.122,.185),vec3(.043,.281,.265),shallow);
   lake+=vec3(.013,.03,.035)*(n.r-.5+w.r*.22);
   lake=mix(lake,lake*vec3(.83,.675,.66),dusk)*(1.-.889*night);
   vec3 mirror=mix(azure,reflected*vec3(.889,.95,1.),valid);
   float strength=(.157+.287*glance+.531*f)*(1.-shallow*.53);
   vec3 c=mix(lake,mirror,strength);
   float spec=clamp(dot(reflect(-v,norm),sun),0.,1.);
   vec3 lamp=mix(vec3(1.,.91,.74),vec3(1.,.495,.16),dusk);
   lamp=mix(lamp,vec3(.36,.565,1.),night);
   c+=lamp*(.39*pow(spec,99.)+2.14*pow(spec,909.))*(1.-night*.66);
   c+=foam*(.16+.11*w.g)*vec3(.82,.91,.87)*(1.-night*.85);
   c+=.017*smoothstep(.68,.91,small.g)*shallow;
   gl_FragColor=vec4(c,1.);
  }`
 }))
 water.renderOrder=4;scene.add(water)
 const reflect=lakeReflection(water,scene)
 return Object.assign(t=>{lightState.t.value=t},{reflect})
}


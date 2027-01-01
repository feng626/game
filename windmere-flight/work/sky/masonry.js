import * as T from 'three'
import {paint,materialTexture,maps,random,lightState} from './materials.js'
// A repeated window atlas is independent of the stonework UVs. This leaves
// the joints aligned and permits each room to have its own lit glass.
function lancets(slim){
 const g=paint(384,640),rnd=random(15)
 const W=slim?82:128,Y=slim?522:571,H=slim?419:525
 function arch(x,y,w,h,color,tip=1.36){
   g.beginPath();g.moveTo(x-w,y);g.lineTo(x-w,y-h+tip*w)
   g.quadraticCurveTo(x-w,y-h+.52*w,x,y-h)
   g.quadraticCurveTo(x+w,y-h+.52*w,x+w,y-h+tip*w)
   g.lineTo(x+w,y);g.closePath()
   if(color){g.fillStyle=color;g.fill()}
 }
 g.shadowColor='rgba(15,9,6,.92)';g.shadowBlur=26;g.shadowOffsetY=12;g.shadowOffsetX=6
 arch(192,Y,W+12,H+15,'#5b4733');g.shadowColor='transparent'
 const outline=g.createLinearGradient(53,0,347,0)
 outline.addColorStop(0,'#e0d1b3');outline.addColorStop(.44,'#c8b99d');outline.addColorStop(1,'#a3947b')
 arch(192,Y,W+9,H+12,outline)
 arch(192,Y-1,W+3,H+1,'#6c6152')
 arch(192,Y-2,W-3,H-6,'#e7d5af')
 arch(192,Y-3,W-9,H-12,'#73604c')
 arch(192,Y-4,W-13,H-16,'#1d1916')
 arch(192,Y-11,W-18,H-38,'#c6b799')
 const glaze=g.createLinearGradient(0,Y-H,0,Y)
 glaze.addColorStop(0,'#24374e');glaze.addColorStop(.25,'#091524');glaze.addColorStop(.97,'#182d3c')
 arch(192,Y-13,W-23,H-46,glaze)
 g.save();g.clip()
 for(let x=40;x<360;x+=22)for(let y=40;y<610;y+=41){
   g.fillStyle=rnd()<.5?'rgba(52,79,109,.32)':'rgba(3,8,25,.2)';g.fillRect(x,y,21,40)
 }
 for(let x=-300;x<719;x+=27){
   g.strokeStyle='#8d82665e';g.lineWidth=1.8
   for(let k of [-1,1]){g.beginPath();g.moveTo(x,48);g.lineTo(x+400*k,600);g.stroke()}
 }
 for(let y=Y-90;y>Y-H+139;y-=87){
   g.fillStyle='#191e24';g.fillRect(20,y,350,8)
   g.fillStyle='#948573';g.fillRect(20,y+2,350,3)
 }
 g.restore()
 const frame=slim?'#746954':'#bbab8b'
 const count=slim?2:3
 for(let i=0;i<count;i++){
  const w=(W-22)/count,x=192-(count-1)*w+i*2*w
  arch(x,Y-12,w-4,H-W*1.28-28,null)
  g.strokeStyle=frame;g.lineWidth=8;g.stroke()
 }
 function rosette(x,y,r){
   g.lineWidth=5;g.strokeStyle='#baac8e';g.beginPath();g.arc(x,y,r,0,Math.PI*2);g.stroke()
   for(let j=0;j<4;j++){const a=j*Math.PI*.5;g.lineWidth=3;g.beginPath();g.arc(x+r*.46*Math.cos(a),y+r*.46*Math.sin(a),r*.39,0,Math.PI*2);g.stroke()}
 }
 rosette(192,Y-H+(slim?86:113),slim?16:32)
 for(const [y,h,c] of [[-3,7,'#f5e5c2'],[4,9,'#ad977b'],[13,6,'#645340'],[19,3,'#b7a184']]){
   g.fillStyle=c;g.fillRect(173-W,Y+y,W*2+38,h)
 }
 const shade=g.createLinearGradient(0,0,0,78);shade.addColorStop(0,'#120e0d56');shade.addColorStop(1,'#120e0d00')
 g.fillStyle=shade;g.fillRect(0,0,384,79)
 return materialTexture(g)
}
export function stonework(type){
 const window=type==='slit'||type==='facade'
 const m=new T.MeshStandardMaterial({vertexColors:true,map:maps.ashlar,normalMap:maps.ashlarNormal,
    normalScale:new T.Vector2(.78,.78),roughness:.92})
 const atlas=window?lancets(type==='slit'):null
 m.onBeforeCompile=s=>{
    Object.assign(s.uniforms,{slates:{value:maps.stone},frameAtlas:{value:atlas},rockNoise:{value:maps.rock},night:lightState.night,dusk:lightState.dusk})
    const vary='varying vec3 wallP;varying vec2 vPanels; varying float roomId;\n'
    s.vertexShader='attribute vec3 panels;\n'+vary+s.vertexShader.replace('#include <begin_vertex>',
    '#include <begin_vertex>\n wallP=position;vPanels=panels.xy;roomId=panels.z;')
    s.fragmentShader=vary+'uniform sampler2D slates,frameAtlas,rockNoise; uniform float night,dusk;\n'+s.fragmentShader.replace('#include <map_fragment>',`
      vec2 mortarUV=vMapUv*vec2(.54,.83)+vec2(.17*roomId,.032*roomId);
      vec3 chips=texture2D(slates,mortarUV).rgb;
      vec3 b=texture2D(map,vMapUv).rgb;
      float r=dot(b,vec3(.347,.479,.174));
      float c=dot(chips,vec3(.27,.56,.17));
      vec3 accent=texture2D(rockNoise,vec2(dot(wallP.xz,vec2(.0261,.0332)),wallP.y*.02)).rgb;
      float stain=dot(accent,vec3(.34,.56,.10))-.169;
      float lightness=clamp(.473+(r-.065)*3.28+(c-.282)*.578+stain*.64,.085,.85);
      vec3 sandstone=mix(vec3(.83,.79,.752),vec3(1.15,1.066,.859),clamp(.57+stain*3.7+b.r-b.b,0.,1.))*lightness;
      float base=smoothstep(14.,27.,wallP.y+stain*13.);
      sandstone*=mix(vec3(.584,.6,.533),vec3(1.),base);
      sandstone*=.911+.12*fract(roomId*33.28);
      vec3 flame=vec3(.0);
      float glass=0.;
      ${window?`
        vec4 pane=texture2D(frameAtlas,vPanels);
        vec2 cell=floor(vPanels)+.32*floor(roomId*336.);
        float hash=fract(sin(dot(cell,vec2(71.31,27.57)))*4571.21);
        glass=smoothstep(.0,.023,pane.b-pane.r*.995)*pane.a;
        float indoors=smoothstep(.91-(.613*night+.35*dusk),.962-(.613*night+.35*dusk),hash);
        flame=indoors*glass*vec3(1.55,.742,.158)*(.65+.6*fract(hash*51.9))*(.75+.53*night+.53*dusk);
        pane.rgb*=mix(vec3(.82+.32*(c-.29)),vec3(.52+.96*fract(hash*15.5)),glass);
        sandstone=mix(sandstone,pane.rgb,pane.a);
      `:''}
      diffuseColor.rgb*=sandstone;
      totalEmissiveRadiance+=flame;
    `).replace('#include <normal_fragment_maps>',`
      vec3 wallMap=texture2D(normalMap,vNormalMapUv).xyz*2.-1.;
      wallMap.xy*=normalScale*(1.-.96*glass);
      normal=normalize(tbn*wallMap);`)
 }
 m.customProgramCacheKey=()=>'stonework'+type
 return m
}
export function patina(){
 const m=new T.MeshStandardMaterial({vertexColors:true,map:maps.slate,normalMap:maps.slateNormal,normalScale:new T.Vector2(.73,.73),roughness:.49,metalness:.18})
 m.onBeforeCompile=s=>{
   Object.assign(s.uniforms,{dust:{value:maps.rock},night:lightState.night,dusk:lightState.dusk})
   s.vertexShader='varying vec3 roofP;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nroofP=position;')
   s.fragmentShader='varying vec3 roofP; uniform sampler2D dust;uniform float night,dusk;\n'+s.fragmentShader.replace('#include <map_fragment>',`
      float scales=texture2D(map,vMapUv).g;
      vec2 p=vec2(dot(roofP.xz,vec2(.031,.044)),roofP.y*.038);
      float soil=texture2D(dust,p).g;
      float grade=clamp(.67+1.24*(scales-.248)+(soil-.156)*1.31,.225,1.3);
      diffuseColor.rgb*=grade;
      totalEmissiveRadiance+=vec3(.005,.013,.023)*(1.-night*.87);
   `).replace('#include <opaque_fragment>',`
    float rim=pow(1.-clamp(dot(normal,normalize(vViewPosition)),0.,1.),3.);
    outgoingLight+=vec3(.126,.208,.264)*rim*(1.-night*.87);
    #include <opaque_fragment>`)
 }
 return m
}


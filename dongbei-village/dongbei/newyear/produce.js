import * as T from 'three'
import {random} from '../../snow/ice.js'

const {cos,sin,PI}=Math
function surface(c,kind,roughness){
  const mat=c.std({roughness,envMapIntensity:1.27,normalMap:c.tex.wear,
    normalScale:new T.Vector2(.118,.118)})
  mat.onBeforeCompile=s=>{
    s.uniforms.grain={value:c.tex.height}
    s.uniforms.crop={value:kind}
    s.vertexShader='varying vec3 localFruit;varying vec2 skin;\n'+s.vertexShader.replace(
      '#include <begin_vertex>','#include <begin_vertex>\nlocalFruit=position;skin=uv;')
    s.fragmentShader='uniform float crop;uniform sampler2D grain;varying vec3 localFruit;varying vec2 skin;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 q=skin+localFruit.xy*vec2(.254,.371);
        float n=texture2D(grain,q*1.321).r;
        float fine=texture2D(grain,skin*vec2(5.21,3.56)).r;
        float top=smoothstep(.033,.85,skin.y);
        float glaze=smoothstep(.56,.804,.45*n+.55*fine);
        vec3 base;
        if(crop<.5){
          // Frozen autumn pear, with frost crystals rather than a painted white spot.
          base=mix(vec3(.021,.009,.007),vec3(.211,.102,.043),n*n);
          float ice=smoothstep(.566,.871,n*.481+fine*.354+top*.249);
          base=mix(base,vec3(.74,.721,.653),ice*.825);
          base*=1.-.73*smoothstep(.852,1.,skin.y);
        }else if(crop<1.5){
          base=mix(vec3(.651,.23,.011),vec3(1.,.749,.231),n*.61+top*.383);
          base*=.87+.25*fine;
        }else if(crop<2.5){
          vec2 kernels=skin*vec2(16.,24.);
          kernels.x+=skin.y*.412;
          kernels.y+=.096*sin(floor(kernels.x)*2.13);
          vec2 centre=fract(kernels)-.5;
          float edge=length(centre*vec2(1.,.969));
          float rim=smoothstep(.318,.538,mix(max(abs(centre.x),abs(centre.y)),edge,.42));
          float light=1.-smoothstep(.037,.248,length(centre-vec2(.093,.203)));
          float fade=smoothstep(.326,.854,length(fwidth(skin*vec2(16.,24.))));
          rim=mix(rim,.266,fade);
          base=mix(vec3(.996,.522+.093*n,.044),vec3(.327,.093,.009),rim*.791);
          base+=vec3(.54,.362,.196)*light*(1.-fade);
          base*=.811+.189*n+.153*fine;
        }else if(crop<3.5){
          vec2 weave=skin*vec2(67.,6.);
          weave.x+=.5*floor(weave.y);
          vec2 centre=abs(fract(weave)-.5);
          float seam=smoothstep(.29,.5,centre.y)+.451*step(.438,centre.x);
          base=mix(vec3(.243,.09,.027),vec3(.689,.381,.178),n)*(.927+.167*fine);
          base*=1.-.433*seam;
        }else if(crop<4.5){
          base=mix(vec3(.252,.006,.001),vec3(.973,.04,.004),n+.216*top);
          base+=vec3(.242,.122,.031)*glaze;
        }else{
          base=mix(vec3(.684,.079,.002),vec3(1.,.364,.007),.462*n+.372*top+.101*fine);
          base*=.802+.279*fine;
        }
        diffuseColor.rgb=base*(.326+.754*top);
      `)
  }
  return mat
}

function round(k,mat,x,y,z,size,kind,angle){
  const geo=new T.SphereGeometry(1,18,13),p=geo.attributes.position
  for(let i=0;i<p.count;i++){
    const a=p.getX(i),b=p.getY(i),w=p.getZ(i),side=sin(4.7*Math.atan2(a,w)+angle)
    const r=size*(1+.023*side+.018*sin(7*b+3*a)+.021*cos(9*w+b))
    const width=kind===0?1-.256*b:kind===1?1+.138*Math.max(0,-b):1+.092*b
    const h=kind===1?Math.max(-.613,b)*.948:kind===0?b*1.189:b*.932-.123*Math.abs(b)**9
    p.setXYZ(i,a*r*width,r*h,w*r*width)
  }
  geo.computeVertexNormals()
  k.add(geo,mat,x,y,z,0,angle,.117*cos(angle),['round',2*size,2*size,2*size])
}

export const cornFinish=c=>c.m.corn??=surface(c,2,.559)

// The geometry below stays grouped with its basket's existing rigid body.
// No kernels or individual wicker strands participate in the physics budget.
export function marketProduce(c){
  const pear=surface(c,0,.226),bun=surface(c,1,.377),corn=cornFinish(c)
  const cane=surface(c,3,.672),sugar=surface(c,4,.199),apple=c.m.apple
  const citrus=surface(c,5,.361)
  const rnd=random(5928)
  function single(k,type,x,y,z,size,a=0){
    round(k,[pear,bun,citrus][type],x,y+size*[1.134,.571,.835][type],z,size,type,a)
    if(type===0)k.beam([x,y+size*2,z],[x+.009,y+size*2.603,z+.004],.0024,0x4c321a,7,.0018)
    if(type===1)k.ball(x,y+1.487*size,z,.0064,.0027,.0064,0xac1807,9)
    if(type===2){
      k.ball(x,y+size*1.672,z,.006,.003,.005,0x635927,9)
      const leaf=new T.SphereGeometry(1,11,6).scale(.023,.003,.009)
      k.add(leaf,0x446220,x+.017*cos(a),y+size*1.798,z-.017*sin(a),0,a,.248)
    }
  }
  function wicker(k,x,y,z){
    k.cyl(x,y+.071,z,.272,.14,cane,0,0,0,33,.343)
    k.cyl(x,y+.147,z,.326,.012,0x69432c,0,0,0,29)
    for(const v of [0,1]){
      const r=v?.336:.283
      k.add(new T.TorusGeometry(r,.014,6,36),c.m.oak,x,y+(v?.145:.018),z,PI*.5)
    }
  }
  function ears(k,x,y,z){
    for(let i=-3;i<=3;i++){
      const a=-i*.194,dx=x+i*.056,v=z+(i%2)*.121,h=y+.233
      k.cyl(dx,h,v,.053,.318,corn,0,0,a,16,.038)
      k.ball(dx-.164*sin(a),h+.164*cos(a),v,.037,.046,.037,0xcd963e,9,a)
      for(const d of [-1,1])k.ball(dx+.077*sin(a)+.024*d,h-.071*cos(a),v+.017,.024,.134,.029,
        d===1?0xb18945:0xaf8537,10,a+d*.182)
    }
  }
  function steamed(k,x,y,z){
    for(let i=0;i<11;i++){
      const a=i*PI*.25,low=i<8,r=low?.214:.087
      const u=x+r*sin(low?a:i*2.094),v=z+r*cos(low?a:i*2.094)
      const height=y+(low?.043:.142),s=.072+.005*rnd()
      round(k,bun,u,height,v,s,1,a)
      k.ball(u+.004,height+.93*s,v,.009,.0041,.009,0xae2011,7)
    }
  }
  function mound(k,x,y,z,frozen,red){
    for(let j=0;j<19;j++){
      const inner=j>=11,top=j===18
      const radius=top?0:inner?.142:.239
      const angle=(inner?(j-11)/7+.071:j/11)*2*PI
      const u=x+radius*sin(angle),v=z+radius*cos(angle)
      const h=y+(frozen?.072:.058)+(top?.173:inner?.094:0)+.018*rnd()
      const r=.064+.007*rnd()
      if(frozen||red){
        const a=.51*rnd()-.247
        round(k,frozen?pear:apple,u,h,v,r,frozen?0:2,angle)
        k.beam([u,h+r*.718,v],[u+r*a,h+r*(frozen?1.526:1.143),v+.006],.0032,0x513620,5)
      }else k.ball(u,h,v,r,r*.92,r,0xfa9124,14)
    }
  }
  function stick(k,x,y,z,scale,a){
    const u=sin(a)*scale,v=cos(a)*scale
    k.beam([x,y,z],[x+u*.743,y+v*.743,z],.004,c.m.oak,8)
    for(let j=0;j<7;j++){
      const h=.294+j*.068,r=(.034+.006*rnd())*scale
      k.ball(x+u*h,y+v*h,z,r,r*.94,r,sugar,12)
    }
  }
  return {wicker,ears,steamed,mound,stick,single}
}

import * as T from 'three'

// Long gravity waves carry the floating boards. Each row contains a
// horizontal wave vector (rad/m), amplitude, and angular speed. Render
// and simulation read the same components and the same slow-motion clock.
const data=[
  [.439,.281,.036],[-.255,.761,.0231],[1.147,.189,.013],[.787,-1.428,.0097]
]
const waves=data.map(([u,v,a])=>new T.Vector4(u,v,a,Math.sqrt(9.81*Math.hypot(u,v))))
export function seaLevel(x,z,t){
  let h=.147
  for(const k of waves)h+=k.z*Math.sin(k.x*x+k.y*z-k.w*t)
  return h
}

export function coast(scene,noise){
  const rings=Array.from({length:10},()=>new T.Vector4(0,0,-30,0))
  const uniforms={clock:{value:0},waveNoise:{value:noise},
    longWave:{value:waves},landing:{value:rings},count:{value:0}}
  let current=0
  function hit(e,time){
    if(e.x<109||e.x===undefined||Math.abs(e.z+22)>61||e.y>3.5)return
    const p=e.type==='shock'?1.53:e.spread??.73
    let smallest
    for(const a of rings){
      const age=time-a.z
      if(age<.14&&Math.hypot(e.x-a.x,e.z-a.y)<1.67){
        a.w=Math.min(1.67,Math.max(p,a.w)+.074)
        return
      }
      if(!smallest||a.w-.46*age<smallest.w-.46*(time-smallest.z))smallest=a
    }
    if(time-smallest.z<.313&&p+.076<smallest.w)return
    smallest.set(e.x,e.z,time,p)
    current=Math.min(rings.length,current+1)
  }
  function reset(){
    for(const a of rings)a.set(0,0,-30,0)
    current=0
  }
  const mat=new T.ShaderMaterial({uniforms,side:T.DoubleSide,
    vertexShader:`varying vec3 p;
      uniform float clock;
      uniform vec4 longWave[4];
      void main(){
        p=position;
        for(int i=0;i<4;i++){
          vec4 k=longWave[i];
          p.y+=k.z*sin(dot(p.xz,k.xy)-k.w*clock);
        }
        gl_Position=projectionMatrix*modelViewMatrix*vec4(p,1.);
      }`,
    fragmentShader:`uniform float clock;
      varying vec3 p;
      uniform vec4 longWave[4],landing[10];
      uniform sampler2D waveNoise;
      uniform int count;
      void main(){
        if(p.x<168.&&abs(p.z+22.)>57.)discard;
        vec3 v=normalize(cameraPosition-p);
        float dist=length(cameraPosition-p);
        vec2 q=p.xz;
        vec2 slopes=vec2(0.);
        for(int i=0;i<4;i++){
          vec4 k=longWave[i];
          slopes+=k.z*k.xy*cos(dot(q,k.xy)-k.w*clock);
        }
        mat2 wind=mat2(.891,.454,-.454,.891);
        vec2 sw=wind*q;
        vec2 swell=vec2(sin(dot(q,vec2(.352,-.164))-clock*.514),
          cos(dot(q,vec2(.269,.232))+clock*.592));
        vec2 a=texture2D(waveNoise,sw*vec2(.026,.074)-vec2(.009,.017)*clock+swell*.034).rg-.5;
        vec2 b=texture2D(waveNoise,wind*sw.yx*vec2(.057,.138)+vec2(.013,.021)*clock+a*.24).rg-.5;
        float detail=1.-smoothstep(20.,91.,dist);
        float chop=cos(sw.y*4.82+1.9*swell.x+sw.x*.735-3.21*clock)
             +.48*sin(sw.x*3.185+sw.y*2.91+swell.y*2.04+2.17*clock);
        slopes+=detail*(.92*a+.69*b+vec2(.022,.041)*chop);
        float rings=0.;
        for(int i=0;i<10;i++){
          if(i>=count)break;
          vec4 r=landing[i];
          float age=clock-r.z;
          if(age>2.95||age<0.)continue;
          vec2 diff=q-r.xy;
          float d=length(diff)+.001;
          float trail=d-age*(1.84+r.w*.58);
          if(trail>.32||trail< -1.93)continue;
          float k=trail+.081*swell.x+.067*swell.y+.041*chop+.293*a.x+.213*b.y;
          float fall=r.w*(1.-smoothstep(.211,2.95,age))/(.68+d*.572);
          float wave=cos(14.1*k-3.211*k*k)*exp(-4.9*(k+.195)*(k+.195))*(1.-smoothstep(.06,.31,k));
          slopes+=diff/d*wave*fall*.351;
          rings+=max(0.,wave)*fall*clamp(.48+3.41*a.y+2.92*b.x+.21*chop,0.,1.);
        }
        vec3 n=normalize(vec3(-slopes.x,1.,-slopes.y));
        float f=pow(1.-clamp(dot(v,n),0.,1.),3.27);
        vec3 reflected=reflect(-v,n);
        vec3 light=normalize(vec3(-.81,.294,-.526));
        float sun=max(0.,dot(reflected,light));
        float glow=.65*pow(sun,72.)+1.1*pow(sun,432.);
        vec3 cloud=mix(vec3(.522,.655,.758),vec3(.207,.359,.518),smoothstep(.014,.84,reflected.y));
        vec2 atoll=(q-vec2(144.,-22.))/vec2(13.81,16.68);
        float angle=atan(atoll.y,atoll.x);
        float r=length(atoll)/(.991+.087*sin(3.*angle-.37)+.076*sin(angle*5.+1.2)+.039*cos(9.*angle)+.014*sin(angle*15.));
        float wall=114.6+2.16*sin((p.z+22.)*.228)+1.01*sin((p.z+22.)*.532)+.42*sin(p.z*1.32);
        float shoal=1.-smoothstep(.15,7.81,min(abs(r-1.)*15.,abs(p.x-wall)));
        vec3 deep=mix(vec3(.012,.072,.106),vec3(.035,.166,.177),shoal);
        vec3 c=mix(deep,cloud,.09+.88*f)+vec3(.988,.724,.452)*glow;
        float uneven=.033*chop+.3*a.x+.127*b.y;
        float foam=1.-smoothstep(.018,.137,abs(r-.963+uneven));
        float shore=1.-smoothstep(.09,1.21,abs(p.x-wall+uneven*8.));
        float spray=smoothstep(-.011,.146,a.x+b.x+uneven*.52);
        c+=(foam+shore)*(.102+spray*.531);
        c*=.947+.043*chop*detail+.264*spray;
        c+=min(.25,rings*.182)*vec3(.72,.873,.91);
        c=mix(c,vec3(.44,.595,.714),smoothstep(29.,173.,dist));
        gl_FragColor=vec4(c,1.);
        #include <colorspace_fragment>
      }`
  })
  // Concentrate samples near the piers. The horizon only needs a few
  // large triangles, while the moving shoreline needs short ones.
  const geo=new T.PlaneGeometry(1,1,248,236)
  const pos=geo.attributes.position,uv=geo.attributes.uv
  for(let j=0;j<pos.count;j++){
    const u=uv.getX(j),v=uv.getY(j)*2-1
    const x=110+u*95+Math.max(0,u-.651)**2*3420
    const z=-22-v*76-Math.sign(v)*Math.max(0,Math.abs(v)-.74)**2*2892
    pos.setXYZ(j,x,.147,z)
  }
  const surface=new T.Mesh(geo,mat)
  surface.name='辽东海湾'
  surface.userData.horizon=true
  surface.renderOrder=17
  scene.add(surface)
  function render(t,visible){
    uniforms.clock.value=t
    if(current&&rings.every(a=>t-a.z>3))reset()
    uniforms.count.value=current
    surface.visible=visible
  }
  return {hit,reset,render,rings}
}

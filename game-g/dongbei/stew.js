import {hob} from './kitchen.js'
import * as T from 'three'
import {random,clamp} from '../snow/ice.js'
import {TAU} from '../snow/road.js'
import {simmer} from './supper.js'

const circle=(n,r)=>[Math.cos(n)*r,Math.sin(n)*r]
const shape=pts=>new T.LatheGeometry(pts.map(a=>new T.Vector2(...a)),68)
function ring(k,r,y,b,m){k.add(new T.TorusGeometry(r,b,7,56),m,0,y,0,Math.PI/2)}

// The broth and oil move at different rates. Heat changes the surface
// normals, the ring of bubbles, and the browning on the corn cakes.
export function broth(c,tex,toppings){
  const clock={value:0},heat={value:0},wake={value:new T.Vector4()}
  const soup=c.std({color:0xab4823,roughness:.318,metalness:.017,envMapIntensity:.715})
  soup.onBeforeCompile=s=>{
    Object.assign(s.uniforms,{clock,heat,wake,oil:{value:tex.height},contactMap:{value:toppings??tex.height},batched:{value:toppings?1:0}})
    const both='uniform float clock,heat,batched;uniform vec4 wake;varying vec2 pan;\n'
    s.vertexShader=both+s.vertexShader.replace('#include <begin_vertex>',`
      #include <begin_vertex>
      pan=position.xz;
      if(batched>0.){
        float d=distance(pan,wake.xy);
        float cap=1.-smoothstep(.35,.449,length(pan));
        float ladle=sin(d*108.-clock*17.4)*wake.w*(1.-smoothstep(.0,.314,d));
        float roll=sin(pan.x*47.+clock*7.)*cos(pan.y*71.-clock*5.42)*heat;
        transformed.y+=cap*(.0064*ladle+.0021*roll);
      }`)
    s.fragmentShader=both+'uniform sampler2D oil,contactMap;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 wakeDir=pan-wake.xy;
        float radius=length(wakeDir);
        float front=cos(radius*108.-clock*17.4)*wake.w*(1.-smoothstep(.0,.314,radius));
        vec2 ripple=wakeDir/(.017+radius)*front;
        vec2 flow=pan*1.97+.014*vec2(sin(clock*.571),cos(clock*.762))+.019*ripple;
        float fat=texture2D(oil,flow).r;
        float stock=texture2D(oil,flow*3.023+clock*.023).r;
        float sheen=smoothstep(.54,.65,.79*fat+.21*stock);
        float occluded=batched*texture2D(contactMap,pan+.5).r;
        float rim=batched*smoothstep(.331,.437,length(pan));
        diffuseColor.rgb=mix(vec3(.091,.023,.006),vec3(.517,.174,.035),sheen);
        diffuseColor.rgb+=vec3(.133,.054,.014)*stock;
        diffuseColor.rgb*=(.74+.223*heat)*(1.-.739*occluded)*(1.-.63*rim);`)
      .replace('#include <roughnessmap_fragment>',`
        #include <roughnessmap_fragment>
        roughnessFactor=clamp(roughnessFactor+.168*occluded+.131*rim-.071*sheen,.245,.77);`)
      .replace('#include <normal_fragment_maps>',`
        #include <normal_fragment_maps>
        vec2 drift=(vec2(fat,stock)-.489)*.42;
        vec2 wave=vec2(sin(length(pan)*171.-clock*9.14),cos(pan.y*109.+clock*7.42));
        drift+=.233*ripple+.052*heat*wave;
        normal=normalize(normal+mat3(viewMatrix)*vec3(drift.x,0.,drift.y));`)
      .replace('#include <lights_fragment_end>',`
        #include <lights_fragment_end>
        // Spread the broad reflection of the sky across the film of fat.
        // Keep the reflected colours even in the low-cost, non-HDR view.
        vec3 spec=reflectedLight.directSpecular;
        float peak=max(spec.r,max(spec.g,spec.b));
        reflectedLight.directSpecular*=1./(1.+1.79*peak);`)
  }
  return {soup,clock,heat,wake}
}
// A cross-cut has two belly flaps and a spine. Draw the grain in arcs
// following the muscle, then tarnished silver skin round the outer edge.
function cutlet(k,x,z,yaw,r,skin,rng){
  const outline=[[-.401,-.795],[-.116,-.92],[.22,-.916],[.55,-.757],[.718,-.426],[.855,-.058],
    [.85,.4],[.65,.792],[.404,.985],[.183,1.094],[.017,1.041],[.104,.753],[.314,.631],[.46,.307],[.298,.181],[.062,.366],[-.088,.622],
    [-.37,.88],[-.544,.89],[-.793,.619],[-.893,.197],[-.91,-.224],[-.821,-.474],[-.666,-.673],[-.482,-.843]]
  // Wider than a fillet and tapered enough to leave the belly cavity open.
  const path=outline.map(([u,v])=>[u*1.264,v])
  const a=Math.cos(yaw),b=Math.sin(yaw)
  const p=(u,v,h)=>[x+(a*u+b*v)*r,.011+r*(h+.056*u-.046*v),z+(a*v-b*u)*r]
  const slab=(s,h,d,mat)=>{
    const form=new T.Shape(path.map(([u,v])=>new T.Vector2(u*s*r,v*s*r)))
    const solid=new T.ExtrudeGeometry(form,{depth:r*d,steps:1,bevelSegments:2,bevelSize:.032*r,bevelThickness:.029*r})
    solid.rotateX(Math.PI/2)
    const pos=solid.attributes.position
    for(let j=0;j<pos.count;j++){
      const pt=p(pos.getX(j)/r,pos.getZ(j)/r,h+pos.getY(j)/r)
      pos.setXYZ(j,...pt)
    }
    solid.computeVertexNormals()
    k.add(solid,mat,0,0,0)
  }
  slab(1,.343,.567,skin)
  slab(.905,.405,.132,0xe5ad69)
  k.ball(...p(-.146,-.234,.418),r*.159,r*.061,r*.137,0x95481c,12)
  k.ball(...p(-.146,-.234,.444),r*.079,r*.048,r*.087,0xffdda0,10)
  for(const side of [-1,1]){
    for(let j=0;j<5;j++){
      const v=-.61+j*.202
      const right=side>0
      const tip=j===0?.548:j===1?.783:.884
      const offset=j===4&&right?.49:.043
      const draw=([u,v],h)=>p(side*u,v,h)
      const arc=[[offset,v],[.421+.29*offset,v-.119],[tip,v+.094]]
      k.pipe(arc.map(q=>draw(q,.43)),r*(.012+.019*rng()),j&1?0xc88142:0xbf6934,11)
      k.pipe(arc.map(([u,v])=>draw([u,v+.035],.431)),r*.012,0xffdaa1,9)
    }
  }
  for(let i=0;i<path.length;i++){
    const q=path[i],w=path[(i+1)%path.length]
    for(let j=0;j<3;j++){
      const t=.17+.302*j
      k.ball(...p((1-t)*q[0]+t*w[0],(1-t)*q[1]+t*w[1],.066+.208*rng()),
        r*.058,r*.051,r*.047,[0xb18855,0x9d7544,0x69513b][j],6)
    }
  }
}
function toppings(k,c,rng,serving=false){
  const skin=c.std({color:0x6a4d39,roughness:.266,metalness:.193})
  const steaks=serving?[[-.061,.011,1.052,.15]]:[[-.132,-.043,.958,.094],[.08,-.118,-.785,.091],[-.041,.131,-1.144,.079]]
  for(const a of steaks)cutlet(k,...a,skin,rng)
  const tofu=serving?[[.179,.078,.56],[-.19,-.172,.11],[.115,.167,.466],[.101,-.164,-.79]]:
    [[.191,.082,.56],[-.19,-.141,.11],[.135,.149,.466],[-.212,.086,1.143],[-.049,-.209,.182]]
  for(const [x,z,a] of tofu){
    k.box(x,.013,z,.081,.051,.064,0xf5ca7e,-.19,a,-.183,.008)
    for(let i=0;i<9;i++){
      const u=rng()-.5,v=rng()-.5
      k.ball(x+u*.058,.038-.009*u+.009*v,z+v*.042,.002,.002,.002,0xb67934,5)
    }
  }
  const herbs=serving?[[.003,-.014,.089],[-.142,.041,.082],[.154,.092,.056],[.215,-.101,.021],[-.036,-.215,.023],[-.081,.223,.021]]:
    [[-.146,-.006,.068],[.107,-.162,.065],[.195,.085,.058],[-.031,.205,.059],[.121,.188,.027],[-.073,-.16,.022]]
  for(const [x,z,y] of herbs){
    for(let i=0;i<5;i++){
      const v=x+rng()*.063-.046,w=z+rng()*.063-.031
      k.add(new T.TorusGeometry(.008+rng()*.006,.0036,6,12),[0xadca49,0x719622,0x468227][i%3],v,y+.006*rng(),w,1.19+rng()*.71,0,rng()*.4)
    }
    for(let i=0;i<4;i++)k.ball(x+rng()*.056,y,z-.044+rng()*.087,.005,.002,.003,0xffcf86,6,i*.271)
  }
  const peppers=serving?[[-.098,.086,-.079,.51],[.071,.024,.223,.36],[.173,.025,-.053,-.899],[-.176,.027,.166,.372]]:
    [[-.142,.068,-.068,-.72],[.076,.068,-.078,.451],[.004,.064,.146,-.375],[.217,.026,-.069,-.844],[-.184,.025,.174,.545]]
  for(const [x,y,z,a] of peppers){
    const p=(u,v,dy)=>[x+Math.cos(a)*u+Math.sin(a)*v,y+dy,z+Math.cos(a)*v-Math.sin(a)*u]
    k.pipe([p(-.063,-.023,-.006),p(-.009,.002,.001),p(.041,.003,-.004)],.009,0xb81a08,12)
    k.pipe([p(-.059,-.021,0),p(-.018,.001,.011),p(.027,.003,.004)],.003,0xe44c16,10)
    k.beam(p(.037,.003,-.003),p(.051,.008,0),.006,0x585618,8,.002)
  }
}
// Iron blocks direct light from the fire below the pan. The hot rim,
// window and sky still light the food from above.
export function screenFire(mesh,glow){
  const mat=mesh.material
  const previous=mat.onBeforeCompile
  const key=mat.customProgramCacheKey()
  mat.customProgramCacheKey=()=>key+'-wok'
  mat.onBeforeCompile=s=>{
    previous.call(mat,s)
    s.uniforms.embers=glow
    const lights=T.ShaderChunk.lights_fragment_begin.replace('getPointLightInfo( pointLight, geometryPosition, directLight );',`
      getPointLightInfo( pointLight, geometryPosition, directLight );
      directLight.color*=smoothstep(-.24,.12,inverseTransformDirection(directLight.direction,viewMatrix).y);`)
    s.fragmentShader='uniform float embers;\n'+s.fragmentShader.replace('#include <lights_fragment_begin>',lights+'\nirradiance+=vec3(1.14,.736,.486)*embers;')
  }
}
export function stew(scene,c,tex){
  const rng=random(5684),pan=c.kit(scene),{soup,clock,heat}=broth(c,tex)
  pan.root.name='Cast iron stew pot'
  const iron=c.std({color:0x242528,metalness:.51,roughness:.486,normalMap:tex.wear,normalScale:new T.Vector2(.117,.119)})
  const rim=c.std({color:0x514942,metalness:.725,roughness:.35})
  const baked=c.std({color:0xf0bd64,roughness:.88,normalMap:tex.height,normalScale:new T.Vector2(.25,.14)})
  const fresh=new T.Color(0xf1ca73),golden=new T.Color(0xdf8829)
  pan.add(shape([[.003,.012],[.108,.011],[.198,.036],[.264,.082],[.332,.162],[.389,.258],[.415,.348],[.433,.357],[.433,.377],
    [.401,.377],[.395,.344],[.364,.27],[.311,.17],[.249,.096],[.165,.05],[.001,.026]]),iron,0,0,0)
  ring(pan,.424,.375,.009,rim)
  ring(pan,.413,.342,.008,iron)
  for(const side of [-1,1]){
    pan.pipe([[side*.389,.338,-.107],[side*.478,.362,-.097],[side*.507,.392,0],[side*.478,.362,.097],[side*.389,.338,.107]],.021,iron,21)
    for(let j=0;j<2;j++){
      const z=(j-.5)*.148
      pan.ball(side*.412,.34,z,.016,.017,.016,rim,11)
    }
  }
  const hanger=c.kit(pan.root)
  hanger.pipe([[-.471,.371,0],[-.336,.588,0],[-.112,.717,0],[0,.729,0],[.112,.717,0],[.336,.588,0],[.471,.371,0]],.009,iron,32)
  hanger.finish()
  pan.finish()
  const food=c.kit(pan.root)
  food.cyl(0,0,0,.325,.023,soup,0,0,0,68,.334)
  toppings(food,c,rng)
  food.finish(false)
  const cakes=c.kit(pan.root)
  for(let i=0;i<9;i++){
    const a=(i+.337)/9*TAU
    const [x,z]=circle(a,.338)
    const pancake=new T.SphereGeometry(1,21,13),p=pancake.attributes.position
    for(let i=0;i<p.count;i++){
      const r=.954+.061*rng(),w=p.getX(i)*.102*r,s=p.getZ(i)*.027
      p.setXYZ(i,w,.094*p.getY(i)*r,s-w*w*1.46)
    }
    pancake.computeVertexNormals()
    cakes.add(pancake,baked,x,.276,z,.523,Math.PI/2-a,0)
    for(let j=0;j<9;j++){
      const s=(rng()-.5)*.12,y=.245+rng()*.097,r=.305+(y-.276)*.49
      cakes.ball(Math.cos(a)*r+Math.sin(a)*s,y,Math.sin(a)*r-Math.cos(a)*s,.005+rng()*.006,.007,.006,0x9d5117,6)
    }
  }
  cakes.finish(false)
  const glow={value:0}
  for(const group of [food,cakes])for(const obj of group.root.children){
    if(obj.material.vertexColors)obj.material=obj.material.clone()
    screenFire(obj,glow)
  }
  const count=83,bubbles=new T.InstancedMesh(new T.SphereGeometry(1,8,5),c.std({color:0xf9bf6a,transparent:true,opacity:.72,depthWrite:false,roughness:.18,metalness:.1}),count)
  screenFire(bubbles,glow)
  pan.root.add(bubbles);bubbles.frustumCulled=false
  const dummy=new T.Object3D(),foam=Array.from({length:count},()=>({
    r:.006+.014*rng(),a:rng()*TAU,d:.194+.127*rng(),v:1.39+rng()*2.747,h:rng()}))
  return (g,t)=>{
    const meal=g.cooking
    pan.root.visible=!!meal?.fish&&!g.county?.broken.has(meal.id)
    if(!pan.root.visible)return
    const indoor=meal.id==='stove'
    if(indoor)pan.root.position.set(18,hob-.008,1.43)
    else pan.root.position.set(16.83,.656,9.66)
    hanger.root.visible=!indoor
    pan.root.scale.setScalar(indoor?.741:1)
    const done=clamp(1-meal.left/simmer),boil=g[meal.id]>0?clamp(done*1.294):0
    baked.color.copy(fresh).lerp(golden,done)
    glow.value=g[meal.id]>0?.989+.048*Math.sin(12.71*t):.177
    heat.value=boil
    clock.value=g[meal.id]>0?t:t*.042
    food.root.position.y=.184+.004*Math.sin(t*9)*boil
    food.root.rotation.y=indoor?.54+.015*boil*Math.sin(4*t):.029*boil*Math.sin(3.502*t)
    let written=0
    if(boil>0)for(const f of foam){
      const u=(t*f.v+f.h)%1
      const r=f.r*Math.sqrt(u)*boil
      const [x,z]=circle(f.a+.029*Math.sin(f.v*t),f.d)
      dummy.position.set(x,.186+boil*.012*u,z)
      dummy.scale.set(r,r*.875,r);dummy.updateMatrix()
      bubbles.setMatrixAt(written++,dummy.matrix)
    }
    bubbles.count=written;bubbles.instanceMatrix.needsUpdate=true
  }
}

// A blue-rimmed enamel bowl with a stamped red plum pattern. The visible
// serving uses the same camera and gloves as the tools.
export function enamelBowl(scene,c,gear,glove,tex){
  const bowl=c.kit(scene),k=bowl
  const china=c.std({color:0xede7ce,roughness:.182,metalness:.138})
  const blue=c.std({color:0x114483,roughness:.215,metalness:.189})
  const {soup:food,heat,clock}=broth(c,tex)
  heat.value=.364
  k.root.name='Blue rim soup bowl'
  k.add(shape([[.001,.007],[.065,.006],[.071,.009],[.071,.018],[.087,.026],[.109,.043],[.123,.061],[.134,.083],[.139,.104],[.144,.115],[.145,.12],[.138,.121],[.132,.109],[.122,.082],[.074,.029],[.001,.023]]),china,0,0,0)
  ring(k,.144,.119,.005,blue)
  ring(k,.137,.102,.0016,blue)
  ring(k,.113,.046,.0017,blue)
  ring(k,.069,.007,.003,blue)
  for(const theta of [0,1.015,-1.015,2.14,-2.14,3.14]){
    for(let i=0;i<5;i++){
      const a=TAU*i/5
      const t=theta+.096*Math.cos(a),y=.075+.012*Math.sin(a),r=.132+.431*(y-.075)
      k.ball(Math.sin(t)*r,y,Math.cos(t)*r,.0089,.0087,.0084,0xbe2014,9)
    }
    k.ball(Math.sin(theta)*.134,.075,Math.cos(theta)*.134,.006,.006,.006,0xf5b436,8)
    for(const s of [-1,1]){
      const t=theta+.22*s
      k.ball(Math.sin(t)*.13,.072,Math.cos(t)*.13,.01,.005,.005,0x305954,9,s*.4)
    }
  }
  const soup=c.kit(k.root,0,.099,0)
  soup.cyl(0,0,0,.132,.009,food,0,0,0,62)
  const chunks=c.kit(soup.root)
  toppings(chunks,c,random(1175),true)
  chunks.root.scale.setScalar(.406)
  chunks.finish(false);soup.finish(false);k.finish(false)
  const steam=[],haze=new T.ShaderMaterial({transparent:true,depthWrite:false,side:T.DoubleSide,
    uniforms:{sec:{value:0}},
    vertexShader:`varying vec2 flow;uniform float sec;
      void main(){flow=uv;vec3 p=position;p.x+=.017*uv.y*sin(p.y*27.+sec*3.25);
        gl_Position=projectionMatrix*modelViewMatrix*vec4(p,1.);}`,
    fragmentShader:`varying vec2 flow;uniform float sec;
      void main(){
        float x=flow.x-.5,y=flow.y;
        float w=.6+.3*sin(y*19.-sec*6.7)+.12*sin(y*55.-sec*9.);
        float a=exp(-x*x*24.)*sin(3.14159*y)*w;
        gl_FragColor=vec4(.79,.837,.91,.199*a);
        #include <colorspace_fragment>
      }`})
  for(let j=0;j<4;j++){
    const m=new T.Mesh(new T.PlaneGeometry(.099,.247,1,12),haze)
    k.root.add(m);m.renderOrder=7;steam.push(m)
  }
  for(const s of [-1,1]){
    const arm=c.kit(k.root)
    const grip=[s*.174,.027,.003]
    glove(c,arm,grip,[.09*s,.304,-.938],[s*.435,-.101,.473],gear,s)
    arm.finish(false)
  }
  const rise=(n,a,b)=>T.MathUtils.smoothstep(n,a,b)
  return (g,aspect)=>{
    const e=g.time-g.servedAt
    k.root.visible=e>=0&&e<2.39&&g.action<=0
    if(!k.root.visible)return false
    const show=rise(e,0,.559)*(1-rise(e,1.867,2.39))
    const lift=rise(e,.593,1.504)*(1-rise(e,1.786,2.21))
    const narrow=clamp((1.054-aspect)*1.14)
    k.root.position.set(.024*(1-show),-.516+.361*show+.064*lift,-.482-.151*narrow+.174*lift)
    k.root.rotation.set(.331+.039*show+.15*lift+.013*Math.sin(e*3.422),.121+.037*Math.cos(1.831*e),.047*(1-show))
    const sip=rise(e,1.453,1.887)
    soup.root.position.y=.094-.043*sip
    soup.root.scale.set(1-.176*sip,1,1-.176*sip)
    clock.value=.605*e
    haze.uniforms.sec.value=e
    for(const [j,m] of steam.entries()){
      m.position.set(.032*(j-1.5)+.014*Math.sin(e*3.01+j*2.26),.25+.041*Math.sin(2.345*e+j*3.51),j%2?.044:-.041)
      m.rotation.y=.37*Math.cos(e+j*2.433)
    }
    return true
  }
}

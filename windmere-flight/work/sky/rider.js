import * as THREE from 'three'

// Local forward is -Z. The broom and the pilot are baked into two vertex-coloured
// meshes. The cloak and scarves retain a little parametric surface for wind.
export function makeRider() {
  const root = new THREE.Group(), tip = new THREE.Object3D()
  const tilt={value:0},shift={value:0},visibility={value:1}
  tip.position.set(0, .08, 1.95)
  root.add(tip)

  const {sin,cos,PI}=Math, tau=PI*2, V=THREE.Vector3
  const gold=0xffc460, light=0xffea96, bronze=0xae581e, wood=0x6d3524,
        leather=0x50213a, boot=0x321d34, night=0x19153d, iris=0x2c3c73,
        plum=0x403869, sky=0x4dddea, hair=0xffcf87, blond=0xffecb5,
        coral=0xe7352a, red=0xac1728, skin=0xffb27c
  const batches = [0,1].map(()=>({pos:[],col:[],idx:[]}))
  const color=new THREE.Color()
  function vert(b,p,c) {
    const i=b.pos.length/3
    b.pos.push(...p)
    color.set(c)
    b.col.push(color.r,color.g,color.b)
    return i
  }

  // Tapered rings, oriented along a path or in a fixed plane for tailoring.
  function sweep(c, path, axis='', n=10, metal=0) {
    const b=batches[metal], first=b.pos.length/3
    let basis=new V(1,0,0)
    path.forEach(([x,y,z,a,d=a],j)=>{
      let u,v
      if(axis==='y'){
        u=new V(1,0,0); v=new V(0,0,-1)
      }else if(axis==='z'){
        u=new V(1,0,0); v=new V(0,1,0)
      }else{
        const dir=new V().fromArray(path[Math.min(path.length-1,j+1)]).sub(new V().fromArray(path[Math.max(0,j-1)])).normalize()
        if(dir.lengthSq()<1e-8) dir.fromArray(path[path.length-1]).sub(new V().fromArray(path[0])).normalize()
        if(Math.abs(basis.dot(dir))>.97) basis=Math.abs(dir.y)<.95?new V(0,1,0):new V(1,0,0)
        v=new V().crossVectors(dir,basis).normalize()
        basis=u=new V().crossVectors(v,dir).normalize()
      }
      for(let i=0;i<n;i++){
        const angle=i*tau/n, h=a*cos(angle), k=d*sin(angle)
        vert(b,[x+u.x*h+v.x*k,y+u.y*h+v.y*k,z+u.z*h+v.z*k],Array.isArray(c)? c[i%c.length] : c)
        if(j){
          const left=first+(j-1)*n+i,right=first+(j-1)*n+(i+1)%n
          b.idx.push(left,right,left+n,right,right+n,left+n)
        }
      }
    })
  }
  function oval(c,x,y,z,rx,ry=rx,rz=rx,m=0,n=12) {
    const steps=Math.max(5,n/2)
    const path=[]
    for(let i=0;i<=steps;i++) {
      const a=PI*(i/steps-.5)
      path.push([x,y+ry*sin(a),z,rx*cos(a),rz*cos(a)])
    }
    sweep(c,path,'y',n,m)
  }
  function rod(c,a,b,r,s=r,m=0,n=10) {
    sweep(c,[[...a,0],[...a,r],[...b,s],[...b,0]],'',n,m)
  }
  function trim(c,p,r=.012,m=1,n=7) {sweep(c,p.map(v=>[...v,r]),'',n,m)}
  function star(x,y,z,r,scaleY=1,c=light) {
    const b=batches[1], h=vert(b,[x,y,z+.018],c)
    for(let i=0;i<16;i++) {
      const a=tau*i/16, size=r*(i%2?.27:i%4?.56:1)
      vert(b,[x+sin(a)*size,y+cos(a)*size*scaleY,z],i%2?gold:c)
      b.idx.push(h,h+1+(i+1)%16,h+1+i)
    }
  }

  // The broom has a curved handle, leather handgrips and a bound sheaf.
  sweep(wood,[[0,.195,-1.68,0],[0,.19,-1.655,.055],[0,.154,-1.54,.046],[0,.067,-1.37,.038],[0,.02,-1.09,.036],[0,0,-.54,.04],[0,0,.1,.049],[0,.02,.65,.065],[0,.035,1.17,.077]],'z',14)
  oval(sky,0,.195,-1.665,.047,.047,.061,1)
  function bind(z,r,s,width,c=gold,y=0) {
    sweep(c,[[0,y,z-.004,r*.85],[0,y,z,r],[0,y,z+width,s],[0,y,z+width+.004,s*.82]],'z',18,1)
  }
  bind(-1.64,.058,.057,.035,light,.183)
  bind(-1.14,.044,.044,.05,gold,.026)
  bind(-.93,.046,.05,.42,boot,.008)
  for(let i=0;i<7;i++) bind(-.938+i*.069,.052,.051,.011,i%3?bronze:gold,.01)
  sweep([0xca6327,0xf79637,0xffc35b,0xe27f24],[[0,.034,.85,.062],[0,.04,1.15,.107],[0,.045,1.34,.154],[0,.06,1.67,.17],[0,.07,1.88,.105],[0,.08,1.95,0]],'z',24)
  for(let i=0;i<24;i++){
    const a=i*tau/24, len=1.81+.17*(.5+.5*sin(i*51)), r=.14+.045*sin(i*23)**2
    sweep([0xffae32,0xffd470,0xe67c22,0xe99941,0xffbc57][i%5],[
      [cos(a)*.06,.04+sin(a)*.06,1.07,.028],
      [cos(a-.1)*.137,.04+sin(a-.1)*.137,1.36,.035],
      [cos(a-.24)*r,.055+sin(a-.24)*r,1.65,.031],
      [cos(a-.27)*r*.93,.07+sin(a-.27)*r*.93,len-.045,.016],
      [cos(a-.32)*r*.79,.08+sin(a-.32)*r*.79,len,0]
    ],'z',5)
  }
  bind(.77,.07,.13,.22,bronze,.03)
  bind(.815,.091,.094,.023,light,.026)
  bind(.945,.133,.14,.057,gold,.034)
  bind(1.01,.137,.14,.03,light,.035)
  bind(1.052,.143,.159,.13,leather,.036)
  bind(1.1,.147,.152,.03,sky,.038)
  bind(1.17,.164,.175,.063,gold,.04)
  for(const s of [-1,1]){
    trim(gold,[[s*.04,.043,.67],[s*.072,.113,.816],[s*.105,.115,.91],[s*.129,.064,1.02]],.016)
    oval(sky,s*.145,.04,1.1,.028,.048,.04,1)
    rod(gold,[s*.06,0,-.26],[s*.15,-.14,-.28],.026)
    // Breeches and boots, legs swept back in flight.
    oval(night,.11*s,.128,0,.12,.114,.135)
    const knee=[.28*s,-.118,-.245], ankle=[.302*s,-.494,.31]
    rod(night,[.104*s,.135,0],knee,.114,.085)
    oval(iris,...knee,.088,.09,.083)
    rod(boot,knee,ankle,.079,.06)
    rod(leather,[.285*s,-.178,-.159],[.291*s,-.264,-.034],.107,.083)
    rod(gold,[.285*s,-.172,-.167],[.285*s,-.192,-.138],.11,.109,1)
    rod(bronze,[.295*s,-.416,.194],[.297*s,-.435,.224],.074,.076,1)
    oval(boot,.301*s,-.507,.247,.075,.076,.142)
    oval(leather,.301*s,-.543,.223,.074,.039,.164)
    oval(boot,.301*s,-.575,.299,.068,.036,.073)
    star(.301*s,-.504,.389,.038)
  }
  // Tunic, belt and folded sleeves.
  sweep(iris,[[0,.095,.006,.126,.095],[0,.16,.004,.223,.149],[0,.285,-.065,.153,.128],[0,.522,-.19,.202,.144],[0,.608,-.237,.217,.15],[0,.7,-.28,.11,.117]],'y',18)
  sweep(leather,[[0,.227,-.02,.204,.15],[0,.31,-.071,.177,.142]],'y',18)
  sweep(gold,[[0,.237,-.025,.205,.151],[0,.248,-.031,.203,.15]],'y',18,1)
  for(const s of [-1,1]){
    const elbow=[s*.349,.396,-.267], wrist=[s*.082,.117,-.687+s*.063]
    sweep(iris,[[s*.18,.595,-.253,.076],[s*.236,.563,-.245,.107],[s*.305,.469,-.243,.114],[...elbow,.08]])
    oval(plum,s*.213,.581,-.23,.102,.106,.127)
    oval(gold,s*.295,.593,-.223,.025,.043,.05,1)
    rod(iris,elbow,wrist,.073,.048)
    oval(iris,...elbow,.082)
    const loc=p=>elbow.map((x,i)=>x+(wrist[i]-x)*p)
    rod(boot,loc(.49),loc(1.05),.082,.051)
    rod(gold,loc(.48),loc(.54),.089,.085,1)
    rod(gold,loc(.92),loc(.96),.061,.059,1)
    oval(leather,.035*s,.05,wrist[2]-.017,.069,.063,.079)
    oval(boot,.043*s,.002,wrist[2]-.038,.049,.039,.05)
    oval(gold,.084*s,.069,wrist[2]-.032,.023,.026,.032,1)
  }
  rod(skin,[0,.62,-.272],[0,.837,-.36],.096)
  oval(red,0,.67,-.275,.23,.085,.206)
  oval(coral,0,.713,-.309,.198,.072,.195)
  oval(gold,.164,.67,-.139,.043,.047,.024,1)
  oval(sky,.165,.67,-.122,.027,.031,.018,1)
  // Face and a windblown bob, with curls visible from behind.
  oval(skin,0,.891,-.403,.162,.19,.157,0,20)
  oval(skin,0,.865,-.556,.021,.018,.021)
  trim(0x9c3c2e,[[-.028,.833,-.55],[0,.826,-.551],[.028,.833,-.55]],.004,0)
  oval(hair,0,.955,-.358,.205,.195,.205,0,20)
  for(const s of [-1,1]){
    oval(skin,.159*s,.872,-.384,.035,.05,.028)
    oval(gold,.169*s,.817,-.385,.016,.035,.016,1)
    oval(boot,.079*s,.9,-.54,.014,.027,.013)
    oval(blond,.078*s,.91,-.551,.006)
    sweep(blond,[[.13*s,1.045,-.461,.068],[.153*s,.957,-.489,.045],[.172*s,.855,-.395,.038],[.229*s,.796,-.279,.024],[.212*s,.793,-.241,0]],'',10)
    sweep(hair,[[.095*s,1.063,-.48,.085],[.075*s,.99,-.542,.056],[.028*s,.947,-.562,0]],'',10)
  }
  const hairStart=batches[0].pos.length/3
  for(let i=-4;i<=4;i++){
    const s=i/4, q=sin(i*42)
    sweep([hair,blond,0xffbe67][(i+6)%3],[
      [.157*s,.975,-.344,.081],[.158*s,.885,-.29-.063*s*s,.071],
      [.18*s+.018,.827,-.178-.079*s*s,.062],[.22*s+.05,.819+.035*q,-.04-.075*s*s,.041],
      [.258*s+.074,.86+.045*q,.035+.04*q,0]
    ],'z',9)
  }
  const hairEnd=batches[0].pos.length/3
  // Sculpted hat brim with a shallow, asymmetric wave and gold piping.
  function brim(r,a) {
    return [cos(a)*r,1.054+(.065*sin(a)+.038*cos(a*2+.6)+.033*sin(3*a))*(r/.544)**1.7,-.4+sin(a)*r*.88]
  }
  const b=batches[0], first=b.pos.length/3, res=48
  ;[[.126,night],[.236,iris],[.387,iris],[.482,night],[.534,plum],[.55,night]].forEach(([r,c],j)=>{
    for(let i=0;i<res;i++){
      vert(b,brim(r,tau*i/res),c)
      if(j){
        const l=first+(j-1)*res+i,h=first+(j-1)*res+(i+1)%res
        b.idx.push(l,h,l+res,h,h+res,l+res)
      }
    }
  })
  trim(gold,Array.from({length:res+1},(_,i)=>brim(.54,tau*i/res)),.009)
  sweep(iris,[[0,1.018,-.397,.252,.22],[0,1.176,-.387,.216,.204],[.023,1.29,-.372,.168,.155],[.02,1.412,-.303,.119,.103],[-.054,1.532,-.243,.091,.073],[-.161,1.584,-.204,.061],[-.246,1.56,-.19,.042],[-.352,1.464,-.135,0]],'',18)
  sweep(red,[[0,1.086,-.391,.247,.228],[.003,1.189,-.385,.217,.212]],'y',24)
  for(const [y,r] of [[1.08,.251],[1.181,.223]]){
    sweep(gold,[[0,y,-.386,r,r-.015],[0,y+.014,-.385,r-.004,r-.019]],'y',24,1)
  }
  star(0,1.14,-.147,.092,1.11)
  oval(sky,0,1.14,-.127,.03,.035,.019,1)
  star(.061,1.313,-.199,.047)
  star(-.061,1.401,-.207,.024)
  trim(gold,[[-.339,1.477,-.143],[-.35,1.409,-.121]],.006)
  star(-.35,1.37,-.115,.041,1.28)

  function mount(b,metal=false,dynamic=false) {
    const g = new THREE.BufferGeometry()
    g.setIndex(b.idx)
    g.setAttribute("position",new THREE.Float32BufferAttribute(b.pos,3))
    g.setAttribute("color",new THREE.Float32BufferAttribute(b.col,3))
    const mat=new THREE.MeshStandardMaterial({vertexColors:true,side:THREE.DoubleSide,roughness:metal?.34:.76,metalness:metal?.32:.02,emissive:metal?0x352006:0x09051a})
    mat.onBeforeCompile=s=>{
      s.uniforms.hunch=tilt;s.uniforms.veer=shift;s.uniforms.appear=visibility
      s.vertexShader='uniform float hunch,veer;\n'+s.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
        float upper=smoothstep(.162,.667,position.y);
        float tuck=upper*hunch;
        transformed.y-=.164*tuck+.021*abs(veer)*upper;
        transformed.z-=tuck*(.123+.195*max(0.,position.y-.61));
        transformed.x+=veer*upper*.057;`)
      s.fragmentShader='uniform float appear;\n'+s.fragmentShader.replace('#include <opaque_fragment>',`
        if(appear<.99 && fract(dot(gl_FragCoord.xy,vec2(.754877,.56984)))>appear) discard;
        float rim=1.-abs(dot(normalize(vViewPosition),normal));
        outgoingLight+=.128*pow(max(0.,rim),3.)*vec3(1.,.73,.42);
        outgoingLight+=diffuseColor.rgb*.071;
        #include <opaque_fragment>`)
    }
    const mesh=new THREE.Mesh(g,mat)
    if(dynamic){
      g.attributes.position.setUsage(THREE.DynamicDrawUsage)
      mesh.frustumCulled=false
    }else g.computeVertexNormals()
    mesh.castShadow=true
    mesh.receiveShadow=true
    root.add(mesh)
    return g
  }
  const pilot=mount(batches[0])
  const strands=pilot.attributes.position
  const rest=strands.array.slice(hairStart*3,hairEnd*3)
  strands.setUsage(THREE.DynamicDrawUsage)
  mount(batches[1],true)

  // One moving mesh carries the cape, both scarf ends, woven borders and crest.
  const cloth={pos:[],col:[],idx:[]}, uv=[]
  function stitch(kind,u,v,c,lift=0) {
    uv.push([kind,u,v,lift])
    return vert(cloth,[0,0,0],c)
  }
  function fabric(kind,uu,vv,tint){
    vv.forEach((v,j)=>uu.forEach((u,i)=>{
      const k=stitch(kind,u,v,tint(u,v))
      if(i&&j){
        const p=k-uu.length-1
        cloth.idx.push(p,p+1,k,p,k,k-1)
      }
    }))
  }
  fabric(0,[-1,-.97,-.957,-.923,-.9,-.8,-.72,-.61,-.5,-.4,-.31,-.22,-.11,0,.11,.22,.31,.4,.5,.61,.72,.8,.9,.923,.957,.97,1],
    [0,.05,.1,.15,.2,.25,.3,.35,.4,.45,.5,.55,.6,.65,.7,.75,.8,.85,.89,.91,.933,.946,.96,.98,1],(u,v)=>{
      const x=Math.abs(u)
      if(x===.957||x===.923||v===.91||v===.933)return gold
      if(v===.98||x===1)return red
      if(x>.8||v>.946)return night
      return x<.5?0x343075:plum
    })
  // Eight-point compass embroidered onto the cloak.
  const hub=stitch(0,0,.374,light,.014)
  for(let i=0;i<16;i++){
    const a=tau*i/16, d=(i%2?.26:i%4?.57:1)
    stitch(0,d*.44*sin(a),.374+d*.193*cos(a),i%2?gold:light,.014)
    cloth.idx.push(hub,hub+1+i,hub+1+(i+1)%16)
  }
  for(const r of [.125,.14]){
    const k=uv.length
    for(let i=0;i<=32;i++){
      const a=i*tau/32
      stitch(0,sin(a)*r*2.26,.374+r*cos(a),gold,.009)
      if(i&&r>.13)cloth.idx.push(k+i-1,k+i-34,k+i-33,k+i-33,k+i,k+i-1)
    }
  }
  for(let q=1;q<=2;q++){
    fabric(q,[-1,-.86,-.78,-.6,0,.6,.78,.86,1],
      [...Array.from({length:25},(_,i)=>i/28),.88,.897,.917,.946,.97,1],(u,v)=>{
        if(Math.abs(u)===.86||v===.897||v===.917)return light
        if(Math.abs(u)===1)return red
        return u===0?0xff5231:coral
      })
  }
  const drape=mount(cloth,false,true)
  let flutter=0
  function update(t,dt,boost=0,bank=0,speed=0,lean=0,vis=1) {
    tilt.value=lean;shift.value=bank;visibility.value=vis
    const p=drape.attributes.position
    flutter+=dt*speed*2
    const windPhase=t*5+flutter
    for(let i=hairStart;i<hairEnd;i++) {
      const j=(i-hairStart)*3,x=rest[j],y=rest[j+1],z=rest[j+2]
      const w=Math.max(0,z+.31)**2
      strands.setXYZ(i,x+w*(.16*cos(2*windPhase+x*9)-bank),y+w*(.23*sin(2*windPhase+x*17)+boost*.32),z)
    }
    strands.clearUpdateRanges()
    strands.addUpdateRange(hairStart*3,rest.length)
    strands.needsUpdate=true
    for(let i=0;i<uv.length;i++){
      const [kind,u,v,lift]=uv[i]
      if(!kind){
        const swell=sin(v*9-windPhase+u*2)
        const hem=(.13*sin(PI*u)**2+.055*Math.abs(u)-.05)*v**4
        p.setXYZ(i,
          (.202+.384*v**.78+.036*v*boost)*u+(.065*sin(v*6-5*t)-bank*.23)*v*v,
          .674-.482*v**.68+.025*v*speed+.158*v*boost-.09*u*u-.058*v*cos(3*PI*u)+.062*v*swell+lift,
          -.146+v*1.163+hem-.086*u*u+.048*v*swell+lift)
      }else{
        const sign=kind===1?-1:1, phase=v*10-windPhase*1.48+kind*2.1
        const edge=(kind===1?.093:.066)*u
        const zigzag=.117*Math.abs(u)*v**8
        p.setXYZ(i,
          sign*(.17+.63*Math.sin(v*1.34)+.091*v*sin(phase*.62))-.51*bank*v*v+edge*.33,
          .68+v*(.128*boost+.108*speed-.18)+.115*v*sin(phase)+edge*(.98+.14*cos(phase))+.05*Math.sin(v*4),
          -.225+v*(kind===1?2.21:1.39)+zigzag)
      }
    }
    p.needsUpdate=true
    drape.computeVertexNormals()
  }
  update(0,0)
  return {root,update,tip}
}

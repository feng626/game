import {hob} from './kitchen.js'
import * as T from 'three'
import {V} from './environment.js'
import {random} from '../snow/ice.js'
import {TAU} from '../snow/road.js'
let flameField
export function noise3D(){
  if(flameField)return flameField
  const rng=random(456876),data=new Uint8Array(64**3)
  for(let i=0;i<data.length;i++)data[i]=rng()*256
  const tex=new T.Data3DTexture(data,64,64,64)
  tex.format=T.RedFormat
  tex.minFilter=tex.magFilter=T.LinearFilter
  tex.wrapR=tex.wrapS=tex.wrapT=T.RepeatWrapping
  tex.needsUpdate=true
  flameField=tex
  return tex
}
export function volume(tex){
  const mat=new T.ShaderMaterial({
    uniforms:{t:{value:0},warp:{value:tex},eye:{value:V()}},side:T.FrontSide,depthWrite:false,transparent:true,premultipliedAlpha:true,
    vertexShader:`varying vec3 p;
    void main(){p=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(p,1.);}`,
    fragmentShader:`
      precision highp sampler3D;
      uniform sampler3D warp;
      uniform float t;
      uniform vec3 eye;
      varying vec3 p;
      float tex(vec3 w){return texture(warp,w*.015625).r;}
      float density(vec3 w){
        return .57*tex(w)+.25*tex(w*2.14)+.127*tex(w*4.32)+.053*tex(w*8.37);
      }
      void main(){
        vec3 dir=normalize(p-eye);
        vec3 bounds=(sign(dir)*.5-p)/(dir+.00001);
        float L=min(min(bounds.x,bounds.y),bounds.z);
        if(L<=0.)discard;
// The slow core and faster jets share the same advected density.
        // Keep the base pooled between the logs, tear the tips into thin sheets.
        float detail=1.-smoothstep(3.,14.,length(eye-p));
        int steps=int(18.+detail*25.);
        float ds=L/float(steps);
        float offset=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
        float tr=1.;
        vec3 sum=vec3(0.);
        for(int i=0;i<43;i++){
          if(i>=steps)break;
          vec3 q=p+dir*((float(i)+offset)*ds);
          float y=q.y+.5;
          float radius=.366-.268*y;
          float r=length(q.xz);
          if(r>radius+.154)continue;
          vec3 w=q*vec3(9.4,4.18,8.5)-vec3(.722*t,t*4.17,.247*t);
          vec2 v=vec2(tex(w*.64),tex(w.yzx*.732+14.))-.5;
          float flutter=.113*sin(4.2*t-y*8.21)-.041*cos(t*2.67-y*4.5);
          vec2 off=q.xz+v*(.092+.41*y)+vec2(flutter-.046,.043*cos(5.*t-y*9.))*y;
          w.xz+=v*2.15;
          float turbulent=density(w)-.495;
          vec2 axis=off*(1.+.49*y);
          float a1=length((axis-vec2(-.174,.042))*vec2(1.23,1.));
          float a2=length(axis-vec2(.132,.081));
          float a3=length((axis-vec2(.034,-.118))*vec2(1.52,1.));
          float shape=min(length(off)+.033,min(a1,min(a2,a3))+.109);
          float fuel=radius*.852-shape+turbulent*.626;
          float taper=(1.-smoothstep(.48,.928,y-.92*turbulent+.051*sin(t*5.1)))
            *(1.-smoothstep(.885,.993,y))*smoothstep(.008,.109,y);
          if(fuel<-.066||taper<.001)continue;
          float sheet=1.-smoothstep(.008,.083,abs(fuel-.037));
          float heat=clamp(fuel*4.3+.458-.556*y+.183*sheet,.008,1.);
          vec3 c=mix(vec3(1.42,.045,.002),vec3(3.282,1.161,.061),heat*heat);
          c=mix(c,vec3(5.411,3.582,1.129),smoothstep(.672,1.,heat));
          c*=.574+.346*sheet;
          float alpha=1.-exp(-ds*(1.72+5.21*sheet)*taper*smoothstep(-.052,.044,fuel));
          sum+=tr*alpha*c;
          tr*=1.-alpha;
          if(tr<.014)break;
        }
        float alpha=1.-tr;
        if(alpha<.003)discard;
        gl_FragColor=vec4(sum/max(alpha,.001),alpha);
        #include <colorspace_fragment>
        gl_FragColor.rgb*=alpha;
      }`
  })
  const mesh=new T.Mesh(new T.BoxGeometry(1,1,1),mat)
  mesh.renderOrder=4
  return mesh
}
// A single charcoal bed. Incandescence follows the cracks in the crust;
// at low heat the surface stays dark and the fissures cool to deep red.
export function charcoal(c,root,rng,width,depth,n,base){
  const mat=c.std({color:0x2d211d,roughness:.938,normalMap:c.tex.barkN,normalScale:new T.Vector2(.27,.27)})
  const heat={value:0},clock={value:0}
  mat.onBeforeCompile=s=>{
    s.uniforms.emberHeat=heat;s.uniforms.emberTime=clock;s.uniforms.bed={value:c.tex.height}
    s.vertexShader='varying vec3 charcoalPos;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncharcoalPos=position;')
    s.fragmentShader='varying vec3 charcoalPos;uniform float emberHeat,emberTime;uniform sampler2D bed;\n'+s.fragmentShader.replace(
      '#include <emissivemap_fragment>',`
        #include <emissivemap_fragment>
        vec2 p=charcoalPos.xz+charcoalPos.y*vec2(.526,.913);
        float ash=texture2D(bed,p*5.31).r;
        float lump=texture2D(bed,p*1.621).r;
        float split=1.-smoothstep(.006,.087,abs(ash*.69+lump*.31-.486));
        float flicker=.821+.138*sin(emberTime*6.33+lump*17.8+p.x*9.61);
        float glow=emberHeat*flicker*(split*(.39+.69*lump)+.25*smoothstep(.41,.74,lump));
        totalEmissiveRadiance=vec3(2.42*glow,.211*glow+.126*glow*glow,.006*glow);
        diffuseColor.rgb*=.557+.667*ash;
      `)
  }
  for(let i=0;i<n;i++){
    const a=TAU*rng(),d=Math.sqrt(rng()),x=width*d*Math.cos(a),z=depth*d*Math.sin(a)
    const r=width*(.096+.099*rng())
    const piece=new T.IcosahedronGeometry(r,1),v=piece.attributes.position
    for(let j=0;j<v.count;j++){
      const u=v.getX(j),h=v.getY(j),l=v.getZ(j)
      const bump=.933+.182*Math.sin(u*97+h*232+l*391+i*13.977)
      v.setXYZ(j,u*bump,h*bump*.57,l*bump*.784)
    }
    piece.computeVertexNormals()
    root.add(piece,mat,x,base+rng()*r*.54,z,.13,a,.086)
  }
  return (t,value)=>{clock.value=t;heat.value=value}
}

export function fireplaces(scene,c,campHeight){
  const noise=noise3D(),rng=random(843)
  function spot(id,x,y,z,scale){
    const root=new T.Group();root.position.set(x,y,z);root.scale.setScalar(scale);scene.add(root)
    const flame=volume(noise)
    flame.position.y=.595;flame.scale.set(1.214,1.233,1.214)
    root.add(flame)
    const logs=c.kit(root)
    for(let i=0;i<11;i++){
      const a=i*TAU/11
      const start=[.371*Math.sin(a),.112,.387*Math.cos(a)]
      const end=[.107*Math.sin(a-.8),.23+rng()*.11,.124*Math.cos(a-.8)]
      logs.beam(start,end,.073,0x422a21,8,.043)
      logs.beam(start,[start[0]*1.12,.121,start[2]*1.12],.051,0x98704a,8)
    }
    const embers=charcoal(c,logs,rng,.32,.293,43,.086)
    logs.finish()
    const glow=new T.PointLight(0xff812a,0,6.75*scale,1.74)
    glow.position.set(x,y+scale*.735,z);scene.add(glow)
    const kettle=c.kit(scene,id==='stove'?18:x,id==='stove'?hob:1.018,id==='stove'?1.43:z)
    const enamel=c.std({color:0x306663,roughness:.317,metalness:.177,normalMap:c.m.metal.normalMap,normalScale:new T.Vector2(.075,.083)})
    const points=[[.183,.024],[.219,.03],[.241,.056],[.249,.104],[.249,.212],[.24,.26],[.211,.311],[.179,.35],[.182,.362]]
    kettle.add(new T.LatheGeometry(points.map(([x,y])=>new T.Vector2(x,y)),48),enamel,0,0,0)
    for(const h of [.178,.206])kettle.cyl(0,h,0,.251,.012,0xc5c4a1,0,0,0,48)
    kettle.cyl(0,.043,0,.233,.046,0x222521,0,0,0,36,.247)
    kettle.cyl(0,.325,0,.206,.019,c.m.metal,0,0,0,36,.197)
    kettle.cyl(0,.347,0,.203,.024,enamel,0,0,0,36,.176)
    kettle.cyl(0,.01,0,.226,.044,0x222429)
    kettle.cyl(0,.369,0,.194,.029,c.m.metal,0,0,0,36,.135)
    kettle.cyl(0,.406,0,.071,.043,0x16181c)
    kettle.pipe([[.178,.156,0],[.31,.176,0],[.352,.291,0],[.414,.322,0]],.043,c.m.metal)
    kettle.pipe([[0,.254,-.218],[0,.549,-.152],[0,.611,0],[0,.549,.152],[0,.254,.218]],.016,0x231818)
    kettle.cyl(.419,.336,0,.046,.016,0x21212c,0,0,-.94,18)
    kettle.cyl(.421,.338,0,.048,.011,c.m.metal,0,0,-.94,18)
    kettle.cyl(.428,.342,0,.036,.009,0x17181c,0,0,-.94,18)
    kettle.finish()
    const lid=c.kit(kettle.root)
    lid.cyl(0,.392,0,.074,.018,0xb03b1c,0,0,0,32)
    lid.finish(false)
    const cam=V()
    function update(g,camera,t){
      root.visible=!g.county?.broken.has(id)
      if(!root.visible){glow.intensity=0;return}
      const on=g[id]>0
      flame.visible=on;kettle.root.visible=g.cooking?.id===id&&!g.cooking?.fish
      lid.root.visible=!!g.cooking?.fruit
      if(kettle.root.visible){
        const v=on?Math.max(0,1-g.cooking.left*.37):0
        kettle.root.rotation.set(.0073*v*Math.sin(t*15),-.194,.006*v*Math.sin(t*21))
        kettle.root.position.y=(id==='stove'?hob:1.018)+v*.003*Math.sin(t*56)
      }
      if(!on)embers(t,0)
      const f=.96+Math.sin(t*8.63)*.103+Math.sin(t*16.31)*.08+Math.cos(t*4.65)*.076
      // Keep the fire's key light under the iron. A light above the pan
      // bleached the broth and lit the food through the bottom of the pot.
      const cooking=g.cooking?.id===id,fish=cooking&&g.cooking.fish
      glow.position.y=y+scale*(fish?.263:cooking?.485:.735)
      glow.intensity=on?(id==='stove'?6.35:11.74)*f*(fish?.712:cooking?.856:1):0
      if(!on)return
      flame.scale.y=(fish?.326:cooking?.608:.972)*(.64+f*.422)+Math.sin(t*6.77)*.053
      flame.scale.x=flame.scale.z=fish?.978:cooking?1.077:1.152
      flame.position.y=flame.scale.y*.5+.056
      root.updateMatrixWorld()
      flame.material.uniforms.eye.value.copy(flame.worldToLocal(cam.copy(camera.position)))
      flame.material.uniforms.t.value=t
      embers(t,f)
    }
    return {update,kettle,root,glow}
  }
  const pit=spot('pit',16.83,.343,9.66,1)
  const stove=spot('stove',17.213,.454,1.43,.509)
  const camp=spot('camp',64.21,campHeight,53,1.054)
  return (g,camera,t)=>{
    pit.update(g,camera,t);stove.update(g,camera,t);camp.update(g,camera,t)
    // The distant camp and market are never in range together. Share the
    // light slot so walking into the yard doesn't compile new shaders.
    const a=g.aunt
    if(a&&Math.abs(g.viewer.z-a.kettle.z)<13&&Math.abs(g.viewer.x-a.kettle.x)<14){
      const p=camp.glow
      p.position.set(a.kettle.x,a.kiln.y+.627,a.kettle.z-.751)
      p.intensity=a.ruined?0:(.39+2.43*a.heat)*(.91+.064*Math.cos(t*23)+.048*Math.sin(t*7))
    }else camp.glow.position.setX(64.21).setZ(53)
  }
}

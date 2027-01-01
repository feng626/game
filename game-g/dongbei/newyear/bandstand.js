import * as T from 'three'
import {clamp,random} from '../../snow/ice.js'
import {danceFloor as origin} from './geography.js'
import {gold,red} from './props.js'
import {drummer} from './drummer.js'

const {PI,sin,cos,exp,max,min}=Math,tau=2*PI
// This temporary platform bridges the bank behind the homestead. Find
// the highest spot under the boards instead of flattening the snowfield.
function deckHeight(g){
  let high=-Infinity
  for(let i=-16;i<=16;i++)for(let j=-6;j<=6;j++){
    high=max(high,g.snow.height(origin.x+i*.298,origin.z+j*.299))
  }
  return high+.084
}
function footShadows(parent){
  const geo=new T.PlaneGeometry(2,2)
  const density=new T.InstancedBufferAttribute(new Float32Array(15),1)
  geo.setAttribute('weight',density)
  const mat=new T.ShaderMaterial({
    transparent:true,depthWrite:false,
    vertexShader:`
      attribute float weight;
      varying vec2 offset;varying float value;
      void main(){
        offset=position.xy;
        value=weight;
        gl_Position=projectionMatrix*modelViewMatrix*instanceMatrix*vec4(position,1.);
      }`,
    fragmentShader:`
      varying vec2 offset;varying float value;
      void main(){
        float f=max(0.,1.-dot(offset,offset));
        gl_FragColor=vec4(.024,.012,.016,value*f*f);
        #include <colorspace_fragment>
      }`
  })
  const m=new T.InstancedMesh(geo,mat,15),stamp=new T.Object3D()
  m.instanceMatrix.setUsage(T.DynamicDrawUsage)
  m.frustumCulled=false
  stamp.rotation.x=-PI/2
  parent.add(m)
  return (id,x,z,w,d,level)=>{
    stamp.position.set(x-origin.x,.004,z-origin.z)
    stamp.scale.set(w,d,1);stamp.updateMatrix()
    m.setMatrixAt(id,stamp.matrix)
    density.setX(id,clamp(level))
    if(id===14)density.needsUpdate=m.instanceMatrix.needsUpdate=true
  }
}

function drum(c,stage,d){
  const x=4.05*d,z=.24,m=c.m
  const post=c.kit(stage.root,x,.819,z)
  for(const j of [-1,1]){
    stage.box(x+.245*j,.067,z,.17,.134,1.134,m.oak,0,0,0,.018)
    for(const u of [-1,1]){
      stage.beam([x+.245*j,.132,z-.452*u],[x+.245*j,.742,z+.412*u],.066,m.timber,8)
      stage.cyl(x+.311*j,.394,z,.046,.062,gold,0,0,PI/2,12)
    }
    stage.beam([x+.245*j,.223,z+.404],[x-.245*j,.223,z+.404],.037,m.oak)
  }
  const body=new T.LatheGeometry([[.446,-.437],[.49,-.372],[.534,-.243],[.551,-.126],
    [.558,0],[.551,.119],[.523,.264],[.49,.373],[.466,.424]].map(p=>new T.Vector2(...p)),48)
  post.add(body,red,0,0,0)
  const leather=c.std({map:c.tex.base,color:0xe5c89a,roughness:.87})
  for(const s of [-1,1]){
    post.cyl(0,s*.413,0,.492,.059,0x672111,0,0,0,40)
    post.cyl(0,s*.392,0,.497,.017,gold,0,0,0,40)
    post.cyl(0,s*.442,0,.474,.018,leather,0,0,0,40)
    for(let j=0;j<28;j++){
      const a=j*tau/28
      post.ball(.496*sin(a),s*.425,.496*cos(a),.014,.014,.014,gold,7)
    }
  }
  for(const m of [-1,1]){
    post.add(new T.TorusGeometry(.106,.014,8,18),gold,.562*m,-.081,0,0,PI*.5)
    post.cyl(.551*m,.023,0,.058,.039,0xdda231,0,0,PI/2,12)
  }
  post.add(new T.TorusGeometry(.366,.009,6,48),0xa24a27,0,.451,0,PI/2)
  post.cyl(0,.452,0,.081,.004,0xb33617,0,0,0,32)
  const skin=c.kit(post.root,0,.453,0)
  const ring=c.std({color:0xffd57f,emissive:0xfe771f,emissiveIntensity:.91,transparent:true,depthWrite:false})
  skin.add(new T.TorusGeometry(.391,.012,8,46),ring,0,.01,0,PI/2)
  skin.finish()
  const node=post.finish()
  node.rotation.set(.55,-.278*d,0,'YXZ')
  const player=drummer(c,stage,node,d)
  return {node,player,x:origin.x+x,z:origin.z+z,time:-2,good:false,
    move(now,ready=0){
      const q=now-this.time
      const press=q>=0?exp(-q*15):0
      node.rotation.x=.55-.082*press*sin(q*62+.48)
      node.scale.y=1-.057*press*cos(q*79)
      player.pose(now,q,this.good,ready)
      skin.root.visible=this.good&&q>=0&&q<.345
      if(skin.root.visible){
        skin.root.scale.setScalar(.27+.831*(1-exp(-q*14)))
        ring.opacity=.94*(1-clamp(q/.345))
      }
    }}
}

export function bandstand(c,stage,g){
  const {m}=c,rng=random(7656)
  const w=9.638,length=3.73
  const boards=18
  for(let i=0;i<boards;i++){
    const z=length*((i+.5)/boards-.5),j=.67+cos(i*1.752)*2.17
    for(const [a,b] of [[-w/2,j-.003],[j+.003,w/2]]){
      stage.box((a+b)*.5,-.04,z,b-a,.08,length/boards-.004,rng()<.192?m.timber:m.floor,0,0,0,.005)
      for(const u of [a+.081,b-.081])stage.cyl(u,-.001,z,.0083,.004,0x423a34,0,0,0,6)
    }
  }
  for(const d of [-1,1]){
    for(const j of [-1.33,1.34])stage.box(d*3.927,-.611,j,.183,1.13,.18,m.oak)
    stage.box(d*4.644,-.174,0,.205,.217,length,m.timber)
    for(let i=0;i<2;i++)stage.box(0,.001,d*(1.318+.069*i),9.486,.004,i?.016:.031,0xae3b21)
  }
  stage.box(0,-.154,1.796,9.633,.175,.156,m.oak)
  const redCloth=c.std({map:c.tex.base,color:0x991510,roughness:1})
  const flap=new T.PlaneGeometry(w,1.32,186,9),v=flap.attributes.position
  for(let i=0;i<v.count;i++){
    const x=v.getX(i),y=v.getY(i)
    v.setXYZ(i,x,y+.038*sin(x*2.265),(.73-y)*(.037*sin(x*17.64)+.029*cos(32.13*x)))
  }
  flap.computeVertexNormals()
  stage.add(flap,redCloth,0,-.842,1.831)
  for(let i=-17;i<=17;i++){
    const x=i*.274
    stage.cyl(x,-.126,1.882,.019,.014,gold,PI/2,0,0,9)
    stage.box(x,-.269,1.876,.118,.018,.009,0xd09b43,0,0,.562)
    stage.box(x+.1,-.269,1.876,.118,.018,.009,0xd09b43,0,0,-.562)
  }
  const drums=[drum(c,stage,-1),drum(c,stage,1)]
  const effect=(name,x,z,y,gain)=>g.holiday.effect(name,{x,z,y:stage.root.position.y+y,gain})
  let at=-5,previous=-5,land=-1,shook=-4
  return {
    shadow:footShadows(stage.root),pulse:0,lead:-1,floor:0,drums,
    reset(){
      this.floor=stage.root.position.y=deckHeight(g)
      at=previous=shook=-5;land=-1
      this.lead=-1;this.pulse=0
      for(const d of drums){d.time=-5;d.move(0)}
    },
    strike(side,now,good){
      const drum=drums[side]
      if(!good&&now-previous<.151)return
      previous=now
      drum.time=now;drum.good=good
      drum.move(now)
      if(good){
        at=now;this.lead=side
        effect(side?'barrelR':'barrelL',drum.x,drum.z+.27,1.19,1.387)
      }else effect('stick',drum.x,drum.z+.27,1.19,.496)
    },
    draw(time,beats,rhythm,results){
      const next=beats.findIndex((at,i)=>!results[i]&&at-time>-.15&&at-time<.459)
      for(let i=0;i<2;i++){
        const raise=rhythm[next]===i?sin(PI*clamp((beats[next]-time+.15)/.609))**2:0
        drums[i].move(time,raise)
      }
      const age=time-at
      this.pulse=exp(-age*6.36)*(1-exp(-age*55))*1.442
      // Foley follows the actual landing and gesture, even in silent
      // practice mode where the performance clock advances without music.
      const step=Math.floor(2*(time-.088))
      if(step>=0&&step!==land&&step<33){
        land=step
        const x=origin.x+(step%2?.146:-.146),z=origin.z+.17
        effect(step%4===2?'scuff':'deck',x,z,0,.226)
      }
      const turn=Math.floor((time-.246)/2.5)
      if(turn>=0&&turn!==shook&&turn<7){
        shook=turn
        effect('fan',origin.x+(turn%2?-1.43:1.43),origin.z,1.31,.224)
      }
    },
    cheer(){effect('cheer',origin.x+.39,origin.z+3.625,1.531,.684)}
  }
}

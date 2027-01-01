import * as T from 'three'
import {colors} from './craft.js'
const {iron,rust,cream}=colors
const pi=Math.PI
export const yardX=8.65,yardZ=.76
// The yard is part of the normal village, on the far side of the home
// fence. The shortcut only positions the visitor beside a trestle.
const views=[
  [13.095+yardX,-11.604+yardZ,14.732+yardX,.826,-9.906+yardZ],
  [18.81,5.798,18.889,1.224,4.262],
  [16.36,12.189,16.36,.507,10.975],
  [6.315,2.835,4.62,.609,2.835]
]
export function visitBackyard(g,index=0){
  const station=views[index%views.length]
  const [x,z,tx,ty,tz]=station
  g.to({x,z,yaw:Math.atan2(tx-x,z-tz)})
  g.experiment=index%views.length
  g.pitch=Math.atan2(ty-g.eye,Math.hypot(tx-g.x,tz-g.z))
  g.tool=1;g.swapped=0;g.releaseAxe=false
  g.action=g.hold=g.reelGuard=0;g.auto=false;g.strike=null
  g.fire('vehicle')
}
function lip(profile,sides=20){
  return new T.LatheGeometry(profile.map(([r,y])=>new T.Vector2(r,y)),sides)
}
export function buildBackyard(scene,c,g){
  const {m}=c,k=c.kit(scene,yardX,0,yardZ)
  const box=(x,z,w,d)=>g.box(x+yardX,z+yardZ,w,d)
  const stoneware=c.std({color:0xa95026,roughness:.324,metalness:.066,normalMap:m.metal.normalMap,normalScale:new T.Vector2(.042,.042)})
  const glazed=c.std({color:0x457771,roughness:.208,metalness:.137,
    normalMap:m.metal.normalMap,normalScale:new T.Vector2(.052,.067)})
  for(const glaze of [glazed,stoneware])glaze.onBeforeCompile=s=>{
    s.uniforms.pores={value:m.metal.normalMap}
    s.vertexShader='varying vec2 kiln;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nkiln=uv;')
    s.fragmentShader='uniform sampler2D pores; varying vec2 kiln;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      float speck=texture2D(pores,kiln*vec2(5.2,2.2)).r;
      float stain=texture2D(pores,kiln*vec2(3.1,.65)).g;
      float rings=sin(231.*kiln.y+sin(kiln.x*6.28)*1.6+stain*.6);
      diffuseColor.rgb*=.71+.227*stain+.265*speck+.065*rings;
      diffuseColor.rgb*=.81+.23*smoothstep(.035,.202,kiln.y);
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.40,.235,.137),.5*smoothstep(.767,.93,speck));
    `)
  }
  const label=(text,r,y,h,len,x,z,turn,bg,fg)=>{
    const art=c.art(text,fg,bg,len*r,h,true,'STKaiti, Kaiti SC, serif')
    const strip=new T.CylinderGeometry(r,r,h,18,1,true,turn-len*.5,len)
    k.add(strip,art,x,y,z)
  }
  const glass=c.std({color:0x276245,roughness:.159,metalness:.226,transparent:true,opacity:.883,envMapIntensity:1.66})
  const frosted=c.std({color:0xb5e2ff,roughness:.224,metalness:.27,transparent:true,opacity:.791,envMapIntensity:1.321,
    normalMap:m.ice.normalMap||m.snow.normalMap,normalScale:new T.Vector2(.084,.084)})
  const ceramic=(x,y,z,s,glaze,link)=>{
    const pot={mode:'free',name:'泡菜坛',material:'china',layer:1,shadow:y-.002,link}
    k.mark(pot,'vessel')
    const scale=[[0,.002],[.116,.002],[.134,.026],[.167,.174],[.161,.246],[.139,.277],[.099,.311],
      [.104,.346],[.086,.346],[.086,.301],[.14,.24],[.146,.184],[.11,.027],[0,.027]].map(([r,h])=>[r*s,h*s])
    k.add(lip(scale,24),glaze,x,y,z)
    k.mark(pot,'trim')
    for(const h of [.17,.214])k.cyl(x,y+h*s,z,.168*s,.009*s,glaze===glazed?0xb7d8c9:0xf3d896,0,0,0,26)
    const turn=glaze===glazed?Math.PI+.694:Math.PI+.052
    label(glaze===glazed?'腌':'酱',.171*s,y+.176*s,.117*s,.73,x,z,turn,'#8c1a0f','#f3cb7d')
    for(let j=0;j<3;j++)k.cyl(x,y+(.307+j*.011)*s,z,(.108-j*.001)*s,.01*s,0xd3ac6d,0,0,0,24)
    k.cyl(x,y+.354*s,z,.127*s,.021*s,glaze,0,0,0,24)
    k.cyl(x,y+.378*s,z,.042*s,.037*s,glaze,0,0,0,18)
    k.mark()
    return pot
  }
  const bottle=(x,y,z,s,link)=>{
    const obj={mode:'free',name:'玻璃瓶',material:'pane',density:185,layer:1,shadow:y-.003,link}
    k.mark(obj,'vessel')
    k.add(lip([[0,0],[.062,0],[.073,.016],[.072,.217],[.065,.256],[.033,.285],[.027,.342],[.031,.349],[.03,.363],[0,.363]].map(([r,v])=>[r*s,v*s]),16),glass,x,y,z)
    k.mark(obj,'trim')
    k.cyl(x,y+.359*s,z,.033*s,.016*s,rust,0,0,0,14)
    k.cyl(x,y+.119*s,z,.073*s,.09*s,cream,0,0,0,18)
    k.cyl(x,y+.117*s,z,.0733*s,.049*s,0x9d3426,0,0,0,18)
    label('辽东',.0741*s,y+.117*s,.04*s,1.43,x,z,Math.PI+.338,'#971c0f','#ffd986')
    k.cyl(x,y+.311*s,z,.0283*s,.038*s,0xbca162,0,0,0,18)
    k.mark()
  }
  const bin=(x,y,z)=>{
    const obj={mode:'free',name:'搪瓷桶',material:'tin',density:41}
    k.mark(obj,'vessel')
    k.add(lip([[0,0],[.133,0],[.142,.01],[.196,.389],[.19,.389],[.134,.017],[0,.017]]),m.sheet,x,y,z)
    k.mark(obj,'trim')
    for(const h of [.036,.052,.284,.372]){
      const band=new T.TorusGeometry(.144+.14*h,.007,6,26)
      k.add(band,iron,x,y+h,z,Math.PI/2)
    }
    k.cyl(x,y+.461,z-.221,.02,.152,m.oak,0,0,pi/2)
    k.pipe([[x-.182,y+.324,z],[x-.17,y+.373,z-.102],[x,y+.46,z-.221],[x+.17,y+.373,z-.102],[x+.182,y+.324,z]],.009,m.metal)
    k.mark()
  }
  // Four individual legs and a single knotted plank. The pots are supported
  // by the upper face, never animated with the table.
  const table={mode:'free',name:'长木凳',material:'wood',link:'trestle',density:358}
  const x=14.03,z=-9.712,h=1.285
  // Old stone paving next to the woodshed. A jar landing here hits
  // stone. Several steps away, the drift makes a softer landing.
  const slab=c.std({map:m.plaster.map,color:0x887d6c,roughness:.93})
  k.site('青石台',{extra:true,floor:.087})
  k.mark({mode:'protected',name:'青石台',material:'brick'})
  for(let i=-2;i<=2;i++)for(let j=0;j<4;j++)
    k.box(x+.662*i,.162,z+.41-j*.514,.658,.322,.51,slab,0,0,0,.012)
  k.site()
  k.mark(table,'leg')
  for(const side of [-1,1])for(const end of [-1,1]){
    const px=x+.719*side,pz=z+.164*end
    const foot=.324
    k.box(px,(foot+h-.031)*.5,pz,.074,(h-.031-foot)*1.009,.076,m.oak,-.114*end,0,.081*side,.006)
  }
  k.mark(table,'seat')
  k.box(x,h,z,1.883,.068,.489,m.oak,0,0,0,.01)
  k.mark(table,'trim','metal')
  for(const side of [-1,1])for(const end of [-1,1])k.cyl(x+.686*side,h+.034,z+.127*end,.013,.008,iron,0,0,0,9)
  k.mark()
  table.boundary=box(x,z,1.885,.492)
  ceramic(13.356,1.322,z+.069,.877,stoneware,table.link)
  bottle(13.925,1.323,z-.108,1.13,table.link)
  bottle(14.153,1.323,z-.072,1.023,table.link)
  ceramic(14.725,1.322,z-.079,1.224,glazed,table.link)
  bin(15.454,.325,-9.433)
  // A salvaged sash, leaning between the woodpile and the fence.
  const windowX=17.232,windowZ=-9.12
  const supports=[],panes=[]
  const frame={mode:'frame',name:'旧窗框',material:'wood',bears:panes,supports}
  for(const s of [-1,1]){
    const post={mode:'post',name:'窗架',material:'wood'}
    supports.push(post)
    k.mark(post,'post')
    k.box(windowX+s*.869,1.291,windowZ,.119,2.48,.143,m.timber)
    k.mark(post,'cover','snow')
    k.box(windowX+s*.869,2.526,windowZ,.148,.081,.179,m.snow,0,0,0,.029)
    k.mark()
    post.boundary=box(windowX+s*.869,windowZ,.147,.149)
  }
  k.mark(frame,'rail')
  for(const y of [.845,1.518,2.189])k.box(windowX,y,windowZ,1.672,.072,.086,m.teal)
  k.box(windowX,1.51,windowZ,.074,1.396,.073,m.teal)
  for(const s of [-1,1])for(const y of [1.18,1.852]){
    const pane={mode:'panel',name:'冰花玻璃',material:'pane',supports}
    panes.push(pane)
    k.mark(pane,'glass')
    k.box(windowX+.42*s,y,windowZ,.761,.59,.015,frosted)
  }
  for(const post of supports)post.bears=[frame,...panes]
  k.mark(frame,'cover','snow')
  k.box(windowX,2.247,windowZ,1.709,.058,.116,m.snow,0,0,0,.018)
  k.mark()
  // Firewood waiting to be sawn and the old brick stack below the wall.
  for(let j=0;j<3;j++){
    const side=j===1?-.17:.12
    const tag={mode:'free',name:'榆木段',material:'wood',link:'backLogs',layer:j===2?1:0,density:382}
    const height=j===2?.722:.497
    k.mark(tag,'billet')
    k.cyl(11.748,height,-9.564+(j===2?-.028:side),.128,1.177,m.bark,0,0,pi*.5,14,.124)
    k.mark(tag,'trim')
    for(const s of [-1,1])k.cyl(11.748+s*.589,height,-9.564+(j===2?-.028:side),.117,.006,0xc4955c,0,0,pi*.5,14)
    k.mark()
  }
  k.mark({mode:'free',name:'垫板',material:'wood',link:'brick-stack',layer:-1})
  k.box(11.804,.305,-8.457,1.35,.169,.281,m.timber,0,0,0,.017)
  k.mark()
  for(let i=0;i<4;i++)for(let j=0;j<4-i;j++){
    const xx=11.327+j*.318+i*.159,zz=-8.457
    k.mark({mode:'free',name:'红砖',material:'brick',link:'brick-stack',layer:i,shadow:.393+i*.107})
    k.box(xx,.447+i*.107,zz,.306,.101,.163,j%2?m.brick:m.darkbrick,0,0,0,.008)
    k.mark()
  }
  for(let i=0;i<3;i++){
    k.mark({mode:'free',name:'冰砖',material:'ice',link:'iceblocks',layer:i})
    k.box(11.937,.568+i*.466,-12.162,.668,.456,.633,m.ice,0,.042*i,0,.027)
    k.mark()
  }
  k.finish()
  // A short length beside the fire ring in the front yard.
  const yard=c.kit(scene)
  const fuel={mode:'free',name:'松木段',material:'wood',density:398}
  const cx=16.36,y=.516,cz=10.975
  yard.mark(fuel,'billet')
  yard.cyl(cx,y,cz,.102,1.184,m.bark,0,0,pi*.5-.076,16,.096)
  yard.mark(fuel,'trim')
  for(const s of [-1,1])yard.cyl(cx+s*.594,y-.045*s,cz,.09,.008,m.oak,0,0,pi*.5-.076,16)
  yard.mark()
  yard.finish()
}

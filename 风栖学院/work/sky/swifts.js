import * as T from 'three'
import {random,lightState} from './materials.js'
const {sin,cos,PI}=Math

// A small number of lake swifts riding thermals. Formations turn tangentially
// to the orbit and use independent slow glides and short bursts of flapping.
export function swifts(scene){
 const rnd=random(32832)
 const v=[],c=[],w=[],route=[],offset=[]
 const body=0x393238,chin=0xe6d6bc,tail=0x1f2431,wing=0x4c4a50,tip=0x232331
 for(const [x0,z0,y0,r0,number,phase] of [[46,-201,68,91,6,2.6],[-230,-306,57,79,9,.75],[238,174,48,59,7,4.21],[-177,194,39,65,6,3.18],[-12,10,131,31,4,1.3],[236,-231,36,68,8,3.81]]){
   for(let i=0;i<number;i++){
     const r=r0+22*(rnd()-.5),x=x0+13*(rnd()-.5),y=y0+rnd()*9,z=z0+12*(rnd()-.5)
     const p=phase+(i-number*.5)*.09+.073*rnd(),speed=(8.5+1.32*rnd())/r0
     const size=.66+.56*rnd(),seed=rnd()*2*PI
     function tri(a,b,d,color){
       const shade=new T.Color(color)
       for(const q of [a,b,d]){
         v.push(q[0]*size,q[1]*size,q[2]*size)
         c.push(shade.r,shade.g,shade.b)
         w.push(Math.abs(q[0]),seed)
         route.push(x,y,z,r);offset.push(p,speed)
       }
     }
     const nose=[0,.046,-.54],base=[0,-.13,-.13],back=[0,.116,-.172],rump=[0,.0,.36]
     for(const s of [-1,1]){
       const hip=[s*.129,0,-.08]
       tri(nose,hip,back,body);tri(nose,hip,base,chin)
       tri(rump,back,hip,body);tri(rump,hip,base,chin)
       tri([0,0,.21],[s*.24,.018,.76],[0,-.02,.536],tail)
       const front=[s*.058,.04,-.26],wrist=[s*.595,.19,-.26],point=[s*1.27,.053,.53]
       const rear=[s*.069,.015,.174],trailing=[s*.651,.132,.088]
       tri(front,wrist,rear,wing);tri(wrist,rear,trailing,body);tri(wrist,trailing,point,tip)
     }
   }
 }
 const g=new T.BufferGeometry()
 for(const [name,array,l] of [['position',v,3],['color',c,3],['wing',w,2],['circle',route,4],['flight',offset,2]])g.setAttribute(name,new T.Float32BufferAttribute(array,l))
 const mat=new T.MeshBasicMaterial({vertexColors:true,side:T.DoubleSide})
 mat.onBeforeCompile=s=>{
   s.uniforms.clock=lightState.t
   s.vertexShader='uniform float clock;attribute vec2 wing,flight;attribute vec4 circle;\n'+s.vertexShader.replace('#include <begin_vertex>',`
    float a=flight.x+clock*flight.y;
    float path=a+sin(clock*.11+wing.y)*.044;
    float s=sin(path),c=cos(path);
    float f=cos(clock*8.5+wing.y-wing.x*.85);
    float flap=smoothstep(.28,.92,sin(clock*1.35+wing.y*.64));
    vec3 local=position;
    local.y+=flap*f*wing.x*.58+position.x*(.24+.12*cos(wing.y+clock*.49));
    local.x*=1.-.136*flap*f*f;
    vec3 transformed=vec3(s*local.x-c*local.z,local.y,c*local.x+s*local.z);
    transformed+=circle.xyz+vec3(s*circle.w,sin(clock*.55+wing.y)*1.75,c*circle.w);`)
 }
 mat.customProgramCacheKey=()=> 'lakeSwifts'
 const flock=new T.Mesh(g,mat)
 flock.frustumCulled=false;scene.add(flock)
 return ()=>{flock.visible=!lightState.night.value}
}

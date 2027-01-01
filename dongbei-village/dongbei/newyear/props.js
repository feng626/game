import * as T from 'three'
import {stillCarp} from '../carp.js'
import {random} from '../../snow/ice.js'

export const red=0xba1309,vermilion=0xe1320e,gold=0xe7aa3c,ink=0x341f1a
const {PI,sin,cos}=Math
const full=PI*2
export function lamp(k,m,x,y,z,s=1){
  k.mark(undefined,'','cloth')
  k.cyl(x,y+.382*s,z,.009*s,.27*s,0x372221)
  k.ball(x,y,z,.267*s,.292*s,.267*s,m.lantern,16)
  for(const d of [-1,1]){
    k.cyl(x,y+d*.255*s,z,.138*s,.049*s,m.gilt)
    k.cyl(x,y+d*.198*s,z,.203*s,.011*s,m.gilt)
    k.cyl(x,y+d*.289*s,z,.086*s,.047*s,red)
  }
  k.cyl(x,y-.442*s,z,.035*s,.202*s,m.cord,0,0,0,9,.021*s)
  k.cyl(x,y-.361*s,z,.035*s,.024*s,m.gilt)
  k.mark()
}
export function skewer(k,m,x,y,z,s=1,a=0){
  const u=sin(a),v=cos(a)
  k.beam([x,y,z],[x+u*.75*s,y+.75*v*s,z],.006*s,m.oak)
  for(let i=0;i<7;i++){
    const h=s*(.29+i*.071)
    k.ball(x+u*h,y+v*h,z,.04*s,.039*s,.04*s,i%3?0xb5180b:0xe12b0d,9)
    k.ball(x+u*h-.012*s,y+v*h+.014*s,z+.034*s,.008*s,.014*s,.005*s,0xffddb5,5)
  }
}
export function basket(k,m,x,y,z,r=.3){
  k.cyl(x,y+.066,z,r*.829,.134,m.oak,0,0,0,18,r)
  for(let i=0;i<4;i++)k.cyl(x,y+.025+i*.035,z,r*(.869+i*.053),.014,i===3?0xbc884f:0x7f522a,0,0,0,18)
  k.cyl(x,y+.137,z,r*.944,.013,0x6b421f,0,0,0,18)
}
export function pear(k,x,y,z,s=1){
  k.ball(x,y+.057*s,z,.059*s,.067*s,.058*s,0x39241d,11)
  k.ball(x,y+.112*s,z,.031*s,.03*s,.032*s,0x5b402c,9)
  k.cyl(x,y+.151*s,z,.004*s,.041*s,0x52391d,0,0,.29,5)
  k.ball(x+.021*s,y+.093*s,z+.039*s,.014*s,.013*s,.013*s,0xb2a198,7)
}
// The filled centre sags into a flat base. The two shoulders narrow into
// a corrugated ridge, with high translucent corners pinched towards us.
const wrapper=new T.MeshStandardMaterial({vertexColors:true,roughness:.493})
export function dumpling(k,x,y,z,a,s=1){
  const geo=new T.SphereGeometry(1,s>.8?28:18,s>.8?52:32)
  const p=geo.attributes.position
  const colors=new T.Float32BufferAttribute(new Float32Array(p.count*3),3)
  const tint=new T.Color(),flour=new T.Color(0xfff3d5)
  for(let i=0;i<p.count;i++){
    const u=p.getY(i),b=Math.sqrt(Math.max(0,1-u*u))
    const v=b<.001?.5:.5-.5*p.getX(i)/b
    const pinch=Math.min(1,Math.max(0,(v-.68)*4))
    const crease=sin(u*PI*5.47+.41*sin(u*9)+.36*cos(v*13)+a)
    const fin=b*(v**4)*(.657*crease+.343*sin(u*19+v*3))
    const X=.083*u+.0027*fin,Y=.004+.024*u*u+b*(.086*v-.004+.0038*fin+.002*pinch)
    const Z=.045*p.getZ(i)*(1.172-.436*v-.528*pinch)-.033*u*u+.007*fin
    p.setXYZ(i,X*s,Math.max(.001,Y)*s,Z*s)
    tint.setHex(0xfde4b5).lerp(flour,.41*pinch+.28*u*u)
      .multiplyScalar(.659+.293*v+.085*u*u-.177*pinch*crease*crease+.061*fin)
    colors.setXYZ(i,tint.r,tint.g,tint.b)
  }
  geo.setAttribute('color',colors)
  geo.computeVertexNormals()
  k.add(geo,wrapper,x,y,z,0,a)
}
export function beanBun(k,x,y,z,s=1){
  k.cyl(x,y+.04*s,z,.067*s,.075*s,0xf3be47,0,0,0,15,.063*s)
  k.ball(x,y+.078*s,z,.063*s,.032*s,.063*s,0xffce59,13)
  k.ball(x,y+.108*s,z,.011*s,.005*s,.011*s,0xc33b17,7)
}
const sauce=new T.MeshStandardMaterial({color:0x6c2312,roughness:.19,envMapIntensity:1.24})
function braisedCarp(k,c,x,z,r){
  // A shallow pool of soy glaze. The fin and narrow tail are part of
  // the same profile as a live catch. Garnishes follow the fish's back.
  k.cyl(x,.065,z,.158,.012,sauce,0,0,0,52)
  stillCarp(k,c,x+.014,.105,z,.414,-1.532,0,true)
  for(let i=0;i<24;i++){
    const at=x+.112*(r()*2-1),v=z+.052*(r()*2-1)
    const h=.143-.864*(at-x)**2-4.77*(v-z)**2
    if(i%3===0){
      k.pipe([[at-.009,h,v-.019],[at,h+.005,v],[at+.011,h-.004,v+.018]],.0028,
        i%2?0xd23811:0xf2cb77,7)
    }else k.add(new T.TorusGeometry(.0064,.0023,5,14),i%2?0x56731b:0xa6ba3a,
      at,h,v,1.19+.614*r(),i*.726)
  }
  for(let i=0;i<12;i++){
    const a=i*2.431
    k.ball(x+.113*cos(a),.072,z+.119*sin(a),.016,.004,.008,i%2?0x9d3111:0xd79135,8,.117)
  }
}
const glaze=new T.MeshStandardMaterial({color:0xefebdb,roughness:.228,envMapIntensity:1.121})
export function porcelain(k,x,y,z,r=.176,s=1){
  const profile=[[.001,.015],[.414,.015],[.432,.002],[.494,.002],[.51,.017],[.81,.035],
    [.996,.068],[1,.075],[.971,.079],[.91,.074],[.861,.067],[.67,.056],[.42,.053],[.001,.053]]
  const bowl=new T.LatheGeometry(profile.map(([w,h])=>new T.Vector2(w*r,h*s)),42)
  k.add(bowl,glaze,x,y,z)
  for(const [w,h,d] of [[.978,.079,.003],[.895,.073,.0018],[.68,.056,.0019]])
    k.add(new T.TorusGeometry(r*w,s*d,5,40),0x265079,x,y+s*h,z,PI/2)
}
export function dinnerDishes(k,produce,c){
  const r=random(152),picks=[]
  const seat=[0,4,1,2,3,-1]
  for(let i=0;i<6;i++){
    const a=full*i/6,u=sin(a),v=cos(a)
    const x=.478*u,z=.458*v
    porcelain(k,x,0,z,i===3?.213:.18)
    for(let j=0;j<10;j++){
      const f=j<7?j*full/7+i:(j-7)*full/3+i+.56,b=j<7?.106:.047
      const x1=x+sin(f)*b,y=.064+(j<7?0:i===0||i===5?.035:.061),z1=z+cos(f)*b
      const angle=i===0||i===5?f+.207*r():f
      const size=1+.074*(r()-.5)
      // Leave a real opening at the top of each shared dish. Its last
      // serving travels separately, all the way from here to the guest.
      if(j===9&&seat[i]>=0){
        picks[seat[i]]=i===3?[x+.047,.141,z-.009,-.192]:[x1,y,z1,angle]
        continue
      }
      if(i===0||i===5)dumpling(k,x1,y,z1,angle,.621)
      if(i===2)produce.single(k,1,x1,y,z1,.043*size,f)
      if(i===4)produce.single(k,0,x1,y,z1,.036*size,f)
      if(i===1)produce.single(k,2,x1,y,z1,.042*size,f)
    }
    if(i===3)braisedCarp(k,c,x,z,r)
  }
  k.cyl(0,.068,0,.19,.118,0x25201c,0,0,0,28,.295)
  k.cyl(0,.129,0,.299,.021,0x272325,0,0,0,28)
  for(const d of [-1,1]){
    k.pipe([[d*.281,.129,-.054],[d*.343,.14,-.034],[d*.343,.14,.034],[d*.281,.129,.054]],.011,0x242223)
  }
  return picks
}
export function placeSettings(k){
  for(let i=0;i<6;i++){
    const a=full*i/6,u=sin(a),v=cos(a)
    const dx=.666*u,dz=.674*v
    k.cyl(dx,.033,dz,.046,.065,glaze,0,0,0,25,.086)
    k.cyl(dx,.067,dz,.086,.008,0x24446d,0,0,0,25)
    k.cyl(dx,.072,dz,.078,.006,glaze,0,0,0,25)
    for(let h=0;h<2;h++){
      const b=.116+h*.018
      k.box(.642*u+v*b,.012,.642*v-u*b,.011,.013,.253,0x522217,0,a)
    }
  }
}

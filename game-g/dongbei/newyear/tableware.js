import * as T from 'three'
import {random} from '../../snow/ice.js'
const {PI,sin,cos,sqrt}=Math
const glaze=new T.MeshStandardMaterial({color:0xeee9dd,roughness:.23,envMapIntensity:.886,side:T.DoubleSide})
const grain=new T.MeshStandardMaterial({vertexColors:true,roughness:.422})
const soy=new T.MeshStandardMaterial({color:0x4e1606,roughness:.125,envMapIntensity:.73})
const ink=0x18396d
const revolve=(points,n=42)=>new T.LatheGeometry(points.map(pair=>new T.Vector2(...pair)),n)

// A single indexed mesh per table setting. The grains follow the rice
// mound and retain the same contact height used by both chopstick rigs.
function rice(){
  const rand=random(198808),p=[],idx=[],col=[]
  const height=(x,z)=>.098-.016*((x*x+z*z)/.007921)+.0011*sin(x*171+z*73)*cos(z*207)
  const vertex=(x,y,z,v)=>{p.push(x,y,z);col.push(v*.98,v*.901,v*.732)}
  for(let j=0;j<=10;j++)for(let i=0;i<42;i++){
    const a=i*PI/21,r=.0091*j,x=sin(a)*r,z=cos(a)*r
    vertex(x,height(x,z),z,(.772-.199*(j/10)**3)*(.833+.168*rand()))
    if(j){
      const u=j*42+i,v=j*42+(i+1)%42
      idx.push(u-42,u,v,u-42,v,v-42)
    }
  }
  for(let i=0;i<510;i++){
    const r=.0878*sqrt((i+rand())/510),a=i*2.39996,x=sin(a)*r,z=cos(a)*r
    const w=.00136+rand()*.0009,h=.0026+.00189*rand(),cx=cos(a*3.11),cz=sin(a*3.11)
    const b=p.length/3,lum=(.789+.141*rand())*(1-.237*(r/.089)**4)
    for(const [u,v,y,light] of [[-h,0,0,.921],[0,w,0,.894],[h,0,0,1],[0,-w,0,.959],[0,0,.00175,1.157]]){
      const X=x+u*cx-v*cz,Z=z+v*cx+u*cz
      vertex(X,height(X,Z)+y+.00018,Z,light*lum)
    }
    for(let n=0;n<4;n++)idx.push(b+n,b+(n+1)%4,b+4)
  }
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(p,3))
  geo.setAttribute('color',new T.Float32BufferAttribute(col,3))
  geo.setIndex(idx);geo.computeVertexNormals()
  return new T.Mesh(geo,grain)
}
let scoop
export function riceBowl(k,turn){
  const shell=revolve([[.001,.006],[.039,.006],[.039,.002],[.045,.002],[.046,.015],[.062,.026],
    [.077,.041],[.09,.063],[.099,.086],[.104,.093],[.103,.096],[.099,.097],
    [.094,.09],[.087,.071],[.072,.045],[.052,.026],[.001,.021]])
  k.add(shell,glaze,0,0,0)
  for(const [r,h,t] of [[.102,.094,.0034],[.097,.082,.0013],[.075,.039,.0012],[.045,.008,.002]])
    k.add(new T.TorusGeometry(r,t,6,42),ink,0,h,0,PI/2)
  for(let j=-3;j<=3;j++){
    const a=j*.585+turn
    for(let i=0;i<=4;i++){
      const b=a+.078*sin(i*PI*.4),h=.062+.0075*cos(i*PI*.4),r=.091+.524*(h-.062)
      k.ball(r*sin(b),h,r*cos(b),.0046,.0047,.0033,i%2?0x496789:ink,6)
    }
  }
  scoop??=rice()
  const food=scoop.clone()
  food.rotation.y=turn
  food.receiveShadow=true
  k.root.add(food)
}

export function condiments(k,x,z,chili){
  const randomUnit=random(chili?79:91)
  k.add(revolve([[.001,.002],[.055,.002],[.06,.014],[.083,.039],[.083,.044],[.079,.044],[.056,.018],[.001,.014]],34),
    glaze,x,0,z)
  k.add(new T.TorusGeometry(.082,.0021,5,35),ink,x,.043,z,PI/2)
  k.cyl(x,.028,z,.069,.009,soy,0,0,0,36)
  for(let n=0;n<29;n++){
    const a=n*2.399+randomUnit(),r=.055*sqrt(randomUnit())
    const u=x+r*cos(a),v=z+r*sin(a),h=.032+.0024*randomUnit()
    if(chili&&n%2===0)
      k.add(new T.TorusGeometry(.007,.0026,5,11),0x9c1306,u,h+.002,v,1.49+.41*randomUnit(),a)
    else k.box(u,h,v,.009,.005,.006,n%3?0xd7b785:0x556b18,.03,a,-.11)
  }
}

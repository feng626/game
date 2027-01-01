import * as T from 'three'
import {TAU} from '../snow/road.js'

const red=0xb92e15,ochre=0xeea133,blue=0x114577,black=0x232426,cream=0xf8d9a2
const profile=(pairs,n=40)=>new T.LatheGeometry(pairs.map(([x,y])=>new T.Vector2(x,y)),n)
export function finishes(c,tex){
  const aged=(color,metalness=.19,roughness=.46)=>c.std({color,metalness,roughness,normalMap:tex.wear,normalScale:new T.Vector2(.185,.168)})
  return {...c.m,brass:aged(0xa86c26,.728,.371),bright:aged(0xfbc96c,.659,.312),
    amber:c.std({color:0xff8b1e,transparent:true,opacity:.26,depthWrite:false,roughness:.141,metalness:.235}),
    filament:c.std({color:0xffdf8e,emissive:0xff8a22,emissiveIntensity:2}),
    green:aged(0x236458),navy:aged(0x103871),cream:aged(0xeee1bf,.21,.249),ebony:aged(0x352819,.06,.485),
    lacquer:aged(0xb31708,.21,.29),vinyl:aged(0x342824,.068,.894),leather:aged(0x8b3416,.11,.71)}
}

export function curio(scene,c,m,id){
  const k=c.kit(scene)
  const {brass,bright,green,navy,ebony,metal,lacquer}=m
  let rotor=null
  const ring=(h,r,t,mat)=>k.add(new T.TorusGeometry(r,t,7,36),mat,0,h,0,Math.PI*.5)
  const foot=(h,r1,r2,col)=>k.cyl(0,h,0,r1,.014,col,0,0,0,38,r2)
  const rivet=(x,y,z,r,col)=>k.cyl(x,y,z,r,.008,col,Math.PI/2,0,0,16)
  switch(id){
    case 0:{
      k.ball(0,.023,0,.027,.026,.027,metal,16)
      k.add(profile([[.011,.017],[.032,.033],[.103,.089],[.119,.123],[.119,.205],[.105,.223],[.087,.227],[.002,.228]]),m.oak,0,0,0)
      for(const [h,r,col] of [[.056,.068,brass],[.117,.119,navy],[.133,.12,bright],[.184,.12,lacquer],[.202,.12,bright]])ring(h,r,.005,col)
      k.cyl(0,.161,0,.12,.034,lacquer,0,0,0,40)
      foot(.23,.099,.092,lacquer);foot(.237,.063,.061,bright);foot(.245,.022,.021,navy)
      for(let i=0;i<9;i++){
        const a=i*TAU/9
        k.ball(.119*Math.cos(a),.16,.119*Math.sin(a),.008,.01,.008,cream,7)
      }
      break
    }
    case 1:{
      k.add(profile([[0,.01],[.104,.01],[.113,.019],[.116,.034],[.116,.192],[.121,.2],[.117,.208],[.112,.201],[.111,.055],[.104,.032],[.002,.032]]),m.cream,0,0,0)
      ring(.202,.118,.008,navy);ring(.018,.106,.005,navy)
      k.pipe([[.106,.167,0],[.167,.17,0],[.186,.15,0],[.182,.079,0],[.158,.062,0],[.108,.063,0]],.013,m.cream,28)
      for(let j=0;j<5;j++)k.cyl(.181,.088+j*.009,0,.0142,.0058,brass,0,0,-.014)
      k.sign('劳 动',0,.131,.118,.126,.067,'#aa1707',null)
      k.sign('光 荣',0,.078,.118,.097,.045,'#aa1b11',null)
      break
    }
    case 2:{
      for(const side of [-1,1]){
        k.box(0,.134+side*.12,0,.434,.031,.068,m.oak,0,0,0,.005)
        k.box(side*.2,.13,0,.029,.237,.067,m.oak)
        for(const up of [.014,.253]){
          k.box(side*.194,up,.034,.048,.032,.006,brass)
          rivet(side*.203,up,.041,.004,bright)
        }
        k.beam([side*.173,.125,0],[side*.173,0,-.092],.011,m.timber)
      }
      k.box(0,.165,.006,.384,.014,.055,m.oak)
      for(let j=0;j<9;j++){
        const x=(j-4)*.041
        k.cyl(x,.134,0,.0042,.212,bright,0,0,0,7)
        for(let q=0;q<7;q++){
          const y=q<5?.04+q*.023+(q>=5-j%4?.015:0):.184+(q-5)*.025+.014*(j%2)
          k.ball(x,y,.006,.0196,.0116,.024,j%3===2?m.leather:ebony,12)
        }
      }
      break
    }
    case 3:{
      k.add(profile([[0,.009],[.104,.009],[.108,.026],[.101,.064],[.081,.081],[.08,.096],[0,.097]]),green,0,0,0)
      k.add(profile([[.056,.09],[.076,.109],[.078,.162],[.061,.215],[.048,.242],[.002,.25]]),m.amber,0,0,0)
      k.ball(0,.156,0,.032,.062,.029,m.filament,14,.07)
      k.cyl(0,.102,0,.027,.027,brass,0,0,0,16)
      for(const s of [-1,1]){
        k.pipe([[.075*s,.055,0],[.115*s,.12,0],[.109*s,.261,0],[.035*s,.288,0]],.016,green,24)
        rivet(.11*s,.204,.019,.013,brass)
        k.pipe([[-.09*s,.112,.041],[0,.17,.08],[s*.081,.233,.042]],.003,metal,11)
      }
      k.pipe([[-.108,.212,0],[-.118,.317,0],[0,.421,0],[.118,.317,0],[.108,.212,0]],.005,metal,29)
      k.cyl(0,.258,0,.095,.049,green,0,0,0,27,.049)
      foot(.295,.057,.054,green)
      ring(.019,.107,.005,brass);ring(.24,.092,.005,brass)
      k.cyl(0,.039,.091,.018,.036,brass,Math.PI*.5,0,0,12)
      break
    }
    case 4:{
      k.box(0,.127,0,.414,.232,.139,m.oak,0,0,0,.018)
      k.box(.001,.127,.071,.392,.208,.014,ebony,0,0,0,.009)
      k.box(-.074,.125,.08,.217,.185,.012,black)
      for(let i=0;i<19;i++)k.box(-.074,.04+i*.0096,.089,.206,.004,.004,brass)
      k.box(.113,.173,.081,.139,.074,.009,cream)
      k.sign('长　波',.111,.188,.088,.107,.032,'#663521',null)
      for(let i=0;i<13;i++)k.box(.055+i*.0096,.149,.087,.0026,i%3?.013:.02,.003,i===5?red:black)
      for(const x of [.074,.149]){
        rivet(x,.077,.085,.029,bright)
        k.cyl(x,.077,.098,.022,.022,ebony,Math.PI*.5,0,0,22)
        k.box(x,.088,.111,.004,.011,.003,cream)
      }
      k.pipe([[-.119,.244,.001],[-.112,.284,0],[.112,.284,0],[.119,.244,.001]],.008,ebony)
      k.beam([-.166,.232,-.042],[-.218,.442,-.037],.004,metal)
      for(const s of [-1,1])k.box(s*.133,.011,0,.062,.02,.114,ebony)
      break
    }
    case 5:{
      for(const s of [-1,1]){
        const x=.105*s
        k.ball(x,.038,0,.094,.034,.164,m.cream,18)
        k.ball(x,.097,0,.092,.075,.158,m.lacquer,19)
        k.cyl(x,.172,-.052,.085,.052,red,0,0,0,24,.083)
        k.cyl(x,.2,-.052,.092,.016,ochre,0,0,0,24)
        k.cyl(x,.211,-.052,.067,.009,ebony,0,0,0,24)
        k.ball(x,.146,.101,.096,.094,.064,ochre,28)
        for(const d of [-1,1]){
          k.ball(x+.071*d,.206,.106,.032,.037,.029,red,12)
          k.ball(x+.069*d,.212,.125,.021,.027,.015,cream)
          k.ball(x+.042*d,.143,.161,.032,.032,.013,cream,12)
          k.ball(x+.042*d,.144,.17,.018,.023,.009,black,12)
          k.ball(x+.04*d-.005,.15,.178,.006,.007,.004,cream,9)
          k.ball(x+.019*d,.103,.167,.026,.02,.009,cream,11)
          for(let j=0;j<3;j++)k.beam([x+.035*d,.107,.171],[x+.085*d,.137-.021*j,.163],.002,black,5)
        }
        k.sign('王',x,.199,.163,.058,.059,'#301206',null)
        k.ball(x,.12,.176,.018,.013,.011,red,9)
      }
      break
    }
    case 6:{
      k.cyl(0,.026,0,.091,.042,m.oak,0,0,0,27,.077)
      k.cyl(0,.135,0,.008,.21,m.oak)
      k.cyl(0,.246,.017,.012,.081,brass,Math.PI*.5)
      const turns=c.kit(k.root,0,.246,.054)
      for(let j=0;j<6;j++){
        const leaf=c.kit(turns.root)
        leaf.root.rotation.z=j*TAU/6
        const geo=new T.BufferGeometry()
        const a=[0,0,.023],b=[-.079,.124,.019],d=[.037,.169,-.026],e=[.061,.077,-.031]
        const points=[a,b,d,a,d,e,a,d,b,a,e,d]
        geo.setAttribute('position',new T.Float32BufferAttribute(points.flat(),3))
        geo.setAttribute('uv',new T.Float32BufferAttribute(Array.from({length:points.length*2},()=>0),2))
        geo.computeVertexNormals()
        leaf.add(geo,[red,ochre,blue,green,cream,lacquer][j],0,0,0)
        leaf.pipe([[0,0,.023],[-.038,.058,.052],b],.005,0xe6ab45)
        leaf.finish()
      }
      k.ball(0,.246,.087,.026,.026,.026,bright,12)
      rotor=turns.finish()
      break
    }
    case 7:{
      k.add(profile([[.126,.019],[.151,.018],[.162,.034],[.143,.05],[.114,.093],[.096,.159],[.087,.21],[.061,.254],[0,.261]]),brass,0,0,0)
      for(const [h,r] of [[.056,.139],[.075,.125],[.21,.087],[.228,.081]])ring(h,r,.006,bright)
      k.add(new T.TorusGeometry(.038,.01,10,28),brass,0,.29,0)
      k.cyl(0,.025,0,.023,.054,ebony)
      k.sign('平安',0,.143,.113,.123,.071,'#45250c',null)
      break
    }
    case 8:{
      k.cyl(0,.18,0,.101,.342,lacquer,0,0,0,32)
      for(const h of [.014,.046,.291,.317])ring(h,.102,.008,bright)
      k.cyl(0,.354,0,.106,.067,metal,0,0,0,32,.068)
      k.cyl(0,.407,0,.057,.053,m.oak,0,0,0,24)
      k.pipe([[.1,.283,0],[.156,.263,0],[.169,.122,0],[.101,.088,0]],.011,ebony)
      k.sign('福',0,.183,.104,.119,.135,'#ffd980',null)
      for(let j=0;j<8;j++){
        const t=j*TAU/8
        k.ball(.066*Math.sin(t),.185+.073*Math.cos(t),.093,.009,.012,.012,cream,8,t)
      }
      break
    }
    case 9:{
      for(const s of [-1,1]){
        const z=s*.097
        k.pipe([[-.192,.04,z],[-.144,.01,z],[.132,.01,z],[.218,.052,z],[.184,.116,z]],.011,metal,22)
        for(const x of [-.132,.115])k.box(x,.072,z,.019,.103,.021,m.oak,0,0,.253)
      }
      for(let i=0;i<6;i++){
        k.box(-.167+i*.061,.131,0,.056,.02,.268,i%2?m.oak:m.teal,0,0,0,.003)
        for(const s of [-1,1])k.cyl(-.167+i*.061,.144,s*.096,.004,.004,brass)
      }
      k.beam([.185,.116,-.116],[.185,.116,.12],.014,m.oak)
      k.pipe([[.191,.11,-.093],[.161,.173,-.047],[.003,.179,.004],[.094,.162,.037],[.191,.11,.093]],.004,red)
      break
    }
  }
  const base=k.finish()
  base.userData.curio=id
  const bounds=new T.Box3().setFromObject(base)
  return {base,rotor,height:bounds.max.y,width:bounds.max.x-bounds.min.x}
}

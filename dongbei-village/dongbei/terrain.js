import * as T from 'three'
import {capacity,spots,fishAt,holeRadius} from './icehole.js'
import {plotShade} from './hexi/occlusion.js'
import {groundShade} from './ground-shade.js'
import {contactShade} from './contact-shade.js'
import {sediment} from './sediment.js'
import {bootprints} from './bootprints.js'
import {CELL,TILE} from '../snow/snowfield.js'
import {clamp} from '../snow/ice.js'
import {V} from './environment.js'

function roadMaterial(tex,carPose,boots,pools,residue,shade){
  const mat=new T.MeshStandardMaterial({roughness:.85,envMapIntensity:.55})
  mat.onBeforeCompile=s=>{
    Object.assign(s.uniforms,{
      feetMask:{value:shade.map},feetRect:{value:shade.rect},
      residue:{value:residue.map},dustRect:{value:residue.rect},
      iceCentres:{value:pools},prints:{value:boots.map},printRect:{value:boots.rect},snowCol:{value:tex.base}, snowN:{value:tex.normal}, powder:{value:tex.height},
      soil:{value:tex.soil},mudN:{value:tex.soilN},asphalt:{value:tex.road}, asphaltN:{value:tex.tar}, cab:{value:carPose}
    })
    s.vertexShader=`
      attribute vec4 lane;
      attribute vec4 surfaceType;
      varying vec4 vLand;
      attribute vec2 ao;
      varying vec4 vl;
      varying vec3 land;
      varying vec2 terrain;
    `+s.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
      vl=lane;land=position;terrain=ao;vLand=surfaceType;`)
    s.fragmentShader=`
      varying vec4 vLand;
      varying vec4 vl;
      varying vec3 land;
      varying vec2 terrain;
      uniform vec4 cab;
      uniform vec2 iceCentres[${pools.length}];
      uniform vec3 printRect;
      uniform sampler2D prints,residue;
      uniform vec3 dustRect,feetRect;
      uniform sampler2D feetMask;
      uniform sampler2D snowCol,snowN,powder,asphalt,asphaltN,soil,mudN;
      float ident(vec2 key) {
        vec3 h=fract(key.xyx*vec3(.1031,.1030,.0973));
        h+=dot(h,h.yzx+33.33);
        return fract((h.x+h.y)*h.z);
      }
      float belt(float a,float w){
        float f=max(.007,fwidth(a)*.68);
        return 1.-smoothstep(w-f,w+f,abs(a));
      }
    `+s.fragmentShader.replace('#include <map_fragment>',`
      vec2 p=land.xz;
      if(abs(p.x-41.)<24. && abs(p.y+78.)<24.){
        for(int i=0;i<${pools.length};i++){
          vec2 offset=p-iceCentres[i];
          if(dot(offset,offset)<${(holeRadius*holeRadius).toFixed(7)})discard;
        }
      }
      vec2 uv=p*.36+land.yy*vec2(.063,.12);
      vec2 suv=p*.185+p.yx*vec2(.096,-.096);
      float f=texture2D(powder,uv*1.47).r;
      float drift=texture2D(powder,suv*.35).r;
      vec3 c=texture2D(snowCol,uv).rgb;
      float grain=texture2D(powder,suv*6.2).r;
      float track=smoothstep(.17,.87,vl.w);
      float x=vl.x,s=vl.y;
      float d=abs(x);
      float road=1.-smoothstep(3.31,3.45,d);
      float exposed=1.-smoothstep(.029,.12,vl.z+.019*(grain-.51));
      float lake=smoothstep(.12,.98,vLand.w+.32*(grain-.45))*(1.-smoothstep(.033,.129,vl.z+.031*(grain-.4)));
      float paving=smoothstep(.22,.89,vLand.z+.32*(grain-.5));
      float path=vLand.x;
      float rut=vLand.y*(.84+.29*grain);
      float corner=0.,joint=0.;
      // Compacted grains, blade chatter and intermittent ribbons of slush.
      vec2 scrapeUv=vec2(x*1.62,s*.113);
      float streak=texture2D(powder,scrapeUv+f*.03).r;
      float slush=smoothstep(.57,.75,.65*streak+.24*grain+.11*f);
      float rub=smoothstep(.44,.79,streak);
      vec3 tarmac=texture2D(asphalt,p*.285).rgb*.79+vec3(.022,.035,.057);
      float dash=1.-smoothstep(2.65,2.73,mod(s+.6,5.8));
      float mark=belt(x,.071)*dash;
      float edge=belt(d-3.1,.065);
      vec3 paint=mix(vec3(1.,.56,.053),vec3(.79,.85,.85),edge);
      tarmac=mix(tarmac,paint,(mark+edge)*smoothstep(.32,.615,f*.35+grain*.65)*(.44+.31*drift));
      vec3 earth=texture2D(soil,p*.32).rgb*vec3(.94,.81,.71)+vec3(.032,.022,.021);
      float damp=smoothstep(.29,.66,drift*.55+f*.45+rut*.23);
      earth*=mix(vec3(1.11,1.07,.98),vec3(.48,.45,.48),damp);
      earth=mix(earth,mix(vec3(.049,.041,.036),vec3(.26,.19,.13),grain),path*.43);
      tarmac=mix(earth,tarmac,road);
      // Half-lap bonds and narrow, ice-filled joints cut into the yard slabs.
      if(paving>.001){
        vec2 q=(p+vec2(.007,.004)*(grain-.5))*vec2(2.93,6.09);
        q.x+=.5*mod(floor(q.y),2.);
        float old=ident(floor(q));
        vec2 edge=(.5-abs(fract(q)-.5))*vec2(.341,.164);
        float margin=min(edge.x,edge.y);
        float aa=clamp(fwidth(margin)*.74,.001,.018);
        float lip=.006+.004*(f-.44)+.006*(old-.5);
        joint=(1.-smoothstep(lip-aa,lip+aa,margin))*paving;
        corner=(1.-smoothstep(lip,.023,margin))*paving;
        vec3 red=mix(vec3(.147,.042,.022),vec3(.367,.141,.066),old);
        vec3 shale=mix(vec3(.09,.091,.093),vec3(.238,.218,.197),old);
        vec3 clay=mix(shale,red,smoothstep(.36,.52,drift*.46+.58*old));
        clay*=.48+.42*f+.54*grain;
        clay=mix(clay,earth*.55,.25*damp+.27*corner);
        clay=mix(clay,vec3(.027,.032,.036)+earth*.22,joint);
        clay+=vec3(.32,.37,.415)*smoothstep(.7,.92,grain*.69+joint*.15+.34*f);
        tarmac=mix(tarmac,clay,paving);
      }
      tarmac=mix(tarmac,vec3(.44,.57,.69),(.014+rub*.11+slush*.217)*(1.-track*.71)*(1.-paving*.71));
      if(lake>.001){
        vec2 under=p+.54*texture2D(powder,p*.123).rg;
        vec2 grid=under*.328;
        vec2 q=fract(grid);
        float closest=9.,second=9.;
        for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
          vec2 ix=vec2(float(i),float(j));
          vec2 point=ix-q+fract(sin(vec2(31.77,8.23)+dot(floor(grid)+ix,vec2(49.31,71.736)))*15723.42);
          float r=dot(point,point);
          second=min(max(closest,r),second);closest=min(r,closest);
        }
        float veins=(1.-smoothstep(.0,.017,second-closest))*(.12+.47*f);
        vec3 ice=mix(vec3(.019,.061,.113),vec3(.194,.335,.39),smoothstep(.18,.76,drift));
        tarmac=mix(tarmac,ice+vec3(.53,.72,.73)*(veins+.12*f+.057*grain),lake);
        exposed=max(exposed,lake);
      }
      float bars=1.-smoothstep(.14,.23,abs(fract((s+x*.042)*4.61)-.5));
      tarmac*=1.-track*(.234+.104*bars);
      vec3 powderColor=mix(c*vec3(.87,.95,1.04),vec3(.76,.83,.92),.36);
      float closeSnow=1.-smoothstep(3.4,13.,length(vViewPosition));
      // Centimetre-scale wind crust and compacted, wetter grains. Samples
      // stay in the local snowpack when walking or orbiting around a cut.
      float husk=texture2D(powder,p*vec2(.37,1.56)+vec2(.084*drift,.139*f)).r;
      float dust=texture2D(powder,(p+vec2(.031,-.019)*husk)*3.632).r;
      float pebble=clamp((.683*grain+.317*dust-.45)*1.38,-.41,.54);
      powderColor*=.738+drift*.384+(grain-.51)*.244+(husk-.5)*.117+(dust-.5)*.234*closeSnow;
      powderColor*=1.+pebble*(.136+rut*.26)*closeSnow;
      powderColor*=mix(vec3(1.),vec3(.89,.916,.921),path);
      powderColor=mix(powderColor,vec3(.204,.239,.271),rut*(.322+f*.26));
      float gravel=smoothstep(.7,.97,.56*grain+.31*f+.13*drift);
      powderColor=mix(powderColor,earth,gravel*path*(.35+.44*rut));
      // Freshly planed walls stay granular, with a darker compacted toe.
      float cutWall=smoothstep(.18,.61,1.-normalize(cross(dFdx(land),dFdy(land))).y);
      float frost=texture2D(powder,vec2((p.x+p.y)*1.38,land.y*2.43+p.y*.291)).r;
      float flakes=smoothstep(.68,.84,.43*frost+.57*grain);
      powderColor*=1.-cutWall*(.064+.35*(1.-frost)+.11*(1.-f)-.33*flakes);
      powderColor+=vec3(.083,.103,.141)*flakes*(1.-rut)*.83;
      // Dust and granules left in the outer centimetres of the blade pass.
      float lip=smoothstep(.012,.053,vl.z)*(1.-smoothstep(.057,.186,vl.z));
      exposed*=1.-lip*smoothstep(.393,.66,.72*grain+.28*frost);
      vec2 footUv=(p-printRect.xy)*printRect.z;
      vec3 sole=texture2D(prints,clamp(footUv,vec2(.001),vec2(.999))).rgb;
      float printBlend=(1.-smoothstep(.39,.5,max(abs(footUv.x-.5),abs(footUv.y-.5))))*smoothstep(.022,.062,vl.z);
      // Tracked-in grit settles into compacted snow, not the raised rim of
      // a fresh boot tread. The same mask polishes the surface underfoot.
      float walked=printBlend*smoothstep(.041,.957,sole.g-sole.b-sole.r*.634);
      float sand=smoothstep(.469,.734,.571*dust+.283*grain+.146*husk);
      powderColor=mix(powderColor,mix(vec3(.263,.282,.31),earth,sand),walked*(.529+.266*sand));
      powderColor*=1.-track*(.22+.105*bars)+printBlend*(.122*smoothstep(.0,.16,sole.r)+sole.b*.451-sole.r*.521);
      float stamp=printBlend*(sole.r-.925*sole.b);
      float squash=smoothstep(.176,.91,sole.r)*printBlend;
      powderColor*=mix(vec3(1.),vec3(.751,.827,.876),squash);
      powderColor+=vec3(.143,.173,.181)*max(-stamp,0.);
      powderColor=mix(powderColor,earth*.788,(1.-lake)*track*rut*.39*smoothstep(.614,.967,husk+pebble*.146));
      vec2 rel=p-cab.xy;
      vec2 local=vec2(dot(rel,cab.wz),dot(rel,vec2(cab.z,-cab.w)));
      float contact=1.-smoothstep(.55,1.12,length(local/vec2(2.32,3.56)));
      float blade=1.-smoothstep(.0,.8,abs(local.y-3.52));
      blade*=1.-smoothstep(2.,2.83,abs(local.x));
      vec3 bed=mix(powderColor,tarmac,exposed);
      // Actual mineral slope is independent of a pile thrown by the fan.
      // Project the bedding along the face so a wall is not a stretched
      // top-down photograph. Snow catches on shelves and in fractures.
      float steep=terrain.y*smoothstep(.85,2.36,land.y);
      float schist=0.;
      float relief=.5;
      if(steep>.163){
        vec2 face1=vec2(p.x,land.y+.088*p.y+.159*p.x);
        vec2 face2=vec2(p.y,land.y-.073*p.x+.091*p.y);
        float side=smoothstep(.24,.76,abs(inverseTransformDirection(normalize(vNormal),viewMatrix).x));
        vec2 shear=vec2(.48*(drift-.47),.16*(f-.48)+.042*(grain-.51));
        float block=mix(texture2D(powder,face1*vec2(.227,.441)+shear).r,
                        texture2D(powder,face2*vec2(.227,.441)+shear).r,side);
        vec2 slab1=face1*vec2(.417,1.38)+shear;
        vec2 slab2=face2*vec2(.417,1.38)+shear;
        vec3 strata=mix(texture2D(soil,slab1).rgb,texture2D(soil,slab2).rgb,side);
        float layer=land.y*2.13+.87*block+.239*f+.94*drift+.144*(p.x+p.y);
        float split=abs(fract(layer)-.5);
        float seam=1.-smoothstep(.012,.083+fwidth(layer)*.69,split);
        float edge=smoothstep(.064,.136,split)*(1.-smoothstep(.118,.29,split));
        float fissure=dot(p,vec2(.773,-.721))+land.y*.417+.791*block+.234*drift+.13*frost;
        float line=abs(fract(fissure+.186*floor(layer+.5))-.5);
        float crack=1.-smoothstep(.011,.058+.66*fwidth(fissure),line);
        float stone=dot(strata,vec3(.313,.594,.093));
        float strataId=ident(floor(vec2(fissure,layer)+.5));
        float ridge=.713+.416*strataId+.24*edge-.313*seam-.276*crack;
        relief=stone*.46+.59*block+.22*ridge+.063*frost;
        float frostLine=steep+1.317*(block-.492)+.423*(grain-.49)+.736*(drift-.5)
          +.624*(frost-.507)-.298*edge-.131*(1.-strataId);
        schist=smoothstep(.513,.756,frostLine)*(1.-lake)*(1.-track*.84);
        vec3 shale=mix(vec3(.046,.049,.063),vec3(.209,.188,.169),smoothstep(.27,.792,block));
        shale*=(.323+stone*2.579+.241*grain+.164*frost)*ridge;
        schist*=1.-.619*smoothstep(.392,.563,vl.z-.24*block)*smoothstep(.24,.683,f);
        bed=mix(bed,shale,schist);
      }
      float dug=smoothstep(.002,.059,-vl.z);
      float stones=smoothstep(.58,.783,grain*.33+f*.45+frost*.22);
      vec3 clod=mix(earth*vec3(.745,.574,.502),vec3(.128,.116,.106),stones);
      bed=mix(bed,clod*(.67+grain*.77+frost*.18),dug);
      // Accumulated dust follows the facets of the deformed ground. Reuse
      // the same ice-grain noise to break the edges at boot level.
      if(dustRect.z>0.){
        vec2 localDust=(p-dustRect.xy+.067*(vec2(grain,husk)-.5))*dustRect.z;
        float bound=max(abs(localDust.x-.5),abs(localDust.y-.5));
        vec3 dep=texture2D(residue,clamp(localDust,vec2(.002),vec2(.998))).rgb;
        dep*=1.-smoothstep(.415,.492,bound);
        float grainy=.735+.836*(dust-.37)+.364*(grain-.51);
        float fleck=smoothstep(.608,.818,grain*.31+f*.21+dust*.48);
        vec3 grit=smoothstep(vec3(.083),vec3(.745),dep*(grainy+fleck*.65));
        dep=min(vec3(.944),dep*(.77+fleck*.26)+grit*.54);
        bed=mix(bed,vec3(.431,.236,.099)*(.46+grain*.83),dep.g);
        bed=mix(bed,vec3(.418,.142,.072)*(.35+dust*.932),dep.b);
        bed=mix(bed,vec3(.103,.086,.078)*(.24+grain*.96),dep.r);
      }
      if(feetRect.z>0.){
        vec2 q=(p-feetRect.xy)*feetRect.z;
        float border=max(abs(q.x-.5),abs(q.y-.5));
        if(border<.496)bed*=1.-texture2D(feetMask,q).r*(1.-smoothstep(.364,.495,border));
      }
      diffuseColor.rgb=bed*terrain.x*(1.-.49*contact-.23*blade);
    `).replace('#include <roughnessmap_fragment>',`#include <roughnessmap_fragment>
      roughnessFactor=mix(.738+.196*grain-.119*track-.102*squash-.238*walked,.41+.21*f+.12*slush-.067*track,exposed);
      roughnessFactor=mix(roughnessFactor,.298+.268*grain+.167*joint,paving*exposed);
      roughnessFactor=mix(roughnessFactor,.717+.223*f,schist);
      roughnessFactor=mix(roughnessFactor,.081+.198*grain,lake);
    `).replace('#include <normal_fragment_maps>',`#include <normal_fragment_maps>
      vec3 sn=texture2D(snowN,uv).xyz*2.-1.;
      vec3 an=mix(texture2D(mudN,p*.32).xyz,texture2D(asphaltN,p*.285).xyz,road)*2.-1.;
      vec3 crumbs=texture2D(snowN,p*2.729+grain*.017).xyz*2.-1.;
      vec3 grainN=mix(sn*.51+crumbs*.256*closeSnow,an*.38,exposed)*(1.-lake*.81);
      vec2 ridge=vec2(dFdx(corner),dFdy(corner))*exposed;
      vec2 tracks=vec2(dFdx(stamp),dFdy(stamp))*(1.-exposed);
      vec3 N=normalize(normal+mat3(viewMatrix)*vec3(grainN.x,0.,grainN.y)+vec3(ridge*.471+tracks*.531,0.));
      vec2 coarse=vec2(dFdx(frost),dFdy(frost));
      vec2 crag=vec2(dFdx(relief),dFdy(relief))*schist;
      normal=normalize(N+vec3(coarse*.769*cutWall+1.58*crag,0.)+vec3(dFdx(stamp),dFdy(stamp),0.)*.521*(1.-exposed));
    `).replace('#include <opaque_fragment>',`
      #if NUM_DIR_LIGHTS > 0
        // Tiny facets face a distribution of directions. A fixed crystal
        // glints only as the eye crosses its sun reflection. Mip out far
        // below a pixel and in tree shade. No time-based flicker.
        vec2 facetUv=land.xz*35.93+land.yy*vec2(3.23,11.17);
        vec2 cell=floor(facetUv);
        vec2 offset=vec2(ident(cell),ident(cell+vec2(332.31,981.55)))-.5;
        vec2 fragment=fract(facetUv)-.5-.679*offset;
        float aa=clamp(length(fwidth(facetUv)),.048,1.01);
        float sparkle=(1.-smoothstep(.018,.091+.471*aa,length(fragment)))*(.089/max(.108,aa));
        vec3 H=normalize(directionalLights[0].direction+normalize(vViewPosition));
        vec3 tiny=normalize(mat3(viewMatrix)*vec3(offset.x*1.842,1.,offset.y*1.842));
        float spec=pow(max(0.,dot(H,tiny)),142.);
        float light=clamp(3.18*dot(reflectedLight.directDiffuse,vec3(.31,.63,.06)),0.,1.);
        outgoingLight+=vec3(.947,.976,1.)*(sparkle*spec*light*closeSnow*3.68)
          *(1.-exposed)*(1.-schist)*(1.-track*.71)*(1.-smoothstep(.52,1.,aa));
      #endif
      #include <opaque_fragment>
    `)
  }
  return mat
}

// Conforming perimeter fans let neighbouring chunks use different LODs
// without opening cracks down the sides of freshly cut snowbanks.
function buildIndex(step){
  const pitch=TILE+1,idx=[]
  for(let j=0;j<TILE;j+=step)for(let i=0;i<TILE;i+=step){
    const k=i+j*pitch,a=k,b=k+pitch*step,c=b+step,d=a+step
    if(step===1||i>0&&j>0&&i+step<TILE&&j+step<TILE){
      idx.push(a,b,d,b,c,d)
      continue
    }
    const center=a+(step>>1)*(pitch+1)
    const edge=(from,to,inside)=>{
      const n=inside?1:step,offset=(to-from)/n
      for(let q=0;q<n;q++)idx.push(center,from+offset*q,from+offset*(q+1))
    }
    edge(a,b,i>0);edge(b,c,j+step<TILE);edge(c,d,i+step<TILE);edge(d,a,j>0)
  }
  return new T.Uint16BufferAttribute(idx,1)
}
const indexes=[1,2,4,8].map(buildIndex)
export function terrain(scene,tex,field,game){
  const shadeLot=plotShade(game)
  shadeLot.update(field)
  const shadeGround=groundShade(game)
  shadeGround(field)
  const carPose=new T.Vector4()
  const pools=Array.from({length:spots.length+capacity},()=>new T.Vector2(500,500))
  const boots=bootprints(),residue=sediment(),shade=contactShade(),material=roadMaterial(tex,carPose,boots,pools,residue,shade)
  material.userData.surface='ground'
  const tiles=[],pages=[]
  const count=(TILE+1)**2
  const {nx,nz,x0,z0,rows,cols}=field
  // Pack up to nine independently deformable, independently tessellated tiles
  // into one draw. Only the vertices of changed tiles are uploaded again.
  const pageSize=3
  for(let y=0;y<rows;y+=pageSize)for(let x=0;x<cols;x+=pageSize){
    const size=Math.min(pageSize,cols-x)*Math.min(pageSize,rows-y)
    const g=new T.BufferGeometry()
    for(const [name,stride] of [['position',3],['normal',3],['lane',4]]){
      g.setAttribute(name,new T.BufferAttribute(new Float32Array(count*size*stride),stride).setUsage(T.DynamicDrawUsage))
    }
    // Two unsigned normalised channels use the original four bytes.
    g.setAttribute('ao',new T.BufferAttribute(new Uint16Array(count*size*2),2,true).setUsage(T.DynamicDrawUsage))
    g.setAttribute('surfaceType',new T.BufferAttribute(new Uint8Array(count*size*4),4,true).setUsage(T.DynamicDrawUsage))
    g.boundingSphere=new T.Sphere()
    g.setIndex(new T.BufferAttribute(new Uint16Array(size*indexes[0].count),1).setUsage(T.DynamicDrawUsage))
    const m=new T.Mesh(g,material)
    m.receiveShadow=true;m.matrixAutoUpdate=false
    scene.add(m)
    const page={m,g,list:[],reshape:true,retile:true}
    pages.push(page)
    for(let j=y;j<Math.min(y+pageSize,rows);j++)for(let i=x;i<Math.min(x+pageSize,cols);i++){
      const a=x0+(i+.5)*TILE*CELL,b=z0+(j+.5)*TILE*CELL
      const tile={page,g,x:a,z:b,i:i*TILE,j:j*TILE,offset:page.list.length*count,k:-1,
        bounds:new T.Sphere(V(a,0,b),6)}
      tiles[i+j*cols]=tile;page.list.push(tile)
    }
  }
  function refresh({g,i,j,offset,bounds,page},lightingOnly=false){
    const {position,normal,lane,ao,surfaceType}=g.attributes
    const {base,depth,side,arc,tread}=field
    const pits=field.excavated
    const at=k=>base[k]+depth[k]-(pits?pits[k]*.01:0)
    let id=offset,top=-Infinity,bottom=Infinity
    for(let z=j;z<=j+TILE;z++)for(let x=i;x<=i+TILE;x++){
      const k=z*nx+x,h=at(k)
      const l=at(k-(x?1:0)),r=at(k+(x<nx-1?1:0)),n=at(k-(z?nx:0)),s=at(k+(z<nz-1?nx:0))
      const dip=Math.max(0,(l+r+n+s)*.25-h)
      const shade=Math.max(field.shade[k],shadeLot.at(x0+x*CELL,z0+z*CELL))
      ao.setX(id,clamp(1-dip*1.42,.43,1)*(1-shade/255-.057*field.furrow[k]/255))
      if(lightingOnly){id++;continue}
      const gx=base[k-(x?1:0)]-base[k+(x<nx-1?1:0)]
      const gz=base[k-(z?nx:0)]-base[k+(z<nz-1?nx:0)]
      const slope=gx*gx+gz*gz
      ao.setY(id,slope/(slope+4*CELL*CELL))
      top=Math.max(top,h);bottom=Math.min(bottom,h)
      const dx=l-r,dz=n-s,inv=1/Math.sqrt(dx*dx+dz*dz+4*CELL*CELL)
      // Small, deterministic lateral offsets break the grid at a fresh
      // lip without moving a height sample or splitting shared tile edges.
      let u=0,v=0
      if(depth[k]>.049){
        const lip=clamp((Math.max(Math.abs(dx),Math.abs(dz))-.16)*2.23)
        if(lip>0){
          const hash=Math.imul(k^k>>>9,0x685dd371)
          u=lip*((hash&255)/255-.5)*.093
          v=lip*((hash>>>16&255)/255-.5)*.093
        }
      }
      position.setXYZ(id,x0+x*CELL+u,h,z0+z*CELL+v)
      normal.setXYZ(id,dx*inv,2*CELL*inv,dz*inv)
      // Negative values are centimetre-scale exposed subsoil. A fresh
      // covering restores the snow shader without raising the old surface.
      const cover=pits&&pits[k]?depth[k]-pits[k]*.01*clamp((.078-depth[k])*21):depth[k]
      lane.setXYZW(id,side[k],arc[k],cover,tread[k]/255)
      surfaceType.array[id*4]=field.branch[k];surfaceType.array[id*4+1]=field.rut[k]
      surfaceType.array[id*4+2]=field.pavers[k];surfaceType.array[id*4+3]=field.stream[k]
      id++
    }
    if(!lightingOnly){
      bounds.center.y=(top+bottom)*.5
      bounds.radius=Math.sqrt(32+(top-bottom)**2*.25)+.07
      page.reshape=true
    }
    for(const attr of lightingOnly?[ao]:[position,normal,lane,ao,surfaceType]){
      if(attr.updateRanges.length>20){attr.clearUpdateRanges();attr.addUpdateRange(0,attr.array.length)}
      else attr.addUpdateRange(offset*attr.itemSize,count*attr.itemSize)
      attr.needsUpdate=true
    }
  }
  for(const t of tiles)refresh(t)
  function update(car,low){
    boots.update(game);residue.update(game);shade.update(game)
    for(let i=0;i<pools.length;i++){
      const p=fishAt(game,i)
      pools[i].set(p?.x??500,p?.z??500)
    }
    const fresh=car.snow!==field
    field=car.snow
    const altered=shadeGround(field)
    shadeLot.update(field)
    if(fresh)for(const t of tiles)refresh(t)
    else for(const i of altered)if(!field.dirty.has(i))refresh(tiles[i],true)
    const vehicle=car.parked||car;carPose.set(vehicle.x,vehicle.z,vehicle.sin,vehicle.cos)
    if(!fresh)for(const k of field.dirty)if(tiles[k])refresh(tiles[k])
    field.dirty.clear()
    for(const page of pages){
      const {g,m,list}=page
      let nearest=Infinity
      if(page.reshape)g.boundingSphere.makeEmpty()
      for(const t of list){
        if(page.reshape)g.boundingSphere.union(t.bounds)
        const d=(car.x-t.x)**2+(car.z-t.z)**2
        nearest=Math.min(d,nearest)
        const k=d<400?0:d<(low?1060:2180)?1:d<4850?2:3
        if(t.k!==k){t.k=k;page.retile=true}
      }
      page.reshape=false
      m.visible=nearest<(low?36100:64000)
      m.castShadow=nearest<400
      if(!page.retile||!m.visible)continue
      let j=0
      for(const t of list){
        const ids=indexes[t.k].array
        for(let i=0;i<ids.length;i++)g.index.array[j++]=t.offset+ids[i]
      }
      g.index.clearUpdateRanges()
      g.index.addUpdateRange(0,j)
      g.index.needsUpdate=true
      g.setDrawRange(0,j)
      page.retile=false
    }
  }
  // Full-resolution tiles are guaranteed within axe reach. Test the two
  // actual deformed triangles of each candidate cell, including the lip.
  const va=new T.Vector3(),vb=va.clone(),vc=va.clone(),vd=va.clone(),hit=va.clone()
  function impact(ray,max){
    const {origin:q,direction:u}=ray
    const x=(q.x-x0)/CELL,z=(q.z-z0)/CELL,dx=u.x*max/CELL,dz=u.z*max/CELL
    const minX=Math.floor(Math.min(x,x+dx))-1,maxX=Math.ceil(Math.max(x,x+dx))+1
    const minZ=Math.floor(Math.min(z,z+dz))-1,maxZ=Math.ceil(Math.max(z,z+dz))+1
    let best
    const test=(a,b,c,object)=>{
      if(!ray.intersectTriangle(a,b,c,true,hit))return
      const d=hit.distanceTo(q)
      if(d<.034||d>=max)return
      best={distance:d,point:hit.clone(),object,face:{normal:T.Triangle.getNormal(a,b,c,new T.Vector3())}}
      max=d
    }
    for(let j=minZ;j<=maxZ;j++)for(let i=minX;i<=maxX;i++){
      if(j<0||j>=nz-1||i<0||i>=nx-1)continue
      const t=tiles[(i>>5)+(j>>5)*cols]
      const k=t.offset+(j-t.j)*33+i-t.i
      const p=t.g.attributes.position
      va.fromBufferAttribute(p,k);vb.fromBufferAttribute(p,k+33)
      vc.fromBufferAttribute(p,k+34);vd.fromBufferAttribute(p,k+1)
      test(va,vb,vd,t.page.m);test(vb,vc,vd,t.page.m)
    }
    return best
  }
  return {update,impact,residue}
}

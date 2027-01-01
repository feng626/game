import * as T from 'three'
import {lightGLSL} from './light.js'
import {R} from './mesh.js'
const ids=Object.entries(R).map(([k,v])=>'#define K_'+k+' '+v+'\n').join('')
const vertex=`
 attribute vec4 dye;
 uniform float clock;
 varying vec3 P,N,paint;
 varying vec2 U;
 flat varying int kind;
 void main(){
   int k=int(dye.a+.5);kind=k;U=uv;paint=dye.rgb/255.;
   mat4 basis=modelMatrix;
   #ifdef USE_INSTANCING
     basis=basis*instanceMatrix;
   #endif
   #ifdef USE_INSTANCING_COLOR
     paint*=instanceColor;
   #endif
   N=normalize(mat3(basis)*normal);
   vec3 pos=position;
   if(k==K_lock){
     float flow=smoothstep(.03,.98,U.y)*smoothstep(.01,.98,U.y);
     pos.x+=flow*(.014*sin(pos.x*13.+clock*6.5)+.006*cos(pos.x*57.+clock*9.));
     pos.y+=flow*.0095*cos(pos.x*36.+clock*7.32);
     pos.z+=flow*.016*sin(pos.x*17.+clock*7.);
   }
   P=(basis*vec4(pos,1.)).xyz;
   if(k==K_leaf||k==K_flower){
     float w=min(.128,.0045*P.y)*(.42+.58*uv.y);
     P.x+=w*(sin(P.z*1.72+clock*1.45)+.55*cos(clock*3.3+P.x));
     P.z+=w*.63*sin(P.x+clock*1.6+P.y*.28);
   }
   if(k==K_flower&&P.y<.03){
     P.x+=.097*cos(clock*1.43+.91*P.z);
     P.z+=.089*sin(P.x*2.31-clock*.89);
     P.y+=.005*sin(P.z*4.17+P.x-clock*2.78);
   }
   if(k==K_fire)P.y+=.003*sin(P.x*9.+clock*12.);
   gl_Position=projectionMatrix*viewMatrix*vec4(P,1.);
 }
`
const fragment=lightGLSL+`
 varying vec3 P,N,paint;
 varying vec2 U;
 flat varying int kind;
 uniform highp sampler2DArray photos,bumps;
 uniform sampler2D lettering,lattice;

 uniform mat4 puddleVP;
 uniform sampler2D puddleMap;
 const vec3 one=vec3(1.);
 vec3 ptex(float layer, vec2 p){return texture(photos,vec3(p,layer)).rgb;}
 vec3 glossNormal(vec3 n,vec3 p,vec2 uv,vec3 bump,float strength){
   vec3 d1=dFdx(p),d2=dFdy(p);
   vec2 t1=dFdx(uv),t2=dFdy(uv);
   vec3 x=cross(d2,n),y=cross(n,d1);
   vec3 T=x*t1.x+y*t2.x,B=x*t1.y+y*t2.y;
   float w=inversesqrt(max(dot(T,T),dot(B,B))+.00000000001);
   return normalize(n+strength*w*(bump.x*T-bump.y*B));
 }
 float grey(vec3 q){return dot(q,vec3(.31,.55,.14));}
 void main(){
   vec3 view=normalize(cameraPosition-P);
   float dist=distance(P,cameraPosition);
   vec3 g=normalize(N);g=dot(g,view)<0.?-g:g;
   vec3 n=g;
   float y=P.y;
   float up=abs(g.y);
   vec2 wall=vec2(P.x+P.z,y);
   vec2 stone=up>.75?P.xz:abs(g.x)>abs(g.z)?vec2(P.z+8.,y):vec2(P.x,y+3.);
   vec2 uv=U;
   int t=kind;
   if(t==K_ridge){
      float k=smoothstep(365.,781.,length(P.xz));
      float groves=fractal(P.xz*.046+P.y*.024)+fractal(P.xz*.469)*.27;
      vec3 hill=paint*vec3(.62,.69,.74)*(.51+groves*.68+max(0.,dot(sun,g))*.31);
      float haze=mix(.634,.871,k)+(1.-smoothstep(.0,78.,P.y))*.118;
      gl_FragColor=vec4(mix(hill,vec3(.991,1.085,1.185),haze),1.);return;
   }
   if(isMirror>.5&&dist>28.&&t!=K_lit&&t!=K_joinery&&t!=K_glass&&t!=K_sign){
      float v=max(.0,dot(g,sun));
      float a=t==K_leaf?abs(dot(g,sun))*.452+.254:.018;
      vec3 lit=vec3(.365,.398,.431)+sunlight(P,g)*vec3(2.151,1.903,1.528)*(v+a);
      gl_FragColor=vec4(fog(paint*paint*lit,P,view),1.);return;
   }
   float layer=float(t-1),gain=1.,rough=.77,glint=.019,light=0.,trans=0.,bump=.0;
   vec3 tint=paint;
   bool wood=(t==K_plank||t==K_wood||t==K_post);
   if(t==K_stone||t==K_slab||t==K_wet){
      uv=stone*.748;layer=0.;bump=.81;
   }else if(t==K_wall){
      uv=stone*.343;bump=.43;
   }else if(wood){
      float jump=dot(floor(P*abs(g)+.051),vec3(.52,.313,.684));
      uv=vec2(U.x*.68+U.y*.027,U.y*.83)+jump;
      if(t==K_post)uv=(up>.7?P.xz:vec2(P.x+P.z,y))*.45;
      bump=.61;rough=.54;
   }else if(t==K_bark){
      uv=U*vec2(.91,.52);bump=1.6;
   }else if(t==K_mat||t==K_bamboo){
      uv=U*.98;layer=9.;bump=.66;
   }else if(t==K_paving||t==K_bank||t==K_brick){
      uv=stone*(t==K_paving?vec2(.256,.279):vec2(.409,.44));bump=1.19;
   }else if(t==K_rock||t==K_moss||t==K_lichen){
      uv=stone*.426;bump=.98;
   }else if(t==K_tile||t==K_roof){
      layer=14.;uv=U*vec2(.46,.47);rough=.58;
   }else if(t==K_lime){
      uv=stone*.6;bump=.53;
   }else if(t==K_cloth||t==K_brocade||t==K_silk||t==K_leather){
      uv=U*vec2(1.85,1.46);layer=10.;bump=.47;
   }else layer=-1.;
   float age=0.;
   if(layer>=0.){
      vec3 tex=ptex(layer,uv);
      float value=grey(tex);
      if(t==K_stone||t==K_slab||t==K_wet){
         vec3 grain=ptex(13.,stone*.61);
         float spots=grey(grain);
         age=fractal(stone*1.15);
         gain=(value*1.22+spots*.72+.056)*(.73+age*.464);
         tint*=vec3(1.,1.,1.023)+.36*(grain-vec3(spots));
         rough=.76;
         if(t==K_slab||t==K_wet){
            float wetness=smoothstep(.343,.608,age+.57*(value-.566)+(t==K_wet?.074:.0));
            rough=mix(.618,.153,wetness);
            glint=mix(.039,.122,wetness);
            gain*=1.-.25*wetness;
            bump*=1.-.77*wetness;
         }
         if(y<1.24){
            vec3 moss=ptex(5.,stone*1.45);
            float m=1.-smoothstep(-.05,.38,y-.43*spots-.40*age+.093-moss.g*.33);
            float spotsAtSpray=fractal(stone*3.274+grain.rg*.3);
            m=max(m,(1.-smoothstep(.57,.952,y))*smoothstep(.395,.679,spotsAtSpray-.16*(value-.594)));
            tint=mix(tint,moss*vec3(1.096,1.08,.838),m*smoothstep(.05,.4,age));
            gain*=.936+.154*(smoothstep(.164,.85,spotsAtSpray)-.4);
            if(t==K_wet)gain*=.943;
            gain*=.53+.47*smoothstep(-.05,.525,y-.13*age);
         }
      }else if(t==K_wall||t==K_lime){
         float dirty=fractal(stone*vec2(4.,1.3));
         float foot=1.-smoothstep(.72,1.95,y+.65*(dirty-.42));
         vec3 cement=ptex(11.,stone*.52);
         float damp=clamp(.11+foot*.8+.36*dirty,.19,1.);
         gain=.844+grey(cement)*.36+(value-.64)*damp*2.-.345*foot;
         gain*=.87+.181*smoothstep(.1,.87,dirty);
         tint*=1.+(tex-vec3(value))*.45;
      }else if(wood){
         gain=t==K_plank?.27+1.96*value:t==K_post?.115+1.89*value:.36+2.67*value;
         tint*=1.+(tex-value)*.82;
         gain*=.86+.29*rain(wall*2.1);
      }else if(t==K_tile||t==K_roof){
         gain=.24+value*1.648;
         gain*=.796+.326*fractal(P.xz*.484);
         if(t==K_tile&&dist<97.){
            float fluting=U.x*30.;
            float facet=.158+.526*(.5+.5*sin(fluting));
            gain*=1.07-.496*facet*facet;
            rough=.527;
         }
         if(t==K_tile)gain*=.88+.12*cos(uv.x*119.);
      }else if(t==K_bark){
         gain=.091+value*3.1;tint*=1.+.62*(tex-value);
      }else if(t==K_cloth||t==K_brocade||t==K_silk||t==K_leather){
         gain=.65+.755*value;rough=t==K_leather?.462:t==K_silk?.52:.91;
         if(t==K_brocade){
            float fleck=rain(U*vec2(86.,139.));
            float nap=.414*sin(U.y*154.+U.x*63.)+.586*sin(U.y*114.-U.x*175.);
            gain*=(.942+.135*fleck+.085*nap);
            bump=.721;
         }
         glint=t==K_leather?.046:.016;
      }else if(t==K_bank||t==K_brick||t==K_paving){
         gain=(t==K_bank?.144+2.86*value:.14+value*1.84);
         gain*=.69+.31*smoothstep(.065,.541,y);
         if(t==K_paving){
           float weather=fractal(stone*.43);
           gain*=.72+.34*weather;
           rough=mix(.62,.258,smoothstep(.37,.76,weather));glint=.038;
           tint*=vec3(.967,.997,1.046);
         }
      }else if(t==K_moss)gain=.11+2.66*value;
      else if(t==K_rock||t==K_lichen)gain=.12+value*2.81;
      else gain=.37+1.15*value;
      if(bump>.0&&dist<83.&&isMirror<.5){
        vec3 texn=texture(bumps,vec3(uv,layer)).rgb*2.-1.;
        n=glossNormal(g,P,uv,texn,bump*(1.-smoothstep(41.,83.,dist)));
      }
   }else if(t==K_leaf||t==K_flower){
      trans=t==K_flower?.38:.7;
      gain=.76+.273*U.y+.061*U.x;
      glint=.021;
   }else if(t==K_bronze){
      rough=.287;glint=.275;
   }else if(t==K_glass){
      rough=.167;glint=.16;
   }else if(t==K_pottery||t==K_porcelain){
      rough=.233;glint=.083;
      if(t==K_porcelain){
        float a=U.x*75.39822;
        float s=sin(a+U.y*9.)+cos(a*1.7-U.y*36.);
        vec2 st=vec2(fract(U.x*12.)-.5,U.y);
        float flower=sin(atan(st.x,st.y-.245)*5.)*.023+.052-length(vec2(st.x*.36,st.y-.245));
        float ink=max(1.-smoothstep(.006,.009,abs(fract(U.y*4.6)-.1)),smoothstep(-.002,.004,flower));
        if(U.y<.19)ink=max(ink,smoothstep(1.16,1.35,s));
        tint=mix(tint,vec3(.043,.183,.399),ink);
      }
   }else if(t==K_lit||t==K_fire||t==K_pearl){
      light=(t==K_lit?1.79:t==K_fire?9.:.432);
      if(t==K_lit){
         gain=.635+.226*smoothstep(.0,.22,fract(U.y*26.));
         gain*=.958-.109*pow(abs(cos(U.x*37.7)),8.);
         light*=.5+.731*abs(dot(g,view));
      }
   }else if(t==K_lock){
     rough=.638;glint=.022;
     float strand=rain(vec2(U.x*492.,U.y*3.1));
     gain=(.797+.332*strand)*(.764+.252*smoothstep(.151,.816,U.y));
     trans=.091;
   }else if(t==K_hair){rough=.534;glint=.023;}
   else if(t==K_skin){trans=.13;rough=.617;glint=.016;}
   else if(t==K_joinery){
     vec3 rgb=texture2D(lattice,U).rgb;
     
     tint*=rgb;
     light=.41*smoothstep(.47,.91,rgb.r);
   }else if(t==K_sign){
     vec4 s=texture2D(lettering,U);
     tint*=s.rgb;
   }else if(t==K_screen){trans=.43;light=.216;}
   vec3 color=pow(max(vec3(.008),tint*max(.042,gain)),vec3(2.16));
   float skyLight=clamp(.53+.47*n.y,.0,1.);
   float sunlit=sunlight(P,g);
   float NdotL=dot(n,sun);
   float wrap=max(0.,NdotL*.968+.032);
   vec3 halfV=normalize(sun+view);
   float nh=max(0.,dot(n,halfV));
   float nv=max(0.,dot(view,n));
   float rough4=pow(rough,4.);
   float d=nh*nh*(rough4-1.)+1.;
   float spec=min(3.,glint*rough4/(3.14159*d*d+.00002));
   float rF=pow(max(.0,1.-nv),4.);
   vec3 bounce=mix(vec3(.279,.227,.168),vec3(.47,.543,.656),skyLight);
   bounce*=.71+.29*smoothstep(0.,4.,y);
   vec3 direct=vec3(2.311,2.053,1.636);
   vec3 col=color*(bounce+light);
   // Light spills from the three hanging lamps, through the open shutters.
   if(P.x>4.6&&P.x<11.53&&abs(P.z-13.)<5.05&&P.y<4.37){
     float entrance=smoothstep(4.6,8.04,P.x)*smoothstep(.01,.71,P.y)*(1.-smoothstep(4.11,4.37,P.y))*(1.-smoothstep(4.55,5.05,abs(P.z-13.)));
     vec3 lamp=vec3(8.887,3.53,13.028+clamp(floor((P.z-13.028)/2.52+.5),-1.,1.)*2.52);
     vec3 L=lamp-P;
     float e=dot(L,L);
     col+=color*vec3(1.,.467,.143)*entrance*((.31+max(.0,dot(n,normalize(L))))*6.68/(.36+e));
   }
   col+=(color*wrap+color*trans*(.227+.784*abs(NdotL))+.67*spec*wrap)*direct*sunlit;
   col+=color*(1.-smoothstep(.08,.61,nv))*trans*.166;
   vec3 envcol=mix(vec3(.073,.072,.056),vec3(.77,.912,1.056),smoothstep(-.2,.74,reflect(-view,n).y));
   col+=envcol*(glint+.324*rF)*pow(1.-rough,1.61)*(.532+.475*sunlit);
   if((t==K_slab||t==K_wet||t==K_paving)&&up>.96&&rough<.53&&view.y>.0&&dist<34.&&isMirror<.5){
      vec3 glancing=reflect(-view,normalize(mix(g,n,.55)));
      vec4 a=puddleVP*vec4(P+glancing*mix(6.91,2.547,view.y),1.);
      vec2 u=a.xy/max(.003,a.w)*.5+.5;
      vec3 reflected=texture2D(puddleMap,u).rgb;
      float edge=1.-smoothstep(.443,.5,max(abs(u.x-.5),abs(u.y-.5)));
      float wet=1.-smoothstep(.132,.49,rough);
      float weight=(t==K_wet?.528:.296)*wet*edge*smoothstep(.0,.065,view.y);
      col=mix(col,reflected*vec3(.91,.964,1.),weight*(1.-smoothstep(22.,34.,dist)));
   }
   if(t==K_leaf){
     float sunlightBehind=pow(max(0.,dot(-view,sun)),2.6);
     col+=color*vec3(.38,.36,.138)*(sunlightBehind+.09)*(.214+sunlit);
   }
   if(t==K_bronze)col+=color*(.14+.556*rF);
   if(t==K_cloth||t==K_brocade||t==K_hair||t==K_silk)col+=vec3(.078,.076,.081)*rF*(.48+sunlit);
   if(t==K_lock)col+=vec3(.201,.134,.069)*rF*(.6+sunlit);
   col=clamp(col,vec3(0.),vec3(10.));
   gl_FragColor=vec4(fog(col,P,view),1.);
 }
`
export function surfaces(uniforms){
 return new T.ShaderMaterial({uniforms,side:T.DoubleSide,vertexShader:ids+vertex,fragmentShader:ids+fragment})
}


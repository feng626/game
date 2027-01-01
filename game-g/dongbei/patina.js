// The outside face of each door has its own door-local UV frame. Keep this
// frame on the surviving boards even after swapping in a cut surface.
export function paintGate(mat,tex){
  mat.userData.surface='wood'
  mat.customProgramCacheKey=()=>'peeling-pine'
  mat.onBeforeCompile=s=>{
    s.uniforms.dryPaint={value:tex.height}
    s.uniforms.peel={value:tex.bark}
    if(mat.vertexColors){
      s.vertexShader='attribute float wound;varying float cutEdge;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncutEdge=wound;')
      s.fragmentShader='varying float cutEdge;\n'+s.fragmentShader
    }
    s.fragmentShader='uniform sampler2D dryPaint,peel;\n'+s.fragmentShader
    .replace('#include <map_fragment>',`
      vec2 leaf=vMapUv;
      float plank=floor(leaf.x*12.);
      float age=fract(51.531*sin(plank+13.14));
      float gap=fract(leaf.x*12.);
      float side=min(gap,1.-gap);
      float footprint=min(.14,fwidth(gap)*.66);
      float joint=1.-smoothstep(.006,.025+footprint,side);
      joint=max(joint,1.-smoothstep(.0008,.005,abs(leaf.x)));
      float edge=1.-smoothstep(.0,.074+footprint,side);
      vec2 tree=leaf.yx*vec2(1.19,1.54)+vec2(.31*age,.71);
      float wood=texture2D(map,tree).r;
      float rough=texture2D(peel,tree.yx*vec2(.83,1.28)).g;
      float fleck=texture2D(dryPaint,leaf*vec2(4.29,2.32)).r;
      float spot=texture2D(dryPaint,leaf*vec2(1.74,.81)).r;
      float darken=clamp(.076+6.3*wood,.36,1.38);
      float foot=1.-smoothstep(-.483,-.21,leaf.y+.08*spot);
      float worn=smoothstep(.643,.762,.59*spot+.41*fleck+rough*.617+.099*foot+.116*edge+.067*age);
      vec3 old=vec3(.28,.146,.064)*(.739+.68*fleck);
      vec3 gloss=vec3(.039,.194,.172)*(.671+age*.325+rough*.594+.247*spot);
      vec3 board=mix(gloss,old,worn)*darken;
      board*=.69+.526*spot-.32*foot;
      board+=vec3(.166,.19,.161)*edge*(1.-smoothstep(.29,.42,gap));
      board*=1.-.913*joint;
      // Wrought iron straps, their contact shadows, and flush rivets.
      vec2 hinge=vec2(abs(leaf.x),abs(leaf.y));
      float rail=abs(hinge.y-.327);
      float top=rail-.018*min(1.,max(0.,(hinge.x-.202)*13.1));
      float iron=1.-smoothstep(-.001,.001,top);
      iron*=smoothstep(.201,.208,hinge.x);
      float rivet=length(vec2(fract(hinge.x*12.)-.5,12.*(hinge.y-.327)));
      float seam=smoothstep(.003,.0+0.013,abs(top));
      float rust=smoothstep(.476,.921,spot*.66+fleck*.34+rough*1.88);
      vec3 steel=mix(vec3(.087,.105,.119),vec3(.157,.073,.033),rust)*(.442+1.21*fleck);
      steel*=.72+.587*step(.327,hinge.y)*(1.-seam);
      steel+=vec3(.102,.109,.112)*(1.-seam);
      steel=mix(vec3(.216,.223,.209)*(1.-6.*rivet+sign(hinge.y-.327)*.372),steel,smoothstep(.055,.085,rivet));
      board*=1.-.634*smoothstep(.225,.346,hinge.x)*(1.-smoothstep(.019,.031,rail));
      diffuseColor.rgb=mix(board,steel,iron);
      #ifdef USE_COLOR
        float raw=smoothstep(.635,.912,cutEdge+(fleck-.47)*.39+rough*.43);
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.738,.417,.176)*(.61+.56*darken),raw);
      #endif
    `)
    .replace('#include <normal_fragment_maps>',`
      vec3 fiber=texture2D(normalMap,tree).xyz*2.-1.;
      vec3 microNormal=vec3(fiber.yx*.51,fiber.z);
      microNormal.xy+=vec2(edge*sign(.5-gap)*.683,0.);
      microNormal=mix(microNormal,vec3(fiber.xy*.153,1.),iron);
      normal=normalize(tbn*microNormal);
    `)
    .replace('#include <roughnessmap_fragment>',`
      #include <roughnessmap_fragment>
      roughnessFactor=mix(.641+.158*fleck+.147*worn,.388+.528*rust,iron);
    `)
    .replace('#include <metalnessmap_fragment>',`
      #include <metalnessmap_fragment>
      metalnessFactor=iron*(.647-.384*rust);
    `)
  }
  return mat
}

export function paintedSign(mat,tex,width,height,framed){
  mat.onBeforeCompile=s=>{
    s.uniforms.boardAge={value:tex.height};s.uniforms.boardKnots={value:tex.wood}
    s.uniforms.boardSize={value:[width,height]};s.uniforms.braced={value:framed?1:0}
    s.fragmentShader='uniform sampler2D boardAge,boardKnots;uniform vec2 boardSize;uniform float braced;\n'+s.fragmentShader
      .replace('#include <map_fragment>',`
        #include <map_fragment>
        vec2 signUV=vMapUv*boardSize;
        vec2 edgeDist=min(vMapUv,1.-vMapUv)*boardSize;
        float margin=min(edgeDist.x,edgeDist.y);
        float knotted=texture2D(boardKnots,signUV*.738).r;
        float seams=texture2D(boardAge,signUV*vec2(.407,5.61)).r;
        float damage=texture2D(boardAge,signUV*vec2(2.141,2.819)).r;
        float wash=texture2D(boardAge,signUV*vec2(1.721,.226)).r;
        float lost=1.-smoothstep(.002,.027,margin+.024*(damage-.583)-.021*(seams-.42));
        vec3 age=vec3(.32,.168,.069)*clamp(knotted*6.82,.216,1.);
        vec3 base=diffuseColor.rgb;
        float stain=smoothstep(.61,.86,damage*.72+wash*.38);
        base*=clamp(.534+.244*seams+.219*damage+.277*wash+knotted*.449,.432,1.22);
        base=mix(base,vec3(.732,.582,.338),stain*.105);
        base=mix(base,age,lost*.937);
        float ice=smoothstep(.964,1.053,vMapUv.y+.057*damage+.086*(seams-.5));
        base=mix(base,vec3(.666,.767,.833),ice*.513);
        if(braced>.5){
          // Counterbored fasteners with small rust streaks beneath them.
          vec2 inset=min(vec2(.076,.061),boardSize*vec2(.119,.128));
          vec2 rivet=edgeDist-inset;
          float radius=length(rivet);
          float hole=1.-smoothstep(.009,.014,radius);
          float stain=exp(-abs(rivet.x)*97.)*smoothstep(.0,.024,rivet.y)*(1.-smoothstep(.021,.159,rivet.y));
          base=mix(base,age*vec3(.533,.316,.256),stain*.722);
          base*=1.-.784*exp(-radius*67.);
          float dome=(1.-smoothstep(.004,.01,radius))*(.743+rivet.y*54.);
          base=mix(base,vec3(.081,.075,.058)+dome*vec3(.334,.303,.254),hole);
        }
        diffuseColor.rgb=base;
      `)
  }
}

export function silkPaper(mat,tex){
  mat.onBeforeCompile=s=>{
    s.uniforms.paperVeins={value:tex.height}
    s.vertexShader='varying vec2 silk;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nsilk=uv;')
    s.fragmentShader='uniform sampler2D paperVeins;varying vec2 silk;\n'+s.fragmentShader.replace('#include <opaque_fragment>',`
      float edge=clamp(dot(normal,normalize(vViewPosition)),0.,1.);
      float fiber=texture2D(paperVeins,silk*vec2(6.324,1.367)).r;
      float paper=texture2D(paperVeins,silk*vec2(1.726,2.027)).r;
      float knuckle=abs(fract(silk.x*10.)-.5);
      float cut=smoothstep(.374,.499,knuckle);
      float x=silk.y+.0012*sin(silk.x*124.)+.003*(fiber-.5);
      float rib=1.-smoothstep(.257,.457,abs(fract(x*27.)-.5));
      float fold=.742+.216*rib+.091*cos(x*169.646)+.071*paper;
      float body=pow(max(.001,sin(silk.y*3.14159)),1.76);
      float grit=(.681+.479*fiber+.113*paper);
      float shade=body*(.147+.853*pow(edge,1.447));
      float flame=totalEmissiveRadiance.r;
      float soft=smoothstep(.185,.872,shade);
      vec3 gold=vec3(.667,.259,.029);
      float tape=smoothstep(.233,.247,abs(x-.5))*(1.-smoothstep(.258,.265,abs(x-.5)));
      float bead=1.-smoothstep(.05,.24,length(vec2(fract(silk.x*59.)-.5,abs(x-.5)*47.-11.85)));
      vec3 cotton=mix(vec3(.187,.003,.001),vec3(.739,.032,.006),shade);
      vec3 base=outgoingLight*.248+.69*cotton;
      vec3 core=vec3(2.643,.148+.412*soft,.009+.061*soft)*flame*shade;
      outgoingLight=(base+core)*grit*fold*(1.-.482*cut);
      outgoingLight=mix(outgoingLight,gold*(.513+.681*shade+.423*bead)*grit,tape*.682);
      #include <opaque_fragment>`)
  }
}


#include <metal_stdlib>
using namespace metal;
// GPU.hpp is prepended by the shader loader
struct Vertex {
    packed_float3 p, n;
    float2 uv;
    uint color, params;
};
struct Out {
    // Shared by the depth and colour variants, including bent meshes.
    float4 p [[position, invariant]];
    float3 wp;
    float3 normal;
    float2 uv;
    float4 color;
    float4 local;
    uint params [[flat]];
    float cut [[flat]];
    float4 mark [[flat]];
};
struct Pixel {
    half4 hdr [[color(0)]];
    half4 aux [[color(1)]];
};
struct Screen {
    float4 p [[position]];
    float2 uv;
};
constexpr sampler tri(filter::linear, mip_filter::linear, address::repeat, max_anisotropy(4));
constexpr sampler lin(filter::linear, address::clamp_to_edge);
constexpr sampler prints(filter::linear,mip_filter::linear,address::clamp_to_edge,max_anisotropy(4));
constexpr sampler pointS(filter::nearest, address::clamp_to_edge);
constexpr sampler shadowS(coord::normalized,filter::linear, address::clamp_to_edge, compare_func::less_equal);
// SodaArt's pressed glass. This finish is separate from windows, display
// panels, valves, broken panes and the lacquer on a playable vehicle.
inline bool sodaGlass(uint params){return (params&0xffffffu)==0x0a3510u;}
// FinishArt.hpp keeps the original field through cuts, with a one-unit
// gutter in U between adjacent prints. Owner IDs stay in the edge byte.
inline float3 printField(float2 uv){
    float number=floor(uv.x*.5f+.0001f);
    return float3(saturate(uv-float2(number*2.f,0.f)),number);
}
inline bool speakerCloth(uint params){return (params&0xffffffu)==0x00ab1fu;}
inline bool linedPane(uint params){return (params&0xffffffu)==0x126d16u;}
inline bool sashPane(uint params){return params==0xff892b10u;}
inline float revealWeight(float2 q,float span){
    float2 d=.5f-abs(q-.5f);
    return smoothstep(-.006f,.059f+min(.044f,span*.31f),min(d.x,d.y));
}

// Analytic surface gradients, whitecap coverage and height. Evaluate in
// river space, so a wave produced by a landing stays behind when turning.
inline float4 boatWater(float2 at,constant Frame& f){
    float4 wake=0.f;
    float2 heading=f.waterHull.zw;
    float energy=dot(heading,heading);
    if(energy>.0001f){
        float range=clamp(f.anchor.w,4.f,96.f);
        float2 delta=(at-f.waterHull.xy)/range;
        if(dot(delta,delta)<4.62f){
            float force=sqrt(energy);
            float2 a=heading/force;
            float2 b=float2(a.y,-a.x);
            float side=dot(delta,b);
            float aft=.433f-dot(delta,a);
            float lobe=.092f+.213f*aft+.09f*smoothstep(0.f,.353f,aft);
            float front=abs(side)-lobe;
            float radius=.044f+.066f*saturate(aft);
            float offset=front/radius;
            float gate=smoothstep(-.077f,.146f,aft)*(1.f-smoothstep(.54f,2.358f,aft));
            float hold=gate*force;
            float lip=max(0.f,1.f-abs(offset));
            float second=max(0.f,1.f-abs(offset+1.238f)*1.262f);
            float2 grad=(b*sign(side)+a*.23f);
            wake.xy+=grad*hold*(lip*offset*.864f+second*(offset+1.238f)*.337f);
            // Small breaking ridges roll aft down the two bow waves.
            // Their phase travels along the boat, the finer foam below
            // drifts in world space. Neither affects the hull height.
            float phase=39.f*aft-6.9f*f.rightTime.w+side*1.97f;
            float ripple=fast::sin(phase+2.33f*offset)+.53f*fast::sin(.479f*phase-offset*3.49f);
            float track=offset-.169f*ripple;
            float froth=max(0.f,1.f-abs(track));
            float trough=max(0.f,1.f-abs(track+1.247f)*1.574f);
            float rear=max(0.f,aft-.817f);
            float axis=side+.023f*ripple;
            float tail=1.f-smoothstep(.01f,.107f+.165f*rear,abs(axis));
            tail*=smoothstep(.77f,1.09f,aft)*(.426f+.144f*ripple);
            wake.z+=hold*(froth*(.857f+.222f*ripple)+.423f*trough+tail);
            wake.w+=hold*range*(.0134f*lip+.0052f*second);
        }
    }
    if(f.waterRing.w>0.f){
        float2 q=at-f.waterRing.xy;
        float r=f.waterRing.z;
        float width=clamp(.121f*r,.57f,7.64f);
        if(dot(q,q)<(r+width)*(r+width)){
            float d=max(.001f,length(q));
            float delta=(d-r)/width;
            float k=f.waterRing.w*max(0.f,1.f-abs(delta));
            float inner=f.waterRing.w*max(0.f,1.f-abs(delta+1.652f));
            wake.xy+=(q/d)*(k*delta+inner*(delta+1.652f)*.418f);
            wake.z+=k+inner*.437f;
            wake.w+=width*(.249f*k+.099f*inner);
        }
    }
    return wake;
}

// Local canvas coordinates are shared by seams, piping and the scalloped
// hem. The impact travels outwards, then the free end rings down.
inline float springSheet(float2 xy,float slide,float4 impact){
    float2 uv=xy/float2(.824f,1.109f);
    float hem=max(0.f,1.f-uv.y*uv.y);
    float fold=.048f*(1.f-slide)*sin(15.708f*(uv.y+1.f))*sqrt(hem);
    if(impact.x<.0f||impact.x>1.628f)return fold;
    float radius=length((uv-impact.yz)*float2(.824f,1.109f));
    float t=max(0.f,impact.x-.098f*radius);
    float support=(1.f-smoothstep(.877f,1.08f,abs(uv.x)))*(1.f-smoothstep(.911f,1.079f,abs(uv.y)));
    float pulse=sin(26.92794f*t)*exp(-6.227f*max(.0f,t-.116667f));
    float bow=.246f+.754f*exp(-radius*radius*2.346f);
    float flutter=sin(31.f*t+5.57f*uv.x)*smoothstep(.071f,.31f,t)*exp(-4.31f*t);
    return fold-impact.w*support*(pulse*bow+.15f*flutter);
}

float3 vertexPosition(device const Vertex &v,constant Instance& i,constant Frame& f) {
    float3 p=(i.matrix*float4(float3(v.p),1)).xyz;
    // A folded projection screen stores row depth, top and -1 / row
    // height. Use the rest height so the two edges of a tear still meet.
    if(i.mark.z< -4.f&&i.mark.w==0.f){
        float row=(i.mark.y-float3(v.p).z)*(-i.mark.z);
        float pleat=1.f-abs(fract(.5f*row)*2.f-1.f);
        p.y-=i.mark.x*pleat;
    }
    if((v.params&255u)==36u)p.z+=springSheet(float3(v.p).xy,i.matrix[1].y,i.mark);
    if((v.params&255u)==17u||(v.params&255u)==30u){
        float mag=saturate((p.z+0.145*p.y-.3)*.34);
        p.xz+=mag*float2(.018,.008)*fast::sin(f.rightTime.w*1.43+p.y*2.1+p.x*.84+p.z*1.44);
    }
    if((v.params&255u)==26u){
        float t=f.rightTime.w;
        p.z+=.031*sin(p.y*.47+t*1.55+p.x*.55)+.044*sin(p.y*.941+p.x*.13-t*.91);
        p.z+=boatWater(p.xy,f).w;
    }
    return p;
}
vertex float4 shadowVertex(uint id [[vertex_id]],uint j [[instance_id]],device const Vertex* v[[buffer(0)]],
 constant Instance* models[[buffer(1)]], constant Frame& f[[buffer(2)]],constant float4x4& map[[buffer(3)]]) {
    return map*float4(vertexPosition(v[id],models[j],f),1);
}
vertex Out modelVertex(uint id [[vertex_id]],uint j [[instance_id]],device const Vertex* vertices[[buffer(0)]],
 constant Instance* models[[buffer(1)]], constant Frame& f[[buffer(2)]]) {
    Vertex v=vertices[id]; Instance m=models[j];
    Out o;
    o.wp=vertexPosition(vertices[id],models[j],f);
    o.p=f.camera*float4(o.wp,1);
    // Inverse transpose without the division. Some articulated pieces use a reflection.
    float3 u=m.matrix[0].xyz, w=m.matrix[1].xyz, h=m.matrix[2].xyz;
    if(m.mark.z< -4.f&&m.mark.w==0.f){
        float row=(m.mark.y-float3(v.p).z)*(-m.mark.z);
        h.y+=m.mark.x*m.mark.z*(fract(.5f*row)>.5f?1.f:-1.f);
    }
    float3 c=cross(w,h);
    float3 n=c*v.n.x+cross(h,u)*v.n.y+cross(u,w)*v.n.z;
    o.normal=n*rsqrt(max(1.e-26f,dot(n,n)))*(dot(u,c)<0?-1.f:1.f);
    o.color=m.tint*float4((v.color>>16)&255,(v.color>>8)&255,v.color&255,(v.color>>24)&255)/255.f;
    o.cut=max(0.f,m.tint.w-1.f);o.mark=m.mark;
    o.color.a*=1.f/max(1.f,m.tint.w);
    o.params=v.params;o.uv=v.uv;
    // Towers.cpp reserves this enamel for the four customs clock faces.
    // Tag only intact faces, independently of the instance paint.
    if(v.params==0x009e16u&&(v.color&0xffffffu)==0xf4dab0u)
        o.params=0xed009e16u;
    if((v.params&255u)==36u){
        float2 q=float3(v.p).xy,d=float2(.004f,.0f);
        float slopeX=springSheet(q+d,w.y,m.mark)-springSheet(q-d,w.y,m.mark);
        float slopeY=springSheet(q+d.yx,w.y,m.mark)-springSheet(q-d.yx,w.y,m.mark);
        o.normal.xy-=o.normal.z*float2(slopeX,slopeY/max(.07f,w.y))/.008f;
        o.normal=normalize(o.normal);
        o.params=(v.params&0xffffff00u)|20u;
        o.mark=float4(0.f);
    }
    o.local=float4(float3(v.p),float(v.params>>24)/255.f);
    if(v.params==0xff3d5110u){
        float3 d=f.eyeTan.xyz-o.wp;
        float3 localEye=float3(dot(d,u),dot(d,w),dot(d,h))/
                        max(float3(dot(u,u),dot(w,w),dot(h,h)),.000001f);
        o.local=float4(localEye.xy,localEye.z*v.uv.x,v.uv.y);
        o.uv=float3(v.n).xy;
    }else if(sodaGlass(v.params)){
        // The three returnables pivot around the foot, not the centre.
        // Carry one WORLD height for all the vertices of a tilted bottle.
        // The two solid marbles have no meniscus. Glass has no wear mask.
        uint dye=v.color&0xffffffu;
        bool bottle=dye==0x72d5b9u||dye==0xffae56u||dye==0xd68888u;
        bool marble=dye==0x64cfccu||dye==0xffc041u;
        o.local.w=bottle?m.matrix[3].z+.351f*h.z:(marble?-1.f:0.f);
    }
    return o;
}
vertex Screen fullscreen(uint id [[vertex_id]]) {
    float2 t=float2((id<<1)&2,id&2);
    return {float4(t*float2(2,-2)+float2(-1,1),1,1),t};
}
float3 ray(float2 uv,constant Frame& f){
    float2 v=(uv-.5)*float2(2,-2)*f.eyeTan.w;
    return f.directionAspect.xyz+f.rightTime.xyz*v.x*f.directionAspect.w+f.upSun.xyz*v.y;
}
float3 aces(float3 c){return saturate((c*(2.51*c+.03))/(c*(2.43*c+.59)+.14));}
float3 invTone(float3 c) {
    float3 b=.03-.59*c;
    float3 a=2.51-2.43*c;
    return (sqrt(max(float3(.0),b*b+.56*a*c))-b)/max(2*a,.02);
}
// The same moon direction is used by the sky and by the ripples on the river.
float3 moonRay(){return normalize(float3(-.371f,1.f,.312f));}
float seededCell(float2 cell){
    float3 k=fract(float3(cell.xyx)*float3(.1031f,.1099f,.3023f));
    k+=dot(k,k.zyx+33.331f);
    return fract((k.x+k.y)*k.z);
}
float3 festivalSky(float3 d,float3 horizon,float h,float a,float time){
    float rise=smoothstep(-.102f,.69f,h);
    // Moonlight and the skyline are authored in linear radiance. Keep the
    // deep blues here in the same range as the painted water at night.
    float3 sky=mix(float3(.048f,.062f,.132f),float3(.008f,.017f,.052f),rise);
    float3 hill=float3(.014f,.028f,.057f);
    float starsMask=smoothstep(.065f,.26f,h);
    float silhouette=1.f-smoothstep(.14f,.28f,h);
    float gray=dot(horizon,float3(.288f,.577f,.135f));
    float layer=saturate(.246f+.83f*gray+.07f*horizon.b);
    sky=mix(sky,hill,1.f-smoothstep(-.29f,-.045f,h));
    sky=mix(sky,sky*layer,silhouette);
    // Compute the blue falloff separately. Keep a cool horizon glow behind
    // the hills even when the daytime panorama is in silhouette.
    float atmosphere=mix(.129f,.043f,rise);
    float edgeBlue=smoothstep(-.28f,-.071f,h)*(.654f+.346f*layer);
    sky.b=.041f+(atmosphere-.041f)*edgeBlue;
    sky+=float3(.057f,.017f,.009f)*exp(-17.8f*abs(h))*(.44f+.56f*abs(sin(a*6.71f)));
    float2 point=float2(a*97.9f,h*102.71f),cell=floor(point);
    float chance=seededCell(cell);
    float2 center=float2(seededCell(cell+17.89f),seededCell(cell+4.17f))*.66f+.17f;
    float delta=length(fract(point)-center);
    float stars=(1.f-smoothstep(.003f,.129f,delta))*smoothstep(.969f,.996f,chance);
    sky+=starsMask*stars*(.718f+.197f*cos(time*1.388f+chance*1207.f))*float3(.916f,.917f,1.f);
    float subtle=length(d-moonRay());
    float disc=1.f-smoothstep(.0431f,.046f,subtle);
    sky+=float3(.166f,.179f,.243f)*exp(-10.9f*subtle);
    sky+=float3(.354f,.306f,.237f)*exp(-32.f*subtle);
    sky=mix(sky,float3(2.53f,1.393f,.756f),disc);
    return sky;
}
fragment Pixel sky(Screen in [[stage_in]],constant Frame& f[[buffer(0)]],texture2d<float> valley[[texture(0)]]) {
    float3 d=normalize(ray(in.uv,f));
    float a=atan2(d.x,d.y);
    float h=asin(d.z);
    float2 t=float2(.5+sin(a+.044)*.474,.512-h*1.377);
    t.y=min(.614f,t.y);
    t.y=mix(t.y,min(t.y,.554f),smoothstep(.1,.74,abs(d.y)));
    float3 base=valley.sample(lin,t).rgb;
    // Beyond the photo's horizon the camera sees atmospheric perspective, never a stretched last row.
    float fromBay=smoothstep(108.f,422.f,f.anchor.y);
    float below=1.-smoothstep(-.064f,-.008f,h);
    base=mix(base,mix(float3(.656,.788,.851),float3(.733,.684,.662),f.effects.w),below);
    float3 c=mix(float3(.74,.83,.91),float3(.19,.53,.87),smoothstep(.055,.96,h));
    c=mix(c,base,smoothstep(0.f,.12f,min(t.x,1-t.x))*smoothstep(-.25f,.08f,t.y));
    float2 other=float2(.5+.37*sin(a*1.26),.429-h*1.042);
    float3 clouds=valley.sample(lin,clamp(other,float2(.086,.012),float2(.913,.53))).rgb;
    float sides=1-smoothstep(.0,.061,min(t.x,1-t.x));
    c=mix(c,clouds,sides*smoothstep(.036,.183,h)*(1-smoothstep(.42,.68,h))*.83);
    c=mix(c,float3(.64,.788,.889),.42*(1.-smoothstep(-.191,.091,h)));
    c=mix(c,float3(.54,.72,.78),smoothstep(.111,.35,-h));
    float day=f.effects.w;
    float q=smoothstep(-.19,.73,h);
    float3 sunset=mix(float3(1.0,.73,.489),float3(.41,.591,.82),q);
    float gold=pow(saturate(dot(d,normalize(float3(.16,1,.234)))),19.f);
    c=mix(c,c*float3(.994,.989,1.032)+float3(.113,.052,.017),day*.46);
    c=mix(c,sunset,day*(.56-.18*q));
    c+=day*gold*float3(.314,.242,.154);
    float3 sea=mix(float3(.534,.725,.789),float3(.649,.714,.729),day);
    c=mix(c,sea,fromBay*(1.-smoothstep(-.129f,-.027f,h)));
    c=mix(c,float3(.854,.749,.651),day*exp(-42.f*abs(h))*.63);
    c=mix(c,c*float3(.75,.66,.68),f.world.z*.57);
    float solar=pow(saturate(dot(d,f.sunlight.xyz)),15.f);
    c+=float3(1,.84,.57)*.32*solar;
    float3 baySky=c;
    if(day>0.f&&f.sunlight.w<1.f){
        // Roll off the two bay glows before inverse tonemapping. Keep the
        // painted panorama in c for the night silhouette and moon.
        float strength=day*(3.f-day*(3.f-day))*(1.f-f.world.z);
        float halo=gold+(1.f-gold)*solar;
        float3 excess=max(c-float3(.82f,.76f,.76f),0.f);
        float3 knee=min(excess,.16f);
        // A quadratic knee meets the linear tail at .16 (3.125 = .5/.16).
        baySky-=(strength*halo)*float3(.76f,.76f,.84f)*(excess-knee*(1.f-3.125f*knee));
        // Cool upper sky behind the late sunlight. Leave the thin warm
        // shelf and the moving silver rim at the horizon intact.
        float clear=fromBay*(1.f-halo)*smoothstep(.048f,.421f,h);
        baySky*=1.f+clear*float3(-.25f,-.078f,.047f);
    }
    float3 radiance=invTone(min(baySky*baySky*.95f,.994f));
    if(f.sunlight.w>.001f){
        float w=saturate(f.sunlight.w);
        float3 blueHour=festivalSky(d,c,h,a,f.rightTime.w);
        radiance=mix(radiance,blueHour,w*(2.f-w));
        radiance+=w*(1.f-w)*float3(.83f,.276f,.067f)*exp(-8.61f*abs(h));
        // Keep the source of the late sunlight visible through the turn
        // to dusk. Carry no extra tint into the workshop, noon or moonlight.
        radiance+=day*gold*(w*(1.f-w))*float3(.83f,.249f,.042f);
        // Between the golden sky and lantern night, leave a narrow copper
        // band at the waterline and a cooler violet shelf just above it.
        float band=smoothstep(-.092f,.017f,h)*(1.f-smoothstep(.08f,.293f,h));
        float dusk=4.f*w*(1.f-w)*band*(.46f+.54f*fromBay);
        radiance+=dusk*mix(float3(.193f,.061f,.021f),float3(.057f,.046f,.127f),
                           smoothstep(.014f,.18f,h));
    }
    if(f.atmosphere.x>.5f){
        float water=f.atmosphere.z;
        float3 dome=mix(float3(.052f,.204f,.238f),float3(.344f,.931f,.882f),smoothstep(-.21f,.96f,d.z));
        radiance=mix(radiance*(1.f-.21f*f.atmosphere.y),dome,water);
    }
    Pixel o;o.hdr=half4(half3(radiance),half(1.f/699.f));o.aux=half4(0,0,0,699);return o;
}
float noise(float2 p){
    float3 p3=fract(p.xyx*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
float3 shadowUv(float4x4 mat,float3 p){
    float3 t=(mat*float4(p,1)).xyz;
    return t*float3(.5,-.5,1)+float3(.5,.5,0);
}
inline float lightAccess(depth2d<float> tex, float3 q, float bias, float radius, float2 tilt) {
    float2 d=radius/float2(tex.get_width(),tex.get_height());
    float acc=0;
    float depth=q.z-bias;
    const float2 u=float2(.27,.84),v=float2(.84,-.27);
    float du=dot(tilt,u),dv=dot(tilt,v);
    acc+=tex.sample_compare(shadowS,q.xy+d*u,depth+du);
    acc+=tex.sample_compare(shadowS,q.xy+d*v,depth+dv);
    acc+=tex.sample_compare(shadowS,q.xy-d*u,depth-du);
    acc+=tex.sample_compare(shadowS,q.xy-d*v,depth-dv);
    acc+=tex.sample_compare(shadowS,q.xy,depth)*1.45;
    return acc/5.45;
}
inline float lightAccess(depth2d<float> tex, float3 q, float bias, float radius) {
    return lightAccess(tex,q,bias,radius,float2(0.f));
}
// Variable penumbra in shadow space. The floor touching a wheel keeps
// the fine five-tap edge. A shutter or high rafter casts a wider penumbra.
// The kernel follows the light, so it cannot crawl when the camera turns.
inline float softDay(depth2d<float> tex,float3 q,float bias,float base,
                     float2 plane,float units,float disk){
    float step=1.f/float(tex.get_width());
    float2 a=float2(1.51f,1.08f),b=float2(-a.y,a.x);
    float2 slope=plane/units;
    // Four probes cover both sides of a silhouette. Look for
    // a blocker after subtracting the depth of the tilted receiving plane.
    float4 d=float4(tex.sample(pointS,q.xy+a*step),
                    tex.sample(pointS,q.xy+b*step),
                    tex.sample(pointS,q.xy-a*step),
                    tex.sample(pointS,q.xy-b*step));
    float2 tilt=float2(dot(slope,a),dot(slope,b));
    float4 gaps=(q.z-bias)-d+float4(tilt,-tilt);
    float gap=max(max(gaps.x,gaps.y),max(gaps.z,gaps.w));
    float span=max(0.f,gap)*units*disk;
    if(span<=.86f)return lightAccess(tex,q,bias,base);
    // Limit the outer rim to the blocker footprint plus the bilinear
    // comparison footprint. Contact shadows retain the small kernel.
    float amount=smoothstep(.86f,3.36f,span);
    float radius=mix(base,3.22f,amount);
    float inner=mix(base,1.54f,amount);
    float2 follow=slope*(.89f*amount);
    float core=lightAccess(tex,q,bias,inner,follow*inner);
    // A centred five-sample core plus four opposite pairs. Keep half of
    // the weight near the middle even on very distant projections.
    const float2 dirs[4]={float2(.989f,.148f),float2(.598f,.804f),
                          float2(-.148f,.989f),float2(-.804f,.598f)};
    float skirt=0.f;
    for(int i=0;i<4;i++){
        float2 offset=dirs[i]*radius;
        float dz=dot(follow,offset);
        skirt+=tex.sample_compare(shadowS,q.xy+step*offset,q.z-bias+dz);
        skirt+=tex.sample_compare(shadowS,q.xy-step*offset,q.z-bias-dz);
    }
    return mix(core,skirt*.125f,.562f*amount);
}
float boundary(float3 q){return min(min(q.x,1-q.x),min(q.y,1-q.y));}
float sunShadow(float3 p,float3 n,float nl,constant Frame& f,depth2d<float> nearTex,depth2d<float> farTex,depth2d<float> moveTex,depth2d<float> streetTex,uint kind){
    float slope=1-nl;
    float3 near=shadowUv(f.nearLight,p+n*(.00145*slope+.00048)*f.world.w);
    float a=1;
    float nearEdge=boundary(near);
    if(near.z<.0||near.z>1.)nearEdge=-1.;
    bool wide=f.optics.w>1.5f&&nl>.19f;
    float2 plane=0.f;
    if(wide){
        float3 L=f.sunlight.xyz;
        plane=float2(L.x*n.y-L.y*n.x,L.z*nl-n.z)*(f.sunDisk.z/nl);
    }
    if(nearEdge>.0){
        float bias=.00007f+.00012f*slope;
        a=wide?softDay(nearTex,near,bias,1.12f,plane,f.sunDisk.x,f.sunDisk.w):
               lightAccess(nearTex,near,bias,1.12f);
    }
    if(nearEdge<.034){
        float3 far=shadowUv(f.farLight,p+n*(.009*slope+.002)*max(1.f,f.world.w*.645));
        // On grazing receivers a far tap can see the same roof or window as an occluder.
        // Project the normal onto the light's X and flipped Y axes, scaled by length(L.xy).
        // Opposite taps follow the plane partway. Each shift stays below the original bias.
        float bias=.00019+.00033*slope;
        float2 tilt=float2(0.f);
        // Keep glazing untouched, and solid window bands once the far map reaches 505 m.
        bool solidBand=kind==12u&&f.world.x<22.f;
        if((kind>=1u&&kind<=4u)||kind==7u||kind==9u||kind==11u||solidBand){
            float3 L=f.sunlight.xyz;
            tilt=float2(L.x*n.y-L.y*n.x,L.z*nl-n.z)*(bias*saturate((.54f-nl)*2.4f));
        }
        float b=boundary(far)>.0&&far.z>0&&far.z<1?lightAccess(farTex,far,bias,1.16,tilt):1;
        a=mix(b,a,smoothstep(.0,.034,nearEdge));
    }
    // Both dynamic maps can only lower visibility. Fully covered pixels
    // need no further lookups. Keep every tap at partially lit edges.
    if(a<=0.f)return 0.f;
    float3 moving=shadowUv(f.moveLight,p+n*(.001*slope+.00045)*max(1.f,f.world.x*.84));
    if(boundary(moving)>.0&&moving.z>0&&moving.z<1){
        float bias=.00010f+.00015f*slope;
        float cast=wide?softDay(moveTex,moving,bias,1.02f,plane,f.sunDisk.y,f.sunDisk.w):
                        lightAccess(moveTex,moving,bias,1.02f);
        a=min(a,cast);
    }
    if(a>0.f&&(p.y>.0||f.world.x>1.0)){
        float3 traffic=shadowUv(f.streetLight,p+n*(.0041*slope+.00225));
        if(boundary(traffic)>.0&&traffic.z>0&&traffic.z<1)a=min(a,lightAccess(streetTex,traffic,.00020+.00032*slope,1.11));
    }
    return a;
}
float3 bump(float3 N,float3 dp1,float3 dp2,float2 d1,float2 d2,float2 grad,float strength) {
    float3 u=cross(dp2,N), v=cross(N,dp1);
    float3 T=u*d1.x+v*d2.x, B=u*d1.y+v*d2.y;
    float m=rsqrt(max(1e-14,max(dot(T,T),dot(B,B))));
    return normalize(N+(T*grad.x-B*grad.y)*m*strength);
}
float3 env(float3 r,float3 p,float rough,float outer){
    float h=smoothstep(-.25-rough,.26+rough,r.z);
    float3 ground=float3(.58,.32,.155),sky=float3(.56,.78,1.06);
    float3 s=mix(ground,sky,h);
    float strip=pow(saturate(1-abs(r.z-.12)),10.f);
    if(outer>=1.f)return s*1.52f+.32f*strip;
    float2 wall=p.xz+r.xz*max(-p.y,.05)/max(.01,r.y);
    float edge=max(abs(wall.x)-2.55,abs(wall.y-1.69)-1.34);
    float frame=1-smoothstep(-rough*1.4,.01+rough*1.4,edge);
    float pane=smoothstep(.06,.24,abs(sin(wall.x*6.1)));
    float3 room=mix(float3(.49,.27,.129),float3(.19,.16,.125),h);
    room+=float3(1.15,1.12,.99)*frame*smoothstep(.01,.41,r.y)*mix(.67,1.f,pane);
    return mix(room,s*1.52,outer)+.32*strip;
}
// Broad illumination through the green doors. The shadow atlas supplies
// the sharp direct light. An analytic aperture supplies the softer skylight
// on surfaces one bounce from the threshold and a streak in glossy finishes.
float shopDay(float2 q,float2 slope,float feather,float4 door){
    float lintel=1.f-smoothstep(2.73f-feather,2.86f+feather,q.y);
    // Project both free edges of the shutters from hingePose, left then right.
    float2 angle=mix(float2(.294f,.239f),float2(1.483f,1.575f),door.x);
    float2 opening=.985f-.508f*fast::cos(angle);
    float2 atTip=q.x+slope.x*(.051f+.508f*fast::sin(angle));
    float edge=max(abs(q.x)-.985f,max(-atTip.x-opening.x,atTip.y-opening.y));
    float gap=1.f-smoothstep(-feather,feather,edge);
    // The orange planks sit at world y=.242 m. Match the low slot in ShopSign.cpp.
    float2 board=q+.242f*slope;
    float lip=.273f-.052f*abs(board.x)+.64f*smoothstep(.087f,.331f,abs(board.x));
    float poster=mix(smoothstep(lip-feather,lip+feather,board.y),1.f,door.y);
    float inset=0.f;
    if(door.w>0.f){
        float2 screen=(q-float2(door.z,.253f))/(float2(.127f,.096f)+.237f*door.w+feather);
        inset=door.w*(1.f-smoothstep(.48f,1.13f,dot(screen,screen)));
    }
    float panes=smoothstep(1.039f-feather,1.079f+feather,q.y)*
                (1.f-smoothstep(2.482f-feather,2.611f+feather,abs(q.x)));
    return saturate(lintel*max(gap*poster,max(panes*.57f,inset)));
}
float shopDay(float3 p,float4 door){
    // Diffuse sky centred below the sun, along the street's morning azimuth.
    float depth=max(.0f,-p.y);
    float2 slope=float2(.1596f,.438f);
    return shopDay(p.xz+depth*slope,slope,.045f+.119f*depth,door);
}
// Workshop::shop, at the plane of the two fixed lights. Keep the cinema
// print and the entire arc of the hanging doors clear. Their changing
// silhouettes come from the real shadow maps, including the punched holes.
inline float sashLight(float2 window,float blur){
    float span=abs(window.x)-.985f;
    float side=smoothstep(0.f,.056f,span)*(1.f-smoothstep(1.609f,1.668f,span));
    if(window.x<0.f)side*=smoothstep(1.074f,1.117f,span);
    side*=smoothstep(1.051f,1.123f,window.y)*(1.f-smoothstep(2.71f,2.817f,window.y));
    float pitch=(2.63f-.985f)/3.f;
    float frame=pitch*abs(fract(span/pitch+.5f)-.5f);
    float gap=min(frame-.052f,.5f*pitch-frame-.0135f);
    float rail=min(abs(window.y-1.623f),abs(window.y-2.155f))-.0225f;
    float pane=smoothstep(-blur,blur,min(gap,rail));
    return 1.f-side*(1.f-pane);
}
float cutFraction(Out in,constant Frame &f){
    if(in.cut<.5)return 0.f;
    float3 to=f.anchor.xyz-f.eyeTan.xyz;
    float3 rel=in.wp-f.eyeTan.xyz;
    float length2=dot(to,to);
    float t=dot(rel,to)/max(.01f,length2);
    float r=length(rel-to*t)/max(.1f,f.anchor.w);
    if(in.cut==1.15625f){
        // Limit the studio sightline relief to the actual dividing wall.
        // A whole-building mask would cut a second hole through the floor.
        if(in.wp.x< -2.788f||in.wp.x> -2.536f||in.wp.z<.011f||in.wp.y>-.219f)return 0.f;
        float side=sign(to.x);
        float face=side<0.f?-2.6275f:-2.7425f;
        float progress=(face-f.eyeTan.x)*side;
        float arm=max(abs(to.x),.001f);
        float between=smoothstep(-.176f,-.122f,progress)*(1.f-smoothstep(arm,arm+.038f,progress));
        if(between<=.0f||t>1.055f)return 0.f;
        // Both faces are closer than a usable focal length while the
        // orbit crosses the plaster. Ease back into the projected cut.
        float inside=1.f-smoothstep(.019f,.093f,progress);
        // Project the cut along the eye ray onto a common plane so the
        // colour on the other side of the wall cannot form a second rim.
        float depth=clamp(progress/arm,.0f,1.f);
        float2 rayAtWall=rel.yz*(progress*side/((rel.x>=0.f?1.f:-1.f)*max(.009f,abs(rel.x))));
        float2 d=(rayAtWall-to.yz*depth)/max(.12f,f.anchor.w);
        float w=(.169f+.465f*depth);
        float edge=length(d*float2(.96f,1.061f));
        float aperture=1.f-smoothstep(.84f*w,1.12f*w,edge);
        return between*max(inside,max(aperture,1.f-smoothstep(.12f,.41f,t)));
    }
    // Between the near plane and a bus, the obstruction spans an angle,
    // not a fixed-width tunnel. Keep the projected cone over the silhouette
    // while leaving walls and the far end of a parked coach intact.
    float street=smoothstep(1.19f,2.1f,f.anchor.w)*(1.f-smoothstep(9.f,17.f,f.anchor.w));
    float cone=mix(.674f,.062f+.598f*saturate(t),street);
    float coverage=(1.-smoothstep(cone,cone+.017f,r))*(1.-smoothstep(.847,.864,t));
    coverage=max(coverage,1.-smoothstep(.196,.21,t));
    // Whole foreground sections give way first. The depth prepass below
    // protects the jaw itself. Keep a short near-plane guard for crossings
    // without punching a body-sized circular opening through solid brick.
    if(in.cut>=1.0625f&&in.cut<=1.09375f){
        coverage=mix(coverage,1.f-smoothstep(.196f,.21f,t),smoothstep(2.81f,4.17f,f.anchor.w));
    }
    // Thrown oranges and crate boards have room to fly past either side
    // of the car. Protect its outline and the lens, not the whole street.
    if(in.cut<.9f){
        float width=.065f+.245f*saturate(t);
        coverage=max(1.f-smoothstep(.196f,.21f,t),
            (1.f-smoothstep(width,width+.014f,r))*(1.f-smoothstep(.714f,.75f,t)));
    }
    // A passing bridge can be wider than the entire image. Only dissolve pieces between
    // the camera and the avatar, with a feathered edge. Keep its distant span and shadows.
    if(in.cut>1.12){
        float aperture=.73f+.68f*(1.f-smoothstep(.28f,.93f,t));
        float nearCut=.339f;
        if(in.cut>=1.265625f&&in.cut<=1.28125f){
            // Fixed radio banks only. Receiver.cpp packs the clearance of
            // this bank from both ends of the sightline in 1/64 of the tag.
            float bank=(in.cut-1.265625f)*64.f;
            aperture=mix(.49f*saturate(t),aperture,bank);
            nearCut=mix(.10f,nearCut,bank);
        }
        // CityDraw tags the workbench with 2.1875. modelVertex subtracts 1
        // exactly, with flat interpolation. Keep the existing rim midpoint.
        constexpr float benchRim=.024f;
        float rim=mix(in.cut==1.1875f?benchRim:.0795f,.016f,street);
        coverage=(1.-smoothstep(aperture+.0795f-rim,aperture+.0795f+rim,r))*
                 (1.-smoothstep(.996f-rim*.28f,1.02f+rim*.28f,t));
        coverage=max(coverage,1.-smoothstep(nearCut-rim*.59f,nearCut+rim*.59f,t));
        // The near grille keeps its woven edge, then recedes past the eye.
        // Receiver.cpp packs the player's clearance in the extra 0.19.
        if(in.cut>1.29f){
            float exit=saturate((in.cut-1.3f)/.19f);
            float room=.356f+.341f*exit;
            float hole=aperture+.082f+.75f*exit;
            coverage=max(1.f-smoothstep(room,room+.012f,t),
                (1.f-smoothstep(hole,hole+.006f,r))*(1.f-smoothstep(.992f,1.014f,t)));
        }
    }
    // Street trees can fill the near plane. Tighten only their mottled
    // camera edge, keeping the half-coverage contour and leaf cutout intact.
    uint leafKind=in.params&255u;
    if(in.cut==1.f&&(leafKind==30u||leafKind==17u)){
        float wide=saturate((1.45f-1.85f*t)*(f.size.y/648.f));
        coverage=saturate(coverage+(coverage-.5f)*(1.65f*street*wide));
    }
    // The timber platform underfoot is not an obstruction. Its upper
    // rail, pulley supports and the far side of the lift still are.
    if(in.cut==1.21875f&&in.wp.z<f.anchor.z-.04f*f.anchor.w)coverage=0.f;
    return coverage;
}
struct CutPixel {
    half4 hdr [[color(0)]];
    half4 aux [[color(1)]];
    uint visible [[sample_mask]];
};
uint coverageMask(Out in,constant Frame& f){
    if(in.cut<.5f)return 0xffffffffu;
    float amount=cutFraction(in,f);
    // Resolve a whole piece through the same subsamples on every pixel.
    // A noisy screen door would turn the moving roof and leaves to grit.
    float fade=(in.cut>=1.0625f&&in.cut<1.09375f)?(1.09375f-in.cut)*32.f:
               (in.cut>1.f&&in.cut<1.03125f)?(1.03125f-in.cut)*32.f:0.f;
    float feather=clamp(.84f*fwidth(amount),.043f,.46f);
    float a=min(1.f-fade,.5f+(.5f-amount)*(.5f/feather));
    // Bit 0 is also the decision for the single-sample low-power mode.
    uint mask=(a>=.5f?1u:0u)|(a>.125f?2u:0u)|
              (a>.875f?4u:0u)|(a>.38f?8u:0u);
    return a>=1.f?0xffffffffu:mask;
}
// The chase camera can be hundreds of metres behind a ship. Use the
// same atmospheric path on the hills and the foliage growing on them.
inline float subjectDistance(float d,float lens,float large){
    float behind=smoothstep(lens*.87f,lens*1.22f+63.f,d);
    return max(.06f,d-.911f*lens*large*(1.f-.42f*behind));
}
// Put inverse depth in the otherwise unused HDR alpha. Filtering inverse
// depth, as opposed to eye Z, gives even a thin wire or thread a vote in
// deciding whether a bilinear colour sample is behind the focal plane.
inline half lensDepth(float z){return half(1.f/max(z,.001f));}
inline void irisTap(texture2d<half> image,float2 uv,float center,float reach,
                    thread float3& sum,thread float& weight){
    half4 other=image.sample(lin,uv);
    // Reject a foreground contaminant on a background pixel, or a wall
    // behind the part crossing the near edge. Within each layer, soft
    // transitions survive on tilted boards and on gently curved surfaces.
    // Two layers well behind the far focus limit are both blurred.
    // Let distant leaf edges share light with the sky, while keeping a
    // whole inverse-depth transition between them and an in-focus bite.
    float off=abs(max(.53f,float(other.a)*reach)-center);
    float w=1.f-smoothstep(.115f,.443f,off);
    float3 c=float3(other.rgb);
    float peak=max(c.r,max(c.g,c.b));
    w*=1.f/(1.f+.103f*max(0.f,peak-2.8f));
    sum+=w*c;
    weight+=w;
}
inline float3 iris(texture2d<half> image, float2 t, half4 raw, constant Frame& f){
    float3 sharp=float3(raw.rgb);
    if(f.optics.z<=.08f)return sharp;
    float depth=float(raw.a);
    float front=max(0.f,f.optics.x*depth-1.f);
    float rear=max(0.f,1.f-f.optics.y*depth);
    float blur=saturate(max(.74f*front,1.46f*rear));
    float radius=f.optics.z*blur;
    if(radius<.10f)return sharp;
    float reach=front>0.f?f.optics.x:f.optics.y;
    depth=max(.53f,depth*reach);
    float2 dr=f.size.zw*radius;
    float weight=.843f;
    float3 sum=sharp*weight;
    const float2 u=float2(.789f,.198f),v=float2(.223f,.756f),w=float2(-.574f,.575f);
    irisTap(image,t+dr*u,depth,reach,sum,weight);
    irisTap(image,t-dr*u,depth,reach,sum,weight);
    irisTap(image,t+dr*v,depth,reach,sum,weight);
    irisTap(image,t-dr*v,depth,reach,sum,weight);
    irisTap(image,t+dr*w,depth,reach,sum,weight);
    irisTap(image,t-dr*w,depth,reach,sum,weight);
    if(f.optics.w>1.5f){
        // The fine setting carries a second, offset ring. No stochastic
        // kernel or temporal history. A paused jaw gives the same image.
        const float2 a=float2(.332f,.308f),b=float2(-.131f,.433f),c=float2(-.427f,.106f);
        irisTap(image,t+dr*a,depth,reach,sum,weight);
        irisTap(image,t-dr*a,depth,reach,sum,weight);
        irisTap(image,t+dr*b,depth,reach,sum,weight);
        irisTap(image,t-dr*b,depth,reach,sum,weight);
        irisTap(image,t+dr*c,depth,reach,sum,weight);
        irisTap(image,t-dr*c,depth,reach,sum,weight);
    }
    return mix(sharp,sum/weight,.937f*smoothstep(.10f,.91f,radius));
}
fragment CutPixel leafCluster(Out in [[stage_in]], constant Frame& f[[buffer(0)]],
        texture2d<float> leaves[[texture(9)]],depth2d<float> farMap[[texture(5)]]){
    // Measure projected area before discarding any lanes. The colour
    // filter must leave coverage and the shape of the moving edge alone.
    float2 dx=dfdx(in.uv),dy=dfdy(in.uv);
    float4 sample=leaves.sample(tri,in.uv);
    uint mask=coverageMask(in,f);
    if(sample.a<.323f||!mask)discard_fragment();
    float3 rgb=sample.rgb/max(.13,sample.a);
    float small=smoothstep(.00006f,.00058f,abs(dx.x*dy.y-dx.y*dy.x));
    // Alpha-weighted mean of Canopy.png, before the per-branch tint.
    rgb=mix(rgb,float3(.309f,.401f,.094f),small*(.23f+.15f*(1.f-sample.a)));

    float3 n=normalize(in.normal);
    float incident=dot(n,f.sunlight.xyz);
    float sun=smoothstep(-.12f,.91f,incident);
    float3 sight=in.wp-f.eyeTan.xyz;
    float z=dot(sight,f.directionAspect.xyz);
    float3 sh=shadowUv(f.farLight,in.wp);
    float margin=min(boundary(sh),min(sh.z,1.f-sh.z));
    float shade=0.f;
    if(margin>0.f){
        shade=(1.f-farMap.sample_compare(shadowS,sh.xy,sh.z-.001f))*smoothstep(0.f,.038f,margin);
        sun*=1.f-.48f*shade;
    }
    float3 color=pow(clamp(rgb*in.color.rgb*float3(1.12,1.01,1.61),.001,1.),2.2f);
    // Cool sky on the underside and a warmer crown. Retain the authored
    // occlusion gradient between the lower spray and the new growth.
    float sky=saturate(.5f+.5f*n.z);
    float3 ambient=float3(.59f,.68f,.83f)+sky*float3(.18f,.17f,.16f);
    float3 hdr=color*mix(ambient,float3(1.63f,1.46f,1.16f),sun);
    // Light through a thin spray follows the eye-to-leaf ray. A camera
    // pan alone cannot change it. Leave the occluded centre green.
    float toward=max(0.f,dot(sight,f.sunlight.xyz));
    float through=saturate(1.57f*toward*toward/max(.001f,dot(sight,sight))-.53f);
    float tissue=(1.f-.64f*sample.a)*saturate(.18f-incident);
    hdr+=color*float3(.862f,.695f,.154f)*(through*tissue*(1.f-shade)*(1.f-f.sunlight.w));
    float fill=min(color.g,.016f)*(1.f-sun);
    hdr=(hdr+float3(.15f,.31f,.40f)*fill)*in.color.a;
    // An exposed spray catches a narrow sunlit tip. Under it the same
    // card takes a cool return from the surrounding leaves. Taper the
    // saturated canopy highlights before adding distant air.
    float tip=saturate(.27f+.63f*sky-.54f*shade);
    float glint=max(0.f,hdr.g-.319f);
    hdr*=float3(.947f,.963f,1.091f)+float3(.062f,.029f,-.054f)*tip;
    hdr*=1.f/(1.f+.53f*glint);
    hdr+=float3(.008f,.018f,.023f)*(1.f-tip)*in.color.a;
    float distance=max(z-.75f,0.f);
    float path=distance*(1.f-.52f*f.effects.w);
    float ridge=smoothstep(116.f,354.f,z);
    float extra=.282f*ridge;
    float3 air=float3(.421f,.697f,.87f);
    float bay=smoothstep(148.f,364.f,f.anchor.y);
    float large=smoothstep(12.f,51.f,f.world.x);
    float coast=bay*large*(1.f-f.sunlight.w);
    if(coast>0.f){
        float land=subjectDistance(distance,length(f.eyeTan.xyz-f.anchor.xyz),large)*(1.f-.615f*f.effects.w);
        path=mix(path,land,coast);
        extra=mix(extra,(.222f-.156f*bay)*smoothstep(169.f,371.f,land),.89f*coast);
        float3 bank=mix(float3(.401f,.618f,.859f),float3(.379f,.456f,.545f),f.effects.w);
        air=mix(air,bank,.91f*coast);
    }
    float mist=1.f-exp(-path*(.00311f-.001778f*smoothstep(1.f,18.f,f.world.x)));
    mist+=extra*(1.f-mist);
    // The shore crowns use brighter air than the solid hills behind them.
    // Ease only the middle distance and meet the original mist at the ridge.
    float port=smoothstep(64.f,92.f,min(f.anchor.y,in.wp.y))*(1.f-smoothstep(216.f,330.f,f.anchor.y));
    float gap=smoothstep(46.f,139.f,z)*(1.f-ridge*ridge);
    mist-=.30f*port*(1.f-f.sunlight.w)*gap*mist*(1.f-mist);
    hdr*=mix(float3(1.f),float3(.069f,.111f,.228f),f.sunlight.w);
    hdr=mix(hdr,mix(air,float3(.019,.031,.078),f.sunlight.w),mist);
    return {half4(half3(hdr),lensDepth(z)),half4(half3(n),half(z)),mask};
}
// The far mesh in StreetBays carries the very same field as the six
// close sash faces. Never use a world-cell hash here. It would switch a
// room on and off as a fractured facade rolled onto the quay.
inline bool distantPane(uint params){return params==0xd3009e0cu;}
inline float3 eveningRoom(float2 uv,float footprint){
    float3 field=printField(uv);
    float2 p=field.xy;
    float seed=fract(.618034f*field.z+.213f);
    float clear=revealWeight(p,footprint);
    float2 q=p-float2(.263f+.484f*seed,.658f);
    float glow=saturate(1.f-dot(q,q)*2.47f);
    float lit=smoothstep(.245f,.454f,seed)*(1.f-smoothstep(.852f,.915f,seed));
    float3 lamp=mix(float3(.648f,.221f,.058f),float3(1.134f,.642f,.237f),
                    smoothstep(.391f,.769f,seed));
    lamp=mix(lamp,float3(.226f,.417f,.678f),smoothstep(.754f,.838f,seed));
    lamp=mix(float3(.009f,.012f,.023f),lamp,lit);
    // A gathered curtain on one side, an upper transom and a thin rail.
    // These are drawn only while the glass is wide enough to read.
    float detail=1.f-smoothstep(.052f,.327f,footprint);
    float u=mix(p.x,1.f-p.x,step(.492f,seed));
    float edge=.037f+.295f*seed+.027f*cos(6.283f*p.y);
    float curtain=1.f-smoothstep(edge-.024f,edge+.024f+footprint,u);
    float hem=min(abs(p.y-.731f),abs(p.x-.5f));
    float bar=1.f-smoothstep(.017f,.036f+.43f*footprint,hem);
    float veil=1.f-detail*(.36f*curtain+.524f*bar);
    return lamp*((.127f+.873f*clear)*(.365f+.635f*glow)*veil);
}
fragment half4 reflected(Out in [[stage_in]],constant Frame& f[[buffer(0)]]){
    if(in.wp.z< -16.88)discard_fragment();
    uint kind=in.params&255;
    float nl=saturate(dot(normalize(in.normal),f.sunlight.xyz));
    float3 color=pow(clamp(in.color.rgb,.01,1.),2.21f)*(.45+nl*1.84);
    if(kind==16)color=mix(color,float3(.129,.19,.25),.55);
    if(kind==18)color*=2.41;
    float dist=length(in.wp-f.eyeTan.xyz);
    float fog=1.-exp(-dist*.00261f*(1.-.63f*f.effects.w));
    float night=f.sunlight.w;
    if(night>.0f){
        float3 nocturne=color*float3(.055f,.082f,.213f);
        if(distantPane(in.params)||sashPane(in.params)||linedPane(in.params))
            nocturne+=eveningRoom(in.uv,.18f)*1.13f;
        else if(kind==16&&in.wp.z> -14.f)nocturne+=float3(.44f,.218f,.053f);
        if(kind==18||kind==28||kind==24)nocturne+=min(color*2.17f,float3(1.f));
        if(in.params==0xed009e16u)nocturne+=float3(.849f,.414f,.138f);
        if(in.params==0xff00ab15u)nocturne+=float3(1.28f,.697f,.196f);
        if(in.params==0xff00ac15u)nocturne+=float3(.536f,.164f,.046f);
        color=mix(color,nocturne,night);
    }
    return half4(half3(mix(color,mix(float3(.46,.63,.81),float3(.015,.037,.097),night),fog)),1);
}
float riverNoise(float2 p){
    float2 cell=floor(p),x=fract(p);
    x=x*x*(3.f-2.f*x);
    return mix(mix(noise(cell),noise(cell+float2(1,0)),x.x),
               mix(noise(cell+float2(0,1)),noise(cell+float2(1,1)),x.x),x.y);
}
// Registration, carved fields and worn ink on the cinema window.
// Reconstruct the coordinates from the original mesh, so every torn
// scrap carries exactly its portion of the fish and the sun.
inline float regDisc(float2 p,float2 axis,float2 size,float fuzz){
    return 1.f-smoothstep(1.f-fuzz,1.f+fuzz,length((p-axis)/size));
}
float3 koiPrint(float2 px,float aa){
    float2 p=(px-float2(-1.533f,2.125f))/float2(.481f,.574f);
    float2 grain=floor(p*float2(398.f,532.f));
    float wear=noise(grain);
    float3 pulp=float3(.992f,.764f,.431f);
    float3 sea=float3(.029f,.267f,.256f);
    float3 line=float3(.061f,.101f,.106f);
    float3 red=float3(.875f,.116f,.034f);
    float3 yolk=float3(1.f,.401f,.061f);
    float edge=max(abs(p.x),abs(p.y));
    p.x+=.0028f*(wear-.5f);
    float2 q=p*float2(.838f,1.f);
    float3 col=mix(pulp,float3(1.f,.574f,.223f),.61f*saturate(q.y+.19f));
    float sun=regDisc(q,float2(.147f,.361f),float2(.466f),aa*2.f);
    col=mix(col,red,sun);
    float haze=smoothstep(.214f,.254f,q.y)*(1.f-smoothstep(.289f,.312f,q.y));
    col=mix(col,pulp,.83f*haze*smoothstep(.04f,.29f,abs(q.x+.21f)));
    for(int i=0;i<3;i++){
        float v=float(i);
        float y=q.y+.337f+v*.227f-.138f*sin(6.87f*q.x+2.467f*v);
        float fade=1.f-smoothstep(-aa,aa,y);
        float2 scallop=float2(fract(q.x*3.781f+.291f*v)-.5f,y*2.477f);
        float strokes=abs(fract(length(scallop)*3.25f)-.5f);
        float glint=1.f-smoothstep(.062f,.098f+aa,strokes);
        float3 wash=mix(sea,line,v*.227f);
        wash=mix(wash,pulp,.54f*glint*saturate(1.f+4.11f*y));
        col=mix(col,mix(wash,pulp,smoothstep(-.038f,-.016f,y)),fade);
    }
    float2 u=float2(dot(q,float2(.799f,.601f)),dot(q,float2(-.601f,.799f)));
    u.y+=.082f+.109f*sin(u.x*4.31f-.631f);
    float aa1=max(aa,.003f);
    float body=regDisc(u,float2(.09f,0.f),float2(.491f,.29f),aa1*3.1f);
    float border=regDisc(u,float2(.09f,0.f),float2(.508f,.306f),aa1*3.1f);
    float2 tail=u+float2(.277f,.0f);
    float distance=length(tail);
    float fan=smoothstep(.004f,.041f,-tail.x)*(1.f-smoothstep(.362f,.405f,distance));
    fan*=1.f-smoothstep(1.11f,1.23f,abs(tail.y)/max(.018f,-tail.x));
    float pleat=.5f+.5f*cos(atan2(tail.y,-tail.x+.00001f)*23.7f);
    col=mix(col,mix(red,yolk,pleat),fan);
    col=mix(col,line,border);
    float2 grid=u*float2(9.38f,10.6f);
    grid.x+=fract(floor(grid.y)*.5f);
    float2 scallop=fract(grid)-.5f;
    float scales=1.f-smoothstep(.029f,.083f+aa*5.f,abs(length(scallop+float2(.26f,0.f))-.529f));
    float3 scaleInk=mix(red,yolk,.49f+.43f*cos(u.x*11.53f+u.y*7.5f));
    scaleInk=mix(scaleInk,pulp,.689f*scales*(1.f-smoothstep(.136f,.286f,u.x)));
    scaleInk=mix(scaleInk,pulp,(1.f-smoothstep(-.199f,-.171f,u.y))*.713f);
    col=mix(col,scaleInk,body);
    col=mix(col,pulp,regDisc(u,float2(.33f,.069f),float2(.092f),aa*10.f));
    col=mix(col,line,regDisc(u,float2(.34f,.073f),float2(.062f),aa*15.f));
    col=mix(col,pulp,regDisc(u,float2(.359f,.091f),float2(.019f),aa*28.f));
    for(int j=0;j<3;j++){
        float2 loc=float2(.468f,.474f)+float(j)*float2(.073f,.111f);
        float glint=abs(length(q-loc)-(.044f-.011f*float(j)));
        col=mix(col,pulp,1.f-smoothstep(.006f,.009f+aa,glint));
    }
    col=mix(col,sea,smoothstep(.903f,.913f,edge));
    col=mix(col,pulp,smoothstep(.937f,.944f,edge));
    col=mix(col,red,smoothstep(.969f,.976f,edge));
    float skipped=(1.f-smoothstep(.0f,.056f,wear))*.473f;
    return mix(col*(.86f+.22f*wear),pulp,skipped);
}
// A little paper theatre, projected at twelve poses per second. The train
// moves across the entire cloth. Its pigment stays on each falling scrap.
float cutPaper(float2 p,float2 center,float2 size){
    float2 d=abs(p-center)-size;
    return 1.f-smoothstep(-.0023f,.0023f,max(d.x,d.y));
}
float3 inkFilm(float2 q,float frameNumber,int reels){
    float t=frameNumber/12.f;
    float drift=noise(float2(frameNumber,87.f))-.5f;
    float2 film=(q-float2(-.5315f,1.579f))/float2(3.511f,1.248f)+float2(.5f,0.f);
    float2 p=(film-.5f)*float2(2.813f,1.f);
    p.y+=drift*.0022f;
    float3 paper=mix(float3(.916f,.357f,.121f),float3(1.419f,1.117f,.473f),saturate(.583f-p.y));
    float sun=1.f-smoothstep(.121f,.124f,length(p-float2(-.571f,.117f)));
    paper=mix(paper,float3(2.14f,1.697f,.812f),sun);
    float cloud=p.x+.038f*t;
    float hills=p.y+.066f-.093f*sin(cloud*4.52f)-.046f*sin(cloud*11.53f+1.17f)-.031f*sin(cloud*22.01f);
    paper=mix(paper,float3(.468f,.164f,.073f),1.f-smoothstep(-.002f,.001f,hills));
    float foothill=p.y+.152f-.074f*sin((p.x-.047f*t)*6.19f+.07f)-.034f*sin(p.x*17.9f+.384f*t);
    paper=mix(paper,float3(.216f,.083f,.043f),1.f-smoothstep(-.002f,.001f,foothill));
    float3 ink=float3(.024f,.016f,.013f);
    float river=1.f-smoothstep(-.273f,-.269f,p.y);
    float wave=.6f+.4f*sin(p.y*243.f+t*2.65f+sin(p.x*24.f+p.y*11.f));
    paper=mix(paper,float3(.21f,.328f,.292f)*(.73f+.31f*wave),river);
    float2 arch=float2(fract(p.x*3.28f+.5f)-.5f,(p.y+.313f)*3.28f);
    float bridge=step(p.y,-.152f)*step(-.317f,p.y)*smoothstep(.407f,.423f,length(arch));
    bridge=max(bridge,cutPaper(p,float2(0,-.146f),float2(1.53f,.016f)));
    bridge=max(bridge,step(p.y,-.273f)*smoothstep(.407f,.422f,abs(arch.x))*smoothstep(-.382f,-.337f,p.y));
    if(reels>0){
        // The first tin brings back a crooked flight of swallows.
        for(int i=0;i<6;i++){
            float k=float(i);
            float u=fract(.063f*t+.947f+.016f*k);
            float2 b=p-float2(1.61f-u*3.26f,.272f+.062f*sin(k*2.13f+.57f*t)+.037f*abs(2.5f-k));
            float wing=.017f+.014f*cos(t*13.4f+.937f*k);
            float arc=wing*(1.f-pow(saturate(abs(abs(b.x)-.019f)*53.f),2.f));
            float shape=(1.f-smoothstep(.002f,.006f,abs(b.y-arc)))*(1.f-smoothstep(.032f,.041f,abs(b.x)));
            paper=mix(paper,ink,shape);
        }
    }
    if(reels>1){
        // Behind the piers, a junk with two stitched russet sails.
        float x=1.714f-3.319f*fract(.116f*t+.327f);
        float2 a=p-float2(x,-.332f+.009f*sin(3.91f*t));
        a.x+=a.y*.073f*sin(t*2.122f);
        float hull=cutPaper(a,float2(0,0),float2(.113f+a.y*.86f,.017f));
        hull=max(hull,cutPaper(a,float2(-.026f,.025f),float2(.041f,.014f)));
        float sails=.0f;
        for(int i=0;i<2;i++){
            float2 loc=a-float2(-.062f+.089f*float(i),.014f);
            float h=.102f+.028f*float(i);
            hull=max(hull,cutPaper(loc,float2(0,h*.5f),float2(.003f,h*.546f)));
            float flap=saturate((h-loc.y)/h);
            float shape=cutPaper(loc,float2(-.014f,h*.527f),float2(.019f+.021f*flap,.401f*h));
            sails=max(sails,shape*(.62f+.38f*smoothstep(.031f,.119f,abs(fract(43.f*loc.y)-.5f))));
        }
        paper=mix(paper,float3(.918f,.168f,.039f),sails);
        paper=mix(paper,ink,hull);
        float wakeLine=abs(a.y+.037f+.004f*cos(67.5f*a.x+3.84f*t));
        float wake=(1.f-smoothstep(.003f,.007f,wakeLine))*(1.f-smoothstep(.067f,.26f,abs(a.x-.079f)));
        paper=mix(paper,float3(1,.751f,.382f),wake);
    }
    paper=mix(paper,ink,bridge);
    float2 cab=p-float2(fract(t*.114f)*4.18f-1.708f,-.082f);
    float train=cutPaper(cab,float2(-.04f,.037f),float2(.151f,.038f));
    train=max(train,cutPaper(cab,float2(-.134f,.086f),float2(.046f,.072f)));
    train=max(train,cutPaper(cab,float2(-.134f,.151f),float2(.064f,.009f)));
    train=max(train,cutPaper(cab,float2(.047f,.106f),float2(.017f,.059f)));
    train=max(train,cutPaper(cab,float2(.047f,.154f),float2(.027f,.011f)));
    train*=1.f-cutPaper(cab,float2(-.134f,.108f),float2(.025f,.023f));
    for(int i=0;i<3;i++){
        float2 car=cab+float2(.326f+i*.218f,0);
        train=max(train,cutPaper(car,float2(0,.051f),float2(.103f,.054f)));
        train=max(train,cutPaper(car,float2(0,.104f),float2(.109f,.007f)));
        float window=cutPaper(float2(fract((car.x+.022f)/.044f)-.5f,car.y),float2(0,.067f),float2(.34f,.016f));
        train*=1.f-window*step(abs(car.x),.081f);
    }
    float wheel=length(float2(fract((cab.x+.016f)/.1f)-.5f,(cab.y+.018f)*10.f));
    train=max(train,step(abs(cab.x+.39f),.491f)*(1.f-smoothstep(.298f,.322f,wheel))*smoothstep(.041f,.077f,wheel));
    for(int i=0;i<5;i++){
        float u=fract(t*.823f+i*.2f);
        float2 steam=float2(.045f-u*u*.516f,.172f+.224f*u+.018f*sin(u*12.67f));
        float dist=length(cab-steam)-(.009f+.055f*u);
        train=max(train,(1.f-smoothstep(.0f,.005f,dist))*(1.f-smoothstep(.64f,1.f,u)));
    }
    paper=mix(paper,ink,train);
    if(reels>2){
        // A fish cut from the same vermilion paper as the loading window.
        float a=fract(t*.147f+.072f)*2.33f-.243f;
        float t0=saturate(a);
        float2 d=p-float2(.792f-1.548f*t0,-.393f+2.674f*t0*(1.f-t0));
        float2 nose=normalize(float2(-1.548f,2.674f*(1.f-2.f*t0)));
        float2 local=float2(dot(d,nose),dot(d,float2(-nose.y,nose.x)));
        local.y+=.012f*sin(11.28f*local.x+11.98f*t);
        float tail=step(local.x,-.061f)*step(-.156f,local.x)*
            (1.f-smoothstep(-.005f,.002f,abs(local.y)+.65f*(local.x+.046f)));
        float skin=regDisc(local,float2(0),float2(.106f,.054f),.042f);
        float outline=regDisc(local,float2(0),float2(.113f,.062f),.036f);
        float pupil=regDisc(local,float2(.057f,.014f),float2(.011f),.19f);
        float glow=regDisc(local,float2(.06f,.014f),float2(.019f),.16f);
        float visible=smoothstep(-.41f,-.293f,p.y)*step(.0f,a)*step(a,1.f);
        float3 gold=mix(float3(1.26f,.299f,.03f),float3(1.71f,.921f,.184f),glow);
        paper=mix(paper,ink,visible*max(tail,outline));
        paper=mix(paper,gold,visible*max(tail,skin)*(1.f-pupil));
    }
    float vignette=saturate(1.1f-.427f*dot((film-.5f)*2.f,(film-.5f)*2.f));
    float2 weave=abs(fract(q*float2(214.f,336.f))-.5f);
    float threads=.931f+.067f*smoothstep(.07f,.31f,min(weave.x,weave.y));
    float leader=step(.438f,abs(p.y));
    float holes=step(abs(p.y)-.465f,.02f)*step(.452f,abs(p.y))*step(.293f,abs(fract(p.x*15.f)-.5f));
    paper=mix(paper,ink+.742f*holes,leader);
    return paper*(.549f+.498f*vignette)*threads*(1.f+.026f*drift);
}
kernel void printFrames(texture2d<float,access::write> paper[[texture(0)]],
                        constant int2& config[[buffer(0)]],uint2 pixel[[thread_position_in_grid]]){
    if(pixel.x>=paper.get_width()||pixel.y>=paper.get_height())return;
    float2 uv=(float2(pixel)+.5f)/float2(paper.get_width(),paper.get_height());
    float3 layer;
    if(config.x<0)layer=koiPrint(float2(-1.533f,2.125f)+(uv-.5f)*float2(.962f,1.148f),.0026f);
    else layer=inkFilm(float2(-2.287f,1.579f)+uv*float2(3.511f,1.248f),float(config.x),config.y);
    paper.write(float4(layer,1.f),pixel);
}
float2 movieUV(float2 q){return (q-float2(-2.287f,1.579f))/float2(3.511f,1.248f);}
float puppetShadow(float2 q,constant Frame& f){
    float2 lamp=float2(.604f,2.141f);
    float slope=(f.anchor.y+4.26f)/1.224f;
    float2 shadow=mix(lamp,q,saturate(slope))-f.anchor.xz;
    float2 at=shadow/max(.1f,f.anchor.w);
    float profile=sin(f.puppet.x);
    float x=abs(at.x)-mix(.273f,.469f,abs(profile));
    float y=at.y+.176f;
    float width=.107f+.138f*f.puppet.z;
    float arch=f.puppet.y*(.291f+at.x*.487f*profile);
    float upper=max(x,abs(y-width-arch)-width);
    float lower=max(x,abs(y+.084f)-.097f);
    float mask=1.f-smoothstep(-.036f,.047f,min(upper,lower));
    return 1.f-.761f*mask*step(.0f,slope)*step(slope,1.f)*f.puppet.w;
}
// The same aperture drives both the scattered light in the air and the
// picture on the wall. Coordinates are measured from the player's lens.
float3 cinemaGate(float3 p,constant Frame &f){
    float3 offset=p-f.anchor.xyz;
    float along=dot(offset.xy,f.projection.xy);
    float end=min(119.f,f.world.x*6.18f);
    float across=dot(offset.xy,float2(f.projection.y,-f.projection.x));
    float w=.186f*f.world.x+.446f*max(0.f,along);
    float2 spot=float2(across,(offset.z-.173f*f.world.x)/.63f)/max(.024f,w);
    float2 box=abs(spot)-.814f;
    float edge=length(max(box,0.f))+min(max(box.x,box.y),0.f);
    float gate=smoothstep(.341f,.596f,along/f.world.x)*(1.f-smoothstep(.867f,1.f,along/end));
    float light=f.projection.z*gate*(1.f-smoothstep(.105f,.243f,edge));
    return float3(spot,light);
}
float cinemaBeam(float3 p,constant Frame &f){
    return cinemaGate(p,f).z;
}

// A clipped tea hedge carries both recessed mature leaves and folded tips.
// Offset each sprig within its own cell. Return to the common underleaf
// tone at the boundary, even when the two cells have different angles.
inline float teaSprig(float2 st,float blur){
    float seed=noise(floor(st)+float2(3.f,17.f));
    float2 q=fract(st)-.5f;
    float lip=saturate(8.f*(.5f-max(abs(q.x),abs(q.y))));
    float bud=fract(seed*4.65f);
    q+=.516f*(abs(float2(bud,seed)-.5f)-.25f);
    q.y*=1.11f;
    float turn=(seed-.5f)*2.718f;
    float2 axis=float2(cos(turn),sin(turn));
    float2 leaf=float2(dot(q,axis),dot(q,float2(-axis.y,axis.x)));
    leaf.y+=.27f*leaf.x*leaf.x-.023f;
    float fill=1.f-smoothstep(.243f-blur,.243f+blur,abs(leaf.y)+leaf.x*leaf.x*(1.4f-.47f*seed));
    float fold=smoothstep(-.109f-blur,.109f+blur,leaf.y);
    float green=.56f+.322f*bud+.33f*fold+.19f*leaf.x;
    return mix(.847f,green,fill*lip);
}
// V = normalize(f.eyeTan.xyz-p), L = f.sunlight.xyz, n = geometric normal.
// Pass the existing paintTown values. direct already includes sunShadow.
// doorOpen is the clear fraction of the studio entrance, separate from the
// workshop shutters. The effect is disabled when the building falls.
inline float3 lensLight(float3 hdr, float3 p, float3 n, float3 V, float3 L,
                        float shadow, float doorOpen, float daylight, float ao,
                        float3 diff, float3 indirect, float3 reflection, float3 direct) {
    if(doorOpen<0.f || daylight<=0.f || p.x< -5.82f || p.x> -2.7425f ||
       p.y< -5.44f || p.y> -.27f || p.z<0.f || p.z>=3.06f) return hdr;

    // Join the workshop at the breach and the pavement at the open threshold.
    float east=-2.7425f-p.x, north=-.27f-p.y;
    // Let the outside lighting meet the wood only at the actual doorway.
    float street=saturate(doorOpen)*(1.f-smoothstep(.46f,.83f,abs(p.x+3.53f)))
                *(1.f-smoothstep(1.17f,1.49f,p.z));
    float threshold=1.f-street*(1.f-smoothstep(0.f,.38f,north));
    float weight=saturate(daylight)*smoothstep(0.f,.46f,east)*threshold
                *(1.f-smoothstep(2.72f,3.06f,p.z));
    float side=min(east,p.x+5.82f);
    float room=smoothstep(0.f,.87f,min(side,min(p.y+5.44f,north+street)));

    // Broad sky return from the open court behind the roof break. The real
    // tree and rafters cast the direct shadow. No projected leaf pattern.
    float court=smoothstep(-.70f,.70f,-2.58f-p.y);
    float3 tint=mix(float3(.695f,.551f,.409f),float3(.762f,.798f,.725f),court);
    float3 fill=indirect*tint*(.71f+.29f*room);
    float upright=1.f-saturate(abs(n.z));
    float low=upright*(1.f-smoothstep(.07f,1.24f,p.z));
    fill+=float3(.096f,.049f,.021f)*low*(1.f-.43f*court);

    // The front counter faces the open court. Its rear-facing surfaces see
    // some sky even when the street door is closed.
    float face=saturate(-n.y)*(1.f-court)*(.55f+.45f*room);
    fill+=float3(.119f,.150f,.172f)*face;

    // Soft one-bounce light only. Approximate the solid angle of the real
    // .92 x 1.17 m street opening from its centre, facing into the room.
    float3 gap=float3(-3.53f,-.083f,.585f)-p;
    float inv=1.f/(.42f+dot(gap,gap));
    float front=max(0.f,dot(n,gap));
    float aperture=saturate(doorOpen)*gap.y*inv*(.12f+.97f*front*inv);
    float sun=saturate(L.y)*(.31f+.69f*saturate(shadow));
    fill+=aperture*(float3(.28f,.316f,.34f)+float3(.32f,.157f,.056f)*sun);

    // Retain oblique glints on the brass and varnish. Roll off the very
    // brightest incident light once without raising the floor in shadow.
    float rim=1.f-saturate(dot(n,V));
    float gloss=(.41f+.15f*court+.09f*rim*rim+.12f*aperture+.42f*upright)*(.61f+.39f*room);
    float3 envReturn=reflection*mix(float3(1.071f,.941f,.803f),float3(.995f,1.f,.96f),court);
    // Use one continuous gain for all channels, including the gold rim as
    // it turns into the sun. A dim direct contribution is unchanged.
    float peak=max(direct.x,max(direct.y,direct.z));
    float excess=max(0.f,max(dot(direct,float3(.26f,.62f,.12f)),.86f*peak)-.48f);
    float roll=1.f+.85f*excess;
    float shoulder=roll/(roll+.43f*excess*excess);
    float3 local=(diff*fill+envReturn*gloss)*ao+direct*shoulder;
    return mix(hdr,local,weight);
}

// East of the workshop. The shutters in SodaArt rise 1.325 m behind
// a 1.30 m lintel. Both diffuse light and reflections use the clear gap,
// independent of camera cuts, the bite puffs in xy and the studio skylight.
inline bool sodaRoomVisible(constant Frame& f){
    if(f.biteLight.z<=1.f)return false;
    // drawSoda keeps the room (but not necessarily the small props) visible
    // through the open street door. Restore the feet from the raised anchor.
    if(f.biteLight.w<=0.f&&(f.anchor.y>5.f||f.world.x>4.71f))return false;
    float3 offset=f.anchor.xyz-float3(3.77f,-1.81f,.341f*f.anchor.w);
    return dot(offset,offset)<=42.f*42.f;
}
inline float2 sodaGaps(float2 state){
    return clamp((state-float2(1.f,0.f))*1.325f-.0005f,0.f,1.30f);
}
inline float sodaVolume(float3 p,float2 gap){
    // Blend through an open threshold, not through a solid return wall.
    float2 lateral=abs(float2(p.y+2.345f,p.x-3.663f));
    float2 edge=max(lateral-float2(.704f,.568f),p.z-gap);
    float2 travel=saturate(.5f-9.f*edge)*saturate(17.f*gap);
    float west=smoothstep(2.685f,2.7425f+.284f*travel.x,p.x);
    float north=smoothstep(0.f,.181f+.304f*travel.y,-.087f-p.y);
    // The rafters meet the underside at 3.10. Keep the transition to
    // outdoor sky inside the solid roof, above the last tongue board.
    return west*north*(1.f-smoothstep(3.102f,3.16f,p.z));
}
inline float sodaSun(float3 p,float3 L,float lift){
    // The side door only sees the repair shop. A ray from the street
    // has to clear the shutter, the two jambs and the outer lintel.
    if(lift<=0.f||L.y<=.01f)return 0.f;
    float2 slope=L.xz/L.y;
    float2 q=p.xz+slope*(-.087f-p.y);
    float2 jambX=q.x-3.663f+float2(max(-.181f,p.y+.087f),.189f)*slope.x;
    float jamb=max(abs(jambX.x),abs(jambX.y))-.568f;
    float head=max(q.y-lift,q.y+.189f*slope.y-1.30f);
    // Only reject definitely blocked rays. The real shadow maps are still
    // responsible for the edge, along with the furniture and player.
    return saturate(55.f*lift)*(1.f-smoothstep(.0f,.035f,max(jamb,head)));
}
inline float3 sodaBounce(float3 p,float3 n,float2 gap){
    // Apparent area of each opening with a finite core at the threshold.
    // A rising shutter increases both the area and the height of its centre.
    float3 w=float3(2.685f,-2.345f,.5f*gap.x)-p;
    float3 s=float3(3.663f,-.087f,.5f*gap.y)-p;
    float2 depth=float2(-w.x,s.y);
    float2 inv=1.f/(.463f+float2(dot(w,w),dot(s,s)));
    float2 face=max(float2(0.f),float2(dot(n,w),dot(n,s)));
    float2 area=gap*float2(1.408f,1.136f)*depth*inv;
    float2 incoming=area*(.16f+.84f*face*inv);
    // Cool green wall return, warm low bounce from the counter and floor.
    // The lightest surface still contributes its own diffuse colour below.
    float up=saturate(.5f+.5f*n.z);
    float rim=min(min(p.y+5.44f,5.78f-p.x),min(depth.x+area.x,depth.y+area.y));
    float reach=smoothstep(.0f,.48f,rim);
    float3 room=mix(float3(.273f,.164f,.086f),float3(.375f,.451f,.486f),up);
    room*=.72f+.28f*reach;
    room+=float3(.027f,.081f,.067f)*saturate(n.x+.42f)*(1.f-.69f*up);
    room+=float3(.594f,.423f,.224f)*incoming.x;
    room+=float3(.684f,.824f,.96f)*incoming.y;
    return room;
}
// Project a reflected or transmitted ray onto both openings. Work in
// homogeneous coordinates so a ray grazing the wall needs no large divide.
inline float2 sodaPorts(float3 p,float3 r,float2 gap,float rough){
    float2 axis=saturate(float2(-r.x,r.y));
    float2 depth=float2(p.x-2.685f,-.087f-p.y);
    float2 lateral=float2(p.y+2.345f,p.x-3.663f)*axis+r.yx*depth;
    float2 z=p.z*axis+depth*r.z;
    float2 top=gap*axis;
    float2 miss=max(abs(lateral)-float2(.704f,.568f)*axis,max(-z,z-top));
    float2 blur=.007f+.011f*axis+depth*(.017f+.339f*rough*rough);
    float2 inv=.5f/blur;
    float2 a=saturate(.5f-miss*inv);
    return a*a*(3.f-2.f*a)*saturate(top*inv)*saturate(6.f*axis);
}
inline float3 sodaReturn(float3 p,float3 r,float2 gap,float rough){
    float3 room=mix(float3(.282f,.166f,.086f),float3(.086f,.209f,.19f),
                    smoothstep(-.43f,.18f,r.z));
    if(rough<.69f){
        float2 port=sodaPorts(p,r,gap,rough);
        float focus=1.f-smoothstep(.49f,.69f,rough);
        room+=focus*(float3(1.28f,.792f,.351f)*port.x+float3(1.49f,1.708f,1.96f)*port.y);
    }
    return room;
}
inline float sodaBeads(float3 q,float u,float span){
    // Only on resolved, cold bottle walls. Builder::spin stores angle
    // times radius in U. Leave an empty margin on both sides of the seam.
    if(span>=.0048f||q.z<.036f||q.z>.424f)return 0.f;
    float arc=u*rsqrt(max(.0025f,dot(q.xy,q.xy)))*(28.f/6.2831853f);
    float2 st=float2(arc,q.z*37.f);
    float seed=seededCell(floor(st));
    float2 offset=fract(float2(17.41f,21.19f)*seed)-.5f;
    float2 d=fract(st)-.5f-.51f*offset;
    float body=saturate(1.f-dot(d,d)*(21.f+53.f*fract(31.7f*seed)));
    float keep=saturate(7.f*(seed-.678f))*(1.f-smoothstep(.0013f,.0048f,span));
    float band=smoothstep(.036f,.059f,q.z)*(1.f-smoothstep(.357f,.424f,q.z));
    return body*keep*band*clamp(9.6f*d.y+.25f,-.68f,1.f);
}
// Follow a bent ray to the matching panel of SodaInterior. The broad
// ochre floor, dark tile dado, cream rail and plaster roof provide
// different reflections even with the street shutter fully closed.
inline float3 bottleRoom(float3 p,float3 r,float span){
    float3 limit=select(float3(2.7425f,-5.44f,0.f),float3(5.78f,-.268f,3.1f),r>0.f);
    float3 dist=abs(limit-p)/max(abs(r),.00017f);
    float travel=min(dist.x,min(dist.y,dist.z));
    float3 q=p+r*travel;
    float blur=min(.119f,.007f+span*(1.04f+2.46f*travel));
    float2 floorUnit=(q.xy-float2(2.9205f,-5.262f))*float2(2.23755f,2.28405f);
    float2 joint=abs(fract(floorUnit+.5f)-.5f);
    float stone=1.f-smoothstep(.006f,.019f+blur,min(joint.x,joint.y));
    float pip=1.f-smoothstep(.079f,.119f+blur,joint.x+joint.y);
    float3 warm=mix(float3(.536f,.345f,.164f),float3(.041f,.115f,.108f),.68f*pip);
    warm*=1.f-.42f*stone*(1.f-6.f*blur);
    float3 tile=mix(float3(.039f,.025f,.018f),float3(.031f,.173f,.182f),
                    smoothstep(.144f-blur,.144f+blur,q.z));
    float band=1.f-smoothstep(.011f,.039f+blur,abs(q.z-.737f));
    float3 lime=mix(float3(.606f,.405f,.193f),float3(.178f,.092f,.042f),
                    smoothstep(1.14f,3.08f,q.z));
    float3 walls=mix(tile,lime,smoothstep(.79f-blur,.79f+blur,q.z));
    walls+=float3(.661f,.523f,.321f)*band*(1.f-5.f*blur);
    return mix(walls,warm,1.f-smoothstep(0.f,.044f+blur,q.z));
}
// Optical approximation in the existing opaque pass. No scene-colour
// fetch or depth write-through. Keep the nearest bottle in the auxiliary
// buffer so contact, targeting and the actor outline still see its surface.
inline float3 pressedGlass(Out in,float3 n,float3 V,float nv,float3 ref,
                           float3 direct,float3 indirect,float3 dye,float ao,
                           float2 gap,float volume,float span,float dz){
    float3 p=in.wp;
    float rim=1.f-nv;
    float f2=rim*rim;
    float fres=.044f+.956f*f2*f2*rim;
    // Air to glass at n=1.5. A solid sphere bends the ray again at
    // the opposite intersection. Thin walls use just the first bend.
    float ct=sqrt((5.f+4.f*nv*nv)*(1.f/9.f));
    float3 through=(nv*n-V)*(2.f/3.f)-ct*n;
    bool ball=in.local.w<0.f;
    if(ball){
        float3 exitNormal=n+2.f*ct*through;
        through=1.5f*through-(1.5f*ct-nv)*exitNormal;
    }
    float3 rear=mix(float3(.267f,.141f,.072f),float3(.267f,.538f,.697f),
                    smoothstep(-.42f,.44f,through.z));
    if(volume>0.f){
        float3 back=sodaReturn(p,through,gap,ball?.047f:.173f);
        rear=mix(rear,.27f*back+.86f*bottleRoom(p,through,span),volume);
        float3 reflected=reflect(-V,n);
        ref+=volume*.67f*bottleRoom(p,reflected,span);
    }
    float wet=ball?1.f:0.f;
    float seam=0.f,wall=0.f,bead=0.f;
    if(in.local.w>0.f){
        float h=p.z-in.local.w-.0029f*f2;
        float width=.0017f+.62f*dz;
        wet=1.f-smoothstep(-width,width,h);
        seam=saturate(1.f-abs(h)/width)*(.0017f/width);
        // The thick rolled lip and heavy bottom follow the real profile,
        // whereas the waterline remains horizontal as the cap comes off.
        wall=1.f-smoothstep(.009f,.046f,in.local.z)+smoothstep(.522f,.543f,in.local.z);
        bead=sodaBeads(in.local.xyz,in.uv.x,span);
    }
    float3 thin=.33f+.58f*in.color.rgb;
    // A rolling marble is solid. The longest path through dyed glass
    // is near its middle, with a pale caustic around the lower rim.
    float3 tint=mix(thin,.025f+.975f*dye,wet);
    float3 body=tint*(.829f*rear+.346f*indirect);
    body*=1.f-.33f*wall-.39f*f2;
    float3 gleam=ref*(.108f+.11f*wall+.79f*fres);
    float peak=max(direct.x,max(direct.y,direct.z));
    float3 sun=direct/(1.f+1.12f*peak);
    float3 glass=body*(1.f-.84f*fres)+gleam;
    if(ball){
        float focus=1.f-smoothstep(.026f,.186f,abs(nv-.544f));
        glass+=focus*saturate(-1.8f*n.z)*(.092f+.417f*dye)*volume;
    }
    glass+=float3(.23f,.267f,.259f)*(seam+.61f*bead)*(.54f+.46f*ref);
    return max(float3(.001f),glass)*ao+sun;
}

// Smoked glass on the receiver's four valves. The tube is drawn once.
// Follow a ray through a thin shell to two coaxial cylinders: a shallow
// cage and a much narrower heater. Changes in view angle move the winding
// behind the clips. There is no transparency sort or second scene image.
inline float3 receiverTube(Out in,float3 R,float nv,float ao,float width,float3 reflected){
    float2 xy=in.uv;
    float2 sight=in.local.xy;
    float invLen=rsqrt(max(.00001f,dot(sight,sight)));
    float2 eye=sight*invLen;
    float rise=clamp(in.local.z*invLen,-1.3f,1.3f);
    float height=in.local.w;
    float grazing=1.f-nv;
    float2 behind=eye*.923f+xy*.077f;
    behind*=rsqrt(max(.001f,dot(behind,behind)));
    float offset=dot(xy,float2(-behind.y,behind.x));
    float travel=max(.0f,dot(xy,behind));
    float footprint=clamp(width,.004f,.296f);
    float lip=smoothstep(-.25f,.036f,height)*(1.f-smoothstep(.989f,1.221f,height));
    float clear=smoothstep(-.048f,.064f,height)*(1.f-smoothstep(.951f,1.048f,height));
    float2 q=float2(offset,height-rise*travel);
    float steps=1.f-smoothstep(.087f,.291f,footprint);
    float cageZ=height-rise*(travel-sqrt(max(.0f,.516f-offset*offset)));
    float cage=1.f-smoothstep(.718f-footprint,.718f+footprint,abs(offset));
    float post=1.f-smoothstep(.016f,.047f+footprint,abs(abs(offset)-.577f));
    float bracket=1.f-smoothstep(.012f,.038f+footprint,abs(abs(cageZ-.5f)-.375f));
    float plate=1.f-smoothstep(.044f,.069f+footprint,abs(abs(q.y-.5f)-.358f));
    float outer=1.f-smoothstep(.67f,.91f,abs(offset));
    float3 well=float3(.019f,.0098f,.014f)+float3(.174f,.033f,.005f)*outer;
    well*=.36f+.64f*saturate(abs(q.y-.5f)*2.f);
    well+=float3(.046f,.049f,.055f)*plate*outer;
    float r=.306f;
    float chord=sqrt(max(.0f,r*r-offset*offset));
    float h=height-rise*(travel-chord);
    float2 coil=xy-behind*(travel-chord);
    // Anti-alias the wire before it falls below a pixel. Its average
    // emission is retained through minification, including the short can.
    float turns=7.f;
    float phase=h*turns-.15915494f*atan2(coil.y,coil.x+.00001f);
    float pitch=abs(fract(phase)-.5f);
    float line=1.f-smoothstep(.055f,.151f+min(.115f,footprint),pitch);
    float filament=mix(.187f,line,1.f-smoothstep(.032f,.154f,footprint));
    float enamel=1.f-smoothstep(r-footprint*.75f,r+footprint,abs(offset));
    float hot=smoothstep(.133f,.207f,h)*(1.f-smoothstep(.793f,.858f,h));
    float hRear=h-rise*chord*2.f;
    float2 returnLeg=coil-2.f*chord*behind;
    float rearPhase=hRear*turns-.15915494f*atan2(returnLeg.y,returnLeg.x+.00001f);
    float faint=1.f-smoothstep(.051f,.174f+min(.13f,footprint),abs(fract(rearPhase)-.5f));
    float core=hot*clear*enamel;
    float halo=exp2(-6.21f*offset*offset-10.f*(h-.5f)*(h-.5f))*lip;
    float light=core*(.7f+.3f*chord/r);
    float glow=halo*(.901f+.099f*clear);
    float3 ember=.64f*well+float3(.58f,.092f,.004f)*glow;
    ember+=float3(.182f,.046f,.002f)*core+float3(.87f,.192f,.015f)*core*faint*steps;
    ember+=float3(6.32f,2.07f,.333f)*light*filament;
    float guard=clear*max(post,bracket*cage)*steps;
    float3 iron=float3(.052f,.03f,.015f)+float3(.144f,.101f,.076f)*saturate(-offset);
    ember=mix(ember,iron+float3(.086f,.017f,.0f)*halo,guard*.921f);
    float cap=smoothstep(1.012f,1.398f,height)+.77f*(1.f-smoothstep(-.257f,-.018f,height));
    float3 silver=mix(float3(.014f,.014f,.021f),float3(.159f,.226f,.27f),saturate(R.z+.14f));
    ember=mix(ember,silver,cap);
    // Cold reflections from the open rear cover. The two off-axis strips
    // follow the glass curvature, even after the whole bank tips over.
    float slant=R.x+.212f*R.z;
    float back=smoothstep(.18f,.898f,.33f*R.z-R.y);
    float bar=1.f-smoothstep(.063f,.149f,abs(slant+.33f));
    float small=1.f-smoothstep(.011f,.033f+footprint,abs(slant+.109f));
    float roll=1.f-smoothstep(.021f,.143f,abs(R.z-.447f));
    float3 window=float3(.183f,.286f,.409f)*back*(.81f*bar+.85f*small+.67f*roll);
    float strip=smoothstep(.276f,.653f,R.z)*smoothstep(.43f,.97f,-R.y);
    window*=.375f+.625f*smoothstep(-.47f,.355f,R.z);
    window+=float3(.47f,.56f,.61f)*strip;
    float fres=grazing*grazing;
    float border=smoothstep(.67f,.994f,grazing);
    float glass=.081f+.672f*fres+.34f*cap;
    float3 base=reflected*(.099f+.132f*cap)+float3(.006f,.011f,.023f);
    float3 flare=(.316f+.521f*fres+.354f*cap)*window;
    float warm=1.f-smoothstep(.022f,.083f+footprint,abs(abs(offset)-.787f));
    flare+=float3(.411f,.122f,.032f)*(.46f*warm+.82f*border)*lip;
    // The getter coats only the dome, falling off towards the clamps.
    float lipShine=smoothstep(1.092f,1.158f,height)*(1.f-smoothstep(1.18f,1.37f,height));
    flare+=float3(.037f,.045f,.053f)*(bar+.11f)*lipShine;
    return (.77f+.23f*ao)*(base+(1.f-.77f*glass)*ember+flare);
}
// VentureHalls builds pairs of open roof lights, three trusses and
// pendant lamps. Evaluate a broad specular image of the actual apertures
// in local bay coordinates. The direct beam uses true shadow casters.
inline bool coveredBay(int number){
    return (number>=0&&number<=2)||number==4||number==6||number==8;
}
inline float3 bayReflection(float3 p,float3 R,float rough,int hall){
    bool pipes=hall==8;
    float3 roof=mix(float3(.273f,.144f,.076f),float3(.118f,.176f,.194f),smoothstep(-.5f,.51f,R.z));
    float3 tint=hall==2?float3(.128f,.329f,.317f):hall==0?float3(.369f,.226f,.109f):float3(.22f,.277f,.257f);
    float horizon=1.f-smoothstep(.01f,.43f+.43f*rough,abs(R.z));
    roof+=tint*horizon;
    if(R.z>.073f&&!pipes){
        float y=p.y-9.f-float(hall)*12.f;
        float height=max(0.f,5.52f-p.z);
        // Meet the sloping half reached by the ray.
        float side=sign(p.x*R.z+height*R.x);
        float h=(height-.3094f*side*p.x)/max(.037f,R.z+.3094f*side*R.x);
        float2 q=float2(p.x,y)+R.xy*h;
        float blur=.013f+rough*rough*(.587f+.14f*h);
        float slot=1.f-smoothstep(.986f-blur,1.143f+blur,abs(abs(q.x)-2.282f));
        float end=1.f-smoothstep(5.63f-blur,5.91f+blur,abs(q.y-6.f));
        float steel=abs(fract((q.y-.316f)/3.754f+.5f)-.5f)*3.754f;
        float truss=smoothstep(.016f,.141f+blur,steel);
        float rib=smoothstep(.018f,.091f+blur,abs(abs(q.x)-2.282f));
        float opening=slot*end*mix(truss*rib,1.f,.086f+.67f*rough);
        roof+=float3(1.61f,1.984f,2.46f)*opening*smoothstep(.096f,.42f,R.z);
    }
    return roof;
}
inline Pixel paintTown(Out in, constant Frame &f,
 texture2d_array<float> hi, texture2d_array<float> hn,
 texture2d_array<float> low,texture2d_array<float> ln,
 depth2d<float> closeMap, depth2d<float> cityMap, depth2d<float> movers,depth2d<float> streetMap,depth2d<float> skyMap,texture2d<float> letters,texture2d<float> mirror,
 texture2d<float> poster,texture2d<float> moviePrint) {
    float3 p=in.wp,c=in.color.rgb,ng=normalize(in.normal);
    float3 toEye=f.eyeTan.xyz-p;
    float z=-dot(toEye,f.directionAspect.xyz);
    float3 V=normalize(toEye),L=f.sunlight.xyz;
    float2 t=in.uv;
    uint kind=in.params&255;
    bool postal=(kind==32u);
    if(postal)kind=2u;
    float rough=float((in.params>>8)&255)/255,metal=float((in.params>>16)&255)/255;
    float2 d1=dfdx(t),d2=dfdy(t);
    float3 dp1=dfdx(p),dp2=dfdy(p);
    // UV footprint in one pixel. Keep the existing trilinear samples and fade
    // the fine detail as wood, asphalt or enamel recedes.
    float2 uvWidth=abs(d1)+abs(d2);
    float footprint=max(uvWidth.x,uvWidth.y);
    float ao=in.color.a,strength=1;
    float2 grad=0;
    bool mandarin=false,orchardSkin=false,wetCut=false;
    bool sail=in.params==0xc314u;
    bool twoSide=(kind==17||kind==21||kind==33u||kind==35u||sail);
    if(twoSide&&dot(ng,V)<0)ng=-ng;
    float outer=1.-(1.-smoothstep(-.3,1.45,p.y))*(1.-smoothstep(2.63,3.35,abs(p.x)))
                  *smoothstep(-5.71,-5.38,p.y)*f.world.y*(1-smoothstep(3.1,3.47,p.z));
    // Uniform guard follows drawSoda. Do not check room coordinates outside
    // its lifetime. The street shutter can still be seen before it opens.
    bool sodaActive=sodaRoomVisible(f);
    if(kind<12){
        float4 a,n;
        if(kind<3){
            a=hi.sample(tri,t,kind);n=hn.sample(tri,t,kind);
        }else{
            a=low.sample(tri,t,kind-3);n=ln.sample(tri,t,kind-3);
        }
        float l=dot(a.rgb,float3(.30,.59,.11));
        float contrast=1.0;
        if(kind==0){
            // Only the planed workshop floor has the full edge byte on Boards.
            // 01C runs across 00C. Turn its fibres to follow the long cuts,
            // keeping both sample sites and the original board joints.
            bool strip=(in.params>>24)==255u;
            float2 grainT=strip ? t.yx*float2(-.25f,.54f) : t*float2(5.,1.27);
            float3 scratches=hi.sample(tri,grainT,1).rgb;
            float2 fibres=hn.sample(tri,grainT,1).rg-.5;
            // bump uses T*x - B*y. Pull the slope back through the same UV transform.
            if(strip)fibres=fibres.yx*float2(-.54f,.25f);
            float stain=saturate((dot(scratches,float3(.28,.55,.17))-.19)*7.);
            c*=a.rgb/float3(.70,.49,.29);
            float grain=(strip ? .80f : 1.f)-.64f*smoothstep(.00075f,.006f,footprint);
            c*=mix(.788f,.69f+.55f*stain,grain);
            n.rg+=fibres*(.72f*grain);
            // Eight joints per repeat. Spread a subpixel line over the pixel
            // while retaining the width and dark centre of a nearby seam.
            float s=abs(fract(t.x*8.f+.5f)-.5f);
            float blur=clamp(4.f*uvWidth.x,.005f,.25f);
            float radius=max(.008f,blur);
            float joint=(1.f-smoothstep(radius-blur,radius+blur,s))*(.008f/radius);
            c*=1.f-.42f*joint;
            // Preserve the board joins, but let fine scratches recede at toy scale.
            float smoothWood=(1.f-smoothstep(.07f,.24f,abs(p.z)))*(1.f-smoothstep(-.33f,.09f,p.y))*f.world.y;
            strength=1.29f-.47f*smoothWood;contrast=1.31f-.29f*smoothWood;
            if(strip){
                // Workshop.cpp already encodes the walked boards in rough
                // and the narrow, unpolished lips in vertex occlusion. Let
                // the wax bridge small pits without filling the board joint.
                float path=saturate(7.f*(.696f-rough));
                float lip=1.f-in.color.a;
                float film=.591f-.103f*path+.24f*lip;
                a.a=mix(film,a.a,.155f+.208f*grain);
                strength*=1.f-.22f*path;
                // Workshop maps a strip of 86..96 source texels to each
                // 157.5 mm wide board. Let the late growth follow the dark
                // veins in that strip, across both bevels and broken pieces.
                // U and V shrink differently in a grazing view. Suppress the
                // lines before they beat against the real plank joints.
                float rate=dot(uvWidth,float2(532.f,16.f));
                float resolve=1.f-smoothstep(.124f,.433f,rate);
                float ring=t.x*491.f+stain*.286f+l*.824f+
                           .423f*fast::sin(17.21f*t.y+42.16f*t.x);
                float u=fract(ring)-.5f;
                float hollow=saturate(1.37f-7.58f*abs(u));
                float spring=resolve*(.23f-hollow);
                float burnish=saturate(.51f+2.79f*(l-.35f)+.411f*(stain-.24f));
                c*=1.f+float3(.147f,.192f,.257f)*spring;
                c+=float3(.007f,.013f,.023f)*burnish*(1.f-.72f*lip);
                n.r+=u*hollow*resolve*.284f;
                a.a=clamp(a.a+.17f*(.5f-burnish)-.16f*spring,.324f,.859f);
            }
            // Grain separates on the plank itself. The load starts exactly
            // under the player's feet, even on a corner of the timber patch.
            if(f.loft.z>.0f && f.loft.w<.29f && abs(in.local.z-1.579f)<.001f &&
               abs(in.local.x)<.785f && in.local.y> -2.787f && in.local.y< -1.406f){
                float2 d=in.local.xy-f.loft.xy;
                float root=length(d);
                float2 q=d*float2(1.19f,.819f);
                float theta=atan2(q.y,q.x+.000001f);
                float face=floor(theta*1.4323945f+.5f);
                float angle=face*.6981317f;
                float2 dir=float2(cos(angle),sin(angle));
                float u=max(.0f,dot(q,dir));
                float seam=dot(q,float2(-dir.y,dir.x));
                float wave=(fract(u*12.73f+face*17.687f)-.5f);
                float nick=sin(u*84.36f+face*1.76f)*.007f+wave*.012f+sin(face*2.13f+u*29.7f)*.019f;
                float drift=smoothstep(.003f,.047f,root);
                seam+=nick*drift;
                float branch=abs(seam-(u-.138f)*(.641f+.18f*sin(face*2.39f)));
                float cut=min(abs(seam),branch*1.51f+.023f*(1.f-smoothstep(.135f,.187f,u)));
                float halfWidth=.0022f+.0082f*(1.f-smoothstep(.0f,.47f,u));
                float aa=clamp(.52f*(length(dp1)+length(dp2)),.00062f,.015f);
                float gate=1.f-smoothstep(.581f*f.loft.z,.741f*f.loft.z+.002f,root);
                float edge=1.f-smoothstep(halfWidth,halfWidth+aa,cut);
                float fibre=1.f-smoothstep(halfWidth+.0004f,halfWidth+.0038f+aa,cut);
                float active=gate*(1.f-smoothstep(.0f,.29f,f.loft.w));
                c=mix(c,float3(.93f,.594f,.298f),active*.724f*max(.0f,fibre-edge));
                c=mix(c,float3(.131f,.059f,.026f),active*edge);
                ao*=1.f-.66f*active*edge;
            }
        }
        else if(kind==1){
            // A cut and the part torn from it use the same board coordinates.
            // Measure here, while the material ID is still flat over the quad.
            float3 plankArea=0.f;
            if(f.world.x<1.39f&&f.world.y>.5f)
                plankArea=abs(cross(dfdx(in.local.xyz),dfdy(in.local.xyz)));
            float2 grainT=t*float2(.63,3.86);
            float fibre=hi.sample(tri,grainT,0).g;
            float2 ridge=hn.sample(tri,grainT,0).rg-.5f;
            c*=a.rgb/float3(.42,.26,.15);
            float fade=smoothstep(.0012f,.014f,footprint);
            float fleck=mix(.44f+1.43f*fibre,.886f,.58f*fade);
            float slope=.48f-.29f*fade;
            strength=1.36f-.49f*fade;contrast=1.21f-.16f*fade;
            // Broad growth bands and a few more open pores in planed
            // furniture. The secondary fibre already bends over knots. It
            // also roughens the finish across the grain in the window light.
            float growth=clamp((fibre-.311f)*3.41f+(l-.216f)*2.43f,-.47f,.39f);
            float pores=(1.f-smoothstep(.119f,.229f,l))*(1.f-fade);
            a.a=clamp(a.a-.232f*growth+.148f*pores,.347f,.917f);
            c*=float3(.989f,1.013f,1.047f)+float3(.034f,.061f,.124f)*growth;
            c+=float3(.0f,.004f,.012f)*(1.f-pores);
            if(outer<1.f&&f.world.x<1.39f&&p.y<.74f){
                float shop=(1.f-outer)*(1.f-smoothstep(1.04f,1.39f,f.world.x))
                          *(1.f-smoothstep(.26f,.74f,p.y))*(1.f-smoothstep(2.56f,2.73f,abs(p.x)));
                // The scoop and its matching sliver share a 22/29 cm grain.
                // Measure UV area per surface area, independent of camera angle.
                // The original post and sill repeat at 46/83 cm instead.
                float uvArea=abs(d1.x*d2.y-d1.y*d2.x);
                float area2=max(1.e-24f,dot(plankArea,plankArea));
                float raw=smoothstep(25.f*area2,49.f*area2,uvArea*uvArea);
                // The secondary grain runs 3.86x faster along V. Let it merge
                // first, keeping the broader stain and the carved lip's tint.
                float blur=smoothstep(.0013f,.014f,max(.63f*uvWidth.x,3.86f*uvWidth.y));
                float line=clamp(fibre-.312f,-.198f,.187f)*(1.f-.82f*blur);
                fleck=mix(fleck,.908f+(.91f-.48f*raw)*line,shop);
                slope=mix(slope,(.364f-.19f*raw)*(1.f-.81f*blur),shop);
                c=mix(c,in.color.rgb,.32f*raw*shop);
                strength*=1.f-shop*(.16f+.22f*raw);
                contrast=mix(contrast,1.103f-.077f*fade-.131f*raw,shop);
                a.a=mix(a.a,.54f+.18f*raw,shop*(.24f+.44f*raw+.17f*blur));
                // Builder::flat drops the largest component of the face normal.
                // Its projected area / UV area is tile^2, even on the sloped
                // facets and while the matching offcut tumbles and shrinks.
                float projected=max(plankArea.x,max(plankArea.y,plankArea.z));
                bool post=abs(projected-.048841f*uvArea)<.00062f*uvArea;
                // The soda shutter's lower teak rail shares the .29 repeat,
                // but the real stock (and the matching sliver) lies within
                // 58.5 mm of the sill plane. Keep the east-track rail intact.
                bool sill=abs(projected-.084100f*uvArea)<.00084f*uvArea&&
                          abs(in.local.y)<.059f&&abs(p.x)<1.72f&&p.y>-.87f;
                // ChimeArt uses dawn only on the short pale fingers left
                // by a bite and the torn foot of the falling upper part.
                bool peg=abs(projected-.029929f*uvArea)<.00038f*uvArea;
                if(post||sill||peg){
                    // The stock runs up the post and along X on the sill.
                    // One bowed growth line wraps all the way across the chip.
                    // Leave the tooth grooves to Carve's normals, AO and dye.
                    float3 q=sill?in.local.xyz:in.local.zxy;
                    float pitch=sill?1.f:1.47f;
                    float ring=(q.z*(74.f+164.f*q.y)+q.y*(46.f-97.f*q.y)
                                +q.x*(1.72f+4.91f*q.z))*pitch;
                    float span=footprint*(sill?.29f:peg?.173f:.221f)*pitch;
                    float resolve=1.f-smoothstep(.0011f,.0048f,span);
                    float vein=abs(fract(ring)-.5f);
                    float late=.2125f-saturate(1.35f-8.f*vein);
                    float split=shop*raw;
                    float3 sap=in.color.rgb*float3(.999f,.945f,.849f);
                    sap*=1.f+float3(.103f,.156f,.191f)*(late*resolve);
                    c=mix(c,sap,.93f*split);
                    fleck=mix(fleck,.984f+.24f*line,split);
                    a.a=mix(a.a,.837f,split);
                    strength*=1.f-.58f*split;
                }
            }
            c*=fleck;
            n.rg+=slope*ridge;
        }
        else if(kind==2){
            float chips=smoothstep(.48,.78,l);
            c=mix(c*(.31+l*1.49),float3(.76,.54,.33),chips);
            float4 wear=low.sample(tri,t*1.33,7);
            float exposed=smoothstep(.054,.22,wear.r-wear.g)*.83;
            c=mix(c,wear.rgb*1.23,exposed);strength=1.0;
            if(f.biteLight.z>=1.f&&(in.params&0xffffffu)==0x8402u&&
               p.x>2.528f&&p.x<5.79f&&p.y> -5.45f&&p.y<.319f&&p.z<2.96f){
                // A baked coat on the shutter strips and pressed citrus sign.
                // Use the two existing stains, leaving islands of rust in a
                // smoother film. Keep the paint coherent across tiny ridges.
                float3 dye=in.color.rgb;
                bool teal=dye.g>dye.r+.151f&&dye.b>.265f;
                bool citrus=dye.r>.677f&&dye.b<.52f;
                if(teal||citrus){
                    float fine=1.f-smoothstep(.003f,.039f,footprint);
                    float chip=max(chips,exposed)*(.41f+.59f*fine);
                    float pit=smoothstep(.39f,.83f,chip+.17f*in.local.w);
                    float3 iron=mix(float3(.354f,.167f,.088f),float3(.713f,.411f,.207f),chips);
                    float3 coat=dye*(.969f+clamp(l-.438f,-.226f,.147f)*(.27f+.38f*fine));
                    if(citrus)coat*=float3(1.021f,.934f,.768f);
                    c=mix(coat,iron,pit*(teal?.71f:.426f));
                    strength=.131f+.225f*fine+.318f*pit;
                    a.a=.358f+.083f*(1.f-fine)+.391f*pit;
                }
            }
        }
        else if(kind==3){
            float3 aggregate=a.rgb/float3(.55,.49,.42);
            strength=1.35f;
            if(in.params==0x9e03u){
                // Decor's flowerpot and Pottery's two loose arcs. Both keep
                // -height/.4 on the belly, even with a new pivot on the lip.
                // Show the potter's pull in the clay, not quartz paving.
                float mark=clamp(l-.493f,-.175f,.153f);
                float turn=t.y*(32.f+2.6f*t.y)+.28f*mark;
                float band=.435f-saturate(1.32f-3.77f*abs(fract(turn)-.5f));
                float keep=1.f-smoothstep(.0032f,.013f,uvWidth.y);
                float slip=mark*.59f+band*(.094f*keep);
                aggregate=float3(1.021f,.994f,.967f)+float3(.76f,1.05f,1.22f)*slip;
                strength=.29f+.16f*keep;
                a.a=.731f-.21f*mark;
            }
            // The .80 apron and .89 stone() paving are built in world
            // coordinates. Ignore posed pieces and the vertical faces.
            if((in.params==0xcc03u||in.params==0xe203u)&&ng.z>.68f&&
               p.y>=-.023f&&p.y<=24.5f&&abs(p.x)<6.74f&&all(abs(p-in.local.xyz)<.0005f)){
                float h=p.z+.145f*clamp(p.y-1.1f,0.f,19.f)+.025f*saturate(2.f*p.y);
                float path=(1.f-smoothstep(.136f,.172f,abs(h)))*smoothstep(.68f,.89f,ng.z);
                float fade=smoothstep(.0012f,.0076f,footprint);
                // The two pale paints use stone() too. Keep wear in the
                // valleys, but don't let a quartz chip bleach out the edge.
                float paint=smoothstep(.81f,.86f,in.color.r);
                float3 grain=clamp(aggregate-1.f,-.38f,.31f);
                float scuff=saturate(4.2f*(.463f-l));
                float3 slab=1.f+grain*(.747f-.24f*fade-.174f*paint);
                slab*=1.f-paint*(.053f+.126f*scuff);
                aggregate=mix(aggregate,slab,path);
                strength*=1.f-path*(.28f+.21f*fade+.18f*paint);
                a.a=max(a.a,.339f*path);
            }
            c*=aggregate;
        }
        else if(kind==4){
            float3 lime=a.rgb/float3(.72f,.61f,.47f);
            strength=1.04f;
            if(sodaActive&&p.x>2.74f&&p.x<5.78f&&p.y> -5.44f&&p.y<-.268f){
                // SodaInterior's cement octagons, their repair and the green
                // keys. The real bevel already carries wear in vertex AO.
                // Keep those joints dry and allow a worn, finer centre to
                // catch a broad reflection of the raised shutter.
                if((in.params==0xba04u||in.params==0xaa04u)&&abs(p.z)<.002f&&ng.z>.91f){
                    float edge=saturate(3.85f*(1.f-in.color.a));
                    float pores=saturate(7.f*(.592f-l));
                    float wear=(1.f-edge)*(1.f-.58f*pores);
                    float nearGrain=1.f-smoothstep(.0016f,.014f,footprint);
                    lime=1.f+clamp(lime-1.f,-.31f,.26f)*(.48f+.26f*nearGrain);
                    strength=.18f+.26f*nearGrain+.25f*edge;
                    a.a=.531f-.27f*wear+.109f*edge;
                    n.b=mix(n.b,1.f,.31f*wear);
                }else if(in.params==0xd604u&&p.x>5.74f&&ng.x<-.9f){
                    // The sliced lemon is painted directly onto limewash.
                    // Retain its continuous texture, temper the chalk in the ink.
                    lime=1.f+.56f*clamp(lime-1.f,-.33f,.25f);
                    strength=.63f;
                }
            }
            c*=lime;
        }
        else if(kind==5){
            // Worn steel. Keep the broad stains and limit isolated bright
            // pits on the nut flats, especially when a whole face is tiny.
            float fade=smoothstep(.002f,.026f,footprint);
            c*=1.058f+clamp(l-.227f,-.103f,.084f)*(2.77f-1.32f*fade);
            strength=1.09f-.51f*fade;
            a.a=mix(a.a,.46f,.32f+.29f*fade);
            if(in.params==0xa96705u){
                // Section.inc gives the cut centre .643 AO, the burr .99.
                // Pick that edge up in grazing light, even on a turning chip.
                float burr=smoothstep(.782f,.976f,in.color.a);
                c*=mix(float3(.837f,.806f,.784f),float3(1.03f,1.055f,1.09f),burr);
                a.a=.808f-(.332f-.13f*fade)*burr;
                strength*=.61f-.31f*burr;
            }
        }
        else if(kind==6){
            // Bark has a much longer bright tail than the other materials.
            // Keep the pale ridge, soften the hot dots in a distant crown,
            // and leave cool lichen in the deeper occluded fissures.
            float fade=smoothstep(.0011f,.016f,footprint);
            float3 grain=a.rgb/float3(.39f,.37f,.31f);
            grain-=max(grain-1.126f,0.f)*(.48f+.23f*fade);
            float moss=(1.f-smoothstep(.46f,.89f,n.b))*(1.f-.65f*fade);
            grain*=1.f+float3(-.141f,.113f,.091f)*moss;
            c*=mix(grain,float3(.879f,.802f,.687f),.224f*fade);
            strength=1.041f-.378f*fade;
        }
        else if(kind==7){
            // The rounded tiles carry a dusty crest and a darker trough.
            // A broad, low sheen is retained on the near roofs. Fade the
            // photographed relief before it aliases against the real rolls.
            float fade=smoothstep(.0012f,.022f,footprint);
            float trough=saturate(2.71f*(.478f-l)+.94f*(1.f-n.b));
            float dust=saturate(7.34f*(l-.454f))*(1.f-trough);
            float3 tile=a.rgb/float3(.54f,.535f,.49f);
            tile*=1.f+float3(-.082f,-.031f,.019f)*trough;
            tile+=float3(.043f,.037f,.031f)*dust;
            c*=mix(tile,float3(.872f,.881f,.931f),.17f*fade);
            a.a=mix(a.a,.579f+.203f*trough-.152f*dust,.694f);
            strength=.89f-.372f*fade;
        }
        else if(in.params==0xff00ff08u){
            // GroveLand's matte lawn. Keep the existing soil grain and real
            // shadows. The painted turf supplies the local hue.
            float grain=clamp((l-.25f)*2.17f,-.24f,.18f);
            float detail=1.f-.56f*smoothstep(.0014f,.009f,footprint);
            c*=1.f+grain*detail;
            strength=.21f+.265f*detail;
        }
        else if(kind==8){
            if(in.params==0xe008u||in.params==0xd608u||
               (in.params==0xdd08u&&c.g<.67f*c.r)){
                // Porous break, unglazed backing and the stained inside of
                // the flowerpot. The grass and wet beach use a greener mix.
                float grit=clamp(2.24f*(l-.263f),-.26f,.127f);
                float cut=in.params==0xe008u?1.f:0.f;
                c*=1.f+grit*(.66f-.45f*smoothstep(.002f,.019f,footprint));
                c*=mix(float3(.936f,.897f,.857f),float3(1.f,1.035f,1.079f),cut);
                strength=.46f+.18f*cut;
                a.a=.612f;
            }else c*=a.rgb/float3(.35,.29,.24);
        }
        else if(kind==9){
            float3 brick=a.rgb/float3(.66f,.61f,.55f);
            float joint=1.f-smoothstep(.587f,.961f,n.b);
            float chalk=saturate(4.86f*(l-.531f));
            float keep=1.f-smoothstep(.0017f,.018f,footprint);
            brick-=.49f*max(brick-1.079f,0.f);
            brick*=1.f+float3(.054f,-.014f,-.057f)*(1.f-joint)*(1.f-chalk);
            brick+=float3(.021f,.041f,.057f)*chalk;
            c*=brick;
            ao*=1.f-.147f*joint*keep;
            strength=.621f+.331f*keep;
        }
        else if(kind==10)c=mix(c*(.34+l*1.24),a.rgb*1.12,smoothstep(.04,.23,a.r-a.g));
        else if(kind==11){
            // 11C carries both pale stones and the long, dark fissures.
            // 11R.g is high in the fissures. Keep those cuts legible as
            // the grain and its normal recede over ~0.6 to 4.5 texels/pixel.
            float fade=smoothstep(.0006f,.008f,footprint);
            float grain=.417f-.277f*smoothstep(.00055f,.0044f,footprint);
            float seam=saturate(6.f*(a.a-.5f*l)-4.f);
            float3 base=float3(.355f,.352f,.331f);
            float3 gravel=a.rgb-base;
            gravel-=.49f*max(gravel-.041f,float3(0.f));
            c*=(base+gravel*mix(grain,.64f-.29f*fade,seam))/float3(.42f,.411f,.4f);
            // Street's 4.10 m, .78 rough wearing course. The second layer
            // uses the very same stone as the pavement. Average its grit over
            // twice the footprint, leaving the primary fissures at full detail.
            bool lane=in.params==0xc60bu;
            float filterWidth=lane?1.442f:.721f;
            float wear=low.sample(tri,t*.721f+float2(.137f,.261f),0,
                                  gradient2d(d1*filterWidth,d2*filterWidth)).g;
            if(lane||in.params==0xd60bu){
                // The concrete sample's green mean is .332. Retain its
                // broad discolouration and expose more aggregate where
                // passing wheels have worn the original pitch smooth.
                float fleck=clamp(wear-.332f,-.119f,.124f);
                float wash=(lane?.907f:.881f)+fleck*(.69f-.31f*fade);
                float2 q=in.local.xy;
                float radial=abs(q.x);
                float lower=smoothstep(23.1f,25.93f,q.y);
                float width=3.11f+.812f*lower;
                float verge=1.f-smoothstep(width+.021f,width+.37f,radial);
                float stretch=smoothstep(.98f,2.8f,q.y)*(1.f-smoothstep(59.f,61.f,q.y));
                stretch*=verge*(1.f-smoothstep(17.91f,19.53f,q.y)+lower);
                float gutter=smoothstep(width-.63f,width,radial)*stretch;
                float bend=.132f*fast::sin(q.y*.41f)+.61f*fleck;
                float rut=abs(abs(radial-(1.63f+.37f*lower)+bend)-.719f);
                float path=(1.f-smoothstep(.026f,.283f,rut))*(1.f-seam)*stretch;
                float tar=saturate(.317f+4.49f*fleck+.29f*seam);
                c*=wash*mix(float3(.953f,.999f,1.067f),float3(.824f,.875f,.924f),gutter);
                c*=1.f-.094f*path*(.417f+.583f*tar)-.074f*seam;
                // A broken satin strip at the curb. Never cover the cracks
                // or paint an unbroken pair of tracks across the junction.
                a.a=mix(a.a,.256f+.131f*fade,saturate(.721f*path+.98f*gutter*tar));
                a.a=max(a.a,.324f+.071f*fade);
            }else c*=.66f+.64f*wear;
            strength=1.1f*grain;
        }
        uint profile=in.params>>24u;
        if((kind==4u||kind==9u)&&profile>0u&&profile<=22u){
            // Unwrap elevation from the original wall UV, never world Z.
            // Both sides of a break retain the water mark as they tip.
            // FinishArt::wall gives one profile to a complete facade.
            bool street=profile>=14u&&profile<=18u;
            bool base=profile>=21u;
            uint style=street?profile-13u:profile-1u;
            float tile=street?3.3f:profile==19u?2.54f:(style%2u?2.95f:3.48f);
            float floors=style<6u?2.f:style<9u?3.f:float(style-4u);
            float height=profile==19u?17.814f:floors*2.934f+.21f;
            if(street)height=style%3u==1u?5.92f:style==2u?3.11f:8.73f;
            if(base){
                tile=profile==21u?2.79f:1.95f;
                height=profile==21u?.7185f:.595f;
            }
            float z0=-t.y*tile;
            float plaster=kind==4u?.509f:.491f;
            float grit=clamp((l-plaster)*2.59f,-.436f,.374f);
            float broad=abs(t.x)*5.89f+.087f*t.y;
            float rill=abs(fract(broad+.207f*grit)-.5f);
            float detail=1.f-smoothstep(.021f,.095f,footprint);
            float rain=saturate(1.21f-4.78f*rill)*detail;
            float drip=(.157f+.287f*rain-.217f*grit);
            float edge=height-z0;
            float eave=1.f-smoothstep(.019f,.352f+drip,edge);
            float low=base?.103f:.81f;
            float stain=1.f-smoothstep(low-.12f,low+.056f+drip,z0);
            float damp=saturate(stain*(.56f+.37f*rain-.49f*grit));
            c*=1.f-float3(.211f,.139f,.076f)*damp;
            c*=1.f-(.052f+.074f*rain)*eave;
            ao*=1.f-eave*(base?.204f:.281f);
            strength*=.87f+.09f*detail;
        }
        if(in.params==0xff008e01u||in.params==0xff00e203u||
           in.params==0xff518e05u||in.params==0xff478e05u){
            // Harbor.cpp. Below the tide line the same planks darken,
            // above it the salt dries to a pale irregular band. Read the
            // texture already in hand. No decal on top of a broken pier.
            float stain=(kind==1u?.216f:kind==3u?.339f:.226f)-l;
            float level=p.z+16.84f-clamp(1.94f*stain,-.162f,.197f);
            float damp=1.f-smoothstep(.083f,.562f,level);
            float salt=1.f-smoothstep(.037f,.164f,abs(level-.421f));
            float dry=saturate(1.f-1.671f*abs(ng.z));
            c*=1.f-damp*float3(.331f,.229f,.159f);
            c=mix(c,float3(.716f,.711f,.579f),salt*dry*.307f);
            if(kind==5u){
                float oxide=smoothstep(.024f,.087f,stain)*(1.f-smoothstep(.017f,.085f,footprint));
                c=mix(c,float3(.477f,.231f,.119f),oxide*.677f);
                metal*=1.f-.509f*oxide;
                a.a+=.37f*oxide;
            }
            a.a=mix(a.a,.139f+.08f*stain,.817f*damp);
        }
        c=(c-in.color.rgb*.56)*contrast+in.color.rgb*.56;
        ao*=mix(.53,1.f,n.b);
        rough=clamp(rough+(a.a-.54)*.64,.16,.98);
        grad=n.rg*2-1;
    }else if(kind==13||kind==14||kind==15||kind==19||kind==23){
        float baseRough=rough,baseMetal=metal;
        // GroveArt's rolling peel and the tiny fruit on the trees share Skin.
        // Test local radius against height and latitude. The far mesh bakes
        // propSize before posing, the near mesh keeps its unit cage.
        if(kind==19u){
            float arc=.32f*t.y;
            mandarin=in.params==0x9e13u && c.b<.088f &&
                     dot(in.local.xy,in.local.xy)+arc*arc>in.local.z+.176f*t.y-.26f;
            // Exclude the golden pastry with the same skin roughness.
            orchardSkin=in.params==0x8913u||in.params==0x8b13u||in.params==0x8e13u||
                        in.params==0x8413u||in.params==0x6e13u||in.params==0x7713u||
                        in.params==0x8213u||in.params==0x6a13u||
                        (in.params==0x6f13u&&in.color.g<.678f);
            wetCut=in.params==0xad13u||in.params==0x6013u;
        }
        float2 markUV=t;
        if(mandarin){
            // Keep the broken colour attached across the nine raised lobes.
            float3 q=in.local.xyz;
            markUV=.48f*float2(q.x+.62f*q.y,q.z-.42f*q.y+.28f*q.x*q.y);
        }
        float4 marks=low.sample(tri,markUV,5);
        float grime=0.f;
        if(kind!=15u&&kind!=19u)
            grime=dot(low.sample(tri,t*.71f,2).rgb,float3(.3333f));
        float wear=dot(marks.rgb,float3(.3,.58,.12));
        strength=kind==19?.5:.18;
        if(kind==13u){
            float3 q=in.local.xyz;
            float2 pat=float2(q.x+.773*q.y-.16*q.z,q.z+.41*q.y-.33*q.x);
            float4 grains=low.sample(tri,pat*3.61+float2(.342,.761),5);
            float4 pits=low.sample(tri,pat*1.37+float2(.319,.126),5);
            float fleck=dot(grains.rgb,float3(.33,.58,.09));
            float stain=dot(pits.rgb,float3(.33,.58,.09));
            float rim=in.local.w;
            float loss=.49*fleck+.36*wear+.15*stain+.13*rim;
            float chip=smoothstep(.322,.361,loss);
            float border=smoothstep(.296,.349,loss)-chip;
            float streaks=smoothstep(.279,.335,grime)*.64;
            float damage=saturate(chip+streaks);
            c*=.281+1.03*grime+1.01*wear+.91*stain;
            c*=.866+.134*saturate(3.55*grains.r);
            c=mix(c,float3(.318,.172,.085),border*.86);
            c=mix(c,float3(.765,.677,.533)*(.68+1.39*fleck),damage);
            metal=mix(metal,.64,damage);
            rough=clamp(rough+.75*(stain-.21)+.49*(wear-.18)-damage*.157,.22,.83);
        }else if(kind==23u){
            // The printed lightning and roof stripes sit on the enamel.
            // Keep ink grain without cutting bright holes down to metal.
            c*=clamp(.973f+.38f*(wear-.234f)+.30f*(grime-.236f),.894f,1.026f);
            metal*=.5f;
            rough=max(baseRough,.61f);
            strength=.089f;
        }else if(kind==14u){
            // Leave a continuous highlight on the rolled brass and chrome.
            float fade=smoothstep(.002f,.024f,footprint);
            float scuff=clamp(.87f*(grime-.236f)+.21f*(wear-.234f),-.09f,.094f);
            // The turned rings are unwrapped around U. Tarnish collects
            // against the dark foot, with a cooler strip of polished alloy
            // where the raised lip catches the sky. Retain the two samples
            // shared by the other metal finishes.
            float alloy=saturate(5.47f*(c.r-c.g)-.37f);
            float patina=saturate(.18f-5.12f*scuff+.68f*(1.f-ao))*alloy;
            float rate=uvWidth.y*139.f+uvWidth.x*2.13f;
            float line=saturate(1.47f-3.67f*rate)*
                       (.254f-saturate(1.31f-6.38f*abs(fract(t.y*139.f+2.13f*t.x)-.5f)));
            c*=1.079f+scuff*(1.f-.43f*fade)+.089f*line;
            c*=1.f+float3(-.17f,-.057f,.068f)*patina;
            rough=clamp(max(baseRough,.264f+.086f*fade)+.124f*patina-.083f*line,.242f,.922f);
            strength=.151f-.082f*fade;
        }else if(kind==15){
            // Rubber is a diffuse grey bloom over a darker compound. Let
            // the scuffed surface go satin on the tread and keep the edge
            // legible in shadow without making it look like painted iron.
            float dust=smoothstep(.172f,.346f,wear);
            float scale=1.f-.64f*smoothstep(.003f,.057f,footprint);
            c*=1.014f+clamp(wear-.233f,-.086f,.099f)*scale;
            c+=float3(.026f,.022f,.017f)*dust*saturate(1.f-in.color.r*1.37f);
            rough=clamp(baseRough+.157f*(.41f-dust)*scale,.487f,.936f);
            strength=.099f+.068f*scale;
        }
        else if(mandarin){
            // Preserve the wax reflection. Cool skylight reaches the shoulder
            // while the underside rolls away from the ambient fill.
            float pore=clamp((wear-.234f)*max(.27f,.86f-2.64f*footprint),-.038f,.043f);
            float cheek=dot(in.local.xyz-float3(0,0,.433f),float3(.083f,-.093f,.198f));
            c=mix(c,float3(1.f,.522f,.082f),.76f);
            c*=float3(.985f+.79f*pore,1.f+cheek+1.12f*pore,1.f+pore);
            rough=.575f+.41f*pore;
            ao*=saturate(.894f+.167f*ng.z);
        }else if(orchardSkin||wetCut){
            // The flutes and their colouring are modelled. Put a broken
            // wax sheen across them without sprinkling grey dots on the skin.
            float fine=1.f-smoothstep(.012f,.093f,footprint);
            float pore=clamp(wear-.231f,-.112f,.137f);
            float valley=1.f-smoothstep(.67f,.997f,in.color.a);
            c*=1.f+fine*pore*.43f-valley*.072f;
            rough=(wetCut?.393f:.521f)+.061f*valley+fine*pore*.69f;
            strength=.091f+.271f*fine;
        }else c*=.84+wear*.69;
        grad=ln.sample(tri,t,5).rg*2-1;
        if(in.params==0x8e13u||in.params==0x8913u){
            // The rolling mandarin unwraps five repeats, the two pumpkins
            // three and four. An integer count of dimples closes each seam.
            // Offset the oil glands using the original stain. They affect
            // the wax lobe more than the colour of the fruit.
            float detail=1.f-smoothstep(.005f,.026f,footprint);
            float2 cell=fract(t*float2(17.f,21.f)+float2(wear*1.61f,marks.r*2.31f))-.5f;
            float dimple=saturate(1.f-8.617f*dot(cell,cell));
            float oil=(dimple-.182f)*detail;
            float peel=in.params==0x8e13u?1.f:.67f;
            grad=grad*.44f+cell*dimple*(1.31f*peel*detail);
            c*=1.f-float3(.062f,.139f,.101f)*(oil*peel);
            rough=clamp(rough+.131f*oil*peel,.388f,.694f);
        }else if(in.params==0x8b13u){
            // Merchandise's skin winds twice around the stalk. Follow
            // the five green stripes already present on each melon.
            float arc=t.x*2.5f+.057f*fast::sin(13.2f*t.y)+.288f*(wear-.233f);
            float ripple=abs(fract(arc)-.5f);
            float detail=1.f-smoothstep(.022f,.122f,footprint);
            float flute=(.221f-saturate(1.28f-7.19f*ripple))*detail;
            c*=1.f+float3(.29f,.178f,.237f)*flute;
            rough=clamp(rough-.067f-.0798f*flute,.349f,.641f);
            grad*=.39f;
        }
        if(kind==13u){
            grad+=.33*(ln.sample(tri,t*3.44,5).rg*2-1);strength=.39;
            // shell() encodes edge curvature in local.w. Keep the wear on
            // rolled edges. The stamped lightning has its own material.
            float flatCoat=1.f-smoothstep(.23f,.75f,in.local.w);
            float fill=flatCoat*(.38f+.36f*smoothstep(.0016f,.029f,footprint));
            c=mix(c,in.color.rgb*.962f,fill);
            metal=mix(metal,baseMetal,fill);
            rough=mix(rough,clamp(baseRough+.064f,.34f,.83f),fill);
            strength*=1.f-.83f*fill;
            if((in.params&0xffffffu)==0x218b0du){
                // The two halves of the little oxide case. Heroes::caseSkin
                // reduces the rolled edge byte to 36 percent. Expose a thin
                // crescent of primer, then bare brass, on the highest parts
                // of that roll. Both follow the lid, including during a bite.
                float3 q=in.local.xyz;
                float3 px=abs(dfdx(q))+abs(dfdy(q));
                float w=max(px.x,max(px.y,px.z));
                float nearPaint=1.f-smoothstep(.00039f,.0026f,w);
                float shoulder=smoothstep(.119f,.311f,in.local.w);
                float drag=dot(q,float3(37.f,-21.f,84.f));
                float score=abs(fract(drag+.107f*grime+.17f*wear)-.5f);
                float scratch=saturate(1.24f-12.1f*score)*nearPaint;
                float nick=shoulder*(.19f+2.51f*wear+.87f*(grime-.228f)+.308f*scratch);
                float ridge=smoothstep(.695f,.914f,nick);
                float bare=smoothstep(.874f,1.073f,nick);
                // At a distance the bevel can cover less than one pixel.
                // Keep a narrow, warm edge without a string of hot dots.
                float patina=.36f+.64f*nearPaint;
                c=mix(c,float3(.955f,.627f,.397f),patina*.618f*(ridge-bare));
                c=mix(c,float3(.972f,.798f,.551f),patina*.907f*bare);
                metal=mix(metal,.645f,patina*bare);
                rough=mix(rough,.428f+.103f*(1.f-nearPaint),ridge);
                strength*=.69f+.19f*nearPaint;
            }
        }
    }else if(kind==22u){
        wetCut=in.params==0x5b16u||in.params==0x4316u;
        if((in.params>>24u)==221u){
            // Pressed shop tiles. Four quarters share a russet blossom
            // where the grout meets. Re-use the stone's pores under the
            // glaze, then shrink the painted bevel with the pixel footprint.
            float2 cell=fract(in.local.xy*float2(1.f/.84f,14.f/12.f))-.5f;
            float2 corner=.5f-abs(cell);
            float radius=length(corner);
            float edge=min(corner.x,corner.y);
            float aa=clamp(footprint*.51f,.0017f,.046f);
            float relief=1.f-smoothstep(.008f,.047f,footprint);
            float line=1.f-smoothstep(.0021f,.006f+aa,abs(edge-.037f));
            float arc=1.f-smoothstep(.003f,.009f+aa,abs(radius-.162f));
            float petal=length(corner-float2(.072f,.072f));
            float heart=1.f-smoothstep(.044f-aa,.049f+aa,radius);
            float leaf=(1.f-smoothstep(.042f-aa,.046f+aa,petal))*(1.f-heart);
            float pool=1.f-smoothstep(.009f,.028f+aa,edge);
            float3 pores=low.sample(tri,t*.62f,1).rgb;
            float pits=pores.g-.51f;
            float rub=relief*saturate(.88f+pits*.63f);
            c*=1.f+.212f*pits-.164f*pool;
            c=mix(c,float3(.204f,.381f,.319f),rub*max(.53f*line,.81f*arc));
            c=mix(c,float3(.774f,.316f,.178f),rub*leaf);
            c=mix(c,float3(.977f,.751f,.385f),rub*heart);
            rough=rough+.217f*pits+.067f*pool-.048f*leaf;
            grad=(ln.sample(tri,t*.62f,1).rg-.5f)*.28f+
                    step(corner,corner.yx)*sign(cell)*float2(.071f,-.071f)*pool*relief;
        }else if(in.params==0x5b16u){
            // The radial faces of the six/eight live wedges meet at O.
            // Stretch the juice sacs outwards. No screen noise or lookup.
            float3 q=in.local.xyz;
            float r2=dot(q,q);
            float inv=rsqrt(max(.019f,r2));
            float radius=inv*r2;
            float lat=q.z*inv;
            float arc=lat*(6.76f+2.58f*lat*lat);
            float keep=saturate(1.58f-18.f*footprint*inv)*smoothstep(.021f,.104f,r2);
            float2 cell=fract(float2(arc+.39f*radius,radius*2.73f-.346f*arc))-.5f;
            float bead=saturate(1.f-4.f*dot(cell,cell));
            float pulp=(bead-.393f)*keep;
            c*=1.f+float3(.066f,.196f,.153f)*pulp;
            rough=.394f-.146f*pulp;
            // Tangent to the radial membrane in Builder::flat's Y,-Z plane.
            grad=float2(q.z,q.y)*inv*(.39f*cell.x*bead*keep);
        }else if(in.params==0x4316u){
            // An airborne drop or the thin juice band at the rim.
            rough=.298f+.119f*smoothstep(.013f,.119f,footprint);
        }else if(in.params==0x7716u){
            if(c.r>.68f){
                // Pale, dry pith between the wax and the wet cut.
                rough=.705f;
                c*=float3(.978f,.972f,.951f);
            }else if(sodaActive&&p.x>2.74f&&p.x<5.78f&&p.y> -5.44f&&p.y<-.268f&&
                     p.z>.14f&&p.z<.723f&&c.g>c.r+.16f&&c.b>.36f){
                // Two courses of glazed wall tiles. A pool of darker glaze
                // catches the doorway along the actual rolled lip.
                float lip=saturate((1.f-in.color.a)*4.55f);
                c*=1.f-lip*float3(.14f,.084f,.031f);
                rough=.436f-.128f*lip+.113f*smoothstep(.003f,.036f,footprint);
            }
        }else if(in.params==0x1e5416u){
            // The button and broken arc have the same local axis. Only the
            // raised rim wears back to a warmer, paler red, away from the holes.
            float d=dot(in.local.xy,in.local.xy);
            float lip=smoothstep(.000172f,.000282f,d)*smoothstep(.0037f,.0065f,in.local.z);
            float wear=lip*saturate(.53f+21.f*in.local.x-16.f*in.local.y);
            float2 pitch=abs(dfdx(in.local.xy))+abs(dfdy(in.local.xy));
            float detail=1.f-smoothstep(.00039f,.00192f,max(pitch.x,pitch.y));
            float2 drag=float2(in.local.x+.441f*in.local.y,in.local.y-.324f*in.local.x);
            float2 scar=abs(fract(drag*float2(118.f,163.f)+.13f)-.5f);
            float nick=saturate(1.431f-5.16f*scar.x-2.77f*scar.y);
            float rub=saturate(.47f*wear+detail*lip*nick*(.37f+.52f*wear));
            c=mix(c,float3(1.f,.571f,.367f),rub);
            c=mix(c,float3(1.f,.836f,.587f),smoothstep(.496f,.904f,rub));
            rough=.419f-.118f*lip+.115f*rub;
        }else if(in.params==0x1c6316u&&in.color.r>.82f&&in.color.b<.28f){
            // Pencils are hexagonal, sharpened along local X. A varnished
            // centre survives between the bare raised corners. The cropped
            // stub uses the same radius, with a slightly lower axis.
            float2 crossSection=in.local.yz-float2(0.f,.0077f);
            float ridge=smoothstep(.000042f,.000055f,dot(crossSection,crossSection));
            float drag=dot(in.local.xyz,float3(11.f,419.f,-374.f));
            float span=fwidth(drag);
            float streak=saturate(1.f-5.91f*abs(fract(drag)-.5f))*(1.f-smoothstep(.19f,.56f,span));
            c=mix(c,float3(.983f,.838f,.556f),ridge*(.38f+.4f*streak));
            rough=.352f+.131f*ridge+.086f*streak;
        }else if(in.params==0x087016u||in.params==0x0a5816u){
            // The two small pressed teeth have a dark foot, broad flat and
            // rounded cutting edge. Keep the recess in the direct beam too.
            float root=saturate((.98f-in.color.a)*2.19f);
            c*=1.f-float3(.159f,.21f,.24f)*root;
            rough=max(rough,.401f+.124f*root+.089f*smoothstep(.004f,.04f,footprint));
        }else if(linedPane(in.params)){
            // The insert in the back of a deep reveal. Keep the original
            // pale room tint, but let the sill and frame shade the edges.
            float3 page=printField(t);
            float clear=revealWeight(page.xy,footprint);
            c*=.755f+.13f*page.y+.09f*clear;
            ao*=.532f+.468f*clear;
            rough=.303f+.129f*(1.f-clear)+.081f*smoothstep(.023f,.116f,footprint);
        }else if((in.params&0xffffffu)==0x004f16u&&
                 (in.params>>24u)>=64u&&(in.params>>24u)<128u){
            // Cobalt under the glaze on a washstand basin or urn. Height
            // follows the wheel-thrown profile, including after detachment.
            float h=-.51f*t.y;
            float rim=min(abs(h-.177f),abs(h-.417f));
            float stripe=1.f-smoothstep(.004f,.009f+min(.027f,uvWidth.y*.33f),rim);
            float ink=stripe*(1.f-smoothstep(.029f,.159f,uvWidth.y));
            c=mix(c,float3(.18f,.319f,.436f),ink*.83f);
            rough=.339f+.071f*ink;
        }
    }else if(distantPane(in.params)){
        float3 room=printField(t);
        float2 q=room.xy;
        float border=revealWeight(q,footprint);
        float rail=min(abs(q.x-.50f),abs(q.y-.731f));
        float frame=(1.f-smoothstep(.018f,.03f+.31f*footprint,rail))*
                    (1.f-smoothstep(.058f,.227f,footprint));
        // The upper panes catch the sky, with a narrow dark wood reveal.
        float open=border*(1.f-.49f*frame);
        c*=.677f+.294f*open;
        c+=float3(.051f,.087f,.109f)*open*smoothstep(.252f,.811f,q.y);
        rough=.458f;
    }else if(kind==16u){
        if(sodaGlass(in.params)&&dot(ng,V)<0.f)ng=-ng;
        // Limit pin-sharp highlights on small panes. Keep nearby glass clear.
        rough=max(rough,.16f+.09f*smoothstep(.003f,.031f,footprint));
        if(in.params==0x7f892b10u){
            // Tint the side lights by the threshold. Match the real bars at
            // +/- .251 sash widths and the transom. Fade before a light is 2 px.
            float2 panes=saturate(.5f+64.f*float2(abs(t.x)-.251f,-t.y));
            float3 border=mix(float3(.020f,.110f,.044f),float3(.242f,.096f,-.040f),panes.y);
            c+=saturate(1.34f-14.f*footprint)*(panes.x*border+panes.y*float3(.040f,.032f,.006f));
        }
    }
    if(kind==25){
        float glyph=letters.sample(tri,t).r;
        float2 localUv=t*float2(4.0,float(letters.get_height())/256.);
        float grit=low.sample(tri,localUv*float2(1.21,.42),5).g;
        float3 paint=c.g>.68?float3(.543,.183,.087):float3(.982,.859,.579);
        c=mix(c,paint,glyph*(1-smoothstep(.36,.47,grit)))*(.736+1.11*grit);
    }
    if(postal){
        // Paired prints on the market gate. All strokes stay in the
        // unbroken board coordinates as the slats separate and spin.
        bool paired=abs(in.local.x)<.90f;
        bool whole=paired&&in.local.x<0.f;
        float2 q=paired ? float2(in.local.x+(whole?.535f:-.535f),in.local.z-.468f)
                        : in.local.xz-float2(1.532f,.402f);
        float aa=clamp(.64f*max(length(d1),length(d2)),.0013f,.017f);
        float2 uv=q*float2(.965f,whole?1.074f:1.f);
        float a=atan2(uv.y+.00001f,uv.x)+.19f;
        float rr=length(uv)+.0021f*sin(13.f*a+.21f)+.0016f*sin(21.f*a);
        float3 ivory=paired?float3(1.f,.907f,.667f):float3(.986f,.774f,.440f);
        float3 gold=float3(1.f,.634f,.126f),orange=float3(.99f,.349f,.044f);
        float3 brick=float3(.719f,.129f,.036f);
        float rind=1.f-smoothstep(.247f-aa,.247f+aa,rr);
        float3 art=mix(ivory,brick,smoothstep(.234f-aa,.234f+aa,rr));
        if(whole){
            // Three bands of ink, with a crescent of reflected yellow.
            float3 pulp=mix(brick,orange,1.f-smoothstep(.242f-aa,.244f+aa,length(uv-float2(-.041f,.051f))));
            float crescent=length(uv-float2(-.058f,.079f));
            pulp=mix(pulp,gold,.88f*(1.f-smoothstep(.159f-aa,.163f+aa,crescent)));
            float2 glint=(uv-float2(-.132f,.119f));
            float2 stroke=float2(.811f*glint.x+.585f*glint.y,.811f*glint.y-.585f*glint.x);
            float shine=1.f-smoothstep(.016f-aa,.017f+aa,length(stroke*float2(.343f,1.f)));
            shine=max(shine,1.f-smoothstep(.010f-aa,.012f+aa,length(uv-float2(-.071f,.155f))));
            pulp=mix(pulp,ivory,shine);
            art=mix(art,pulp,1.f-smoothstep(.225f-aa,.225f+aa,rr));
        }else{
            // Flat brush strokes surround the wedges, leaving a narrow pith
            // line at the rim. Keep the delivery hatch in vermilion.
            float angle=a+.038f*sin(3.f*a)+.014f*sin(7.f*a);
            float3 pulp=mix(orange,gold,.46f+.28f*sin(4.f*angle));
            if(!paired)pulp=mix(brick,orange,.59f+.34f*sin(4.f*angle));
            float edge=abs(sin(4.f*angle))*.25f*rr;
            float line=1.f-smoothstep(.0052f-aa,.0064f+aa,edge);
            line=max(line,1.f-smoothstep(.022f-aa,.022f+aa,rr));
            float gleam=1.f-smoothstep(.0037f-aa,.0043f+aa,abs(rr-.184f));
            gleam*=smoothstep(.012f,.037f,edge)*(1.f-smoothstep(.058f,.123f,q.x-q.y));
            float3 flesh=mix(pulp,ivory,max(line,gleam*.86f));
            art=mix(art,flesh,1.f-smoothstep(.207f-aa,.207f+aa,rr));
        }
        // The inked outlines taper at both ends of a folded leaf.
        float stamp=rind;
        float2 root=q-float2(whole?-.019f:.012f,whole?.208f:.221f);
        root.x*=whole?-1.f:1.f;
        for(int side=-1;side<=1;side+=2){
            float2 tip=side>0?float2(.188f,.109f):float2(-.145f,.085f);
            float u=dot(root,tip)/dot(tip,tip);
            float bow=4.f*u*(1.f-u);
            float v=dot(root,normalize(float2(-tip.y,tip.x)))*float(side)-.009f*bow;
            float edge=abs(v)-bow*(side>0?.052f:.039f);
            float leaf=1.f-smoothstep(-aa,aa,edge);
            float3 pigment=mix(float3(.235f,.389f,.124f),float3(.598f,.712f,.217f),smoothstep(-aa,aa,v));
            float vein=1.f-smoothstep(.0013f-aa,.0027f+aa,abs(v));
            pigment=mix(pigment,ivory,max(.84f*vein,.68f*smoothstep(-.006f-aa,-.005f+aa,edge)));
            art=mix(art,pigment,leaf);stamp=max(stamp,leaf);
        }
        float dash=1.f-smoothstep(.0036f-aa,.0045f+aa,abs(length(q)-.291f));
        dash*=smoothstep(.21f,.52f,cos(a*24.f))*(1.f-smoothstep(.155f,.218f,q.y));
        art=mix(art,ivory,dash);stamp=max(stamp,dash);
        float inkWear=smoothstep(.07f,.253f,c.g+.13f*ao);
        c=mix(c,art*(.81f+.424f*c.g),stamp*(.423f+.546f*inkWear));
    }
    if(sail){
        // Fortune's panels keep their local X/-Z around a turning mast.
        // Broad folds crest between the real battens. A finer doubled
        // selvage disappears into the dye when the sheet is far away.
        float x=t.x+.052f*t.y;
        float fold=fast::sin(3.81f*x+.38f*fast::sin(t.y*2.71f));
        float detail=1.f-smoothstep(.071f,.207f,footprint);
        float seam=abs(fract(1.646f*x+.129f*fold)-.5f);
        float hem=saturate(1.38f-17.64f*seam)*detail;
        float rolled=saturate(1.24f-9.62f*seam)*detail;
        c*=.926f+.094f*fold+.153f*hem-.124f*rolled;
        c*=float3(1.f,.941f,.868f);
        rough=.787f-.103f*hem;
        grad=float2(fold*.271f,.107f*hem);
        strength=.413f;
    }else if(in.params==0xff00dd15u||in.params==0xff00af14u||in.params==0xff009e14u){
        // Shop canvas. Use the same dye on both sides, with a raised seam
        // along each strip and a worn binding down the hanging lip.
        float3 page=printField(t);
        float x=page.x-.5f;
        float seam=abs(abs(x)-.413f);
        float aa=min(.093f,uvWidth.x*.62f);
        float ridge=1.f-smoothstep(.013f,.021f+aa,seam);
        ridge*=1.f-smoothstep(.076f,.273f,uvWidth.x);
        float rise=1.f-4.f*x*x;
        float dye=.872f+.128f*rise-.097f*ridge;
        if(kind==21u){
            float hem=1.f-smoothstep(.003f,.009f+min(.016f,uvWidth.y),abs(page.y-.941f));
            dye+=.129f*hem*(1.f-smoothstep(.019f,.096f,uvWidth.y));
        }
        c*=dye;
        rough=.826f;
        grad=float2(.244f*x,.117f*ridge);
        strength=.516f;
    }else if(in.params==0xff00ce14u){
        // ReceiverArt::clothLead wraps the two leads with ten opposing
        // plies. A lighter cotton tracer comes up every fifth crossing.
        // Resolve each diagonal separately along the length of the wire.
        float2 winding=float2(t.x+t.y,t.x-t.y);
        float2 spread=abs(float2(d1.x+d1.y,d1.x-d1.y))+abs(float2(d2.x+d2.y,d2.x-d2.y));
        float2 keep=saturate(1.49f-3.17f*spread);
        float2 delta=fract(winding)-.5f;
        float2 yarn=(.333333f-4.f*delta*delta)*keep;
        float tracer=abs(fract((winding.x+1.f)*.2f)-.5f);
        float pale=saturate(1.74f-22.f*tracer)*saturate(1.34f-1.38f*spread.x);
        c*=.936f+.28f*yarn.x+.234f*yarn.y;
        c=mix(c,float3(.897f,.674f,.412f),.43f*pale);
        float2 twist=delta*keep;
        grad=float2(twist.x+twist.y,twist.y-twist.x);
        strength=.341f;
        rough=.851f-.114f*(yarn.x+yarn.y);
    }
    if(kind==31u&&!speakerCloth(in.params)){
        // Opaque furnishings share the cloth material. Reserve transmitted
        // light and the oval driver for the actual radio grille. A rug, a
        // curtain and the loudspeaker on the travelling TV have different
        // thread counts and must not acquire a lamp as the room falls.
        uint finish=in.params&0xffffffu;
        bool rug=finish==0xcf1fu;
        bool cushion=finish==0xbf1fu;
        bool reed=finish==0xd41fu;
        float2 pitch=reed?float2(3.4f,2.9f):float2(31.f,26.f);
        if(rug||cushion){
            float3 page=printField(t);
            float2 panel=abs(page.xy-.5f);
            float2 scale=rug?float2(1.89f,1.f):float2(1.f);
            float2 inset=(.5f-panel)*scale;
            float edge=min(inset.x,inset.y);
            float aa=clamp(dot(scale,uvWidth)*.51f,.002f,.071f);
            float seam=1.f-smoothstep(.009f,.017f+aa,abs(edge-.051f));
            float3 binding=cushion?float3(.839f,.271f,.148f):float3(.987f,.823f,.587f);
            if(rug){
                float2 diamonds=abs(fract(page.xy*float2(6.f,3.f))-.5f);
                float outline=abs(diamonds.x+diamonds.y-.333f);
                float stitch=1.f-smoothstep(.053f,.079f+2.11f*aa,outline);
                float hem=1.f-smoothstep(.078f-aa,.104f+aa,edge);
                float keep=1.f-smoothstep(.018f,.066f,aa);
                c*=1.f-hem*.172f;
                c=mix(c,binding,.565f*stitch*(1.f-hem)*keep);
                pitch=float2(104.f,51.f);
            }
            c=mix(c,binding,seam*.68f*(1.f-smoothstep(.019f,.071f,aa)));
            ao*=.78f+.22f*smoothstep(0.f,.064f,edge);
        }
        float2 threads=t*pitch;
        float2 wave=fract(threads)-.5f;
        float2 resolved=saturate(1.37f-3.13f*pitch*uvWidth);
        float2 strand=(.333333f-4.f*wave*wave)*resolved;
        float crossOver=saturate(3.f*abs(fract((threads.x-threads.y)*.33333f)-.5f));
        float twill=mix(.5f,crossOver,min(resolved.x,resolved.y));
        float nap=mix(strand.y,strand.x,twill);
        c*=.941f+(reed?.361f:.25f)*nap;
        rough=clamp(rough-.106f*nap,.548f,.931f);
        grad=wave*resolved*float2(twill,1.f-twill);
        strength=.347f;
    }
    if((in.params&0xffffffu)==0xb815u){
        // Three cloth-bound volumes per bundle. Corners and labels use
        // the original bookcase coordinates even on a detached shelf.
        float3 page=printField(t);
        float x=abs(fract(page.x*3.f)-.5f);
        float spine=1.f-smoothstep(.339f,.496f,x);
        float y=abs(page.y-.5f);
        float band=1.f-smoothstep(.023f,.051f+uvWidth.y,abs(y-.361f));
        float label=1.f-smoothstep(.069f,.096f+uvWidth.y,abs(page.y-.654f));
        float show=1.f-smoothstep(.061f,.263f,footprint);
        c*=1.f-show*(.46f*(1.f-spine)+.079f*floor(page.x*2.99f));
        c=mix(c,float3(.979f,.809f,.529f),show*spine*max(.817f*band,.564f*label));
    }
    if(speakerCloth(in.params)||kind==37u){
        // A 2/1 twill. Both sides and the loose scraps keep the same cloth
        // coordinates. Let the pores follow the slight bow of each yarn.
        float2 bow=sin(t.yx*float2(.53f,.69f)+t*float2(.143f,-.117f));
        t+=bow*float2(.146f,.106f);
        float2 center=fract(t)-.5f;
        float2 yarn=1.f-4.f*center*center;
        // The squared parabolic profile averages 8/15. Filter each axis
        // separately to keep the longer yarn visible on a lifting flap.
        float2 resolved=saturate(1.36f-3.66f*uvWidth);
        float bundle=min(resolved.x,resolved.y);
        float2 crest=yarn*yarn*resolved;
        yarn=crest+.5333333f*(1.f-resolved);
        float crossing=abs(fract((t.x-t.y)/3.f)-.5f);
        float over=mix(.35f,smoothstep(.143f,.369f,crossing),bundle);
        float2 exposed=1.f-yarn.yx*float2(1.f-over,over);
        float2 strands=yarn*exposed;
        float cover=strands.x+strands.y;

        // Bound cycles per pixel, including the cross-axis bow and twist.
        float2 rate=uvWidth*float2(3.23f,4.18f)+uvWidth.yx*float2(.26f,.33f);
        float2 detail=saturate(1.68f-3.5f*rate);
        float2 twist=cos(t*float2(18.84956f,25.13274f)+1.47f*bow.yx);
        float nap=dot(strands,.093f*detail*twist+.036f*resolved*bow.yx);
        float visible=1.f-smoothstep(.213f,.72f,max(length(d1),length(d2)));
        float breathing=mix(.1315f,(1.f-cover)*(1.f-cover),bundle);
        if(kind==31u){
            float2 radial=(in.local.xz-float2(0,.231f))*float2(.66f,1.f);
            float marks=length(radial);
            float banding=1.f-smoothstep(.0024f,.0043f,abs(marks-.213f));
            float honey=1.f-smoothstep(.0042f,.0063f,abs(marks-.194f));
            c=mix(c,float3(.29f,.152f,.068f),.75f*banding);
            c=mix(c,float3(.96f,.795f,.461f),.68f*honey);
            // The paired warp casts a fine diagonal on the weft. It is
            // most visible at the dark sides of the case. Do not raise
            // the transmitted light or change the coverage of the holes.
            float rib=bundle*(.231f-saturate(1.29f-6.82f*crossing));
            c*=1.f+float3(.141f,.197f,.246f)*rib;
            rough=clamp(rough-.109f*rib,.591f,.791f);
        }else{
            // The apron is opaque. Keep a broad rubbed nap as the fine
            // weave disappears in the doorway view, with no backlight.
            float2 local=in.local.xz;
            float wash=low.sample(tri,local*float2(3.8f,2.76f)+.731f,5).g;
            float worn=smoothstep(.126f,.483f,wash);
            c=mix(c,c*float3(1.62f,1.37f,1.18f)+.013f,.66f*worn);
            c*=.946f+.121f*over*visible;
        }
        // Mean cover of two crossing yarns is 1 - (7/15)^2.
        float cotton=.862f+.309f*(cover-.78222f)-.013f*bundle+nap;
        c*=mix(.932f,cotton,visible);
        grad=1.81f*center*crest*exposed;
        strength=.423f;
        ao*=1.f-.47f*breathing*visible;
    }
    if(kind>=38u&&kind<=41u){
        // The last intact frame, the mouthful and the tumbling slab use
        // the same object-space cut UVs. No crawling world-space noise.
        float coarse=1.f-smoothstep(.041f,.19f,footprint);
        float fine=1.f-smoothstep(.009f,.041f,footprint);
        if(kind==38u){
            // Pebbles in lime mortar. Directional chips cast a narrow
            // upper glint and a broader pocket of occlusion below.
            float2 q=t*float2(10.8f,14.7f);
            float2 id=floor(q),delta=fract(q)-.5f;
            float pock=noise(id);
            float shade=noise(id+float2(19.f,-53.f));
            delta-=float2(pock-.5f,shade-.5f)*.46f;
            float bevel=saturate((.139f+.203f*shade-length(delta))*(10.f-6.f*(1.f-fine)));
            float grain=riverNoise(t*37.19f)-.5f;
            float patch=riverNoise(t*4.16f)-.5f;
            c*=1.f+coarse*(bevel*(pock-.617f)*.65f+.341f*patch)+fine*(grain*.26f);
            c+=float3(.073f,.051f,.033f)*bevel*fine;
            grad=delta*bevel*coarse*(.87f+pock*.53f)+fine*grain*float2(.154f,.242f);
            rough=.823f+.127f*shade*coarse;
            strength=.86f;
        }else if(kind==39u){
            // The pale core has long split fibres and shorter steps across
            // the grain. Fade the fine ones before the wall reaches a pixel.
            float bend=t.y+sin(t.x*8.87f+t.y*2.7f)*.0184f+sin(t.x*3.69f)*.033f;
            float hull=riverNoise(float2(t.x*2.09f,bend*19.29f));
            float hair=riverNoise(float2(t.x*6.52f,bend*56.12f));
            float crack=smoothstep(.611f,.814f,hull);
            float line=sin(bend*156.1f+hull*4.91f);
            c*=1.027f+coarse*(.103f*hull-.427f*crack)+fine*((hair-.5f)*.272f+line*.066f);
            grad=float2(.04f*(hull-.5f)*coarse,crack*coarse*.315f+line*.146f*fine);
            if((in.params>>24u)==255u){
                float core=1.f-smoothstep(.208f,.249f+min(.17f,footprint),length(t));
                c=mix(c,float3(.182f,.151f,.149f),core);
            }
            strength=.92f;
        }else if(kind==40u){
            float2 cell=floor(t*8.149f);
            float frost=noise(cell)-.5f;
            float edge=saturate(.916f-abs(dot(ng,V)));
            c=mix(c,float3(.962f,1.f,.948f),edge*.73f);
            grad=float2(frost,noise(cell.yx+4.f)-.5f)*.24f*coarse;
            rough=.224f+.104f*frost*coarse;
            strength=.657f;
        }else{
            // Framed prints have their own UV rectangle, including the
            // half that may still be hanging on the far side of a doorway.
            c=poster.sample(prints,saturate(t)).rgb;
        }
    }
    if(kind==35u){
        float2 pageUV=(in.local.xz-float2(-1.533f,2.125f))/float2(.962f,1.148f)+.5f;
        c=poster.sample(prints,pageUV).rgb;
    }
    float3 N=bump(ng,dp1,dp2,d1,d2,grad,strength);
    if(in.mark.w!=0.f){
        float3 rel=(p-in.mark.xyz)/max(.0001f,abs(in.mark.w));
        if(dot(rel,rel)<1.31f){
            float3 u=normalize(cross(ng,abs(ng.z)>.93f?float3(0,1,0):float3(0,0,1)));
            float2 local=float2(dot(rel,u),dot(rel,cross(u,ng)));
            float x=local.x, y=local.y;
            float arch=abs(y)-.267f+.243f*x*x;
            float spacing=fract(x*3.51f+.18f*sign(y))-.5f;
            float tooth=length(float2(spacing*.295f,arch*.686f));
            float height=abs(dot(rel,ng));
            float ink=(1.f-smoothstep(.707f,.792f,abs(x)))*(1.f-smoothstep(.246f,.569f,height));
            float bruise=1.f-smoothstep(.053f,.103f,tooth);
            float glint=1.f-smoothstep(.009f,.033f,abs(tooth-.093f));
            float3 enamel=in.mark.w<0.f?float3(.951f,.693f,.223f):float3(.967f,.827f,.605f);
            c=mix(c,c*.267f,bruise*ink*.76f);
            c=mix(c,enamel,glint*ink*.724f);
            rough=mix(rough,.839f,ink*bruise);
            if(in.mark.w<0.f)c+=float3(.241f,.169f,.039f)*ink*(.76f+.24f*cos(6.8f*f.rightTime.w));
        }
    }
    if(kind==17u&&in.local.w>.001f){
        float texel=8.25f*sqrt(max(dot(dp1,dp1),dot(dp2,dp2)));
        float cover=in.local.w*(1.f-smoothstep(.053f,.25f,texel));
        if(cover>.001f){
            // The bevel has one collapsed UV direction. Project two
            // diagonal fields across all faces to avoid stretched stripes.
            float3 local=8.12f*in.local.xyz;
            float2 st=float2(local.x-local.y+.223f*local.z,.63f*(local.x+local.y)-local.z);
            float2 alt=float2(local.x+.84f*local.y-.267f*local.z,.79f*(local.y-local.x)+1.11f*local.z);
            // A clipping can shrink close to the camera. Use both UV
            // axes to fade its fine leaves without losing the hedge tint.
            // UV area divided by the gradient norm stays stable on turns
            // and ignores a single stretched direction on the bevel.
            float area=abs(d1.x*d2.y-d1.y*d2.x);
            float narrow=1.78f*area*rsqrt(max(1.e-10f,dot(d1,d1)+dot(d2,d2)));
            float blur=.031f+min(.161f,max(texel,narrow));
            float a=teaSprig(st,blur);
            float b=teaSprig(alt*1.22f+.517f,blur*1.15f);
            float leaves=(.56f*a+.44f*b-.857f)*(1.f-smoothstep(.053f,.25f,narrow));
            // The small tufts already have a height tint. Let the clipped
            // wall catch more light at the crown, with wax on young folds.
            // Edge bytes are 237 on the wall and 183 on the tufts.
            float shoot=(237.f-255.f*in.local.w)*(1.f/54.f);
            float tier=(in.local.z-.469f)*(1.f-1.53f*shoot);
            float3 stain=float3(.862f,.932f,1.f)+float3(.204f,.189f,-.067f)*tier
                        -float3(.066f,-.013f,.05f)*shoot+float3(1.21f,1.075f,.62f)*leaves;
            c*=mix(float3(1.f),stain,cover);
            rough=mix(rough,.892f-.026f*shoot-.25f*leaves,cover);
        }
    }
    float3 albedo=pow(clamp(c,.012,1.22),float3(2.2));
    float sunN=dot(ng,L);
    float slope=abs(sunN);
    float soda=0.f,passage=1.f;
    float workshop=1.f-outer;
    if(sodaActive){
        if(p.x>2.685f&&p.x<5.791f&&p.y> -5.451f&&p.y<-.087f&&p.z>=-.016f&&p.z<3.16f){
            float2 gap=sodaGaps(f.biteLight.zw);
            soda=sodaVolume(p,gap);
            workshop*=1.f-soda;
            passage=mix(1.f,sodaSun(p,L,gap.y),soda);
        }
    }
    float shadow=0;
    // Wake and Glow supply their own radiance below. Water still receives
    // cast shadows from the hull, pontoons and bridges.
    bool bankCloud=in.params==0xff00cb1du;
    bool limestone=in.params==0xff00cc1du;
    bool hilltop=in.params==0xff00cd1du;
    if(passage>0.f&&(sunN>-.26f||twoSide)&&kind!=27u&&kind!=28u&&!bankCloud)
        shadow=passage*sunShadow(p,sunN>0?ng:-ng,slope,f,closeMap,cityMap,movers,streetMap,kind);
    float dark=f.sunlight.w;
    float bay=smoothstep(148.f,364.f,f.anchor.y);
    float3 diff=albedo*(1-metal*.89);
    float3 H=normalize(L+V);
    float3 hdr=0.f;
    // Water needs the hull shadow and light direction. Skip the entire
    // opaque BRDF, room lighting and lamp pass for water, wake and glow.
    // Those materials still share projection, fog and the depth write.
    if((kind<26u||kind>28u)&&!bankCloud&&!limestone&&!hilltop){
        float nl=saturate(dot(N,L));
        float nv=saturate(dot(N,V));
        float3 R=reflect(-V,N);
        // Warm floor bounce and a broad soft sky aperture from the doors
        float floorHeight=p.z+.145*clamp(p.y-1.1,0.f,19.f)+.025*saturate(p.y*2)
                    +.25*clamp(p.y-24.5,0.f,52.5f)+.23375*clamp(p.y-86.,0.f,4.f);
        float vertical=1-abs(ng.z);
        float bench=(1-smoothstep(.49,.91,abs(p.x+.046)))*(1-smoothstep(.45,.81,abs(p.y+3.3)))*(1-smoothstep(.69,.9,p.z));
        float distanceWall=min(2.63-abs(p.x),p.y+5.48);
        ao*=1-.32*(1-smoothstep(0.f,.4f,distanceWall))*workshop*saturate(N.z);
        ao*=mix(.61,1.f,smoothstep(0.f,.105f,max(floorHeight,.0)))*vertical+1-vertical;
        float hemi=saturate(.5+.5*N.z);
        float3 skyAmb=mix(float3(.49,.299,.18),float3(.525,.639,.818),hemi);
        float aperture=(.32+.28*saturate(1+p.y*.22)+.23*saturate(N.y))*(1-bench*.33);
        float3 indirect=mix(skyAmb*aperture,skyAmb*.883,outer);
        indirect+=float3(.093,.049,.026)*(1-.57*hemi);
        int hall=-1;
        bool covered=false;
        if(f.atmosphere.x>.5f){
            // Unlike the road outside, all bays have a level floor.
            hall=int(floor((p.y-9.f)/12.f));
            covered=coveredBay(hall);
            if(covered){
                float level=smoothstep(-.036f,.237f,p.z);
                ao*=1.f-.396f*vertical*(1.f-level);
                float sky=saturate(.48f+.49f*N.z-.2f*N.x);
                float side=smoothstep(2.92f,4.97f,abs(p.x));
                float coffer=smoothstep(2.64f,4.91f,p.z);
                indirect*=mix(float3(.564f,.482f,.439f),float3(.684f,.804f,.859f),sky);
                indirect*=1.f-.248f*side-.156f*coffer;
                float bounce=saturate(.72f-.67f*N.z-.21f*p.z);
                indirect+=float3(.144f,.077f,.026f)*bounce;
                // Match pendant positions in BuilderBay::ceiling. Evaluate
                // the nearest lamp only, with zero contribution at mid-bay.
                float2 l=float2(2.87f*sign(p.x),9.f+float(hall)*12.f);
                l.y+=p.y-l.y<5.947f?4.07f:7.824f;
                float3 lamp=float3(l-p.xy,3.025f-p.z);
                float leak=1.f-smoothstep(.83f,1.86f,abs(lamp.y));
                leak*=1.f-smoothstep(1.27f,2.746f,abs(lamp.x));
                leak*=saturate(.631f*lamp.z);
                float light=dot(lamp,N)*rsqrt(.003f+dot(lamp,lamp));
                indirect+=float3(.293f,.179f,.073f)*saturate(light)*leak;
            }
        }
        if(soda>0.f)indirect=mix(indirect,sodaBounce(p,N,sodaGaps(f.biteLight.zw)),soda);
        float3 key=mix(float3(3.68,3.04,2.19),float3(4.09,2.98,1.94),f.effects.w)*f.upSun.w;
        indirect*=mix(float3(1),float3(.99,1.02,1.23),f.effects.w);
        float nh=saturate(dot(N,H)),hv=saturate(dot(H,V));
        float alpha=max(.04,rough*rough),a2=alpha*alpha;
        float b=nh*nh*(a2-1)+1;
        float D=a2/(3.14159*b*b);
        float vis=.5/max(.016,nl*(nv*(1-alpha)+alpha)+nv*(nl*(1-alpha)+alpha));
        float3 F0=mix(float3(.042),albedo,metal);
        float3 F=mix(F0,float3(1),pow(1-hv,5.f));
        // Project a thin moving penumbra onto the sun-facing patches left by
        // the cached branches. One ray continues from the boards up a stool
        // and across the wall. Remove it with the first plane tree.
        if(f.gust.w>.01f&&L.y>.4f&&p.y> -5.51f&&p.y<5.41f&&p.z<2.86f&&
           p.x<1.79f&&p.x> -3.16f&&shadow>.001f){
            float2 q=p.xz+(1.57f-p.y)*(L.xz/L.y);
            float2 crown=(q-float2(-2.219f,3.57f))*float2(.576f,.435f);
            float dense=1.f-smoothstep(.37f,1.19f,dot(crown,crown));
            float road=smoothstep(.19f,1.44f,p.y)*(1.f-smoothstep(3.46f,5.41f,p.y))
                      *(1.f-smoothstep(.29f,1.79f,p.x))*(1.f-smoothstep(.76f,1.03f,p.z));
            float edge=smoothstep(-3.16f,-2.53f,p.x)*smoothstep(-5.51f,-4.98f,p.y)
                      *(1.f-smoothstep(2.21f,2.86f,p.z));
            if(dense+road>.006f){
                float wind=.19f*fast::sin(f.rightTime.w*1.43f+dot(q,float2(.84f,2.11f)));
                float2 axes=float2(dot(q,float2(9.91f,12.75f)),dot(q,float2(-7.64f,24.41f)));
                float2 branch=fast::sin(axes+float2(wind,-wind));
                float detail=fast::sin(axes.y*2.33f-axes.x+2.17f*wind);
                float leaves=smoothstep(.076f,.687f,dot(branch,float2(.5f,.409f))+.178f*detail);
                float active=1.f-smoothstep(4.53f,5.96f,f.anchor.y);
                shadow*=1.f-edge*leaves*max(.286f*road,.417f*dense)*active;
            }
        }
        float3 direct=(diff+min(F*D*vis*2.43,14.f))*key*nl*shadow;
        if(kind==13||kind==23){
            // Slightly diffused highlights on the battered paint and stamped logo.
            float3 pigment=diff*key*nl*shadow;
            float3 reflected=max(direct-pigment,0.f);
            // Two tapered inlays on the toy cab. Diffuse the chalky reflection
            // on the red ink and leave room for the curve of the ivory roof.
            bool inlay=in.params==0x217017u;
            bool ivory=(in.params&0xffffffu)==0x47700du&&in.color.g>.71f;
            float scatter=1.57f;
            if((inlay||ivory)&&f.world.x<1.54f){
                float layer=smoothstep(.147f,.165f,in.local.z)*(1.f-smoothstep(.174f,.214f,in.local.z))
                           *(1.f-smoothstep(1.07f,1.54f,f.world.x))*(1.f-f.sunlight.w);
                float sun=smoothstep(.53f,1.46f,dot(pigment,float3(.26f,.62f,.12f)));
                pigment*=1.f-.234f*layer*sun;
                scatter+=layer*(inlay?2.31f:.58f);
                // The printed film scatters the broad window return as well.
                // The full-size 07 shares this ink, but its roof is at z=2.7095.
                if(inlay)rough+=.097f*layer;
            }
            direct=pigment+reflected/(1.f+reflected*scatter);
        }
        // Roll off only the peel's direct pigment response. The wax glint,
        // projected leaf shadows and the visible pith keep their own light.
        if(mandarin){
            float beam=nl*shadow;
            direct-=diff*key*(beam*beam/(.42f+beam))*float3(1.f,.49f,.17f);
        }
        if(orchardSkin||wetCut){
            // Keep the juicy rim distinct in sunlight. A broad shoulder on
            // small highlights retains colour during a turn. The soft terminator
            // of the flesh uses the existing visibility of the cut face.
            float beam=nl*shadow;
            float3 pigment=diff*key*beam;
            float3 spec=max(direct-pigment,0.f);
            float glint=max(spec.r,max(spec.g,spec.b));
            float carry=wetCut?.274f:.411f;
            float roll=beam*carry*saturate(max(albedo.r,albedo.g));
            direct=pigment*(1.f-roll)+spec/(1.f+glint*(wetCut?.94f:1.46f));
            if(wetCut){
                float wrap=max(0.f,saturate(sunN+.238f)-nl)*shadow;
                direct+=diff*key*wrap*float3(.72f,.41f,.16f);
                indirect+=float3(.147f,.086f,.057f)*(1.f-nl);
            }else{
                // A little light travels under the peel across the terminator.
                // Do not fill the contact patch beneath a pile of fruit.
                float roll=saturate(.221f+sunN)-saturate(sunN);
                direct+=diff*key*roll*shadow*ao*float3(.522f,.368f,.112f);
            }
        }
        float3 ref=0.f;
        if(covered)ref=bayReflection(p,R,rough,hall);
        else if(soda<1.f)ref=env(R,p,rough,outer);
        if(soda>0.f)ref=mix(ref,sodaReturn(p,R,sodaGaps(f.biteLight.zw),rough),soda);
        float3 glossWeight=mix(F0,max(float3(1-rough),F0),pow(1-nv,5.f));
        float3 reflection=glossWeight*ref*(1-rough*.77);
        hdr=(diff*indirect+reflection)*ao+direct;
        if(workshop>0.f&&f.world.x<1.39f&&p.y<1.f){
            // Keep the door's changes continuous as the subject crosses the sill.
            float room=workshop*(1.f-smoothstep(.04f,1.f,p.y))*(1.f-smoothstep(1.04f,1.39f,f.world.x));
            float day=room*(1.f-f.sunlight.w);
            float delta=shopDay(p,f.doorway);
            float facing=saturate(.16f+.84f*dot(ng,L));
            float fall=room*(.4f+.6f*saturate(1.f+p.y*.26f))*(1.f-.69f*bench);
            bool boards=kind==0u&&ng.z>.86f&&abs(p.z)<.07f;
            // Keep the seat and the ramp on the same light response as the floor.
            float wood=boards?1.f:0.f;
            if(kind==1u)wood=smoothstep(.37f,.89f,ng.z)*(1.f-smoothstep(.37f,.61f,p.z));
            float3 keyTint=direct*float3(.048f,-.026f,-.106f);
            if(wood>0.f){
                // A pale broad highlight over the grain. Roll off only the strong
                // sun term, leaving the reflected doorway and grille independent.
                float energy=dot(direct,float3(.26f,.62f,.12f));
                float3 lit=direct*float3(.786f,.762f,.693f)+energy*float3(.151f,.138f,.124f);
                lit*=1.f-.178f*smoothstep(.42f,1.52f,energy);
                keyTint=mix(keyTint,lit-direct,wood);
                // Shade picks up more skylight towards the sill. Weight the return
                // by the board colour so neither grain nor narrow seams disappear.
                float reach=smoothstep(-3.42f,-.25f,p.y);
                float skyView=(.48f+.52f*reach)*(.73f+.27f*delta)*(1.f-.66f*bench);
                float bounce=(.012f+.31f*dot(diff,float3(.26f,.62f,.12f)))*(1.f-.85f*shadow);
                float3 fill=mix(float3(1.071f,.843f,.712f),float3(.794f,.983f,1.086f),reach);
                hdr+=ao*day*wood*skyView*bounce*fill;
                if(boards&&p.y<0.f){
                    // A shallow warm reflection falls across each board. Keep
                    // real shadows, cut-outs in the shutters and changes of grain.
                    // Only the two glazed side bays have muntins. The middle is
                    // clear here, including when the player bites through it.
                    float2 window=p.xz-L.xz*(p.y/max(.286f,L.y));
                    float blur=clamp(.009f-.0052f*p.y+max(length(dp1),length(dp2)),.013f,.066f);
                    float pane=sashLight(window,blur);
                    float distance=smoothstep(-5.13f,-4.68f,p.y)*(1.f-smoothstep(-.13f,0.f,p.y))
                                  *smoothstep(.35f,.85f,L.y);
                    float returnLight=day*distance*shadow*ao;
                    float graze=1.f-nv;
                    float varnish=saturate(1.49f-1.49f*rough);
                    float shine=graze*graze*(.28f+.71f*varnish);
                    hdr+=float3(.418f,.249f,.139f)*returnLight*(shine+.091f)*(.28f+.72f*pane);
                    hdr-=day*distance*direct*(.207f*(1.f-pane));
                    hdr*=1.f-day*distance*(1.f-shadow)*.179f*(1.f-.493f*delta);
                }
            }else if(kind==15u&&p.z<.16f){
                // The rubber picks up floor light above its contact patch.
                float lift=smoothstep(0.f,.018f,p.z)*(1.f-smoothstep(.076f,.16f,p.z));
                float side=(.19f+.81f*hemi)*(1.f-.79f*shadow)*(1.f-.68f*bench);
                hdr+=float3(.013f,.017f,.021f)*ao*day*lift*side;
            }
            // A cool recess, warm reflected timber and the original shadowed key.
            float recess=1.f-delta*facing;
            hdr+=day*(ao*diff*indirect*float3(-.246f,-.116f,.097f)*recess+keyTint);
            float3 sky=float3(.142f,.183f,.253f)*delta*(.24f+.76f*hemi);
            float3 reveal=float3(.304f,.178f,.071f)*delta*facing*(.28f+.72f*shadow);
            float3 floors=float3(.192f,.093f,.039f)*saturate(.86f-N.z)*(.22f+.78f*delta);
            float3 shutters=float3(.013f,.061f,.058f)*(1.f-delta)*(1.f-hemi*.43f);
            hdr+=ao*diff*(sky+reveal+floors+shutters)*fall;
            if(kind==1u||kind==2u||kind==5u||kind==13u||kind==14u||kind==22u){
                // Warm light returned by the sunlit boards meets a cooler
                // vertical strip from the open doors. Let the opening govern
                // both terms, including on the sides of moving furniture.
                float floorView=saturate(.7f-.86f*N.z)*(1.f-smoothstep(.071f,.847f,p.z));
                float windowView=saturate(.27f+.73f*N.y)*(1.f-shadow*nl);
                float openSky=delta*(.39f+.61f*delta);
                float3 bounce=float3(.164f,.071f,.029f)*floorView+float3(.066f,.131f,.196f)*windowView;
                hdr+=day*ao*(diff+.151f*F0)*bounce*openSky*(1.f-.57f*bench);
            }
            if(kind==14u||kind==22u){
                float face=saturate(.29f+.64f*N.y+.83f*N.z);
                float rim=saturate(.96f-nv);
                float floorLight=(1.f-smoothstep(.11f,.28f,p.z))*(.48f+.52f*bench);
                hdr+=ao*albedo*(float3(.114f,.149f,.198f)*face+float3(.179f,.103f,.058f)*rim*rim)
                     *floorLight*day;
            }
            bool glossy=kind==13u||kind==14u||kind==16u||kind==23u;
            // The nut flats and the lip of the cut catch the same opening as
            // the turned bevel. Broad facets average over the pitted surface.
            bool brushed=kind==5u&&metal>.38f&&abs(p.x)<2.73f;
            if((boards||glossy||brushed)&&p.y<.2f){
                float3 ray=(boards||brushed)?mix(reflect(-V,ng),R,boards?.17f:.32f):R;
                float2 raySlope=ray.xz/max(.09f,ray.y);
                float depth=max(.0f,-p.y);
                float blur=.043f+rough*(.21f+.153f*depth);
                float forward=smoothstep(.06f,.36f,ray.y);
                float pane=shopDay(p.xz+depth*raySlope,raySlope,blur,f.doorway)*forward;
                float3 roomRef=mix(float3(.51f,.283f,.137f),float3(.192f,.218f,.269f),smoothstep(-.42f,.48f,ray.z));
                float3 daylight=boards?float3(1.137f,1.114f,1.053f):float3(1.28f,1.069f,.822f);
                roomRef+=daylight*pane*(1.f-.72f*bench);
                if(f.opening.w>0.f&&p.y<f.opening.y){
                    // In the radio, polished surfaces catch the nearer cloth aperture.
                    float gap=f.opening.y-p.y;
                    float2 offset=p.xz+gap*raySlope-f.opening.xz;
                    float spread=.108f+.16f*rough;
                    float glow=forward*smoothstep(0.f,.073f,gap)*bench*saturate(3.7f*f.opening.w);
                    roomRef+=float3(1.21f,.743f,.316f)*glow/(1.f+dot(offset,offset)/(spread*spread));
                }
                float weight=ao*day*(1.f-smoothstep(-.27f,.2f,p.y));
                if(brushed){
                    float tilt=saturate(.42f+.67f*ng.y+.53f*ng.z);
                    roomRef+=float3(.085f,.157f,.256f)*tilt;
                    weight*=1.f-smoothstep(2.56f,2.73f,abs(p.x));
                }
                hdr+=weight*(glossWeight*roomRef*(1.f-rough*.77f)-reflection);
                if(boards){
                    float graze=1.f-saturate(dot(ng,V));
                    float sheen=graze*graze*(1.f-.76f*rough)*(.35f+.65f*shadow);
                    hdr+=weight*float3(.201f,.181f,.153f)*pane*sheen*(1.f-.78f*bench);
                }else{
                    float clear=(1.f-rough)*(1.f-rough);
                    hdr+=weight*float3(.938f,.773f,.536f)*pane*clear*(.071f+.39f*metal+.12f*delta);
                }
            }
            if(glossy){
                // Compress sun-facing cream paint before the doorway exposure lift.
                float peak=max(0.f,dot(hdr,float3(.26f,.62f,.12f))-.56f);
                // The ferrule rings and narrow turned edges become subpixel
                // before the broad paint does. Limit hot glints, not the base.
                float shoulder=.34f;
                if(kind==14u)shoulder+=.216f*smoothstep(.0014f,.012f,footprint)
                                            *(1.f-smoothstep(2.56f,2.73f,abs(p.x)));
                hdr/=1.f+shoulder*day*peak;
            }
        }
        if(f.studio.w>=0.f && f.world.y>.5f && p.x< -2.7425f && p.x> -5.82f &&
           p.y> -5.44f && p.y<-.27f && p.z>=-.008f && p.z<3.06f &&
           (kind<16u||kind==22u||kind==23u||kind==25u||kind==29u)){
            float daylight=f.studioDaylight;
            hdr=lensLight(hdr,p,ng,V,L,shadow,f.studio.w,daylight,ao,diff,indirect,reflection,direct);
            float3 sky=f.studio.xyz;
            float skyN=dot(ng,sky);
            if(skyN>.032f){
                float slope=1.f-saturate(skyN);
                float3 uv=shadowUv(f.studioLight,p+ng*(.002f+.0027f*slope));
                float contact=lightAccess(skyMap,uv,.000341f+.00023f*slope,1.04f);
                float soft=lightAccess(skyMap,uv,.000529f+.00046f*slope,2.37f);
                float cast=.58f*contact+.42f*soft;
                float plane=min(min(p.x+5.82f,-2.7425f-p.x),min(p.y+5.44f,-.27f-p.y));
                float weight=smoothstep(.0f,.25f,plane)*daylight;
                float court=smoothstep(-2.93f,-2.29f,p.y);
                float3 paint=diff*mix(float3(1.02f,.793f,.468f),float3(1.47f,1.196f,.813f),court);
                float edge=saturate(dot(N,sky));
                float spec=pow(saturate(dot(reflect(-sky,N),V)),mix(79.f,11.f,rough));
                float3 bounce=paint*edge+(F0+.038f)*spec*(1.f-rough)*.77f;
                hdr+=bounce*weight*cast*ao;
            }
        }
        // A worn oval of speaker cloth leaks window light. Project back onto
        // that plane so the beam, weave and pool on the planks stay together.
        // A separate term for the lacquer lets the stamped brass edge glint
        // without bleaching the dark red enamel on the way towards the fabric.
        if(f.opening.y<-3.f&&p.y<=f.opening.y+.018f&&p.y>f.opening.y-.989f&&
           p.z<.664f&&abs(p.x+.037f)<.584f&&!speakerCloth(in.params)){
            float gap=f.opening.y-p.y;
            float room=smoothstep(-.018f,.06f,gap)*(1.f-smoothstep(.79f,.989f,gap));
            room*=(1.f-smoothstep(.467f,.574f,abs(p.x+.037f)))*(1.f-smoothstep(.566f,.664f,p.z));
            float day=(1.f-f.sunlight.w)*room;
            float2 aperture=p.xz+float2(.524f,.646f)*gap-float2(.071f,.261f);
            float2 elliptical=aperture*float2(4.27f,5.52f);
            float cone=1.f-smoothstep(.48f,1.2f,dot(elliptical,elliptical));
            float u=aperture.x+.481f*aperture.y;
            float spread=.009f+.037f*gap;
            float slit=1.f-smoothstep(.041f,.057f+spread,abs(u-.021f));
            float rim=1.f-smoothstep(.004f,.009f+spread,abs(u+.102f));
            float stripe=cone*(.047f+.919f*slit+.712f*rim);
            float dim=1.f-smoothstep(.1f,.67f,f.opening.w);
            float3 shaftDir=normalize(float3(.524f,1.f,.646f));
            float light=saturate(dot(N,shaftDir)*1.27f+.04f);
            float catchlight=saturate(dot(R,shaftDir));
            float sheen=pow(catchlight,9.f)*(1.f-.65f*rough);
            float edge=smoothstep(.105f,.481f,abs(p.x+.037f));
            float pool=1.f-smoothstep(.064f,.339f,abs(p.x+.062f));
            float shade=(.201f+.324f*edge+.157f*smoothstep(.256f,.558f,p.z))*dim;
            hdr*=1.f-day*shade;
            // Project three sections of the moving case back along the incoming
            // beam. The old contact patch alone stopped exactly at its edge. The
            // silhouette now travels with the actual yaw, jump and open jaw.
            float cast=0.f;
            if(p.z<.011f&&ng.z>.84f&&f.anchor.w>.1f){
                float size=f.anchor.w;
                float air=max(0.f,f.anchor.z-.341f*size-p.z)/size;
                float2 along=f.projection.xy;
                float2 side=float2(along.y,-along.x);
                float2 point=(p.xy-f.anchor.xy)/size;
                float2 extent=float2(.19f,.457f);
                float spread=.034f+.078f*air;
                float rise=.22f+.099f*f.puppet.y;
                float outside=2.f;
                for(int j=0;j<3;j++){
                    float2 test=point+float2(.811f,1.548f)*(air+.029f+rise*(.5f*j));
                    float2 d=abs(float2(dot(test,side),dot(test,along)))-extent;
                    outside=min(outside,max(d.x,d.y)+.21f*max(-.055f,min(d.x,d.y)));
                }
                cast=(1.f-smoothstep(-spread,spread,outside))*(1.f-smoothstep(.62f,1.18f,air));
            }
            hdr*=1.f-.44f*day*cast*dim;
            float3 bronze=diff*light*2.57f+(.028f+.46f*metal)*light+F0*sheen*3.44f;
            float3 shaft=day*ao*float3(1.63f,1.073f,.602f)*bronze
                        *(stripe*(.217f+.783f*dim)+.087f*pool*dim)*(1.f-.977f*cast);
            if(kind==13u||kind==14u||kind==22u){
                // Compress only the bright lobe. The darker red flanks and
                // the crease along the lid stay on the original exposure.
                float energy=dot(shaft,float3(.26f,.62f,.12f));
                float over=max(0.f,energy-.39f);
                shaft*=1.f/(1.f+.33f*over*over/(.537f+over));
            }
            hdr+=shaft;
            float open=smoothstep(.169f,.94f,f.opening.w);
            float unlit=day*ao*(1.f-.817f*stripe)*(1.f-.61f*cast);
            float3 rimLight=float3(.067f,.121f,.184f)*saturate(.24f+.76f*N.y+.28f*N.z);
            float3 bounce=float3(.176f,.094f,.037f)*saturate(.49f-.59f*N.z)*pool;
            hdr+=unlit*(.042f+.793f*diff+.19f*F0)*(rimLight+bounce)*(.53f+.47f*open);
            if(in.params==0x877a0cu){
                // Solid .48/.53 is ReceiverArt's wound copper, between the
                // two heated valves on the Y axis. Resolve the glint only
                // while the 9.6 mm turns are still separated on screen.
                float wide=max(dot(dp1,dp1),dot(dp2,dp2));
                float detail=1.f-smoothstep(.000003f,.000032f,wide);
                float band=saturate(2.56f*(abs(R.y)-.579f));
                float warm=mix(.284f,band*band,detail);
                hdr+=day*ao*F0*float3(1.f,.731f,.456f)*(.119f+.613f*warm);
            }
        }
        // Short-range spill and elongated highlights from the receiver's
        // four heaters. Scope the evaluation to the physical cabinet and
        // the piece being pulled. No additional light/shadow render passes.
        if(f.heaters[0].w+f.heaters[2].w>.016f&&p.y< -2.53f&&p.y> -4.38f&&
           p.z<.798f&&abs(p.x+.037f)<.889f&&kind!=16u&&kind!=18u){
            float bounce=0.f,shine=0.f;
            for(int i=0;i<4;i++){
                float4 bulb=f.heaters[i];
                float3 to=bulb.xyz-p;
                float squared=dot(to,to);
                if(squared>.2025f||bulb.w<.008f)continue;
                float dist2=squared+.0048f;
                float3 dir=to*rsqrt(squared+.000042f);
                float edge=saturate(1.f-4.94f*squared);
                float radius=bulb.w*bulb.w;
                float power=.0119f*radius*edge*edge/dist2;
                bounce+=saturate(dot(N,dir)+.11f)*power;
                float3 axis=to-R*dot(to,R);
                axis.z*=.63f;
                float lobe=saturate(1.f-dot(axis,axis)/(.0027f+rough*rough*squared));
                shine+=saturate(dot(R,dir))*lobe*lobe*power;
            }
            float3 reflectedHeat=(diff+.027f+.084f*F0)*bounce;
            reflectedHeat+=shine*(.31f+1.84f*(1.f-rough))*F0;
            hdr+=ao*float3(1.51f,.448f,.092f)*reflectedHeat;
        }
        if(speakerCloth(in.params)){
            float2 aperture=p.xz-f.opening.xz;
            float core=exp(-dot(aperture,aperture)*36.57f);
            // Rounded gaps have the same mean area as the old square mask.
            float2 gap=.5f-abs(fract(t)-.5f);
            float pinholes=mix(1.f-smoothstep(.001f,.059f,dot(gap,gap)),.09425f,
                              smoothstep(.044f,.243f,footprint));
            float3 glow=float3(1.16f,.583f,.179f);
            float2 local=in.local.xz-float2(.0f,.219f);
            float falloff=exp(-dot(local,local)*7.79f);
            float backlight=(.039f+falloff*(.085f+.198f*pinholes)+core*(.221f+pinholes*.723f));
            if(f.opening.w>0.f){
                // Sunlight through the grille follows intact cloth and the torn hole.
                // A shaded rim suggests the driver behind it. Keep the weave tied to
                // the fabric as the door swings back, not to the camera or its pixels.
                float2 face=local*float2(.679f,1.f);
                float cone=1.f-smoothstep(.027f,.048f,dot(face,face));
                float angle=local.x+.481f*(local.y-.042f)-.108f;
                float stripe=1.f-smoothstep(.037f,.084f,abs(angle-.021f));
                float rim=1.f-smoothstep(.004f,.032f,abs(angle+.102f));
                float shaft=cone*(.17f+.81f*stripe+.519f*rim);
                float fold=saturate(1.f-3.1f*abs(local.x-.057f));
                float sun=smoothstep(.0f,.114f,f.opening.w);
                float pores=1.f-smoothstep(.141f,.571f,max(length(d1),length(d2)));
                float transmission=mix(.063f,pinholes,pores);
                hdr*=mix(1.f,.132f+.322f*shaft+.159f*fold,sun);
                backlight=mix(backlight,.012f+(.62f*shaft+.281f*core)*(.451f+transmission*1.54f),sun);
            }
            hdr+=glow*backlight*(1.f-.582f*f.sunlight.w);
        }
        if(f.opening.w>.0f&&p.y<f.opening.y&&p.y>f.opening.y-.88f){
            // Diffuse transmission through the fabric follows the torn patch. Keep
            // the narrow direct shadow on the boards and the shaded side of the case.
            float d=f.opening.y-p.y;
            float2 axis=f.opening.xz-L.xz*(d/max(.2f,L.y));
            float2 edge=(p.xz-axis)/(float2(.099f,.109f)+float2(.138f,.221f)*d);
            float falloff=exp(-dot(edge,edge)*1.24f)*(1.f-smoothstep(.47f,.86f,d));
            float wrap=saturate(.25f+.75f*dot(ng,L));
            float light=min(f.opening.w*1.86f,.19f+.76f*f.opening.w);
            hdr+=ao*(.71f*diff+.079f)*float3(1.44f,.931f,.386f)*falloff*wrap*light*(1.f-f.sunlight.w);
            // The inner rim of a fresh hole illuminates the adjacent cheek,
            // shed fibres and the bridge of the case. Make the bright core
            // grow continuously from the actual torn centre in Receiver.cpp.
            float lift=smoothstep(.197f,.941f,f.opening.w);
            float2 q=(p.xz-axis)/(float2(.031f,.019f)+float2(.081f,.114f)*lift+.103f*d);
            float core=saturate(1.f-dot(q,q));
            float spill=core*core*lift*(1.f-smoothstep(.317f,.687f,d));
            float3 innerKey=float3(1.114f,.829f,.472f)*(.483f*diff+.117f+.156f*F0);
            hdr+=innerKey*ao*wrap*spill*(1.f-f.sunlight.w);
        }
        if(kind==16u){
            if(in.params==0xff3d5110u){
                float pitch=max(length(dp1),length(dp2))*(1.f/0.052f);
                hdr=receiverTube(in,R,nv,ao,pitch,hdr);
            }else if(sodaGlass(in.params)){
                float span=sqrt(max(dot(dp1,dp1),dot(dp2,dp2)));
                hdr=pressedGlass(in,N,V,nv,ref,direct,indirect,albedo,ao,sodaGaps(f.biteLight.zw),
                                 soda,span,abs(dp1.z)+abs(dp2.z));
            }else if(in.params==0x9e10u){
                float edge=1.f-smoothstep(.824f,.944f,in.color.a);
                float graze=1.f-nv;
                if(soda>0.f&&abs(in.local.y+5.369f)<.052f&&p.z>1.02f&&p.z<1.79f){
                    // The static wash rack uses plain Glass too. Pale backing
                    // is already in the vertices. Keep each empty, even when
                    // inverted, with a soft return from the real opening.
                    float clear=nv*(1.f-edge);
                    hdr*=.923f-.114f*edge;
                    hdr+=ao*(.152f*clear*in.color.rgb*indirect+(.047f+.164f*graze*graze)*ref);
                }else{
                    // A glass section is the thickness of a pane. It cannot
                    // reflect a second full street facade at its chipped rim.
                    float glint=(.21f+.79f*edge)*(.28f+.72f*graze*graze);
                    hdr=hdr*(.834f-.127f*edge)+ao*glint*(.56f+.44f*shadow)*float3(.182f,.446f,.415f);
                }
            }else{
                // Warped reflections of the opposite windows, eaves and pale sky on old float glass.
                float2 smudgeUV=in.local.zx+in.local.y*float2(.336,.925);
                bool sash=sashPane(in.params);
                if(sash)smudgeUV=t*float2(.771f,1.19f);
                float glassDust=mix(.271f,low.sample(tri,smudgeUV*.64,5).r,.374f);
                float2 hit=(abs(ng.x)>.7?p.yz+R.yz*6.7/max(.34,abs(R.x)):p.xz+R.xz*3.4/max(.34,abs(R.y)));
                hit+=.036f*float2(sin(p.z*6.7+p.x*3.2),sin(p.y*6.6+p.z*2.97));
                // Measure the reflected skyline from the falling street. Using
                // world zero turned every lower-storey window by the quay black.
                if(sash)hit.y+=floorHeight-p.z;
                float3 skyColor=mix(float3(.164,.229,.264),float3(.32,.52,.74),smoothstep(-.5,.97,R.z));
                float canopy=4.6+sin(hit.x*.68)*1.7+.43*cos(hit.x*2.36);
                float2 panes=abs(fract(hit*float2(.592f,.357f))-.5f);
                float pane=(1.f-smoothstep(.34f,.411f,panes.x))*(1.f-smoothstep(.26f,.345f,panes.y));
                float3 facade=mix(float3(.135,.141,.124),float3(.022,.052,.066),pane);
                float edge=smoothstep(-.19,.28,hit.y-canopy);
                float fresnel=pow(saturate(1-nv),3.f);
                hdr=hdr*.65+mix(facade,skyColor,edge)*(.24+.58*fresnel);
                hdr+=float3(.028,.054,.083)*smoothstep(-.08,.46,R.z);
                hdr*=.837+1.24*glassDust;
                hdr+=float3(.021,.019,.01)*smoothstep(.236,.366,glassDust);
                if(sash){
                    float3 page=printField(t);
                    float seed=fract(page.z*.618034f+.213f);
                    float clear=revealWeight(page.xy,footprint);
                    float detail=1.f-smoothstep(.068f,.231f,footprint);
                    // A pale curtain a hand's breadth behind selected panes.
                    // Parallax is bounded at grazing angles. Its edge stays
                    // behind the stile and is clipped with the glass.
                    float tangent=dot(V.xy,float2(ng.y,-ng.x));
                    float2 behind=page.xy+.096f*float2(tangent,-V.z)/(.42f+nv);
                    float side=seed>.674f?1.f-behind.x:behind.x;
                    float fold=saturate(1.f-3.46f*abs(fract(side*8.27f)-.5f));
                    float hem=.27f+.246f*seed-.099f*behind.y;
                    float shade=(1.f-smoothstep(hem-.01f,hem+.031f+footprint,side))
                               *smoothstep(.408f,.596f,seed)*(.72f+.28f*fold*detail);
                    float3 linen=mix(float3(.216f,.123f,.062f),float3(.096f,.156f,.164f),step(.743f,seed));
                    float roof=1.f-smoothstep(.087f,.416f+min(footprint,.42f),abs(hit.y-canopy));
                    float sky=smoothstep(-.327f,.426f,R.z);
                    float3 silver=float3(.056f,.103f,.158f)*(.13f+.87f*sky);
                    float3 room=linen*shade*(.36f+.64f*nv);
                    float3 haze=silver*edge+float3(.073f,.061f,.041f)*roof;
                    float3 enamel=hdr*(.694f+.115f*page.y)+haze*(.54f+fresnel)+room;
                    float peak=max(0.f,dot(enamel,float3(.27f,.61f,.12f))-.436f);
                    hdr=(.64f+.36f*clear)*enamel/(1.f+.76f*peak);
                }
            }
        }else if(linedPane(in.params)){
            // A detached insert should keep the deep tint of coloured glass,
            // never the complete picture of the opposite house. A horizon and
            // the white of a fresh edge are sufficient as the slab rotates.
            float3 page=printField(t);
            float clear=revealWeight(page.xy,footprint);
            float sky=smoothstep(-.31f,.42f,R.z);
            float edge=1.f-nv;
            float3 returnLight=mix(float3(.036f,.031f,.026f),float3(.156f,.253f,.331f),sky);
            float signal=.183f+.38f*edge*edge+.29f*(1.f-clear);
            hdr=hdr*(.762f+.108f*clear)+returnLight*signal*(.54f+.46f*shadow);
        }
        if(sail){
            // Red canvas is translucent, especially from astern. Let the
            // actual yards and hull interrupt the low sun on the reverse.
            float pass=saturate(-sunN)*shadow;
            float3 transmitted=albedo*key*float3(.394f,.217f,.131f);
            float facing=saturate(1.f-nv);
            hdr+=pass*transmitted*ao+albedo*float3(.072f,.036f,.019f)*facing;
            float peak=max(.0f,dot(hdr,float3(.31f,.57f,.12f))-.547f);
            // A red sail can clip in just one channel long before its
            // luminance reaches a white point. Keep the dyed canvas folds.
            float red=max(0.f,hdr.r-1.19f);
            hdr*=1.f/(1.f+.54f*peak+.421f*bay*red);
        }
        if(kind==17){
            // Loose leaves have zero cover. Several layers of tea tips pass
            // less backlight than a single leaf, even on a broken piece.
            float transmission=saturate(dot(-L,N))*.78+.12;
            transmission*=1.f-.64f*in.local.w*in.local.w;
            if(in.local.w>.001f)hdr*=.86f;
            else{
                float mid=1.f-smoothstep(.001f,.035f,abs(in.uv.x-.5f));
                float vein=1.f-smoothstep(.019f,.062f,abs(fract((in.uv.y-.39f*abs(in.uv.x-.5f))*6.f)-.5f));
                float tip=saturate(in.uv.y);
                if(in.params==0xd311u&&in.local.z>.75f){
                    // CityArt's .83 blades bend at a real midrib. Filter the
                    // subpixel veins to their mean before lighting either side.
                    // The .83 kerb grass is authored below this height.
                    float day=1.f-f.sunlight.w;
                    mid=mix(mid,.036f,day*smoothstep(.027f,.152f,uvWidth.x));
                    vein=mix(vein,.081f,day*smoothstep(.019f,.081f,uvWidth.y+.39f*uvWidth.x));
                    float thin=(.53f+.443f*tip)*(1.f-.29f*mid)*in.color.a;
                    transmission*=mix(thin,1.f,f.sunlight.w);
                }else if(in.params==0xe211u&&in.local.z>.75f){
                    // The .89 inner bunch occludes its own back. Dry leaves at
                    // the studio well are at floor level and use the same finish.
                    mid*=f.sunlight.w;
                    vein=mix(.081f,vein,f.sunlight.w);
                    transmission*=mix(.283f,1.f,f.sunlight.w);
                }else{
                    // Thin leaves on the slope and on the first two plane
                    // trees. Resolve the rib on close leaves and average the
                    // serration into the blade once it covers only a few pixels.
                    float wide=smoothstep(.027f,.196f,uvWidth.x);
                    float narrow=smoothstep(.021f,.095f,uvWidth.y+.39f*uvWidth.x);
                    mid=mix(mid,.036f,wide);
                    vein=mix(vein,.081f,narrow);
                    transmission*=.689f+.228f*tip-.157f*mid;
                }
                hdr*=.65f+.42f*tip+.22f*mid+.059f*vein;
            }
            hdr+=albedo*shadow*key*float3(1.14,1,.42)*transmission;
            if(in.local.w<=.001f){
                float shoulder=max(0.f,hdr.g-.437f);
                float shade=saturate(1.f-nl*shadow);
                hdr*=1.f/(1.f+.44f*shoulder);
                hdr+=float3(.003f,.016f,.022f)*shade*ao;
            }
        }
        if(kind==18)hdr+=albedo*2.42;
        if(kind==24)hdr+=float3(2.3,1.82,1.08)*(.15+shadow);
        if(bay>0.f&&dark<1.f&&p.y>302.f&&p.y<913.f){
            // Park.cpp / Craft.hpp: lacquered rims, cream spokes, coloured
            // porcelain and rolled brass. Let the white of a sun glint turn
            // into the original pigment before it fills an entire spoke.
            uint finish=in.params&0xffffffu;
            bool paint=finish==0x47680du||finish==0x47510du;
            bool glaze=finish==0x8c16u||finish==0x8216u||finish==0x6316u;
            bool brass=finish==0xdd540eu;
            bool bulb=kind==18u;
            if(paint||glaze||brass||bulb){
                float zone=smoothstep(302.f,427.f,p.y)*(1.f-smoothstep(748.f,913.f,p.y));
                float coat=bay*(1.f-dark)*zone*smoothstep(-16.46f,-14.79f,p.z);
                if(bulb){
                    // Only the wheel's bulbs, not channel markers or the quay.
                    float2 hub=p.xy-float2(0.f,535.f);
                    coat*=1.f-smoothstep(27.f*27.f,38.f*38.f,dot(hub,hub));
                }
                float3 y=float3(.26f,.62f,.12f);
                if((paint||glaze)&&in.mark.w==0.f){
                    float white=clamp(min(hdr.x,min(hdr.y,hdr.z))-.127f,0.f,.61f);
                    float3 dye=saturate(in.color.rgb);
                    dye*=dye;
                    hdr+=(dye-dot(dye,y))*(.47f*coat*white);
                }
                // A monotone shoulder in scene light, ahead of aerial haze,
                // night lighting and display mapping. A single gain keeps hue.
                float peak=max(hdr.r,max(hdr.g,hdr.b));
                float over=max(0.f,mix(dot(hdr,y),peak,.29f)-.48f);
                float bend=1.f+.91f*over;
                hdr*=mix(1.f,bend/(bend+.548f*over*over),coat);
            }
        }
        if(dark>.001f){
            // A cool moon key, warm interiors, and the five nearest practical lights.
            // Point lighting runs only at night and uses a finite radius.
            float3 blue=hdr*float3(.054f,.088f,.197f)+albedo*float3(.021f,.037f,.079f);
            float3 toSubject=p-f.anchor.xyz;
            float inside=1.f-smoothstep(.56f,1.268f,length(toSubject)/max(.119f,f.world.x));
            float3 warm=float3(1.f,.477f,.153f);
            float strengthNear=0.f;
            for(int j=0;j<5;j++){
                float4 lamp=f.lights[j];
                if(lamp.w<.05f)continue;
                float3 dir=lamp.xyz-p;
                float dd=dot(dir,dir);
                float falloff=saturate(1.f-dd/(lamp.w*lamp.w));
                float dn=dot(N,dir)*rsqrt(.013f+dd);
                strengthNear+=falloff*falloff*(.099f+.811f*saturate(dn))*2.59f;
            }
            blue+=albedo*warm*min(strengthNear,2.112f)*(.51f+.49f*ao);
            blue+=albedo*float3(.68f,.577f,.482f)*inside*(.612f+.32f*nl);
            blue+=inside*float3(.074f,.109f,.157f)*pow(saturate(1.f-nv),3.f);
            if(p.y>74.f&&outer>.9f){
                // Blue light on the deck, roof caps and the turned shoulders
                // of the hull. The sky colour matches the moon's water path.
                float shore=smoothstep(74.f,99.f,p.y);
                float moon=saturate(dot(N,moonRay()));
                float rim=1.f-nv;
                float copper=in.params==0xff518e05u?1.f:0.f;
                float3 reflected=albedo*float3(.117f,.151f,.204f)+F0*.11f;
                reflected+=float3(.016f,.032f,.068f)*rim*rim;
                float3 edge=reflected*(.31f+.69f*moon)*(.457f+.543f*hemi);
                edge+=copper*albedo*float3(.163f,.052f,.027f)*(.53f+.47f*moon);
                blue+=edge*shore*ao*(1.f-.857f*inside);
                if(in.params==0xff009e04u)
                    blue+=float3(1.f,.587f,.182f)*(.672f+.927f*saturate(-ng.z));
            }
            if(distantPane(in.params)||sashPane(in.params)||linedPane(in.params)){
                blue+=eveningRoom(t,footprint)*(.94f-.412f*inside);
            }else if(kind==16&&!sodaGlass(in.params)){
                float edge=smoothstep(.36f,.77f,1.f-abs(N.z));
                float2 partition=floor(float2((p.x+.37f*p.y)*.921f,p.z*.494f));
                float amber=seededCell(partition);
                float on=smoothstep(.218f,.249f,amber);
                float interior=mix(.49f,.977f,on);
                float glassWarm=(1.f-inside)*edge*smoothstep(.87f,1.998f,floorHeight);
                blue+=float3(.927f,.398f,.079f)*glassWarm*interior*(.49f+.38f*amber);
            }
            if(in.params==0xed009e16u){
                // A milk-glass diffuser behind the real metal hands. Lift
                // the rim at dusk but leave the outer copper rings dark.
                // Every dial is narrower than the clock tower's half-width.
                // The smaller horizontal distance selects the face axis.
                float offset=min(abs(in.local.x),abs(in.local.y));
                float2 dial=float2(offset,in.local.z-15.929f)/1.976f;
                float r2=dot(dial,dial);
                float light=saturate(1.f-r2);
                float gilt=1.f-smoothstep(.007f,.075f,abs(r2-.687f));
                blue+=float3(.873f,.52f,.161f)*(.287f+.68f*light+.17f*gilt);
            }
            if(kind==25)blue+=albedo*float3(.782f,.524f,.287f);
            if(kind==17)blue+=albedo*float3(.037f,.059f,.088f);
            if(kind==18||kind==24)blue+=albedo*(kind==18?4.16f:2.84f);
            if(kind==20||kind==21||kind==23)blue+=albedo*.046f;
            if(in.params==0xff00ab15u){
                float rim=saturate(.24f+.76f*abs(dot(N,V)));
                blue+=float3(5.82f,2.77f,.698f)*(.65f+.35f*rim);
            }else if(in.params==0xff00ac15u){
                blue+=float3(.968f,.241f,.073f);
            }
            if(kind==11||kind==3){
                // Narrow pools of amber light on paving. The surface retains its original roughness.
                float fresnel=pow(saturate(1.f-nv),2.41f);
                blue+=warm*min(1.f,strengthNear)*(.087f+.21f*fresnel)*(.4f+.59f*ao);
                blue+=float3(.019,.042,.079)*fresnel;
            }
            float twilight=4.f*dark*(1.f-dark);
            float3 dusk=mix(float3(.892f,.548f,.371f),float3(.548f,.634f,.871f),1.f-nl*shadow);
            hdr=mix(hdr*(1.f+twilight*outer*(dusk-1.f)*.56f),blue,dark);
        }
    }
    if(kind==26){
        float time=f.rightTime.w;
        float2 st=p.xy;
        float2 t0=st*float2(.026,.086)+float2(.007,.018)*time;
        float2 t1=st.yx*float2(.124,.082)+float2(.041,-.016)*time;
        float2 d0=ln.sample(tri,t0,0).xy-.5;
        float2 d9=ln.sample(tri,t1,5).rg-.5;
        float swell=riverNoise(st*float2(.184,.473)+float2(time*.32,time*.042));
        float2 rip=float2(riverNoise(st*float2(.438,1.89)-float2(.18,.274)*time+swell*1.435),
                         riverNoise(st*float2(.973,.281)+float2(.37,.284)*time+swell*1.471))-.5;
        // One footprint for the two tight sun lobes and the small facets
        // that steer the reflected shoreline. Do not filter the boat wake.
        float2 cells=(abs(dp1.xy)+abs(dp2.xy))*float2(.973f,1.89f);
        float span=max(cells.x,cells.y);
        float unresolved=smoothstep(.16f,.68f,span);
        float distant=smoothstep(1.2f,5.1f,span);
        float seaDay=bay*(1.f-dark);
        float facet=1.f-max(seaDay,dark)*unresolved*(.31f+.41f*distant);
        float2 waves=d0*.34f+d9*.46f+rip*(float2(.176f,.387f)*facet)+float2(-.041f,.076f)*(swell-.5f);
        float4 bow=boatWater(st,f);
        waves+=bow.xy;
        float3 Nw=normalize(float3(waves,1));
        float fres=pow(1-saturate(dot(Nw,V)),3.3f);
        float3 re=reflect(-V,Nw);
        float hum=.21*swell+.72*riverNoise(st*float2(.055,.059)+float2(.47,-.13)+swell*.27);
        float3 river=mix(float3(.036,.137,.133),float3(.041,.265,.282),hum);
        // Sunlit sand at the foot of the quay, blue-green open water.
        // Use world distances and the very same bank as in Land.cpp. A
        // narrow wave rolls up the shoal without following the camera.
        float harbour=smoothstep(83.f,90.f,st.y)*(1.f-smoothstep(210.f,258.f,st.y));
        float shoreWeight=harbour*(1.f-f.effects.w);
        float riverDay=shoreWeight*(1.f-dark);
        float tide=0.f,shoalLight=0.f;
        if(shoreWeight>.001f){
            float side=st.x>0.f?1.f:-1.f;
            float shore=191.f+6.8f*fast::sin(.087f*st.y+side)+3.4f*fast::cos(.167f*st.y-.79f*side);
            float edge=218.f+4.1f*fast::sin(.065f*st.x)+1.06f*fast::sin(.51f*st.x);
            float delta=min(st.y-89.9f,shore-abs(st.x));
            float harbourWall=max(edge-st.y,89.f-abs(st.x-30.f));
            delta=min(delta,harbourWall)+.93f*rip.x+(swell-.5f)*1.07f;
            float shelf=1.f-smoothstep(1.6f,17.f,delta+4.f*(hum-.48f));
            shoalLight=shelf*shoreWeight;
            float3 deep=mix(float3(.012f,.091f,.151f),float3(.017f,.235f,.309f),hum);
            float3 shoal=mix(float3(.063f,.341f,.321f),float3(.177f,.561f,.481f),hum);
            river=mix(river,mix(deep,shoal,shelf),riverDay);
            float line=delta-.69f-.31f*fast::sin(time*2.66f+1.79f*hum);
            float run=1.f-smoothstep(.06f,.72f,abs(line));
            float returnWave=1.f-smoothstep(.024f,.49f,abs(line-1.739f-.81f*rip.y));
            float froth=run+.48f*returnWave*saturate(.31f+1.46f*rip.x);
            tide=froth*(.154f+.51f*swell)*shoreWeight*(1.f-.69f*distant);
        }
        float2 screen=in.p.xy*f.size.zw;
        float2 flicker=waves*float2(.043,.109)*clamp(46./max(z,1.f),.374,1.228);
        float2 mirrorUV=screen+flicker*(1.f-.29f*distant);
        float4 objects=mirror.sample(lin,clamp(mirrorUV,float2(.005),float2(.995)));
        // Do not stretch the last column of a boat across the entire
        // screen edge when a ripple samples beyond the reflection view.
        float2 bounds=min(mirrorUV,1.f-mirrorUV);
        objects*=smoothstep(-.008f,.009f,min(bounds.x,bounds.y));
        float focus=1.f-unresolved*(.6f+.31f*distant);
        float peak=1.f-unresolved*(.85f+.11f*distant);
        if(dark<1.f){
            float3 sky=mix(float3(.739,.792,.839),float3(.206,.479,.782),smoothstep(.0,.79,re.z));
            float horizonWarm=(1.-smoothstep(.08,.991,re.z))*f.effects.w;
            sky=mix(sky,float3(1.04,.634,.434),horizonWarm*.617);
            river=mix(river,float3(.019,.093,.165)+float3(.009,.196,.172)*hum,f.effects.w);
            float3 reflection=objects.rgb+(1.-objects.a)*sky;
            float ndl=saturate(dot(re,L));
            // Broaden before the waves are subpixel. Retain some sharp glints
            // on the approach and the original broad streaks at every distance.
            float shine=pow(ndl,874.f*focus)*(4.73f*peak)+pow(ndl,68.f)*.75+pow(ndl,13.f)*.15;
            hdr=mix(river*(.414+.586*shadow),reflection,.197+.616*fres+.124*objects.a)
                +float3(1,.838,.591)*shine*shadow;
            // Both highlights see the same piers as the main sun. Keep a
            // weak sky response under the boards and the full sun path beyond.
            float lit=1.f-.79f*seaDay*(1.f-shadow);
            hdr+=.193f*lit*pow(saturate(dot(Nw,H)),93.f);
            hdr+=.058f*max(0.f,rip.y*facet+.616f*waves.y);
            // Keep the sun path but let the blue body colour survive the
            // grazing white reflection. Compensate only the open river.
            float sheen=riverDay*(1.f-.85f*objects.a);
            hdr*=mix(float3(1.f),float3(.627f,.884f,.987f),sheen);
            hdr=mix(hdr,float3(.712f,.936f,.936f)*(.55f+.54f*shadow),tide);
            // Large moving bands of deeper water follow the channel,
            // under the much smaller facets already used by reflection.
            if(seaDay>.001f){
                float lane=riverNoise(st*float2(.0081f,.0129f)+float2(-.012f,.007f)*time+hum*.077f);
                float blue=smoothstep(.17f,.874f,.81f*lane+.19f*swell);
                float pool=seaDay*(1.f-.78f*fres)*(1.f-.97f*objects.a);
                float3 cool=mix(float3(.374f,.635f,.829f),float3(.516f,1.027f,.894f),blue);
                float3 through=float3(.003f,.037f,.033f)*saturate(blue+.31f*rip.y);
                hdr=mix(hdr,hdr*cool+through,pool);
            }
            if(f.effects.w>0.f){
                float3 gold=normalize(float3(.16,1,.234));
                float glitter=saturate(dot(re,gold));
                float streak=.462f*pow(glitter,49.f)+(4.26f*peak)*pow(glitter,857.f*focus);
                hdr+=float3(1.31f,.649f,.229f)*(f.effects.w*lit)*streak/(1.f+.227f*streak);
            }
        }
        if(dark>.001f){
            float3 nightBlue=float3(.003f,.021f,.048f)+float3(.012f,.029f,.044f)*hum;
            float3 waterSky=float3(.037f,.044f,.126f)+float3(.041f,.074f,.089f)*(1.f-saturate(re.z));
            float3 waterReflection=objects.rgb+(1.f-objects.a)*waterSky;
            nightBlue=mix(nightBlue,waterReflection,.246f+.532f*fres+.11f*objects.a);
            float spot=saturate(dot(re,moonRay()));
            // Broaden the moon path over unresolved waves just as for
            // the daylight path. Keep the silhouette of a piling and the
            // calmer water in its lee instead of bleaching the reflection.
            float moon=.154f*pow(spot,62.f)+2.46f*peak*pow(spot,478.f*focus);
            float openWater=(1.f-.581f*objects.a)*(.73f+.27f*shadow);
            nightBlue+=float3(.697f,.744f,.697f)*(moon/(1.f+.434f*moon))*openWater;
            nightBlue+=float3(.004f,.034f,.031f)*shoalLight*(1.f-.41f*objects.a);
            nightBlue=mix(nightBlue,float3(.098f,.242f,.263f),tide*.638f);
            for(int i=0;i<5;i++){
                float4 light=f.lights[i];
                if(light.w<.05f)continue;
                float3 toward=light.xyz-p;
                float dist2=dot(toward,toward);
                float range=1.81f*light.w;
                if(dist2>=range*range)continue;
                float inv=rsqrt(max(.0001f,dist2));
                float k=saturate(1.f-dist2*inv/max(.1f,range));
                float lamp=pow(saturate(dot(toward*inv,re)),22.f);
                nightBlue+=float3(1,.352f,.083f)*k*k*(.246f+1.54f*lamp);
            }
            hdr=mix(hdr,nightBlue,dark);
        }
        // Foam folds into the space vacated by the hull, then spreads thin.
        // World-space swell breaks up the edge without sampling the screen.
        float wash=0.f;
        if(f.pulse.y<0.f){
            float2 gap=st-f.pulse.zw;
            float span=clamp(.273f*f.anchor.w,4.21f,10.8f);
            float dist2=dot(gap,gap),span2=span*span;
            if(dist2<2.f*span2){
                float band=dist2/span2-1.167f+.265f*(-f.pulse.y)+.37f*(swell-.5f);
                float rim=saturate(1.f-3.7f*band*band);
                wash=(-f.pulse.y)*rim*rim*(.114f+.603f*swell);
            }
        }
        if(bow.z>.012f||wash>0.f){
            float lace=smoothstep(.124f,.747f,swell+.81f*rip.y+.38f*rip.x);
            float fine=.5f;
            if(f.optics.w>.5f&&span<.681f){
                // Folding the wave sheet gives the foam darker pools and
                // torn white crests. Stop before a bubble hits pixel scale.
                float2 cell=float2(st.x*1.92f-st.y*.717f,st.y*2.76f+st.x*1.47f);
                float bubble=riverNoise(cell+float2(-.32f,.65f)*time+1.567f*rip);
                fine=mix(bubble,.5f,smoothstep(.142f,.681f,span));
            }
            float density=bow.z*(.67f+.55f*swell+.714f*rip.x+.277f*lace);
            float crest=smoothstep(.196f,.622f,density+fine*.56f-.277f);
            float mist=smoothstep(.027f,.483f,density);
            float froth=mist*(.35f+.258f*lace)+crest*.391f;
            froth*=.71f+.29f*smoothstep(.164f,.441f,fine+.125f*rip.y);
            float3 milk=mix(float3(.727f,.946f,.997f),float3(.081f,.214f,.273f),dark);
            float curl=crest*smoothstep(.36f,.737f,fine+.12f*rip.y);
            milk+=curl*mix(float3(.356f,.347f,.281f),float3(.311f,.357f,.346f),dark);
            // Only the original wake carries the fast ripple. Fill uncovered
            // water up to the stronger coverage, never add two white caps.
            float light=.637f+.377f*shadow;
            float3 fill=(milk*light-hdr)*(.897f*max(0.f,wash-froth));
            hdr=mix(hdr,milk*(light+.256f*rip.y),froth*.897f)+fill;
        }
        ng=Nw;
    }
    if(kind==27){
        float froth=riverNoise(p.xy*float2(2.483,3.669)+float2(.18,1.033)*f.rightTime.w);
        // At long range an entire foam band can be less than one pixel
        // thick. Preserve its average, not individual high-contrast flecks.
        float along=smoothstep(78.f,306.f,z);
        float tops=mix(smoothstep(.243,.761,froth),.491f,along*.937f);
        float3 wash=mix(float3(.089,.34,.36),float3(.954,1.07,1.16),tops);
        // Foam is reflected light. At night a soft edge separates the shore
        // from the water without competing with buoys and lanterns.
        float3 moonWash=mix(float3(.031f,.073f,.103f),float3(.141f,.321f,.401f),tops);
        hdr=mix(wash,moonWash*(1.f-.366f*along),dark*(2.f-dark));
    }
    if(kind==28)hdr=albedo*4.94+.25;
    if(bankCloud){
        // The surface-net field holds optical thickness in vertex alpha.
        // Small-scale density travels with each cloud, even in a bank turn.
        float3 q=in.local.xyz;
        float2 wisps=float2(q.x-.34f*q.z,q.z+.72f*q.y);
        float2 cloud=low.sample(tri,wisps*.827f,1).rg;
        float detail=low.sample(tri,wisps*2.48f+.37f*cloud,5).g;
        float plume=saturate(.44f+.53f*dot(ng,L)+.37f*ng.z+.59f*(cloud.x-.37f)+.42f*(detail-.21f));
        float rim=1.f-saturate(dot(ng,V));
        float silver=rim*rim*(.13f+.73f*ao)*(.281f+.719f*saturate(dot(-V,L)));
        float3 cool=mix(float3(.328f,.434f,.589f),float3(.335f,.242f,.337f),f.effects.w);
        float3 lit=mix(float3(1.63f,1.59f,1.428f),float3(1.634f,.879f,.486f),f.effects.w);
        hdr=mix(cool,lit,plume*(.79f+.21f*ao))+silver*float3(1.95f,1.6f,1.24f);
        float moon=saturate(dot(ng,moonRay()));
        hdr=mix(hdr,float3(.016f,.024f,.061f)+float3(.053f,.092f,.15f)*(moon*moon+.64f*silver),dark);
    }else if(limestone||hilltop){
        // Oblique strata cut by steep, wet runnels. The strata continue
        // across triangle seams, while the moss hugs the sun-facing ledges.
        float3 rock=in.local.xyz;
        float2 layer=float2(rock.x+.69f*rock.y,rock.z+.087f*rock.x-.033f*rock.y);
        float2 mottling=low.sample(tri,layer*1.62f,2).rg;
        float2 flutes=float2(layer.x*4.46f+.42f*mottling.r,layer.y*.82f);
        float2 fissure=low.sample(tri,flutes,0).rg;
        float grit=low.sample(tri,t*1.324f+.41f*mottling,5).r;
        float scatter=clamp((grit-.23f)*1.85f+(mottling.g-.34f)*.84f,-.42f,.53f);
        // The same karst mesh may be a boulder or an entire headland.
        // Broad vegetation and vertical stains have a physical scale,
        // independent of how that mesh was stretched. Retire the finer
        // foliage once several metres project to a single pixel.
        float metres=max(length(dp1),length(dp2));
        float2 terrace=p.xy*float2(.084f,.109f)+p.z*float2(.028f,-.063f);
        float grove=riverNoise(terrace+.79f*mottling);
        float2 runnel=float2(.281f*p.x-.198f*p.y,p.z*.049f)+.581f*grove;
        float streak=riverNoise(runnel+.244f*fissure);
        float crown=.5f;
        if(metres<2.48f&&f.optics.w>.5f){
            float2 leaves=terrace*5.47f+.68f*runnel.yx+1.12f*streak;
            crown=mix(riverNoise(leaves),.5f,smoothstep(.437f,2.48f,metres));
        }
        float clusters=(grove-.5f)+.91f*(crown-.5f);
        float bed=layer.y*19.8f+.93f*mottling.r+.49f*fissure.g+.452f*grove;
        float band=(1.f-smoothstep(.017f,.117f,abs(fract(bed)-.5f)))*
                   (1.f-smoothstep(.16f,.68f,fwidth(bed)));
        float face=1.f-smoothstep(.04f,.67f,ng.z);
        float moss=hilltop?1.f:smoothstep(.234f,.83f,ng.z+.43f*scatter+.227f*(rock.z-.5f)+.52f*clusters);
        float groove=smoothstep(.23f,.43f,fissure.g);
        float3 stone=mix(float3(.078f,.095f,.116f),float3(.416f,.338f,.233f),
                         saturate(.781f-.61f*groove+.68f*scatter));
        stone*=1.f-face*(.173f*band+.14f*groove+.286f*streak);
        float3 green=mix(float3(.007f,.047f,.037f),float3(.163f,.293f,.054f),
                         saturate(.48f+.73f*scatter-.24f*face+.701f*clusters));
        float3 skin=.411f*albedo+.589f*mix(stone,green,moss);
        skin*=max(.5f,1.f+.56f*clusters+.46f*face*(.5f-streak));
        float nl=saturate(dot(L,ng)+.081f*(groove-.4f));
        float3 fill=float3(.334f,.483f,.584f)*(.65f+.35f*ng.z);
        float3 sun=mix(float3(1.63f,1.441f,1.18f),float3(1.456f,.942f,.59f),f.effects.w);
        hdr=skin*(1.f+.307f*scatter)*(fill+sun*(.26f+.74f*shadow)*nl);
        hdr=mix(hdr,skin*float3(.052f,.112f,.243f)*(.54f+.46f*nl),dark);
    }else if(kind==29){
        float lum=low.sample(tri,t*.149f,5).r;
        float leaf=low.sample(tri,t*.62f,0).g;
        hdr*=.479+lum*1.84+leaf*.633;
        hdr=mix(hdr,float3(.057,.151,.179),.41);
        hdr*=.54+.46*saturate(dot(N,L));
        // Water-darkened limestone meets the lighter, salt-stained shelf.
        // Preserve the painted verdure above it and the original silhouette.
        float coast=smoothstep(77.f,96.f,p.y);
        float high=p.z+16.84f+2.11f*(leaf-.332f)+(lum-.274f);
        float damp=1.f-smoothstep(.17f,2.96f,high);
        float shelf=1.f-smoothstep(.21f,1.43f,abs(high-2.16f));
        hdr*=1.f-coast*damp*float3(.472f,.358f,.201f);
        hdr+=coast*shelf*mix(float3(.076f,.069f,.058f),float3(.007f,.013f,.018f),dark);
    }
    if(kind==35u){
        // Diffuse transmission through the thin sunlit print.
        hdr+=albedo*(ng.y<0?.66f:.287f)*(1.f-.707f*f.sunlight.w);
    }
    if(kind==34u){
        // Rounded glass and phosphor lines remain attached to the cabinet
        // as it opens. Attenuate the line pattern below pixel resolution.
        bool rear=in.local.y<0.f;
        float2 center=rear?float2(0.f,.549f):float2(-.085f,.549f);
        float2 extent=rear?float2(.248f,.121f):float2(.316f,.177f);
        float2 uv=(in.local.xz-center)/extent;
        if(!rear)uv.x=-uv.x;
        uv*=1.f+.031f*dot(uv,uv);
        float sweep=.0f;
        float vertical=1.f;
        if(in.mark.z>.9f && in.mark.w==.0f){
            vertical=.013f+.987f*in.mark.x;
            if(in.mark.y>=.0f){
                float across=uv.y-(2.31f*in.mark.y-1.13f);
                sweep=(1.f-smoothstep(.0f,.31f,abs(across)))*(1.f-in.mark.y);
                uv.x+=sweep*(.038f+.073f*sin(4.22f+uv.y*47.f));
            }
        }
        float2 q=uv*float2(1.632f,.563f)+float2(-.5315f,2.203f);
        float greys=dot(moviePrint.sample(prints,movieUV(q)).rgb,float3(.299f,.587f,.114f));
        float scan=uv.y*72.f;
        float keep=1.f-smoothstep(.16f,.58f,fwidth(scan));
        float raster=1.f-(.099f+.073f*cos(6.2831853f*scan))*keep;
        float edge=1.f-.361f*smoothstep(.67f,1.29f,dot(uv,uv));
        float bloom=pow(saturate(1.f-dot(V,ng)),2.6f);
        float gloss=pow(saturate(dot(reflect(-V,ng),normalize(float3(-.43f,.31f,.75f)))),19.f);
        float3 tube=float3(.768f,.903f,.892f)*(.019f+greys*1.24f)*raster*edge;
        float mask=1.f-smoothstep(vertical,vertical+.057f,abs(uv.y));
        tube=tube*mask*(1.f-.394f*sweep)+float3(.39f,.62f,.561f)*((1.f-vertical)*mask+.167f*sweep);
        hdr=tube+hdr*.097f+float3(.063f,.112f,.123f)*bloom+.132f*gloss;
    }else if(kind==33u){
        float transmission=ng.y<0?1.f:.627f;
        float shadowFilm=puppetShadow(in.local.xz,f);
        hdr=hdr*.187f+moviePrint.sample(prints,movieUV(in.local.xz)).rgb*transmission*shadowFilm;
    }else if(f.projection.w>.5f&&p.y<-.92f&&abs(p.x)<2.611f){
        // Warm spill from the projection booth and the lift's call lights.
        float3 delta=float3(-1.491f,-3.925f,.42f)-p;
        float nearLamp=saturate(1.f-length(delta)/.944f);
        float cabinet=saturate(1.f-length(p-float3(-.53f,-3.036f,2.146f))/1.831f);
        float warm=nearLamp*nearLamp*1.88f+cabinet*cabinet*1.04f;
        hdr+=float3(1.16f,.613f,.221f)*warm*(diff+.041f);
        float falloff=saturate(1.f-abs(p.y+2.58f)/1.61f)*(1.f-smoothstep(.4f,1.5f,p.z));
        hdr+=float3(.124f,.083f,.042f)*diff*falloff*(1.f-.703f*dark);
    }
    if(f.projection.z>.0f){
        float3 gate=cinemaGate(p,f);
        // Cropping to the centre of the wide screen keeps the circular sun
        // round, even when a moving car is only part way into the image.
        float2 uv=.5f+gate.xy*float2(.2821f,.5f);
        float2 gx=dfdx(uv),gy=dfdy(uv);
        if(gate.z>.001f){
            float3 print=moviePrint.sample(prints,uv,gradient2d(gx,gy)).rgb;
            float sepia=dot(hdr,float3(.26f,.637f,.103f));
            float front=saturate(-dot(ng.xy,f.projection.xy)+.46f*ng.z);
            float incidence=.286f+.714f*front;
            float3 bounce=print*(.349f+.769f*min(sepia,1.56f))*incidence;
            float3 wash=float3(1.282f,.892f,.532f)*(.082f+sepia*.726f);
            hdr=mix(hdr,bounce+wash,gate.z*.897f);
            hdr+=float3(.349f,.221f,.103f)*gate.z*(1.f-abs(dot(V,ng)));
        }
    }
    float dist=max(z-.75,0.f);
    // Keep fine limewash and tile variation on broad sunlit gables.
    if(kind==4u||kind==7u){
        float oldTown=smoothstep(.36f,2.7f,p.y)*(1.f-smoothstep(67.f,118.f,p.y));
        float wall=oldTown*(1.f-f.sunlight.w)*smoothstep(.57f,1.87f,dot(hdr,float3(.24f,.64f,.12f)));
        hdr*=1.f-wall*(kind==4u?.33f:.19f)*float3(.97f,.99f,1.09f);
    }
    hdr*=mix(float3(1),float3(.88,.56,.56),f.world.z);
    float anchorDepth=length(f.eyeTan.xyz-f.anchor.xyz);
    float prominent=smoothstep(12.f,51.f,f.world.x);
    dist=subjectDistance(dist,anchorDepth,prominent);
    if(kind==26)hdr*=mix(float3(1),float3(.672,.875,1.022),bay);
    if(kind==28)hdr=mix(hdr,min(hdr,float3(3.1,1.73,.76)),bay*.76);
    // Atmospheric perspective preserves a warm strip of air behind the doorway
    dist*=1.-.615*f.effects.w;
    float density=.00311-.001778*smoothstep(1.,18.,f.world.x);
    float fog=1-exp(-dist*density);
    fog+=(.222-.156*bay)*smoothstep(169.,371.,dist)*(1.-fog);
    if(kind==26){
        float horizonFog=.92f*smoothstep(237.f,497.f,dist);
        float clear=bay*(1.f-dark)*(.318f+.184f*(1.f-smoothstep(107.f,292.f,dist)));
        fog=max(fog*(1.f-clear),horizonFog);
    }
    if(bankCloud)fog*=.448f;
    if(limestone||hilltop){
        // Peaked mist around the foot of each stack, opening onto a
        // green crown above. Equal fog for ridge vegetation and rock.
        float lowBank=1.f-smoothstep(.08f,.61f,in.local.z);
        fog*=.517f+.284f*lowBank+.217f*smoothstep(322.f,922.f,dist);
        fog+=.099f*lowBank*(1.f-fog);
    }
    // Daytime on the slope: separate the first roofs from the far bank.
    // The earlier haze raised both to the same pale cream in backlight.
    float valley=(1.f-dark)*(1.f-bay)*smoothstep(-.2f,5.f,p.y);
    fog*=1.f-.19f*valley*(1.f-smoothstep(94.f,218.f,dist));
    // Read the waterfront against the hills only once both camera and player
    // have cleared the doors. Measure depth behind the subject as the lens moves.
    float behind=z-anchorDepth;
    if(behind>136.f&&kind<26u&&kind!=17u&&kind!=18u&&kind!=24u){
        float outside=smoothstep(0.f,1.5f,min(f.eyeTan.y,f.anchor.y-1.35f));
        float street=outside*(1.f-smoothstep(90.f,179.f,f.anchor.y))*(1.f-prominent);
        float bank=smoothstep(136.f,410.f,behind)*(1.f-smoothstep(545.f,670.f,behind));
        // Leave clear air and full extinction fixed. Retire before the far clip.
        fog-=170.f*density*street*(1.f-dark)*bank*fog*(1.f-fog);
        // Bay.cpp locates the striped steel beacons either side of passX
        // and the enamel wheel across the inlet. At street scale the rim
        // and braces are about a pixel wide. Keep some pigment in
        // their unresolved white glints without thinning the sea mist.
        if(street>0.f&&dark<1.f&&p.y>295.f&&(kind==5u||kind==13u)){
            bool tower=kind==5u;
            float2 offset=tower?float2(abs(p.x-30.f)-77.5f,p.y-311.2f):p.xy-float2(0.f,535.f);
            float radius=tower?9.5f:27.f;
            float coast=1.f-smoothstep(radius*radius,1.88f*radius*radius,dot(offset,offset));
            // Leave the dark lacquer pontoon at waterZ + 0.144 unchanged.
            float raised=smoothstep(-16.4f,-13.6f,p.z);
            float metresPerPixel=2.f*z*f.eyeTan.w*f.size.w;
            float cover=street*bank*coast*raised*(1.f-dark)*smoothstep(.115f,.54f,metresPerPixel);
            // Reassign only a common RGB component. The correction has
            // zero luminance before fog. Already saturated paint is left alone.
            float3 coat=saturate(in.color.rgb);
            coat*=coat;
            float grey=dot(coat,float3(.26f,.62f,.12f));
            float white=clamp(min(hdr.r,min(hdr.g,hdr.b)),0.f,.245f);
            hdr+=(coat-grey)*(.68f*cover*white/max(.154f,grey));
        }
    }
    float3 horizon=kind==26?float3(.179,.349,.429):mix(float3(.401,.618,.859),float3(.302,.535,.782),valley);
    horizon=mix(horizon,kind==26?float3(.266,.411,.453):float3(.379,.456,.545),f.effects.w);
    if(kind==28)fog*=1.-.45*f.effects.w;
    if(limestone||hilltop)horizon=mix(horizon,float3(.139f,.315f,.379f),.64f);
    float3 haze=mix(float3(.98,.73,.52),horizon,outer);
    haze=mix(haze,mix(float3(.06,.022,.009),float3(.019,.033,.079),outer),dark);
    if(in.mark.z==-2.f&&in.mark.w==0.f){
        // A light-sensitive plate starts milky and develops in the dark.
        // All light and glints on the surrounding brass remain physical.
        float3 emulsion=in.color.rgb*in.color.rgb;
        float grey=dot(emulsion,float3(.27f,.61f,.12f));
        float3 ink=mix(grey*float3(.96f,.85f,.64f),emulsion,.75f);
        float3 fresh=mix(.062f*hdr+.218f*float3(.78f,.853f,.72f),.127f*hdr+.411f*ink,in.mark.x);
        hdr=fresh+.108f*in.mark.y*float3(1.f,.882f,.54f);
    }
    // The case teeth catch the warm light bounced by the tongue.
    // Keep the sockets dark, including in profile under the radio lid.
    if(kind==22u&&(in.params>>24u)==220u){
        float rim=1.f-saturate(abs(dot(ng,V)));
        float bounce=.085f+.123f*rim*rim;
        hdr+=bounce*float3(1.f,.902f,.752f)*ao*ao*(1.f-.51f*f.sunlight.w);
    }
    if(f.atmosphere.x>.5f){
        // A cut wire affects just its own room and the light leaking
        // through the grille. Keep the two lamp rows at the threshold.
        float3 stage=f.atmosphere.yzw;
        float room=floor((f.anchor.y-9.f)/12.f);
        float endWall=abs(p.y-15.f-12.f*room);
        float local=1.f-smoothstep(5.43f,7.03f,endWall);
        float shade=stage.x;
        float depth=stage.y;
        float lightsOut=stage.z*local;
        float hero=1.f-smoothstep(.57f,1.521f,length(p-f.anchor.xyz)/max(.231f,f.anchor.w));
        bool glow=kind==18u||kind==24u||kind==28u;
        if(!glow){
            float darken=lightsOut*(1.f-.56f*hero);
            hdr*=mix(float3(1),float3(.206f,.338f,.464f),darken);
            // Warm ground bounce from the coloured shop tiles; blocked
            // daylight is cooler near the high pump-room windows.
            float bounce=saturate(.83f-.117f*p.z-.284f*ng.z);
            hdr+=shade*bounce*c*c*float3(.167f,.108f,.065f)*(1.f-lightsOut*.76f);
            hdr*=1.f-shade*float3(.086f,.058f,.012f);
            // Physical corners and the lower window reveals of each shop.
            // Relative position belongs to the surface, not to the camera,
            // to avoid reversing the shadows on a return through a gate.
            float along=abs(fract((p.y-9.f)/12.f)-.5f)*12.f;
            float edge=4.928f-abs(p.x);
            float wallFall=1.f-smoothstep(.018f,.923f,edge);
            float jamb=(1.f-smoothstep(5.1f,5.91f,along))+.001f;
            float arch=smoothstep(1.61f,2.11f,abs(p.x))*(1.f-saturate(jamb));
            float foot=(1.f-smoothstep(.016f,1.28f,p.z))*max(wallFall,arch);
            float high=smoothstep(2.11f,4.77f,p.z);
            float cover=(.344f*foot+.157f*high)*(1.f-.68f*hero);
            cover*=1.f-smoothstep(4.97f,5.62f,abs(p.x));
            hdr*=1.f-cover*float3(.86f,.99f,1.09f);
            // A grazing highlight on the side facing the windows picks
            // out a moving jar from the cabinet behind it.
            float glassEdge=1.f-saturate(abs(dot(ng,V)));
            float lampEdge=glassEdge*glassEdge*saturate(.29f+ng.z+.29f*abs(ng.x));
            hdr+=lampEdge*float3(.092f,.076f,.049f)*ao*(.3f+hero*.77f)*
                 (1.f-lightsOut)*local*(1.f-depth);
            if(ng.z>.96f&&p.z<.013f){
                float track=abs(abs(p.x)-1.282f);
                float grime=(1.f-smoothstep(.028f,.111f,track))*(1.f-depth);
                hdr*=1.f-.179f*grime;
            }
            if(depth>.001f){
                float now=f.rightTime.w;
                float2 card=p.xy+float2(.394f,-.285f)*p.z;
                float2 bend=sin(card.yx*float2(1.97f,1.41f)+float2(now*.74f,-now*.617f));
                // A trough focuses the sunlight when the local map from
                // the moving surface to the sand folds. Sum four wave
                // curvatures along their directions, then look for small
                // determinants. The field stays coherent on passing fish,
                // pillars and the floor, including on the far side of a cut.
                float2 pos=card+.173f*bend;
                float4 phase=pos.x*float4(6.61f,-2.077f,3.695f,10.41f)
                            +pos.y*float4(1.874f,5.677f,-6.91f,8.025f)
                            +now*float4(.88f,.587f,.657f,-1.142f);
                float4 waves=fast::cos(phase)*float4(.836f,.674f,.619f,.35f);
                float xx=dot(waves,float4(.926f,.118f,.222f,.627f));
                float yy=dot(waves,float4(1.f))-xx;
                float xy=dot(waves,float4(.262f,-.323f,-.416f,.484f));
                float fold=abs((1.f+xx)*(1.f+yy)-xy*xy);
                float px=min(.339f,7.82f*max(length(dp1),length(dp2)));
                float width=.142f+px;
                float line=width*width/(width*width+fold*fold);
                line*=.174f/(.135f+px);
                float direct=saturate(.358f+.554f*ng.z);
                float tendril=line*direct*(1.f-smoothstep(5.33f,16.f,dist));
                // Retain the hue of the near corals and weathered brass.
                // The slowly travelling wavefront has two ridges, so the
                // sun flecks continue over a rolling float without tiling.
                float pulse=smoothstep(-.23f,.92f,bend.x*.69f+bend.y*.41f);
                float shaft=smoothstep(.31f,.96f,sin(card.x*2.17f+card.y*.667f+
                              bend.x*.327f+now*.28f)*.734f+.379f*bend.y);
                float lateral=smoothstep(.97f,3.84f,abs(p.x));
                float sand=(1.f-smoothstep(.009f,.046f,p.z))*saturate(ng.z);
                float ripple=sin(card.y*19.8f+bend.x*2.14f+card.x*5.371f);
                float swell=1.f+.067f*ripple*sand*(.31f+.69f*pulse);
                float beam=(.76f+.29f*pulse+.17f*shaft)*swell*(1.f-.25f*lateral);
                float3 shallow=float3(.759f,.947f,1.035f)*beam;
                float3 rim=float3(.076f,.343f,.47f)*lampEdge;
                float3 streak=tendril*float3(.57f,.932f,.789f)*(.55f+.571f*shaft+.147f*pulse);
                hdr*=mix(float3(1),shallow+streak,depth*(1.f-.58f*hero));
                hdr+=depth*(rim*.37f+float3(.052f,.112f,.092f)*tendril);
            }
        }
        float gateGlow=1.f-smoothstep(0.f,2.43f,abs(p.y-20.83f-room*12.f));
        float3 daylight=mix(float3(.692f,.743f,.717f),float3(.241f,.354f,.417f),shade);
        daylight=mix(daylight,float3(.077f,.143f,.213f),lightsOut*(1.f-.347f*gateGlow));
        float3 seawater=mix(float3(.015f,.116f,.206f),float3(.057f,.352f,.367f),
                            smoothstep(-.153f,3.46f,p.z));
        haze=mix(daylight,seawater,depth);
        float bank=smoothstep(.19f,17.6f,max(z-.35f,0.f));
        float air=bank*(.115f+shade*.198f+lightsOut*.202f);
        float wash=1.f-exp(-max(.0f,z-1.16f)*.114f);
        if(depth>.01f){
            float plane=p.x+.382f*p.z;
            float caustics=sin(plane*2.47f+.787f*p.y+.227f*f.rightTime.w);
            float beam=smoothstep(.43f,.94f,caustics)*smoothstep(.213f,2.31f,p.z);
            haze+=float3(.061f,.143f,.138f)*beam*depth;
        }
        fog=saturate(mix(air,wash,depth))*(1.f-.79f*hero);
        if(glow)fog*=.614f;
    }
    hdr=mix(hdr,haze,fog);
    Pixel o; o.hdr=half4(half3(max(hdr,.0001)),lensDepth(z));o.aux=half4(half3(ng),half(z));return o;
}

// A fragment that can punch a hole through an occluder has to run before
// visibility is resolved. Give solid batches a separate, discard-free entry
// point, with exactly the same material and light computation.
// Only the cutout pass exports a mask. Solid materials and shadow maps
// keep early depth and their original pipelines. Facing the falling loft,
// a wall-space fade can be 90 pixels wide. Narrow it in screen space
// and let MSAA resolve the edge instead of discarding random pixels.
fragment CutPixel shadeTownV5(Out in [[stage_in]], constant Frame &f [[buffer(0)]],
 texture2d_array<float> hi[[texture(0)]], texture2d_array<float> hn[[texture(1)]],
 texture2d_array<float> low[[texture(2)]],texture2d_array<float> ln[[texture(3)]],
 depth2d<float> closeMap[[texture(4)]], depth2d<float> cityMap[[texture(5)]], depth2d<float> movers[[texture(6)]],depth2d<float> streetMap[[texture(7)]],depth2d<float> skyMap[[texture(13)]],texture2d<float> letters[[texture(8)]],texture2d<float> mirror[[texture(10)]],
 texture2d<float> poster[[texture(11)]],texture2d<float> moviePrint[[texture(12)]],depth2d<float> playerDepth[[texture(14)]]) {
    uint mask=coverageMask(in,f);
    // Falling facades can pass across an entire front portrait. Resolve
    // close overlap against the actual mast, roof, teeth and hull rather
    // than enlarging the cone over a whole neighbouring shop.
    if(in.cut>=1.0625f&&in.cut<=1.09375f&&mask){
        float z=dot(in.wp-f.eyeTan.xyz,f.directionAspect.xyz);
        float center=dot(f.anchor.xyz-f.eyeTan.xyz,f.directionAspect.xyz);
        if(z<center+.84f*f.anchor.w){
            float raw=playerDepth.sample(pointS,in.p.xy*f.size.zw);
            // Bias by a projected pixel, not a fraction of the vehicle.
            // The previous overlap band could leave a vertical sliver of
            // a tumbling wall on the cab or rigging after it had passed.
            float pixel=2.f*z*f.eyeTan.w*f.size.w;
            if(raw<.99999f&&(1.f-raw)*(z-pixel)<.065f*f.anchor.w)mask=0;
        }
    }
    if(!mask)discard_fragment();
    Pixel p=paintTown(in,f,hi,hn,low,ln,closeMap,cityMap,movers,streetMap,skyMap,letters,mirror,poster,moviePrint);
    return {p.hdr,p.aux,mask};
}

fragment Pixel shadePlain(Out in [[stage_in]], constant Frame &f [[buffer(0)]],
 texture2d_array<float> hi[[texture(0)]], texture2d_array<float> hn[[texture(1)]],
 texture2d_array<float> low[[texture(2)]],texture2d_array<float> ln[[texture(3)]],
 depth2d<float> closeMap[[texture(4)]], depth2d<float> cityMap[[texture(5)]], depth2d<float> movers[[texture(6)]],depth2d<float> streetMap[[texture(7)]],depth2d<float> skyMap[[texture(13)]],texture2d<float> letters[[texture(8)]],texture2d<float> mirror[[texture(10)]],
 texture2d<float> poster[[texture(11)]],texture2d<float> moviePrint[[texture(12)]]) {
    return paintTown(in,f,hi,hn,low,ln,closeMap,cityMap,movers,streetMap,skyMap,letters,mirror,poster,moviePrint);
}

// Integrated quartic density along the visible part of a dust ellipsoid.
// In scaled coordinates the ray segment through the cloud is [-r,r]. The
// front and back are clipped to the camera and the nearest real surface.
float airborneDust(float3 eye,float3 look,float depth,float3 center,float3 extent){
    float3 start=(eye-center)/extent;
    float3 d=look/extent;
    float speed=length(d);
    float3 axis=d/max(speed,.0001f);
    float k=-dot(start,axis);
    float3 a=start+k*axis;
    float h2=1.f-dot(a,a);
    if(h2<=.0001f)return 0.f;
    float r=sqrt(h2);
    float2 l=clamp(float2(-k,depth*speed-k),float2(-r),float2(r))/r;
    float2 u=l*l;
    float2 integral=l*(1.f+u*(-.6666667f+u*.2f));
    return max(.0f,(integral.y-integral.x)*r*h2*h2);
}
// Half-resolution radiance, ambient occlusion and discrete sun shaft integration.
fragment half4 atmospheric(Screen in [[stage_in]],constant Frame& f[[buffer(0)]],
 texture2d<half> gbuffer[[texture(1)]],depth2d<float> closeMap[[texture(2)]],
 depth2d<float> cityMap[[texture(3)]],depth2d<float> studioDepth[[texture(4)]]){
    float2 t=in.uv, texel=f.size.zw;
    float3 look=ray(t,f);
    // The colour pass resolves MSAA, then this pass runs at half size.
    // Snap positions to the same pixel centres as the geometric normal.
    // Without this, perfectly flat floorboards occlude themselves at a
    // grazing view, which looks like moving pepper on a toy-scale floor.
    float2 site=(floor(t*f.size.xy)+.5f)*texel;
    float4 sample=float4(gbuffer.sample(pointS,site));
    float3 N=sample.xyz;
    float z=sample.w;
    float rnd=noise(floor(in.p.xy));
    float occlusion=0;
    if(z<max(28.f,f.world.x*5.6f)&&dot(N,N)>.3f){
        float a=6.2831853f*fract(52.982f*fract(dot(in.p.xy,float2(.06711056f,.00583715f))));
        float2 dir=float2(fast::cos(a),fast::sin(a));
        float2 r=1.f/float2(f.directionAspect.w,1.f);
        float radius=clamp(z*.148f,.041f,.52f*max(1.f,f.world.x*.36f));
        float2 offset=radius/(2.f*f.eyeTan.w*max(.06f,z))*r;
        float3 centre=ray(site,f)*z;
        // The inner four samples hug joints. The outer samples see the
        // underside of a shelf or the bend where a door meets a wall.
        float fine=0.f,wide=0.f;
        float grain=max(.00028f,z*(.00043f+f.size.w*.314f));
        int count=f.optics.w>1.5f?21:14;
        float stride=1.f/float(count);
        for(int i=0;i<count;i++){
            float d=(i+.54f)*stride;
            float2 uv=site+dir*(d*d*.963f+.033f)*offset;
            uv=(floor(uv*f.size.xy)+.5f)*texel;
            float4 s=float4(gbuffer.sample(pointS,uv));
            float3 D=ray(uv,f)*s.a-centre;
            float len2=dot(D,D)+grain*grain;
            float inv=rsqrt(len2);
            float distance=len2*inv;
            float angle=max(0.f,(dot(D,N)-grain*.84f)*inv-.033f);
            float range=saturate(1.f-distance/radius);
            float joint=saturate(.94f-dot(s.xyz,N)*.82f);
            float hit=angle*range;
            fine+=hit*range*joint;
            wide+=hit;
            dir=float2(-.737369f*dir.x-.67549f*dir.y,.67549f*dir.x-.737369f*dir.y);
        }
        float energy=stride*(1.77f*wide+1.98f*fine);
        occlusion=min(.746f,energy/(1.f+.435f*energy));
    }
    float scatter=0;
    if(f.eyeTan.y<.25&&f.eyeTan.y>-5.76&&abs(f.eyeTan.x)<2.95&&look.y>-.15&&f.world.y>.5){
        float len=min(z, min(6.f,(.28-f.eyeTan.y)/max(.001,look.y)));
        float3 origin=f.eyeTan.xyz;
        float weight=1.f;
        if(sodaRoomVisible(f)){
            // The moving shutters never enter closeMap. Integrate workshop
            // air only on the west part of the visible segment, including
            // a look back from the east. Use the wall thickness for rays
            // nearly parallel to the jamb and ease out at the camera limit.
            float run=look.x*len;
            float west=saturate(.5f+(2.685f-origin.x-.5f*run)/max(.115f,abs(run)));
            weight=1.f-smoothstep(2.685f,2.95f,origin.x);
            if(run<0.f)origin+=look*(len*(1.f-west));
            len*=west;
        }
        if(len>0.f){
            float3 start=shadowUv(f.nearLight,origin);
            float3 delta=(shadowUv(f.nearLight,origin+look*len)-start)/12.f;
            for(int i=0;i<12;i++){
                float3 q=start+delta*(i+rnd);
                scatter+=closeMap.sample_compare(shadowS,q.xy,q.z)*step(.001f,boundary(q));
            }
            scatter*=.00175*len*(.46+1.86*pow(saturate(dot(normalize(look),f.sunlight.xyz)),6.f));
            if(f.world.x<1.38f&&look.y>.035f){
                float3 x=origin+look*(len*.56f);
                scatter*=.842f+.481f*shopDay(x,f.doorway);
                float age=f.gust.y;
                if(f.gust.z>0.f&&age<1.61f){
                    float3 debrisCenter=float3(f.gust.x,.067f-.57f*age,.386f+.103f*age);
                    float s=clamp(dot(debrisCenter-f.eyeTan.xyz,look)/max(.01f,dot(look,look)),0.f,z);
                    float3 d=(f.eyeTan.xyz+s*look-debrisCenter)/(.611f+.167f*age);
                    float dust=saturate(1.f-dot(d,d));
                    scatter+=.036f*f.gust.z*dust*dust*(1.f-smoothstep(.15f,1.55f,age));
                }
            }
            scatter*=weight;
        }
    }
    if(f.atmosphere.x>.5f&&f.optics.w>.5f){
        int hall=int(floor((f.anchor.y-9.f)/12.f));
        if(coveredBay(hall)&&hall!=8){
            // A short, depth-limited chord of lit dust. Stop at the
            // first real surface and fade out before the next gate.
            float gate=max(0.f,6.f-abs(f.anchor.y-(15.f+12.f*float(hall))));
            float reach=min(z,7.1f);
            float3 nearQ=shadowUv(f.nearLight,f.eyeTan.xyz);
            float3 stepQ=(shadowUv(f.nearLight,f.eyeTan.xyz+look*reach)-nearQ)*.125f;
            float lit=0.f;
            for(int j=0;j<8;j++){
                float3 q=nearQ+stepQ*(float(j)+rnd);
                lit+=closeMap.sample_compare(shadowS,q.xy,q.z)*smoothstep(.02f,.12f,boundary(q));
            }
            float sun=saturate(dot(normalize(look),f.sunlight.xyz));
            float visible=smoothstep(.14f,1.12f,gate)*(1.f-f.atmosphere.w);
            scatter+=.000693f*visible*lit*reach*(.613f+1.28f*sun*sun);
        }
    }
    if(f.studio.w>=0.f){
        // Integrate the daylight in the dust under the glazed roof. Use
        // the same light-space projection as the sharp bars on the floor
        // and stop at the first visible surface, including the vehicle.
        float visible=f.studioDaylight;
        float reach=min(z,5.33f);
        float strength=.0f;
        float3 uv0=shadowUv(f.studioLight,f.eyeTan.xyz);
        float3 delta=shadowUv(f.studioLight,f.eyeTan.xyz+reach*look)-uv0;
        for(int j=0;j<7;j++){
            float u=(float(j)+rnd)*(1.f/7.f);
            float3 q=f.eyeTan.xyz+look*(u*reach);
            float edge=min(min(q.x+5.82f,-2.75f-q.x),min(q.y+5.43f,-.273f-q.y));
            float inside=smoothstep(.0f,.22f,edge)*(1.f-smoothstep(2.67f,3.01f,q.z));
            if(inside<=0.f)continue;
            float3 uv=uv0+delta*u;
            float roof=smoothstep(-2.93f,-2.34f,q.y+.22f*(2.97f-q.z));
            strength+=inside*(.196f+.804f*roof)*studioDepth.sample_compare(shadowS,uv.xy,uv.z-.00016f);
        }
        float glare=saturate(dot(normalize(look),f.studio.xyz));
        scatter+=visible*(.00397f+.0163f*glare*glare)*strength*reach;
    }
    // The two drifting puffs can cross the wall into the repair shop.
    // Retain them when the roof itself is entirely outside the view.
    if(f.studioDaylight>0.f&&f.plaster.w<1.27f){
        // A chalk puff stays behind when the teeth move on. The two
        // sides drift apart and sink independently under gravity.
        float age=f.plaster.w;
        float3 at=f.plaster.xyz;
        float u=smoothstep(.0f,.49f,age);
        float3 radius=float3(.142f,.228f,.176f)+u*float3(.212f,.207f,.212f);
        float3 drift=float3(.074f+.197f*age,.031f*age,.0f);
        at.z+=.189f*age-.314f*age*age;
        float air=airborneDust(f.eyeTan.xyz,look,z,at+drift,radius);
        air+=.76f*airborneDust(f.eyeTan.xyz,look,z,at-drift,radius*1.091f);
        float kick=smoothstep(.0f,.064f,age)*(1.f-smoothstep(.192f,1.27f,age));
        scatter+=f.studioDaylight*air*kick*.128f;
    }
    if(f.biteLight.x+f.biteLight.y>0.f){
        // Two small puffs at most. Keep geometry in front of the cut clean.
        float air=0.f;
        for(int i=0;i<2;i++){
            float4 puff=f.biteAir[i];
            if(f.biteLight[i]<=0.f)continue;
            float3 d=puff.xyz-f.eyeTan.xyz;
            float3 leg=cross(look,d);
            if(dot(leg,leg)>=puff.w*puff.w*dot(look,look))continue;
            float3 axis=puff.w*float3(1.f,.96f,.693f);
            air+=f.biteLight[i]*airborneDust(f.eyeTan.xyz,look,z,puff.xyz,axis);
        }
        float rim=saturate(dot(normalize(look),f.sunlight.xyz));
        scatter+=min(.146f,air)*(.683f+.417f*rim*rim);
    }
    if(f.scuff[0].w>0.f){
        // Very short kick of warm dust under a sliding toy. Clip each
        // ellipsoid to scene depth so it cannot wash out a wheel or a jaw.
        float size=clamp(f.world.x,.18f,.67f);
        float light=0.f;
        for(int j=0;j<6;j++){
            float4 mark=f.scuff[j];
            if(mark.w<=0.f)break;
            float age=1.f-mark.w;
            float width=size*(.107f+.162f*age);
            float3 ellipse=width*float3(.937f,1.168f,.629f);
            float fade=smoothstep(0.f,.144f,age)*mark.w*mark.w;
            light+=fade*airborneDust(f.eyeTan.xyz,look,z,mark.xyz,ellipse);
        }
        float sun=saturate(dot(normalize(look),f.sunlight.xyz));
        scatter+=min(.181f,light*(.083f+.077f*sun*sun))*(1.f-f.sunlight.w);
    }
    if(f.pulse.y>0.f&&f.world.y>.5f&&f.world.x<1.32f){
        // The loose joint sheds a narrow puff. The seat lands later and
        // drives two fans of grit out of its opposite ends. Use the existing
        // door aperture and low sun for forward scattering, not a screen flash.
        float age=f.pulse.y;
        float backlight=saturate(dot(normalize(look),f.sunlight.xyz));
        float scatterGain=(.28f+.72f*backlight*backlight)*(1.f-f.sunlight.w);
        float sign=f.pulse.z<.018f?-1.f:1.f;
        float3 leg=float3(f.pulse.zw,.101f)+float3(sign*.213f,-.134f,.244f)*age;
        float3 radius=float3(.119f,.101f,.106f)+age*float3(.331f,.234f,.318f);
        float puff=airborneDust(f.eyeTan.xyz,look,z,leg,radius);
        float fade=smoothstep(.0f,.064f,age)*(1.f-smoothstep(.091f,.758f,age));
        float light=puff*fade*(.079f+.162f*shopDay(leg,f.doorway));
        if(age>.389f){
            float t=age-.389f;
            float shape=smoothstep(.0f,.073f,t)*(1.f-smoothstep(.119f,1.26f,t));
            float3 size=float3(.262f,.199f,.079f)+t*float3(.461f,.371f,.391f);
            for(int j=-1;j<=1;j+=2){
                float3 q=float3(.018f+j*(.287f+.214f*t),-2.12f-.116f*t,.043f+.236f*t);
                float dust=airborneDust(f.eyeTan.xyz,look,z,q,size);
                light+=dust*shape*(.061f+.188f*shopDay(q,f.doorway));
            }
        }
        scatter+=scatterGain*light;
    }
    if(f.loft.z>.0f && f.loft.w>=.0f && f.loft.w<2.44f){
        // A halo of fine dust falls through the new opening. Clip the
        // shaft against the actual scene depth so it never washes over a face.
        float age=f.loft.w;
        float reach=min(z,4.73f);
        float dust=.0f;
        for(int j=0;j<6;j++){
            float3 p=f.eyeTan.xyz+look*((float(j)+rnd)*reach/6.f);
            float drop=1.579f-p.z;
            float2 local=p.xy-mix(f.loft.xy,float2(.0f,-2.098f),.58f);
            local.y-=.088f*drop;
            float radius=.268f+.366f*smoothstep(.0f,.677f,age)+.135f*drop;
            float t=age-.072f*(1.f+sin(p.x*11.6f+p.y*7.02f));
            float cloud=1.f-smoothstep(.46f*radius,max(.002f,radius),length(local));
            float low=.5f*7.8f*max(.0f,t)*max(.0f,t);
            dust+=cloud*smoothstep(-.29f,.08f,drop)*(1.f-smoothstep(low,low+.29f,drop));
        }
        scatter+=.021f*dust*reach*(1.f-smoothstep(.39f,2.44f,age));
    }
    if(f.opening.w>.001f&&f.eyeTan.y<f.opening.y){
        float reach=min(min(z,1.53f),(f.opening.y-f.eyeTan.y)/max(.0001f,look.y));
        float light=0;
        for(int n=0;n<7;n++){
            float3 p=f.eyeTan.xyz+look*((float(n)+rnd)*reach/7.f);
            float distance=f.opening.y-p.y;
            float2 radius=float2(.115f,.094f)+.103f*distance;
            float2 local=(p.xz-(f.opening.xz-float2(.141f,.319f)*distance))/radius;
            light+=saturate(1.f-dot(local,local)*.549f)*(1.f-smoothstep(.331f,.864f,distance));
        }
        scatter+=.021f*light*reach*f.opening.w;
        // Integrate the light in the dust only in front of a surface.
        // Project the closest point on the eye ray to the worn strip and
        // attenuate by the path inside the case, with no extra texture reads.
        float2 origin=f.eyeTan.xz+float2(.524f,.646f)*(f.opening.y-f.eyeTan.y)-float2(.071f,.261f);
        float2 slope=look.xz-float2(.524f,.646f)*look.y;
        float t=clamp(-dot(origin,slope)/max(.0001f,dot(slope,slope)),0.f,reach);
        float2 local=origin+slope*t;
        float dist=f.opening.y-(f.eyeTan.y+look.y*t);
        float beam=saturate(1.f-dot(local,local)*23.f)*(1.f-smoothstep(.414f,.721f,dist));
        float window=1.f-smoothstep(.016f,.116f,abs(local.x+.481f*local.y-.021f));
        float path=smoothstep(.042f,.226f,dist)*smoothstep(.051f,.381f,reach);
        scatter+=.049f*path*beam*(.36f+.64f*window)*(1.f-smoothstep(.25f,.73f,f.opening.w));
    }
    if(f.projection.w>.5f&&f.eyeTan.z>1.037f&&f.eyeTan.y<-.57f){
        // Keep all eight steps between the lens and the canvas. Seeing a
        // distant wall through a tear must not stretch the sampling interval.
        float entry=0.f,endDepth=min(z,4.46f);
        if(abs(look.y)>1.e-5f){
            float2 limits=(float2(-4.26f,-3.036f)-f.eyeTan.y)/look.y;
            entry=max(0.f,min(limits.x,limits.y));
            endDepth=min(endDepth,max(limits.x,limits.y));
        }else if(f.eyeTan.y<-4.26f||f.eyeTan.y>-3.036f)endDepth=0.f;
        float span=endDepth-entry;
        if(span>0.f){
            float flicker=1.f+.024f*sin(floor(f.rightTime.w*12.f)*7.45f);
            float light=0;
            for(int n=0;n<8;n++){
                float3 world=f.eyeTan.xyz+look*(entry+(float(n)+rnd)*span*.125f);
                float u=saturate((world.y+4.26f)/1.224f);
                float2 center=mix(float2(.604f,2.141f),float2(-.531f,2.193f),u);
                float2 beam=abs((world.xz-center)/(.062f+float2(1.754f,.604f)*u));
                light+=(1.f-smoothstep(.831f,1.024f,max(beam.x,beam.y)))*(1.f-.628f*u);
            }
            // Less backscatter when the camera faces the projected image.
            float3 axis=normalize(float3(-1.135f,1.224f,.052f));
            float toward=saturate(.5f-.5f*dot(normalize(look),axis));
            scatter+=.035f*flicker*light*span*(.18f+.44f*toward*toward);
        }
    }
    if(f.projection.z>.01f){
        float reach=min(z,8.8f*f.world.x);
        float light=0;
        for(int j=0;j<8;j++)light+=cinemaBeam(f.eyeTan.xyz+look*(reach*(rnd+j)*.125f),f);
        scatter+=.011f*light*reach/f.world.x;
    }
    return half4(half(occlusion),half(scatter),0.h,half(z));
}
// Filter the original coloured radiance instead of spreading a scalar
// brightness into a fixed yellow disc. Apply the soft knee before averaging
// so a fine wire and a hot filament survive the first 4 x 4 reduction.
inline half3 luminous(half3 rgb,half threshold){
    half peak=max(rgb.x,max(rgb.y,rgb.z));
    half shoulder=threshold*.477h;
    half x=clamp(peak-threshold+shoulder,0.h,2.h*shoulder);
    half spill=max(peak-threshold,.25h*x*x/shoulder);
    return rgb*(min(spill,5.8h)/max(.001h,peak));
}
fragment half4 spreadLight(Screen in [[stage_in]],constant Frame& f[[buffer(0)]],
                           texture2d<half> source[[texture(0)]]){
    float2 t=in.uv;
    float2 pixel=1.f/float2(source.get_width(),source.get_height());
    if(source.get_width()==uint(f.size.x)){
        half knee=half(mix(1.197f,.424f,f.sunlight.w));
        half3 sum=half3(0);
        for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2){
            half3 radiance=source.sample(lin,t+pixel*float2(i,j)).rgb;
            sum+=luminous(radiance,knee);
        }
        return half4(sum*.25h,0.h);
    }
    // Alternating axial and diagonal taps give a rounded, stationary
    // falloff. The weights add to one even at a clamped image boundary.
    half3 sum=source.sample(lin,t).rgb*4.h;
    for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2){
        sum+=source.sample(lin,t+pixel*float2(i,j)).rgb*2.h;
    }
    for(int j=-1;j<=1;j+=2){
        sum+=source.sample(lin,t+pixel*float2(2*j,0)).rgb;
        sum+=source.sample(lin,t+pixel*float2(0,2*j)).rgb;
    }
    return half4(sum*.0625h,0.h);
}
// A ring of light round the newly wound spring. A scene sample must
// be behind its part of the hoop to receive the short glint. Work in
// camera units so the projection scales with the toy, whatever its size.
inline float3 releaseLight(float2 uv,float depth,constant Frame& f){
    float4 e=f.release;
    float phase=e.w;
    float pulse=smoothstep(.057f,.352f,phase)*(1.f-smoothstep(.431f,.976f,phase));
    float slope=.345f;
    float2 q=(uv-e.xy)*float2(f.directionAspect.w,1.f)*(2.f*f.eyeTan.w);
    q.y+=q.x*.122f;
    float arm=q.y/(slope+max(-.314f,q.y));
    float scene=e.z*(1.f-arm);
    float2 rel=float2(q.x*scene,arm*e.z)/max(.011f,f.world.x);
    float radius=length(rel);
    float footprint=f.size.w*f.eyeTan.w*2.f*e.z/max(.01f,f.world.x);
    float reach=.34f+.554f*(1.f-(1.f-phase)*(1.f-phase));
    float span=radius-reach;
    float aa=clamp(footprint*1.7f,.0032f,.024f);
    float width=.026f-.015f*phase;
    float near=1.f-smoothstep(width-aa,width+aa,abs(span));
    float far=1.f-smoothstep(.007f-aa,.007f+aa,abs(span+.066f));
    float angle=7.38f*phase-.78f;
    float2 side=float2(cos(angle),sin(angle));
    float l=dot(side,rel)/max(.016f,radius);
    float stroke=smoothstep(-.091f,.903f,l)*near+.633f*smoothstep(.093f,.92f,-l)*far;
    float through=smoothstep(-.023f,.035f,(depth-scene)/max(.01f,f.world.x));
    return mix(float3(.93f,.51f,.168f),float3(1.f,.967f,.65f),near)*(.78f*stroke*pulse*through);
}
fragment half4 finalize(Screen in [[stage_in]],constant Frame& f[[buffer(0)]],
 texture2d<half> hdr[[texture(0)]],texture2d<half> normals[[texture(1)]],texture2d<half> atmos[[texture(2)]],
 depth2d<float> subject[[texture(3)]],depth2d<float> targetEdge[[texture(4)]],
 texture2d<half> core[[texture(5)]],texture2d<half> ring[[texture(6)]],
 texture2d<half> outerLight[[texture(7)]],texture2d<half> veil[[texture(8)]]){
    float2 t=in.uv,u=f.size.zw;
    float4 sample=float4(normals.sample(pointS,t));
    float z=sample.a;
    float3 color=iris(hdr,t,hdr.sample(lin,t),f);
    if(f.release.w>0.f){
        // Pull only the periphery towards the pivot for the instant that
        // the shells exchange. Tonemap and draw all HUD elements later.
        float t0=f.release.w;
        float2 d=t-f.release.xy;
        float radius=length(d*float2(f.directionAspect.w,1.f));
        float gain=smoothstep(.011f,.277f,t0)*(1.f-smoothstep(.289f,.873f,t0));
        float fringe=gain*smoothstep(.235f,.844f,radius);
        if(fringe>.007f){
            // The sample positions are fixed to the pixel, not the
            // simulation tick. Offset the taps to avoid a duplicate row
            // of needles on fan grilles or railings at the screen edge.
            float offset=noise(floor(in.p.xy));
            float2 step=d*(.00385f*fringe);
            half3 sum=half3(0.h);
            for(int j=0;j<10;j++)
                sum+=min(hdr.sample(lin,t-(float(j)+offset)*step).rgb,half3(5.38h));
            color=mix(color,float3(sum)*.1f,fringe*.933f);
        }
        color+=releaseLight(t,z,f);
    }
    float ao=.0,weight=0,light=0;
    for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
        float2 d=float2(i,j);
        float4 w=float4(atmos.sample(lin,t+d*u*2.04));
        float k=1.f/(1+abs(w.a-z)*54.f/(z+.016)+.55*dot(d,d));
        ao+=w.r*k;weight+=k;
        light+=w.g*.093f;
    }
    half3 glow=core.sample(lin,t).rgb*.213h+ring.sample(lin,t).rgb*.364h;
    if(f.optics.w>.5f)glow+=outerLight.sample(lin,t).rgb*.27h;
    if(f.optics.w>1.5f)glow+=veil.sample(lin,t).rgb*.153h;
    float occ=clamp(1.-ao/max(.001,weight),.21,1.);
    if(f.effects.x>0.f&&z<max(19.f,f.world.x*4.91)&&sample.z>.77){
        float3 p=f.eyeTan.xyz+ray(t,f)*z;
        // Restrict contact to the underside of thin parts. Keep extra
        // tolerance on the 1:6.9 slope, where half a footprint runs uphill.
        float toy=f.world.y*smoothstep(-6.f,-5.38f,f.anchor.y)*(1.f-smoothstep(.74f,1.44f,f.world.x));
        float door=smoothstep(-.18f,.77f,f.anchor.y);
        float room=toy*(1.f-door);
        float local=toy*(1.f-smoothstep(16.92f,24.5f,f.anchor.y))*(1.f-f.sunlight.w);
        float outside=local*door;
        float upper=1.f+4.2f*room+outside*(.62f+1.24f*smoothstep(.991f,.999f,sample.z));
        float contact=0.f;
        for(int i=0;i<int(f.effects.x);i++){
            float4 item=f.blob[i];
            float3 offset=(p-item.xyz)/max(item.w,.002f);
            float footprint=saturate(1.f-dot(offset.xy,offset.xy));
            float gap=max(-offset.z,offset.z*upper);
            contact=max(contact,footprint*saturate(1.f-gap));
        }
        // Round off the outer skirt of the strongest contact just once.
        // Where the screen-space cavity already shades the joint, leave
        // enough reflected light to distinguish rubber from dark planks.
        contact=mix(contact,smoothstep(0.f,1.f,contact),.73f*local);
        float strength=(.65f+.17f*room+.083f*outside)*(1.f-.16f*local*(1.f-occ));
        occ*=1.f-contact*strength;
    }
    // Resolve at native depth inside the tiny landing rectangle. The
    // half-resolution shaft blur otherwise bleeds through wheel spokes.
    if(f.dustBounds.z>0.f&&all(t>=f.dustBounds.xy)&&all(t<=f.dustBounds.zw)){
        float3 look=ray(t,f);
        // A low fan follows the sliding corner. Intersect only the ray
        // up to the first wall or wheel, even after the slab is gone.
        float air=0.f;
        for(int i=0;i<4;i++){
            if(f.dustLight[i]<=0.f)continue;
            float4 cloud=f.settling[i];
            float3 d=cloud.xyz-f.eyeTan.xyz;
            float3 leg=cross(look,d);
            if(dot(leg,leg)>=cloud.w*cloud.w*dot(look,look))continue;
            float3 axis=cloud.w*float3(1.f,1.f,(i&1)?.512f:.394f);
            air+=f.dustLight[i]*airborneDust(f.eyeTan.xyz,look,z,cloud.xyz,axis);
        }
        float sun=saturate(dot(normalize(look),f.sunlight.xyz));
        light+=.783f*min(.435f,air)*(.831f+.307f*sun*sun);
    }
    // Lift the blue end of contact shadows slightly. The sky side of the
    // workshop picks up the green doors, the lit edge stays warm.
    float morning=(1.f-f.sunlight.w)*(1.f-f.effects.w);
    float street=mix(.4f,1.f,smoothstep(-.7f,2.f,f.anchor.y))*
                 (1.f-smoothstep(56.f,131.f,f.anchor.y))*morning;
    color*=occ*mix(float3(1),float3(.93f,.977f,1.04f),street*(1.f-occ));
    float night=f.sunlight.w;
    color+=mix(float3(1.1,.838,.52),float3(.103,.129,.212),night)*light;
    float3 glare=float3(glow);
    glare=mix(glare,float3(dot(glare,float3(.32f,.553f,.127f))),.114f);
    color+=glare*mix(float3(.073f,.068f,.064f),float3(.237f,.194f,.154f),night);
    float2 v=(t-.5)*float2(1.1,.96);
    color*=f.effects.y*(1.-dot(v,v)*.33);
    if(f.gust.z>0.f && f.effects.y>1.f){
        // Retain the warm burst as a door breaks, but let daylight roll off
        // on white paint and the far hillside before it clips to cream.
        float gate=smoothstep(1.f,1.16f,f.effects.y);
        float highlight=saturate(dot(color,float3(.26f,.62f,.12f))-.23f);
        color*=1.f-gate*highlight*float3(.228f,.176f,.111f);
    }
    // Keep bright cream roofs and stone stair treads textured before
    // tonemapping. Preserve detailed midtones, the night sky and flash cues.
    float energy=dot(color,float3(.26f,.62f,.12f));
    float shoulder=smoothstep(.48f,2.16f,energy);
    color*=1.f-street*(.069f+.216f*shoulder);
    // A common shoulder preserves hue while allowing a cream roof,
    // white edge paint and the coloured parts of a sail to separate.
    float sceneDay=(1.f-night)*smoothstep(.28f,3.72f,f.anchor.y);
    float concentrated=max(color.r,max(color.g,color.b));
    float excess=max(0.f,concentrated-1.179f);
    color*=1.f-sceneDay*(.39f*excess/(1.76f+excess));
    color=aces(max(float3(.0001),color));
    float3 display=pow(color,float3(.466));
    float lum=dot(display,float3(.26,.62,.12));
    float clarity=smoothstep(141.f,414.f,f.anchor.y);
    float harbor=clarity*(1.f-night);
    display=mix(float3(lum),display,1.018f+.099f*clarity-.157f*harbor);
    display=display+(display-.562f)*(.109f*clarity-.056f*harbor);
    display=display*float3(1.018,1.008,.992)+float3(.004,.003,.009);
    float shade=1.f-smoothstep(.178f,.572f,lum);
    float slope=street*(1.f-f.world.z);
    display*=1.f+slope*(float3(-.051f,-.009f,.043f)*shade+float3(.015f,.003f,-.008f)*(1.f-shade));
    display+=slope*.076f*(display-.49f)*(1.f-smoothstep(.64f,.98f,lum));
    display+=float3(.82,.44,.18)*f.effects.z*(.055+.45*dot(v,v));
    // After the distant colour boost, keep the enamel and white sails
    // below display clipping. A shared gain keeps their hue at the knee.
    if(harbor>0.f){
        float peak=max(display.r,max(display.g,display.b));
        float top=max(0.f,peak-.836f);
        float headroom=.836f+top*rsqrt(1.f+39.0625f*top*top);
        display*=1.f-harbor*max(0.f,peak-headroom)/max(.836f,peak);
    }
    if(f.ripple.w>.0f&&f.pulse.x<1.17f){
        // Follow real scene depth. Both the floor and the side of a cupboard
        // carry the return wave. No second scene draw or geometry pass.
        float3 offset=(f.eyeTan.xyz+ray(t,f)*z-f.ripple.xyz)/f.ripple.w;
        float distance=length(offset);
        float delta=distance-f.pulse.x;
        float front=1.f-smoothstep(.0014f,.0079f,abs(delta));
        float tail=1.f-smoothstep(.012f,.084f,abs(delta+.037f));
        float latitude=smoothstep(.09f,.33f,abs(dot(normalize(ray(t,f)),sample.xyz)));
        float gain=(front*.37f+tail*.115f)*(1.f-smoothstep(.77f,1.12f,f.pulse.x));
        float3 dye=mix(float3(1.f,.836f,.413f),float3(.364f,1.f,.864f),night);
        display+=dye*gain*(1.f-.54f*latitude);
    }
    // A thin amber stitch outlines just the hidden part. No contour or fill when
    // the hero is already visible. The mask is empty for unobstructed postcard art.
    float raw=subject.sample(pointS,t);
    if(f.clean<.5f&&raw<.99999f){
        float front=f.world.x*.065f/max(.00001f,1.f-raw);
        float hidden=smoothstep(.031f,.113f,(front-z)/f.world.x);
        if(hidden>.002f){
            float2 px=u*max(2.11f,f.size.y*.00253f);
            float x=subject.sample(pointS,t+float2(px.x,0));
            float y=subject.sample(pointS,t+float2(0,px.y));
            float a=subject.sample(pointS,t-float2(px.x,0));
            float b=subject.sample(pointS,t-float2(0,px.y));
            float contour=step(.99999f,max(max(x,y),max(a,b)));
            float3 hue=mix(float3(1.f,.788f,.389f),float3(.517f,1.f,.884f),night);
            float transparency=.081f+.027f*fast::sin(f.rightTime.w*3.74f);
            display=mix(display,hue,(transparency+contour*.812f)*hidden);
        }
    }
    // The contact point can sit behind the cabin in the chase view.
    // Project the exact loose mesh, never a bounding rectangle or the
    // wall behind it. Keep the pattern still in the part's local crop.
    if(f.catchUV.w>0.f){
        float2 offset=(t-f.catchUV.xy)*f.catchUV.zw;
        float radial=dot(offset,offset);
        if(radial<.235f){
            float2 p=offset+.5f;
            float texel=max(1.21f*f.size.w,.00173f)*f.catchUV.w;
            float rawPart=targetEdge.sample(pointS,p);
            float left=targetEdge.sample(pointS,p-float2(texel,0));
            float right=targetEdge.sample(pointS,p+float2(texel,0));
            float up=targetEdge.sample(pointS,p-float2(0,texel));
            float down=targetEdge.sample(pointS,p+float2(0,texel));
            float cover=.25f*dot(step(float4(left,right,up,down),float4(.99999f)),float4(1.f));
            float feather=1.f-smoothstep(.097f,.235f,radial);
            if(rawPart<.99999f){
                float depth=.065f*f.world.x/(1.f-rawPart);
                float behind=smoothstep(.016f,.064f,(depth-z)/f.world.x);
                float hatch=smoothstep(.32f,.74f,fast::cos((offset.x+offset.y)*135.f));
                float ink=saturate((1.f-cover)*2.6f);
                float fill=.047f+behind*(.041f+.132f*hatch);
                float3 ochre=mix(float3(1.f,.84f,.29f),float3(1.f,.97f,.73f),ink);
                display=mix(display,ochre,feather*mix(fill,.98f,ink));
            }else if(cover>0.f){
                display=mix(display,float3(.22f,.105f,.025f),min(.73f,1.8f*cover)*feather);
            }
        }
    }
    display+=(noise(in.p.xy)-.5)*.0085;
    return half4(half3(display),1);
}
// The three channels of the source packages are merged once into two GPU arrays.
kernel void repack(texture2d<float,access::read> d[[texture(0)]],texture2d<float,access::read> n[[texture(1)]],
 texture2d<float,access::read> r[[texture(2)]],texture2d_array<float,access::write> target[[texture(3)]],
 texture2d_array<float,access::write> aux[[texture(4)]],constant uint& layer[[buffer(0)]],uint2 p[[thread_position_in_grid]]){
    float4 arm=r.read(p);
    target.write(float4(d.read(p).rgb,arm.g),p,layer);
    aux.write(float4(n.read(p).rg,arm.r,1),p,layer);
}

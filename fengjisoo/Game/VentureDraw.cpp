#include "Play.hpp"
#include "VentureFrame.hpp"
namespace alley::venture {
namespace {
using P=Part;using S=Substance;
void lengthwise(Draws& draws,int mesh,V a,V b,float width,V tone={1,1,1}){
    float h=len(a-b);
    if(h>.002f)draws.add(mesh,along(a,b)*scale(v(width,width,h)),w4(tone,1));
}
M lidPose(const Prop& b,float s){
    V d=type(b.part).size;
    switch(b.part){
        case P::Sofa:case P::Car:{
            bool bench=b.part==P::Sofa;
            V hinge=(bench?v(0,.171f,-.112f):v(0,-.329f,.198f))*d;
            return trans(hinge)*rx(-s*(bench?1.32f:1.54f))*trans(-hinge);
        }
        case P::Drawer:case P::Locker:return trans(-Y*(s*d.y*.769f));
        case P::Fridge:{
            V hinge=v(-.427f,-.436f,0)*d;
            return trans(hinge)*rz(-s*1.744f)*trans(-hinge);
        }
        case P::Crate:case P::Treasure:case P::Shell:{
            V hinge=v(0,.421f,b.part==P::Shell?.0f:.184f)*d;
            return trans(hinge)*rx(-s*(b.part==P::Shell?1.043f:1.632f))*trans(-hinge);
        }
        default:return matrix_identity_float4x4;
    }
}
float farLimit(const Prop& b){return clamp(b.radius*32.f,5.39f,16.8f);}
V hue(int n){return color(n);}
}
void State::renderProps(const Game& g,Shot& out)const{
    const auto& a=g.scene->circuit;
    Draws& d=out.moving;
    float now=g.time;
    V arm=g.p+Z*(g.size*.341f)-g.camera.eye;
    V sight=unit(arm);
    float reach=len(arm);
    int low=std::max(0,area-1),high=std::min(stations-1,area+1);
    for(int n=low;n<=high;n++){
        const auto& st=stops[n];
        if(n!=area&&n>area&&stops[area].shutter<.25f&&g.p.y<start(n)-6.4f)continue;
        if(n!=area&&n<area&&g.p.y>start(area)+7.1f&&g.camera.forward.y>.37f)continue;
        for(int i=st.first;i<st.end;i++){
            const auto& b=props[i];
            float age=now-b.take;
            bool ingest=b.has(Gone)&&age>=0&&age<.169f;
            if(!ingest&&!b.available())continue;
            int part=int(b.part);
            V gaze=b.at-g.camera.eye;
            float dist2=len2(gaze);
            if(dotp(gaze,g.camera.forward)<-b.radius-.211f)continue;
            if(n!=area&&dist2>15.28f*15.28f)continue;
            bool aimed=n==area&&(i==candidate||i==g.tow.id);
            bool marked=aimed&&eligible(g,b)&&!g.walkingBite;
            float far=farLimit(b);
            bool simple=dist2>far*far&&!aimed;
            V where=b.at;
            V factors=v(1,1,1);
            float bank=0;
            float t=now-b.hit;
            const auto& data=type(b.part);
            if(ingest){
                // Linger at the contact during compression. Pull in only
                // after the mouth closes on that precise patch.
                float l=smooth(.031f,.169f,age);
                float u=smooth(.02f,.11f,age);
                float tiny=std::max(.002f,(1-l)*(1-.5f*u));
                factors*=tiny;factors.z*=1-.34f*u;
                where=mix(b.at,g.mouth(),l);
                where.z+=.135f*std::min(g.size,b.radius)*sinf(pi*l);
                bank=l*.47f;
            }else if(b.has(Prize)){
                bank=.16f*sinf(now*3.071f);
                float appear=smooth(.0f,.233f,now-st.solved);
                factors*=std::max(.02f,appear*(1+.17f*(1-appear)));
            }else if(b.has(Flies)&&b.has(Fixed)){
                where.x+=.033f*sinf(2.236f*now);
                where.y+=.021f*cosf(2.741f*now);
                bank=.08f*cosf(2.912f*now);
            }
            if(!ingest&&t>=0&&t<.342f&&!g.relaxed){
                float k=expf(-10.01f*t)*sinf(31.f*t);
                bool soft=data.surface==S::Fruit||data.surface==S::Rubber||data.surface==S::Cloth;
                float bend=soft?.214f:.034f;
                factors*=v(1.f+.41f*bend*k,1.f-.92f*bend*k,1.f+.63f*bend*k);
                bank+=k*(soft?.14f:.021f);
            }
            M model=trans(where)*b.axes*ry(bank)*scale(factors);
            M authored=model*scale(b.norm);
            if(b.part==P::Brick&&n==Kitchen)authored=authored*ry(pi*.5f);
            V tint=v(1,1,1);
            if(b.part==P::Brick&&n==Kitchen){
                const V row[]={{.71f,1.04f,1.25f},{1.04f,.82f,.87f},{1.09f,1.52f,.94f}};
                tint=row[i%3];
            }
            if(b.part==P::Brick&&n==Toys&&i%2)tint=v(.94f,1.41f,1.24f);
            if(b.frost>now)tint*=v(.71f,1.18f,1.46f);
            if(marked)tint*=v(1.047f,1.077f,1.014f);
            if(n==Foundry&&st.light<.5f&&b.has(Light))tint*=.26f;
            int begin=int(d.size());
            bool cut=b.relief.piece&&!simple;
            // Loose rails, wheels and sign panels can fall across the
            // camera arm even when the centre ray misses the hinge. Only
            // the narrow near-camera mask is used here. Physics and
            // shadow submissions keep their complete physical geometry.
            float depth=dotp(gaze,sight);
            float gap=g.size*.34f+b.radius;
            bool nearby=depth-b.radius<reach*.77f&&
                (depth-b.radius<reach*.23f||len2(gaze-sight*depth)<gap*gap);
            float tag=!aimed&&!ingest&&nearby?1.75f:1.f;
            if(tag>1.f&&depth<reach*.61f){
                // A nearby traffic signal can graze the edge of the
                // image without crossing the optical axis. Fade the full
                // prop as a unit before the lens enters the casing.
                float range=len(joinery::closest(b,g.camera.eye)-g.camera.eye);
                float fade=(1-smooth(reach*.291f,reach*.482f,range))*
                           (1-smooth(reach*.41f,reach*.61f,depth));
                if(fade>.003f)tag=2.09375f-.03125f*fade;
            }
            if(cut)out.carvings.push_back({b.relief.piece,model,w4(tint,tag)});
            else{
                d.add(simple?a.cheap[part]:a.item[part],authored,w4(tint,tag));
                if(b.has(Nibbled)&&!simple&&!ingest){
                    float size=clamp(.49f*b.radius,.048f,.186f);
                    d.back().mark=w4(pt(model,b.end),b.hp==1?-size:size);
                }
            }
            if(a.panel[part]>=0&&a.item[part]==(simple?a.cheap[part]:a.item[part])){
                float slide=b.has(Shoved)?smooth(.0f,.264f,now-b.action):0.f;
                if(slide>0.f&&slide<1.f&&!g.relaxed)slide+=.119f*sinf(slide*pi);
                d.add(a.panel[part],authored*lidPose(b,slide),w4(tint,tag));
            }
            if(!simple&&b.part==P::Belt){
                float distance=st.started<0?0:std::max(0.f,(st.trip>=0?st.trip:now)-st.started)*1.85f;
                for(int k=0;k<11;k++){
                    float y=fmodf(k*.309f+distance,3.394f)-1.694f;
                    d.add(a.band,model*trans(v(0,y,.206f))*scale(v(1.166f,.031f,.013f)),w4(v(1,1,1),tag));
                }
            }
            if(marked&&out.catchMark.w==0.f&&g.biting<0.f){
                V hit=joinery::closest(b,g.mouth());
                out.catchMark=w4(hit,2.f);
                if(cut)out.catchEdge.carving=int(out.carvings.size())-1;
                else{out.catchEdge.first=begin;out.catchEdge.count=int(d.size())-begin;}
            }
            if(!ingest&&!simple&&b.at.z-b.support(Z)<.07f&&dist2<28.f&&out.shadows.size()<29)
                out.contact(xy(b.at)+.003f*Z,clamp((b.span.x+b.span.y)*.523f,.042f,.684f));
            if(n!=area||ingest)continue;
            if(b.has(Prize)){
                d.add(a.crown,trans(xy(where)+Z*.014f)*scale(.468f+.036f*sinf(now*4.38f)));
                if(!g.relaxed)for(int j=0;j<5;j++){
                    float u=fmodf(now*1.31f+.213f*j,1.f),angle=tau*(j*.315f+.097f*now);
                    d.add(a.wink,trans(where+.231f*heading(angle)+Z*(u*.438f-.066f))*scale(.017f+.039f*sinf(pi*u)));
                }
            }else if(i==guide&&candidate!=i&&dist2>1.38f&&dist2<81.f&&
                      (route.rule==Rule::Practice||elapsed<7.64f||g.idle>1.16f||g.time-st.arrived<4.1f||(g.walkingBite&&g.chainHelp>.95f))){
                float z=b.at.z+b.support(Z)+.241f+(g.relaxed?0:.037f*sinf(now*4.46f));
                V point={b.at.x,b.at.y,z};
                d.add(a.arrow,pose(point,g.viewYaw)*scale(.272f));
            }
            if(b.has(Shoved)&&b.has(Switch)&&now-b.action<.27f&&a.panel[part]>=0&&!g.relaxed){
                float age=now-b.action;
                d.add(a.wink,model*trans(v(.0f,-b.span.y,.0f))*scale(.166f*sinf(pi*age/.27f)+.003f));
            }
        }
    }
    for(auto& bit:splinters){
        if(!bit.patch)continue;
        float f=1.f-smooth(1.491f,1.96f,now-bit.born);
        if(f>.015f)out.carvings.push_back({bit.patch,trans(bit.p)*bit.attitude*scale(f)*trans(-bit.local)});
    }
    int remain=g.relaxed?31:91;
    for(int i=int(bits.size())-1;i>=0&&remain>0;i--){
        const auto& bit=bits[i];
        if(len2(g.camera.eye-bit.p)>58.f)continue;
        float age=now-bit.born;
        float f=1-smooth(bit.ttl*.633f,bit.ttl,age);
        if(f<.04f)continue;
        M frame=trans(bit.p)*rz(age*bit.w.x)*rx(age*bit.w.y)*ry(age*bit.w.z);
        d.add(bit.mesh,frame*scale(bit.dim*f),w4(bit.tint,1));
        --remain;
    }
}

void State::renderLife(const Game& g,Shot& out)const{
    const auto& a=g.scene->circuit;
    auto& d=out.moving;
    auto& s=stops[area];
    float now=g.time,y=start(area);
    auto place=[&](float x,float f,float z){return v(x,y+f,z);};
    auto sparkle=[&](V p,float r){if(r>.002f)d.add(a.wink,trans(p)*scale(r));};
    if(area==Kitchen||area==Grocer||area==Toys||area==School||area==Trains){
        if(!g.relaxed){
            float x=g.p.x,y0=g.p.y;
            for(int j=0;j<21;j++){
                float h=.061f+1.12f*(.5f+.5f*cosf(now*.53f+j*19.441f));
                V point=v(x+2.51f*sinf(.123f*now+j*1.331f),y0+3.051f*cosf(.099f*now+j*3.254f),h);
                // Fixed volume of dust; let the player overtake the specks.
                point.x-=x*.34f;point.y+=.253f*sinf(now*.241f+j*1.263f);
                if(dotp(point-g.camera.eye,g.camera.forward)>.67f)
                    d.add(a.dust,trans(point)*scale(.0036f+.0016f*cosf(now+j*17.311f)));
            }
        }
        if(area==Toys){
            for(int j=-2;j<=2;j++)d.add(a.propeller,trans(place(j*1.113f,11.29f,2.319f))*ry(now*(.9f+j*.091f)+j)*scale(.741f));
        }
    }
    if(area==Trains){
        for(int j:{-1,1})for(int k:{0,1}){
            float angle=k==0?-now*.1047f:-now*.008727f;
            d.add(a.clock,trans(place(j*3.161f,3.889f,2.884f))*ry(angle)*scale(k?.639f:.884f));
        }
    }
    if(area==Works){
        auto& stone=props[s.hook[1]];auto& release=props[s.hook[2]];
        if(release.available()&&release.has(Fixed)&&stone.has(Fixed)&&stone.available())
            lengthwise(d,a.rope,release.at+Z*release.span.z,place(-.43f,5.032f,3.14f),.026f);
        auto& bridge=props[s.hook[4]];
        if(bridge.at.z>.27f&&bridge.available()){
            for(float j:{1.f,-1.f})lengthwise(d,a.band,bridge.toWorld(v(j*.423f,.011f,.0f)),bridge.toWorld(v(j*.423f,.171f,.076f)),.06f);
        }
    }
    if(area==Foundry){
        auto& hook=props[s.hook[9]];
        if(hook.available()&&hook.has(Fixed)){
            V top=place(hook.at.x,6.24f,3.589f);
            lengthwise(d,a.rope,hook.at,top,.039f);
            d.add(a.band,trans(top)*scale(v(.73f,.489f,.318f)));
        }
        d.add(a.wheel,trans(place(3.861f,10.981f,1.336f))*ry((s.trip>=0?s.trip:now)*1.16f)*scale(1.43f));
    }
    if(area==School||area==Farm||area==Works){
        for(int i=0;i<4;i++){
            float t=(.48f+.027f*i)*now+1.197f*i;
            float x=3.61f*sinf(t),f=6.667f+3.721f*cosf(t);
            V point=place(x,f,3.234f+.538f*sinf(3.f*t));
            float drop=sin(f*1.376f+now*12.31f)*.49f;
            M root=pose(point,t);
            d.add(a.bird,root);
            d.add(a.wing,root*rx(drop));
            d.add(a.wing,root*rz(pi)*rx(drop)*scale(v(-1,1,1)));
        }
    }
    if(area==Farm){
        for(int j:{-1,1})
            d.add(a.wheel,trans(place(j*3.516f,10.36f,1.313f))*ry(now*(.29f+s.amount*.77f))*scale(1.48f));
    }
    if(area==Reef){
        auto& mast=props[s.hook[0]];
        if(mast.available()){
            float drift=g.relaxed?.07f:.19f*sinf(now*2.141f);
            V tie=mast.toWorld(Z*(.82f*mast.span.z));
            float fold=smooth(.05f,.39f,tie.z);
            if(fold>.017f)d.add(a.cloth,trans(tie)*mast.axes*rz(drift-.32f)*rx(.117f+drift)*scale(fold));
        }
        for(int j=0;j<9;j++){
            float t=now*(.363f+j*.014f)+j*1.3493f;
            float direction=j%2?1:-1;
            float x=3.29f*sinf(t*direction);
            float f=6.047f+3.99f*cosf(t);
            V p=place(x,f,1.031f+.561f*cosf(2.543f*t)+.077f*j);
            V avoid=unit(p-g.p)*.91f*(1.f-smooth(.16f,1.65f,len(p-g.p)));
            p+=avoid;
            // The shoal swims over a close camera instead of clipping
            // through the lens when the player dives beneath it.
            float climb=1-smooth(.83f,2.06f,len(xy(p-g.camera.eye)));
            p.z+=std::max(0.f,g.camera.eye.z+.96f-p.z)*climb;
            M root=trans(p)*rz(atan2f(-3.99f*sinf(t),direction*3.29f*cosf(t)))*ry(.16f*sinf(2.543f*t))*scale(.88f+.043f*j);
            V hue=j%3==1?v(.63f,1.21f,1.93f):v(1,1,1);
            d.add(a.perch,root,w4(hue,1));
            d.add(a.fin,root*trans(-.106f*X)*rz(.38f*sinf(now*9.44f+t)),w4(hue,1));
        }
        for(int j=0;j<20;j++){
            float z=fmodf(now*(.46f+.021f*j)+1.54f*j,4.138f);
            V root=place(3.37f*cosf(8.503f*j)+.108f*sinf(z*3.81f+j*11.19f),
                         6.032f+4.393f*sinf(3.452f*j)+.131f*sinf(z*2.131f),z+.126f);
            if(j%3==1)root=g.p+Z*(.34f*g.size+z*.52f)+v(.24f*cosf(z*2.67f+j),.109f*sinf(z+j));
            float u=.052f+.027f*sinf(j*12.77f+z*.913f);
            d.add(a.bubble,pose(root,g.viewYaw)*scale(u));
        }
        for(int j=0;j<12;j++){
            V root=place((3.27f+.729f*cosf(j*5.28f))*(j%2?1:-1),1.79f+.813f*j,.017f);
            float roll=g.relaxed?.046f:.163f*sinf(now*1.139f+j);
            d.add(a.reed,trans(root)*rz(.41f*j)*ry(roll)*scale(1.27f+.36f*sinf(j*1.13f)));
        }
    }
    if(s.water>=0&&s.amount>.01f){
        float width=.632f+s.amount*.722f;
        V spot=xy(s.source)+.011f*Z;
        float end=std::min(5.78f,start(area+1)-spot.y-.192f);
        float flood=std::min(end,1.44f+(now-s.water)*4.54f);
        d.add(a.pool,trans(spot+Y*(flood*.486f))*scale(v(width*1.07f,flood,.019f)));
        for(int j=0;j<7;j++){
            float t=fmodf((now-s.water)*1.491f+.141f*j,1.f);
            float span=sinf(t*pi);
            V p=spot+Y*(t*flood)+Z*(.014f+.071f*s.amount*span);
            d.add(a.flow,trans(p)*scale(v(width*(.267f+span*.68f),.43f,.42f)));
            V spray=spot+v(.58f*width*sinf(j*7.3f),.477f*t,.353f*span);
            d.add(a.drop,trans(spray)*scale(v(.043f,.036f,.092f)),w4(hue(0xb5ebe6),1));
        }
    }
    if((area==Foundry||area==Drain)&&s.light<.51f){
        for(int j:{-1,1})for(int k=0;k<13;k++){
            V p=place(j*1.288f,.76f+.876f*k,.024f);
            d.add(a.shine,trans(p)*scale(v(.063f,.397f,.028f)),w4(v(.46f,1.16f,1.8f),1));
        }
    }
    float age=now-surge;
    if(age>=0&&age<.52f){
        float u=age/.52f,opening=sinf(u*pi);
        if(gear.count){
            // The physical link below describes the force more clearly
            // than an expanding radial pulse.
        }else if(g.body==Body::Firetruck||g.body==Body::Submarine){
            V start=g.mouth(),end=start+pulseDir*(.71f+3.92f*smooth(0,.27f,u));end.z=.132f;
            V prior=start;
            for(int i=1;i<=7;i++){
                float f=i/7.f;
                V q=mix(start,end,f)+Z*(sinf(pi*f)*.381f);
                lengthwise(d,a.jet,prior,q,opening*(.048f+.079f*f));
                prior=q;
            }
        }else if(action==Trick::Suction||action==Trick::Slice||action==Trick::Rush){
            int count=g.relaxed?3:8;
            for(int j=0;j<count;j++){
                float t=fmodf(1.81f*u+.149f*j,1.f);if(action==Trick::Suction&&!gust)t=1-t;
                float angle=j*2.38f+now*3.321f;
                V flank=crossp(pulseDir,Z)*cosf(angle)+Z*sinf(angle);
                V a0=pulsePoint+pulseDir*t*(gust?2.76f:2.04f)+flank*(.09f+(gust?.47f:.31f)*t);
                a0.z=std::max(.03f,a0.z);
                lengthwise(d,a.shine,a0,a0+pulseDir*.217f,opening*.014f,hue(g.body==Body::Magnet?0xf4a25e:0xf7ffed));
            }
        }else{
            int rings=action==Trick::Chorus?3:1;
            for(int j=0;j<rings;j++){
                float t=u-j*.183f;if(t<=0)continue;
                d.add(a.rim,trans(xy(pulsePoint)+Z*.023f)*scale(v(1,1,.527f)*(.43f+3.119f*t)),
                      w4(hue(action==Trick::Freeze?0x8adcff:0xffd277),1));
            }
        }
    }
    if(gear.count&&gear.zone==area&&gear.owner==g.body){
        V lip=g.mouth(),point=suspension(g);
        if(gear.tool==Linkage::Sling){
            V width=across(g.yaw)*(.054f+.073f*g.size);
            for(float sign:{-1.f,1.f}){
                V base=lip+width*sign;
                V high=point+width*(sign*.26f);
                lengthwise(d,a.bolt,base,high,.041f);
                lengthwise(d,a.band,base,mix(base,high,.39f),.062f,hue(0x334351));
            }
            lengthwise(d,a.bolt,point-width*.4f,point+width*.4f,.079f);
        }
        for(int k=0;k<gear.count;++k){
            const auto& b=props[gear.load[k]];
            if(!b.available()||gear.load[k]==g.tow.id)continue;
            if(gear.tool==Linkage::Auger){
                V end=gear.last;
                lengthwise(d,a.bolt,lip,end,.092f);
                for(int j=0;j<6;j++){
                    float u=fmodf(float(j)/6.f+(g.relaxed?.08f:2.19f*(now-gear.since)),1.f);
                    auto from=mix(lip,end,u),to=mix(lip,end,std::min(1.f,u+.058f));
                    lengthwise(d,a.band,from,to,.123f*(1.f-.57f*u),hue(0x693e28));
                }
                sparkle(end,.053f);
                break;
            }
            V to=b.closest(point);
            V from=k?props[gear.load[k-1]].closest(to):point;
            float h=len(to-from);
            if(h>.017f){
                float sag=gear.tool==Linkage::Sling?.008f:std::min(.041f,h*.112f);
                V centre=mix(from,to,.5f)-Z*sag;
                centre.z=std::max(.02f,centre.z);
                lengthwise(d,a.rope,from,centre,.023f+.014f*g.size);
                lengthwise(d,a.rope,centre,to,.023f+.014f*g.size);
                lengthwise(d,a.bolt,mix(centre,to,.65f),to,.053f);
            }
            sparkle(to,.025f+.011f*sinf(now*5.2f));
            point=b.at;
        }
    }
    if(g.tow.active()&&g.tow.id>=0&&g.tow.id<int(props.size())){
        V lip=g.mouth(),to=props[g.tow.id].toWorld(g.tow.offset);
        float t=g.tow.tension;
        if(len(lip-to)>.029f){
            V mid=mix(lip,to,.5f)-Z*((1-t)*len(lip-to)*.19f);
            lengthwise(d,a.rope,lip,mid,.009f+g.size*.024f);
            lengthwise(d,a.rope,mid,to,.009f+g.size*.024f);
        }
        sparkle(to,.017f+t*.044f);
    }
}
void State::compose(const Game& g,Shot& out)const{
    Draws dynamic,still;
    dynamic.swap(out.moving);still.swap(out.scenery);
    auto cuts=std::move(out.carvings);
    auto shades=std::move(out.shadows);
    auto workspace=std::move(out.shadowCandidates);
    out=Shot{};
    dynamic.swap(out.moving);still.swap(out.scenery);
    out.moving.clear();out.scenery.clear();
    out.carvings=std::move(cuts);out.carvings.clear();
    out.shadows=std::move(shades);out.shadows.clear();
    out.shadowCandidates=std::move(workspace);out.shadowCandidates.clear();
    auto& a=g.scene->circuit;
    out.annex=area;out.backdrop=Backdrop::Town;
    out.focus=g.p;out.cam=g.camera;out.time=g.time;out.length=g.size;out.shop=0;
    out.flash=g.relaxed?0:.24f*g.bump*g.bump;
    out.puppet={g.yaw,g.chompAmount(),appliance(g.body)?1.f:0.f,0};
    out.lightingKey=(uint64_t(14)<<52)+uint64_t(area+1)*148093u;
    float wet=smooth(start(Reef)-1.47f,start(Reef)+1.146f,g.p.y);
    float deep=smooth(start(Drain)-1.37f,start(Drain)+1.181f,g.p.y)*(1-wet);
    float cut=1.f-stops[area].light;
    float delta=g.time-stops[area].trip;
    if(cut>0.f&&delta<.48f&&!g.relaxed)cut*=smooth(.0f,.36f,delta);
    float shade=area==Kitchen?.217f:area==Foundry?.319f:area==Grocer?.103f:.045f;
    out.atmosphere={1.f,shade+.679f*deep,wet,cut};
    out.exposure=1.f-.087f*cut+.046f*wet;
    out.dusk=deep*.44f+wet*.189f;
    int lo=std::max(0,area-2),hi=std::min(stations-1,area+2);
    for(int n=lo;n<=hi;n++){
        M base=trans(here(n,0,0));
        for(int mesh:{a.shell[n],a.ceiling[n],a.arch[n],a.nameplate[n],a.remote[n]})out.scenery.add(mesh,base);
        float opened=stops[n].shutter;
        if(n<route.start)opened=1;
        if(opened<.999f)out.moving.add(a.gate,trans(here(n,0,bay-.162f,.017f+2.863f*opened)));
    }
    if(g.p.z<.31f)out.contact(xy(g.p)+Z*.001f,g.size*(.31f-.117f*g.p.z));
    renderProps(g,out);
    out.subjectStart=int(out.moving.size());
    g.drawPlayer(out);
    out.subjectCount=int(out.moving.size())-out.subjectStart;
    g.drawLinks(out);
    renderLife(g,out);
}
}

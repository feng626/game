#include "Play.hpp"
namespace alley {
namespace {
constexpr int divisions(bool melon){return melon?6:8;}

// Support of the round sector in the local direction of the sloping
// pavement. The equator minimum is either on a radial cut, or inside the
// sector when -up points between the two cuts. The last step includes the
// two poles. This also handles an ellipsoid turned onto its long axis.
float shellDepth(const M& m,V plane,float sine,float cosine){
    V up=vec(simd_transpose(m),plane);
    float x=fabsf(up.x);
    float equator=std::min(0.f,up.y*cosine-x*sine);
    float h2=x*cosine<=-up.y*sine?up.x*up.x+up.y*up.y:equator*equator;
    return sqrtf(h2+up.z*up.z);
}
M spinAbout(V axis,float angle){
    return basis(rot(X,axis,angle),rot(Y,axis,angle),rot(Z,axis,angle));
}
float surfacePad(V q){
    float x=fabsf(q.x);
    if(q.x< -12.f&&q.x> -55.f&&q.y<17&&q.y> -32)return .016f;
    if(q.y>0&&q.y<19.44f&&x>3.22f&&x<6.62f){
        float top=x<3.442f&&!(q.x<0&&q.y<.848f)?.132f:.105f;
        return top*darkroom::apron(q.x,q.y);
    }
    if(q.y>24.85f&&q.y<60.47f){
        float edge=x-3.99f;
        if(fabsf(edge)<.089f)return .062f;
        if(edge<-.089f&&edge>-.295f&&q.y<57.52f&&
           fabsf(remainderf(q.y-25.34f,3.96f))<.245f)return .046f;
        if(edge>=.089f&&x<14.f)return .003f;
    }
    return .001f;
}
}
void Scene::fruitArt(){
    // Build one watertight sector per species. A whole ball is reconstructed
    // by rotating the same piece around its local stem at the instant of impact.
    for(int species=0;species<2;species++){
        bool melon=species>0;
        float arc=tau/divisions(melon);
        Mat skin=Mat(melon?0x649b34:0xf88413,Skin,.751f,.437f);
        Mat rind=Mat(melon?0xd3e59b:0xffedb5,Glaze,.647f,.468f);
        Mat pink=Mat(melon?0xd7352a:0xff9326,Glaze,.617f,.357f);
        Mat amber=Mat(melon?0xf74c35:0xffb335,Glaze,.617f,.265f);
        Mat seed=tire(melon?0x381d14:0xffebbc);
        wedge[species]=model([&]{
            constexpr int bands=15,meridians=6;
            auto surface=[&](int j,int k){
                float lat=pi*j/bands;
                return heading(arc*(k/float(meridians)-.5f))*sinf(lat)+Z*cosf(lat);
            };
            for(int j=0;j<bands;j++)for(int k=0;k<meridians;k++){
                V a=surface(j,k),b=surface(j,k+1),c=surface(j+1,k+1),d=surface(j+1,k);
                V n=unit(a+b+c+d);
                float wear=.943f+.064f*sinf(j*13.33f+k*5.519f);
                Mat color=skin.tint(wear);
                if(j==0)tri(a,c,d,color,n);
                else if(j==bands-1)tri(a,b,d,color,n);
                else quad(a,b,c,d,color,n);
            }
            if(melon)for(int k=0;k<2;k++){
                V last=Z;
                for(int j=1;j<=bands;j++){
                    float phase=pi*j/bands;
                    float alpha=(k-.5f)*arc*.552f+.053f*sinf(phase*7.f+k*.53f);
                    V q=heading(alpha)*sinf(phase)+Z*cosf(phase);
                    rod(last*.991f,q*.991f,.036f,Mat(0x255e20,Skin,.73f),5,.047f);
                    last=q;
                }
            }
            for(int sign:{-1,1}){
                auto radial=heading(sign*.5f*arc);
                auto normal=across(sign*.5f*arc)*sign;
                for(int j=0;j<bands;j++){
                    V a=surface(j,sign<0?0:meridians),b=surface(j+1,sign<0?0:meridians);
                    float inner=melon?.876f:.914f;
                    quad(a,b,b*inner,a*inner,rind,normal);
                    V core=radial*.077f;
                    quad(a*inner,b*inner,b*.791f,a*.791f,amber,normal);
                    tri(O,a*.791f,b*.791f,j%3?pink:pink.tint(.943f),normal);
                    if(j%2==0||!melon){
                        V p=normal*.0037f;
                        V end=(a+b)*.397f;
                        rod(p+core,p+end,melon?.006f:.014f,melon?amber:rind,4,.0032f);
                    }
                }
                if(!melon)rod(-Z*.882f,Z*.882f,.047f,rind,7);
                Random seedRng{unsigned(7143+13*sign+147*species)};
                for(int j=0;j<6;j++){
                    float alpha=(j-2.5f)*.392f;
                    V a=radial*(cosf(alpha)*.573f)+Z*(sinf(alpha)*.682f);
                    a+=normal*.007f+radial*seedRng.rnd(-.058f,.077f);
                    V tang=-Z*cosf(alpha)+radial*sinf(alpha);
                    float w=melon?.042f:.026f;
                    if(melon||j%3==0)at(basis(normal,tang,unit(crossp(normal,tang)),a),[&]{
                        ball(O,v(.014f,w*.76f,w*1.41f),seed,7,5);
                    });
                    for(int k=0;k<2;k++){
                        V drop=radial*seedRng.rnd(.124f,.657f)+Z*seedRng.rnd(-.368f,.374f)+normal*.012f;
                        ball(drop,v(.017,.014,.026),amber,5,3);
                    }
                }
            }
        });
        nectar[species]=model([&]{
            ball(O,v(.034,.031,.063),amber,7,5);
            ball(v(-.011,-.009,.024),.019f,rind,5,3);
        });
    }
}
bool Game::sliced(int source)const{
    for(const auto& part:slices)if(part.source==source&&time-part.opened<part.span)return true;
    return false;
}
void Game::peel(int source,bool melon,M frame,V velocityAtHit){
    float r=len(vec(frame,X));
    if(r<.040f*size||len2(pt(frame)-p)>size*size*4.f+1.f)return;
    auto slot=std::find_if(slices.begin(),slices.end(),[&](const auto& cut){return time-cut.opened>cut.span;});
    if(slot==slices.end())return;
    // Positive IDs index a town lot. Negative IDs identify loose fruit.
    // All scoring happens once in strike/swallow. Wedges are purely visual.
    if(melon&&source<0){
        // Draw rolls a loose melon about .92 r. Its mesh centre is at r,
        // i.e. .08 r off that pivot, and follows the roll. A half-turn
        // otherwise moves the core by .16 r on the exact frame of the bite.
        int id=-(source+1);
        if(id<int(food.size())&&food[id].kind==FallenMelon){
            V upright=unit(vec(frame,-Y)); // the local stem was turned by -pi/2 about X
            frame.columns[3]=w4(food[id].p+Z*(.92f*r)+upright*(.08f*r),1);
        }
    }
    M inverse=simd_inverse(frame);
    V bite=pt(inverse,mouth());
    // At a pole the projected lip has no stable azimuth. Start the opening
    // on the side of the approaching body rather than an arbitrary meridian.
    if(len2(xy(bite))<.0036f){
        V bearing=pt(inverse,p);
        if(len2(xy(bearing))<.0036f)bearing=vec(inverse,-heading(yaw));
        bite=bearing;
    }
    slot->source=source;slot->frame=frame;slot->melon=melon;
    slot->angle=atan2f(bite.x,bite.y);
    slot->span=(.344f+.236f*smooth(.053f,.32f,r))/jawTempo();
    slot->opened=time;slot->radius=r;
    slot->launch=velocityAtHit;
}
void Game::drawSlices(Shot& out)const{
    auto& l=out.moving;
    V lip=mouth();
    for(auto& cut:slices){
        float age=time-cut.opened;
        if(age<0||age>cut.span||!cut.source)continue;
        float t=clamp(age/cut.span),r=cut.radius;
        V center=pt(cut.frame);
        V sight=p+Z*(size*.28f)-camera.eye;
        float nearLimit=.81f*len2(sight);
        auto tint=[&](V q){
            // Same narrow foreground mask as a tossed orange. Do not run
            // the cut shader on fruit still ahead of the player's jaw.
            return V4{1,1,1,dotp(q-camera.eye,sight)<nearLimit?1.75f:1.f};
        };
        int count=divisions(cut.melon);
        float pop=relaxed?.51f:1.f;
        float half=pi/count,sine=sinf(half),cosine=cosf(half);
        // Preserve both velocities through the instant the fruit separates.
        // A shared, short coast keeps the unbroken far side together until
        // the opening has actually reached it.
        float dt=std::min(age,.112f);
        float carry=dt*(1.f-dt/.224f);
        V moving=center+cut.launch*carry;
        M shell=cut.frame;shell.columns[3]=w4(O,1);
        if(len2(xy(cut.launch))>.0001f){
            float roll=std::min(.591f,len(xy(cut.launch))*carry/r);
            shell=spinAbout(unit(vec(shell,X)),-roll)*shell;
        }
        // A fruit caught on the way down can touch the pavement while
        // the last sectors are still closed. Support them about a shared
        // centre, easing out only the penetration inherited from the pickup.
        float road=ground(moving.y);
        if(age>0&&moving.z-road<r*1.45f+.14f){
            float slope=(ground(moving.y+.023f)-ground(moving.y-.023f))/.046f;
            float depth=len(vec(simd_transpose(shell),v(0,-slope,1)));
            float target=depth+surfacePad(moving);
            float before=center.z-ground(center.y);
            moving.z=std::max(moving.z,road+mix(std::min(before,target),target,smooth(0,.052f,age)));
        }
        V stem=unit(vec(shell,Z));
        for(int i=0;i<count;i++){
            float phase=tau*(i+.5f)/count,a=phase+cut.angle;
            // The two sectors meeting at the bitten seam close first.
            // The opposite ones finish on the unchanged original end tick.
            float pressure=clamp(.5f+.5f*cosf(phase)/cosine);
            float delay=.202f*(1.f-pressure);
            float u=clamp((t-delay)/(1.f-.316f*pressure-delay));
            float cleave=smooth(0,.204f,u);
            float draw=smooth(.144f,1.f,u);
            float fold=1.f-smooth(.161f,.991f,u);
            if(fold<.004f)continue;
            float side=i<count/2?1.f:-1.f;
            V radial=unit(vec(shell,heading(a)));
            V tang=unit(crossp(radial,stem));
            float toss=4*u*(1-u)*(1.16f-.32f*u);
            V part=radial*(r*(.54f+.376f*pressure)*cleave*(1-draw));
            V arc=tang*(r*.29f*sinf(3*phase))+Z*(r*(1.18f+.37f*sinf(2.07f*phase)));
            V q=mix(moving,lip,draw)+pop*(part+arc*toss);
            // Rotate each slice as a rigid body around its own edge instead
            // of pitching every fruit around the fixed street axes.
            V axis=unit(tang*.84f+radial*(.21f*side)-stem*(.57f*side));
            float tilt=pop*(.723f*cleave+1.15f*draw);
            M model=spinAbout(axis,tilt)*shell*rz(-a)*scale(fold);
            float pavement=ground(q.y);
            if(u>0&&q.z-pavement<1.45f*r*fold+.14f){
                float slope=(ground(q.y+.023f)-ground(q.y-.023f))/.046f;
                float depth=shellDepth(model,v(0,-slope,1),sine,cosine);
                float floor=pavement+surfacePad(q)+depth;
                // Match the intact pickup on frame zero, then clear the
                // pavement as each piece begins to turn in its own time.
                q.z+=std::max(.0f,floor-q.z)*smooth(0,.094f,u);
            }
            model.columns[3]=w4(q,1);
            l.add(scene->wedge[int(cut.melon)],model,tint(q));
            if(!relaxed&&pressure>.31f&&u>0&&u<.746f){
                // Juice escapes the opening between the peel and the pulp.
                // Leave the far side legible, especially on a sweeping bite.
                float drop=smooth(.0f,.049f,u)*(1-smooth(.17f,.746f,u));
                V seam=vec(shell,heading(a-side*half))*.914f;
                V fling=radial*(1.34f*u)+Z*(4.89f*u-4.41f*u*u)+tang*(side*.46f*u);
                V at=moving+seam+fling*r;
                at.z=std::max(at.z,ground(at.y)+surfacePad(at)+.092f*drop*r);
                l.add(scene->nectar[int(cut.melon)],trans(at)*rx(9.47f*u)*scale(drop*r*1.341f),tint(at));
            }
        }
    }
}
}

#include "Showcase.hpp"

namespace alley {
void Scene::showcaseArt(){
    Mat brassRim=steel(0xe2aa59,.319f),dark=steel(0x39251d,.527),enamel=lacquer(0x1d645c,.357);
    Mat lining(0x416e60,Straw,.52,.81),ivory(0xf1d8a4,Chalk),paper(0xe9d3a5,Solid,.44,.83);
    showcaseGround=model([&]{
        // A curved sweep of drawing paper keeps the horizon out of the shot.
        float y= -10.f,z= -.118f;
        for(int i=0;i<21;i++){
            float t=i*pi/40;
            float q=i==20? -2.14f:-.94f-1.2f*sinf(t);
            float h=i==20?6.f:-.118f+1.2f*(1-cosf(t));
            float py=i==0?14.f:y;
            if(i==20)q=y;
            V a=v(-14,py,z),b=v(14,py,z),c=v(14,q,h),d=v(-14,q,h);
            quad(a,b,c,d,i<13?paper:paper.tint(1.02f),unit(crossp(d-a,b-a)));
            y=q;z=h;
        }
        cyl(v(0,0,-.097),.797,.042,dark,96,.011);
        cyl(v(0,0,-.069),.767,.029,enamel,96,.008);
        for(int i=0;i<12;i++)at(rz(i*pi/6),[&]{
            V p=v(0,.784,-.083);
            rod(p,p+Y*.012,.0097,brassRim,10,-1,true);
        });
    });
    showcaseRim=model([&]{
        cyl(v(0,0,-.05),.784,.047,brassRim,112,.007);
        cyl(v(0,0,-.031),.791,.043,enamel,112,.005);
        cyl(v(0,0,-.011),.777,.019,brassRim,112,.003);
        for(int i=0;i<148;i++)at(rz(i*tau/148),[&]{
            float len=i%37==0?.025f:i%4==0?.017f:.009f;
            block(v(0,.7912,-.03),v(.006,.0012,len),i%4?brassRim:ivory,.00019);
        });
        ring(v(0,0,-.057),Z,.784,.003,dark,112,5);
    });
    showcaseTable=model([&]{
        cyl(v(0,0,-.0066),.741,.013,lining,112,.004);
        for(float r:{.665f,.679f,.715f})ring(O,Z,r,.00162f,brassRim,104,6);
        for(int i=0;i<72;i++)at(rz(i*tau/72),[&]{
            float d=i%6==0?.027f:.0091f;
            block(v(0,.699f,.00039),v(i%6?.0016f:.0041f,d,.00065),ivory);
            if(i%12==0)streak(v(0,.626,.00072),-Y*.055,X*.063,ivory);
        });
    });
}
void Turntable::center(){
    angle=0;pitch=.322f;zoom=1;velocity=0;manual=clock;
}
void Turntable::set(Body selected){
    model.body=shape=selected;clock=0;velocity=0;clampAt=-5;manual=-9;
    zoom=1;angle=.79f;pitch=shape==Body::Case?.526f:.376f;
    if(shape==Body::Workshop&&(model.movie.all()||model.has(Body::WindMouse)||model.has(Body::LionTrain)||model.route07.count()==3)){
        angle=pi-.378f;pitch=.273f;
    }
    V lo=v(1e4,1e4,1e4),hi=-lo;
    float horizontal=0;
    // Fix the camera scale from both open and closed poses. The camera never
    // pulses in step with the jaw or tries to follow a spinning propeller.
    for(float t:{.0f,.513f,1.f}){
        Shot pose;
        model.time=1.78f+t*.49f;model.wheelSpin=.47f*t;
        model.drawActor(pose,shape,matrix_identity_float4x4,t);
        for(auto& d:pose.moving){
            const auto& m=model.scene->meshes[d.mesh];
            for(uint32_t i=0;i<m.count;i+=3){
                auto vertex=model.scene->vertices[model.scene->indices[m.start+i]].p;
                V a=pt(d.transform,v(vertex.x,vertex.y,vertex.z));
                horizontal=std::max(horizontal,len2(xy(a)));
                lo=simd_min(lo,a);hi=simd_max(hi,a);
            }
        }
    }
    if(hi.z<lo.z){hi=Z;lo=O;}
    float height=hi.z-lo.z;
    scaleFactor=std::min(.604f/std::max(.03f,sqrtf(horizontal)),.916f/std::max(.034f,height));
    centerZ=.008f-lo.z*scaleFactor;
    focusHeight=clamp(height*scaleFactor*.419f,.096f,.419f);
    offset=shape==Body::Case?.18f:0;
}
void Turntable::rotate(float yaw,float rise,float push){
    manual=clock;
    angle=wrap(angle+yaw);pitch=clamp(pitch+rise,.098f,1.462f);
    zoom=clamp(zoom*expf(push),.827f,2.8f);
    if(fabsf(yaw)>.0001f)velocity=clamp(yaw*12.f,-1.49f,1.49f);
}
void Turntable::compose(Shot& shot,float aspect,float step,bool clampDown){
    float t=std::min(step,.076f);
    clock+=t;
    float rate=spinning?smooth(.618f,1.93f,clock-manual)*.309f:0;
    velocity=approach(velocity,rate,8.2f,t);
    angle=wrap(angle+velocity*t);
    model.time=1.78f+clock;
    model.wheelSpin=clock*1.56f;
    model.steer=.184f*sinf(clock*1.91f);
    if(clampDown&&clock-clampAt>.574f)clampAt=clock;
    float elapsed=clock-clampAt;
    float tooth=smooth(0,.114f,elapsed)*(1-smooth(.192f,.304f,elapsed));
    float snap=smooth(.209f,.32f,elapsed)*(1-smooth(.313f,.454f,elapsed));
    if(elapsed>1.18f)tooth=.131f+.06f*sinf(clock*2.16f);
    auto& s=*model.scene;
    V origin=v(0,11,.001f);
    shot.shadows.clear();shot.moving.clear();shot.scenery.clear();shot.carvings.clear();
    shot.backdrop=Backdrop::Display;shot.shop=0;shot.focus=origin;
    shot.exposure=1.126f;shot.length=1;shot.time=model.time;shot.flash=shot.party=shot.dusk=0;
    shot.lights={};shot.opening={};shot.ripple={};shot.pulse={};shot.projection={};
    shot.gust={};shot.doorway={};shot.waterHull={};shot.waterRing={};
    shot.loft={};shot.puppet={};shot.reelCount=model.movie.total();
    shot.lightingKey=3;shot.subjectCount=shot.subjectStart=0;
    auto& c=shot.cam;
    c.angle(pi,-pitch);c.aspect=aspect;c.nearZ=.016f;c.farZ=68.f;
    c.tangent=.221f/std::max(.1f,std::min(1.f,aspect/1.24f))/zoom;
    c.eye=origin+Z*(focusHeight+.037f)-c.forward*(3.67f-offset);
    M turn=trans(origin)*rz(angle);
    shot.scenery.add(s.showcaseGround,trans(origin));
    shot.scenery.add(s.showcaseRim,trans(origin));
    shot.moving.add(s.showcaseTable,turn);
    M subject=turn*trans(Z*centerZ)*scale(scaleFactor)*scale(v(1+snap*.038f,1+.031f*snap,1-.067f*snap));
    model.drawActor(shot,shape,subject,tooth);
    shot.contact(origin,.464f);
}
}

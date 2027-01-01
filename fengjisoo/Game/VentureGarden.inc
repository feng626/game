// Blades curl alternately away from the midrib. The bottom two knots
// stay anchored in the sand, even on the slowly swaying instance.
void ribbons(Scene& m,int count,float phase){
    const Mat tones[]={Mat(0x357666,Leaf,.46f,.65f),Mat(0x659837,Leaf,.43f,.59f),
        Mat(0x3c9f79,Leaf,.55f,.63f),Mat(0xb0bc54,Leaf,.5f,.66f)};
    for(int j=0;j<count;++j){
        float yaw=phase+j*2.399964f;
        m.at(rz(yaw),[&]{
            float h=.264f+.186f*(.5f+.5f*cosf(j*.92f+phase));
            float length=.103f+.217f*(.5f+.5f*sinf(j*1.793f-phase));
            float k=.032f+.018f*sinf(j*2.27f+phase);
            auto pt=[&](float f,float e){
                float twist=j*.473f+phase+f*2.06f;
                float width=k*(.32f*(1-f)+.81f*sinf(pi*f))+.001f;
                return v(.021f+length*f*f+.025f*sinf(f*5.15f)+e*width*sinf(twist)*.61f,
                    .059f*f*sinf(phase+j*1.053f+f*5.1f)+width*e*cosf(twist),
                    h*f*(1.148f-.25f*f*f)-fabsf(e)*width*.28f);
            };
            for(int i=0;i<6;i++){
                float a=i/6.f,b=(i+1)/6.f;
                auto paint=tones[(3*j+1)%4].tint(.65f+.102f*i);
                for(int e:{-1,1}){
                    V p=pt(a,0),q=pt(a,e),r=pt(b,e),s=pt(b,0);
                    Mat f=paint.tint(e>0?.87f:1.13f);
                    if(e<0){std::swap(q,p);std::swap(s,r);}
                    m.quad(p,q,r,s,f);
                    m.quad(s,r,q,p,f.tint(.82f));
                }
            }
        });
    }
}
[[maybe_unused]] void bed(Scene& m,Random& dice){
    // Cover the exposed ribs at either side. The centre stays open for
    // the brass inlay, the moving flag, the lid and emerging pearls.
    constexpr int tones[]={0x5f8372,0x697877,0x9a9373,0xb89b78};
    for(float sign:{-1.f,1.f})for(int j=0;j<8;j++){
        V center=v(sign*(4.27f+.41f*sinf(j*3.36f+sign)),.763f+j*1.483f,-.084f);
        float h=dice.rnd(.19f,.43f);
        m.ball(center,v(.65f,.832f,h),Mat(tones[j%4],Grit,.64f),8,5);
        for(int k=0;k<3;k++){
            V stem=center+v(-sign*(.43f+.16f*k),.324f*(k-1),.133f);
            m.ball(stem,v(.263f,.327f,.147f),Mat(tones[(j+k)%3],Grit,.48f),7,4);
            if(k==0||k==1){
                // Table corals. The shallow lips catch separate shafts
                // of light when the camera moves past the wreck.
                Mat tub(j%3?0xb94a48:0xe4933b,Skin,.35f,.67f);
                float lift=.168f;
                for(int w=0;w<3;w++){
                    float size=.191f-.04f*w;
                    V cap=stem+v(.081f*sign*w,.086f*cosf(j+2.787f*w),lift);
                    m.rod(stem,cap,.042f,tub,6,.067f);
                    m.at(trans(cap)*ry(.29f*sign-.083f*w)*rx(.21f*cosf(j+k)),[&]{
                        m.ball(O,v(size,size*.71f,.041f),tub.tint(.74f+.24f*w),9,4);
                        m.at(scale(v(1,.71f,1)),[&]{
                            m.ring(Z*.004f,Z,size*.96f,.014f,Mat(0xffbb7d,Skin,.28f),10,4);
                        });
                    });
                    lift+=.128f;
                }
            }
        }
    }
    for(int k=0;k<125;k++){
        float x=dice.rnd(-4.63f,4.61f),y=dice.rnd(.33f,11.67f);
        if(fabsf(x)<.87f)continue;
        float rad=dice.rnd(.036f,.192f);
        V p=v(x,y,-rad*.14f);
        m.ball(p,v(rad,.71f*rad,.452f*rad),Mat(tones[k%4],Grit,.49f),7,4);
        if(k%9==1)m.at(trans(v(x,y,.009f))*scale(dice.rnd(.47f,.97f)),[&]{
            ribbons(m,6,k*.531f);
        });
        if(k%4==1){
            auto shell=Mat(k%3?0xe7b97d:0xb6705e,Glaze,.23f,.48f);
            V base=v(x+.117f,y+.068f,.006f);
            for(int j=-3;j<=3;j++){
                float angle=j*.33f;
                V q=base+v(sinf(angle)*.074f,.081f*cosf(angle),.012f+.014f*cosf(angle));
                m.rod(base,q,.007f,shell,5,.011f,true);
            }
        }
    }
}

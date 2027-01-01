    // Walnut feet, rolled backs, paired cushions and a brass zipper.
    // The spring tray is part of the base and remains when the lid opens.
    void sofa(Mat cloth,bool lid){
        Mat seam(0xb1c693,Weave,.41f,.74f);
        if(lid){
            for(int hand:{-1,1}){
                float x=hand*.191f;
                m.shell(v(x,-.143f,-.057f),v(.377f,.646f,.191f),.072f,.055f,cloth.tint(1.09f),4);
                m.rod(v(x-.153f,-.468f,-.05f),v(x+.153f,-.468f,-.05f),.006f,seam,5);
                m.rod(v(x+hand*.185f,-.376f,-.05f),v(x+hand*.185f,.12f,-.05f),.006f,seam,5);
                m.block(v(x,-.132f,-.155f),v(.311f,.514f,.017f),fibre,.004f);
                for(int k=0;k<5;k++)
                    m.block(v(x-.106f+.053f*k,-.327f,-.166f),v(.024f,.010f,.008f),frame);
            }
            m.block(v(.0f,-.454f,-.087f),v(.061f,.042f,.063f),brass,.012f);
            m.ring(v(.0f,-.479f,-.129f),Y,.030f,.008f,brass,12,5);
            return;
        }
        for(float x:{-.418f,.418f})for(float y:{-.366f,.36f})
            m.rod(v(x,y,-.5f),v(x*.951f,y*.931f,-.343f),.029f,frame,8,.041f,true);
        m.block(v(0,0,-.357f),v(.953f,.869f,.081f),oak,.022f);
        m.block(v(0,-.414f,-.241f),v(.914f,.076f,.178f),cloth.tint(.76f),.028f);
        m.rod(v(-.426f,-.456f,-.28f),v(.426f,-.456f,-.28f),.009f,fibre,6);
        m.block(v(0,.337f,.039f),v(.947f,.236f,.799f),cloth.tint(.78f),.066f);
        for(int hand:{-1,1}){
            m.shell(v(.431f*hand,-.021f,-.066f),v(.132f,.877f,.54f),.063f,.054f,cloth,3);
            m.rod(v(.429f*hand,-.394f,.163f),v(.429f*hand,.231f,.163f),.069f,cloth.tint(1.14f),12,.066f,true);
            m.ring(v(.429f*hand,-.396f,.163f),Y,.048f,.006f,seam,12,5);
            m.ball(v(.429f*hand,-.397f,.163f),v(.019f,.011f,.027f),brass,8,5);
        }
        for(int j=-1;j<=1;j++){
            m.at(trans(v(.259f*j,.268f,.239f))*rx(-.118f),[&]{
                m.shell(O,v(.255f,.216f,.504f),.064f,.062f,cloth.tint(j?1.02f:1.12f),3);
                for(float y:{-.073f,.073f}){
                    m.ball(v(y,-.108f,.012f),v(.014f,.013f,.025f),seam,7,4);
                    m.rod(v(y-.041f,-.109f,.081f),v(y+.041f,-.109f,-.057f),.0037f,cloth.tint(.74f),4);
                }
            });
        }
        for(float x:{-.29f,-.145f,.145f,.29f}){
            V prev=v(x+.054f,-.119f,-.319f);
            for(int i=1;i<=21;i++){
                float u=i/21.f;
                V next=v(x+.054f*cosf(3*tau*u),-.119f+.103f*sinf(3*tau*u),-.319f+.157f*u);
                m.rod(prev,next,.008f,tin,5);prev=next;
            }
        }
    }
    void enamelSwift(){
        Mat blue(0x146492,Enamel,.24f,.27f,.48f);
        m.shell(O,v(.921f,.716f,.297f),.175f,.07f,brass,4);
        // The enamel wraps around both faces. A pin that lands
        // face down still reads as a swallow in the brass surround.
        for(int side:{1,-1})m.at(ry(side<0?pi:0.f),[&]{
            m.shell(Z*.147f,v(.847f,.606f,.104f),.164f,.034f,blue,4);
            for(int j:{-1,1}){
                V a=v(.379f*j,-.24f,.201f),b=v(.041f*j,.168f,.229f),c=v(.099f*j,-.071f,.304f);
                m.tri(a,b,c,cream);m.tri(c,b,v(0,-.064f,.28f),bone);
                m.tri(v(0,0,.259f),v(.141f*j,-.259f,.219f),v(.018f*j,-.149f,.302f),cream);
                m.rod(a,b,.009f,brass,5);
            }
            m.ball(v(0,.072f,.284f),v(.055f,.182f,.112f),cream,9,5);
            m.ball(v(0,.203f,.341f),v(.061f,.077f,.121f),gold,9,5);
        });
        m.ring(v(0,.388f,.019f),Z,.098f,.022f,brass,12,6);
    }

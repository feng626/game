// Fixed fittings live behind the service line or hang from the high lintel.
// Keeping them in the station mesh avoids a per-drawer draw and a body for
// each screw. Loose stock is authored separately in VentureLayout.
    void hookRack(float x,float y,float z){
        V left=v(x-1.044f,y,z),right=v(x+1.044f,y,z);
        m.rod(left,right,.031f,brass,9);
        for(float dir:{-1.f,1.f}){
            V point=v(x+dir*.979f,y,z);
            m.rod(point,point+v(0,.61f,.418f),.023f,bronze,7);
            m.ball(point+X*(dir*.062f),.057f,brass,8,4);
        }
        for(int i=0;i<5;i++){
            V p=v(x-.822f+.408f*i,y,z);
            m.at(trans(p)*ry(.081f*sinf(i*3.7f)),[&]{
                m.ring(O,X,.054f,.011f,bronze,9,4);
                float r=i==2?.093f:i%2?.179f:.134f;
                V bottom=-Z*(.462f+.073f*cosf(8.f*i));
                m.rod(-Z*.049f,bottom,.024f,bronze,8);
                m.rod(-Z*.062f,-Z*.224f,.039f,i%2?oldOak:paint,8);
                auto metal=i==2?brass:i%2?copper:zinc;
                m.rod(bottom+Y*.066f,bottom-Y*.024f,r*.674f,metal,15,r,true);
                m.rod(bottom-Y*.025f,bottom-Y*.034f,r*.813f,i==2?brass:iron,14,r*.797f,true);
                m.ring(bottom-Y*.036f,Y,r*.965f,.013f,brass,15,5);
                if(i==2)m.ball(bottom-Y*.011f,v(.097f,.073f,.133f),zinc,9,5);
            });
        }
    }
    void pantry(){
        // Green louvres frame the window, with a short cotton valance.
        for(int s:{-1,1}){
            float x=s*3.639f;
            m.block(v(x,11.231f,.351f),v(2.179f,.617f,.676f),paint,.026f);
            m.block(v(x,11.156f,.712f),v(2.251f,.756f,.078f),fine,.018f);
            for(int j=-1;j<=1;j++){
                V q=v(x+j*.664f,10.902f,.368f);
                m.block(q,v(.618f,.06f,.548f),oldOak,.019f);
                m.block(q-Y*.039f,v(.543f,.031f,.49f),paint,.013f);
                m.rod(q+v(-.086f,-.082f,.148f),q+v(.086f,-.082f,.148f),.019f,brass,8);
                for(int k=0;k<3;k++)m.block(q+v(0,-.072f,-.046f-.058f*k),v(.399f,.032f,.023f),paint.tint(.754f));
            }
            for(int j=0;j<4;j++){
                if(s>0&&(j==1||j==2))continue;
                float a=x+.464f*(j-1.5f),h=.239f+.083f*((j+s+4)%3);
                V jar=v(a,11.117f,.755f);
                m.cyl(jar+Z*h*.5f,.143f,h,j%2?cream:enamel,12,.022f);
                m.cyl(jar+Z*h*.41f,.145f,.082f,j%2?paint:drape,12);
                m.cyl(jar+Z*(h+.017f),.126f,.037f,brass,11,.008f);
                m.ball(jar+Z*(h+.059f),.043f,oldOak,8,4);
            }
            for(int i=0;i<10;i++){
                float a=x-1.022f+.224f*i;
                auto textile=i%2?drape:canvas;
                float h=.28f+.072f*cosf(2.61f*i);
                m.block(v(a,11.324f,2.493f-h*.5f),v(.235f,.068f,h),textile,.022f);
                m.ball(v(a,11.322f,2.51f-h),v(.114f,.039f,.097f),textile,8,4);
            }
        }
        hookRack(-3.623f,10.958f,2.271f);
        // Woven circular steamer with fitted lid, set into the cabinetry.
        for(int k=0;k<3;k++){
            V p=v(3.59f,10.947f,1.163f+.141f*k);
            m.cyl(p,.313f,.132f,pine,21,.019f);
            m.cyl(p+Z*.047f,.316f,.017f,oldOak,21);
            m.block(p-Y*.32f,v(.184f,.048f,.059f),fine,.013f);
            for(int j=0;j<6;j++)
                m.ball(p+.31f*heading(j*tau/6),.017f,brass,6,3);
        }
        m.block(v(3.59f,10.947f,1.55f),v(.146f,.052f,.087f),oldOak,.014f);
        // Keep the stand mechanically joined to the worktop.
        m.block(v(3.59f,10.964f,.931f),v(.665f,.416f,.321f),pine,.023f);
    }
    void fruitScale(int s){
        const float x=s*3.46f;
        // A hanging beam balance with calibers stamped around a brass rim.
        V center=v(x,10.973f,s<0?2.619f:2.397f);
        m.rod(center,center+Z*(3.82f-center.z),.019f,bronze,8);
        m.rod(v(x,10.973f,3.787f),v(x,11.711f,3.787f),.056f,oldOak,7);
        m.ring(center+Z*.553f,Y,.088f,.019f,brass,9,4);
        m.rod(center+Y*.121f,center-Y*.031f,.526f,paint,24,.531f,true);
        m.rod(center-Y*.043f,center-Y*.073f,.443f,cream,22,.441f,true);
        m.ring(center-Y*.061f,Y,.458f,.029f,brass,22,5);
        for(int i=-9;i<=9;i++){
            V d=vec(ry(.246f*i),Z);
            V q=center-Y*.086f;
            m.rod(q+d*(i%3?.352f:.276f),q+d*.394f,i%3?.008f:.016f,i>4?enamel:zinc,5);
        }
        m.rod(center-Y*.091f,center-Y*.116f+vec(ry(-s*1.241f),Z*.338f),.026f,enamel,8,.009f,true);
        m.ball(center-Y*.113f,.061f,brass,8,5);
        V pan=center-Z*1.068f;
        for(int j=0;j<3;j++){
            V p=pan+heading(j*tau/3)*.429f;
            m.rod(center-Z*.383f,p,.009f,brass,5);
        }
        m.spin(pan,{{0,-.114f},{.29f,-.099f},{.447f,-.029f},{.46f,0},{.422f,0},{.104f,-.074f},{0,-.074f}},brass,16);
        for(int j=0;j<7;j++){
            V p=pan+heading(.6f+j*1.0472f)*(j==6?0.f:.237f)+Z*(j==6?.135f:.058f);
            m.ball(p,v(.13f,.118f,.106f),j%3?honey:enamel,10,6);
            m.ball(p+v(.053f,0,.101f),v(.061f,.039f,.019f),green,6,4);
        }
    }
    void pinwheelKite(float x,float y,float z,float angle){
        m.at(trans(v(x,y,z))*ry(angle),[&]{
            V nose=v(0,-.173f,0),corners[]={v(-.56f,0,0),v(0,0,.411f),v(.56f,0,0),v(0,0,-.685f)};
            for(int j=0;j<4;j++){
                V a=corners[j],b=corners[(j+1)%4];
                m.tri(a,nose,b,j%2?honey:canvas);
                m.rod(a,b,.012f,pine,5);
                m.rod(nose,a,.008f,cream,5);
            }
            V end=corners[3];
            for(int k=0;k<5;k++){
                V next=end+v(.083f*sinf(1.53f*k+angle),.042f,-.144f);
                m.rod(end,next,.009f,brass,5);
                for(int i:{-1,1})m.tri(next+v(.101f*i,0,.038f),next+v(.107f*i,0,-.041f),next,k%2?drape:enamel);
                end=next;
            }
            m.rod(corners[1],v(.17f,0,1.922f),.008f,drape,5);
        });
    }

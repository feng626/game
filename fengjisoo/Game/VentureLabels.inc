// Labels are part of the item mesh. They travel with the torn-off side.
    void tagOnShelf(V at,int number){
        auto mark=[&](float x,float y,float w,float h,Mat ink){
            V q=at+v(x,-.0064f,y),u=X*(.5f*w),v0=Z*(.5f*h);
            m.quad(q-u-v0,q+u-v0,q+u+v0,q-u+v0,ink);
        };
        constexpr int glyphs[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
        auto digit=[&](float x,int value,Mat ink){
            unsigned bits=glyphs[value];
            if(bits&1)mark(x,.013f,.011f,.0034f,ink);
            if(bits&2)mark(x+.006f,.0063f,.0031f,.011f,ink);
            if(bits&4)mark(x+.006f,-.0063f,.0031f,.011f,ink);
            if(bits&8)mark(x,-.013f,.011f,.0034f,ink);
            if(bits&16)mark(x-.006f,-.0063f,.0031f,.011f,ink);
            if(bits&32)mark(x-.006f,.0063f,.0031f,.011f,ink);
            if(bits&64)mark(x,0,.011f,.0031f,ink);
        };
        mark(-.041f,0,.011f,.035f,tomato);
        digit(-.017f,number/10,tomato);
        mark(-.004f,-.011f,.004f,.004f,tomato);
        digit(.009f,number%10,dark);digit(.03f,0,dark);
    }
    void decal(Part kind){
        bool can=kind==P::Can,milk=kind==P::Milk,jar=kind==P::Jam;
        auto brand=jar?tomato:can?pine:milk?Mat(0x285070,Enamel,.22f,.46f):tomato;
        m.at(v(0,-.479f,-.141f),[&]{
            float r=can?.201f:.156f;
            m.rod(O,-Y*.018f,r,brand,14,r*.958f,true);
            m.ring(-Y*.018f,Y,r*.844f,.009f,cream,15,4);
            if(can){
                for(int j=-1;j<=1;j++)m.ball(v(.077f*j,-.027f,.041f-.049f*j*j),v(.041f,.019f,.038f),j?leaf:cream,6,4);
                m.beam(v(-.082f,-.034f,-.073f),v(.084f,-.034f,-.054f),.013f,.021f,cream);
            }else if(milk){
                m.ball(v(0,-.039f,-.029f),v(.073f,.022f,.044f),bone,10,5);
                m.tri(v(-.061f,-.04f,-.013f),v(.062f,-.04f,-.013f),v(.0f,-.04f,.093f),bone);
            }else if(jar){
                for(int j:{-1,1}){
                    m.ball(v(.046f*j,-.033f,-.037f),v(.046f,.019f,.043f),cream,8,4);
                    m.rod(v(.046f*j,-.041f,-.013f),v(.024f,-.041f,.078f),.009f,gold,5);
                }
                m.ball(v(-.022f,-.037f,.069f),v(.051f,.019f,.019f),leaf,6,4);
            }else{
                V a=v(-.074f,-.046f,-.051f),b=v(.051f,-.046f,.073f);
                m.rod(a,b,.02f,cream,6);
                m.ball(b,v(.044f,.027f,.036f),gold,7,4);
                m.ball(a,v(.043f,.022f,.041f),cream,7,4);
            }
        });
        for(int k:{-1,1})m.ring(Z*(-.152f+(can?.241f:.164f)*k),Z,.489f,.01f,brand,15,4);
        if(jar){
            // Crimped brass collar, waxed cotton and a tied string at the neck.
            m.cyl(Z*.363f,.457f,.091f,Mat(0xb34b35,Weave,.25f,.63f),18);
            m.ring(Z*.368f,Z,.461f,.013f,fibre,18,4);
            for(int k=0;k<14;k++)m.at(rz(k*tau/14),[&]{
                m.tri(v(-.101f,-.448f,.336f),v(0,-.479f,.275f),v(.101f,-.448f,.336f),k%2?cream:tomato);
            });
            for(float s:{-1.f,1.f})m.at(trans(v(s*.057f,-.461f,.37f))*ry(s*.31f),[&]{
                m.ring(O,Y,.059f,.013f,fibre,8,4);
                m.rod(v(.047f*s,0,-.016f),v(.103f*s,-.036f,-.193f),.012f,fibre,5);
            });
        }
    }


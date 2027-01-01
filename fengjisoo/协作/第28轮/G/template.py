from study import *
from difflib import unified_diff
f=source('CityArt.cpp')
s=f
anchor1='                    if(!detail){\n                        block(v(0,-offset-.017,z),v(width*.897,.079,1.29),Mat(0x4f5351));'
assert s.count(anchor1)==1
s=s.replace(anchor1,'''                    // Both sides of one shop corner. Stack the shutters on
                    // the market side and leave the crossing side half shut.
                    const bool corner=style==4&&floor==0&&(side==2||side==3);
                    const float hand=side==2?-1.f:1.f,stack=side==2?.323f:.038f;
                    const float bay=pitch*.746f;
                    const Mat panel=paint(0x3c7967,.78f),fanlight(0xe0bb7e,Glaze,.65f,.54f);
                    if(!detail){
                        Mat glass(0x4f5351);
                        if(!corner)block(v(0,-offset-.017,z),v(width*.897,.079,1.29),glass);
                        else{
                            // Split the front of the far window band itself. Keep
                            // its four returns embedded in the wall and omit the buried back.
                            float end=width*.4485f,edge=pitch*.646f;
                            float leaf=pitch-bay*(stack-.161f);
                            V mid=v(0,-offset-.0565f,z),out=-hand*X;
                            auto strip=[&](float a,float b,float low,float high,Mat mat){
                                V l=mid+out*a,r=mid+out*b;
                                quad(l+Z*low,r+Z*low,r+Z*high,l+Z*high,mat,-Y);
                            };
                            strip(-end,edge,-.645f,.645f,glass);
                            strip(edge,end,-.645f,-.304f,panel);
                            strip(edge,leaf,-.304f,.403f,panel);
                            strip(leaf,end,-.304f,.403f,glass);
                            strip(edge,end,.403f,.645f,fanlight);
                            for(float s:{-1.f,1.f}){
                                V l=mid+Z*(s*.645f),r=mid+X*(s*end),d=Y*.079f;
                                quad(l-X*end,l+X*end,l+X*end+d,l-X*end+d,glass,Z*s);
                                quad(r-Z*.645f,r+Z*.645f,r+Z*.645f+d,r-Z*.645f+d,glass,X*s);
                            }
                        }''')
a=s.index("                                for(int n=-1;n<=1;n++)block(v(n*pitch*.238")
b=s.index("                                block(v(0,-.095,-half-.081)",a)
s=s[:a]+'''                                if(corner&&j==(side==2?windows-1:0)){
                                    float w=bay;
                                    Mat oak=wood(0xc68b51,.72f);
                                    // An inset glazed opening under a three-light transom.
                                    block(v(0,-.102f,.548f),v(w,.046f,.306f),fanlight);
                                    for(float s:{-1.f,1.f})
                                        block(v(s*w/6,-.133f,.547f),v(.042f,.038f,.32f),frame);
                                    block(v(0,-.111f,.38f),v(w+.056f,.132f,.079f),beamWood);
                                    // A worn ledge doubles as the lower runner. Short
                                    // knee braces tuck behind the old masonry sill line.
                                    block(v(0,-.081f,-.522f),v(w,.056f,.357f),panel.tint(.84f));
                                    block(v(0,-.118f,-.531f),v(.049f,.03f,.358f),frame);
                                    block(v(0,-.128f,-.337f),v(w+.081f,.162f,.079f),oak,.009f);
                                    for(float s:{-1.f,1.f}){
                                        V p=X*(s*w*.389f);
                                        beam(p+v(0,-.096f,-.556f),p+v(0,-.180f,-.36f),.057f,.052f,beamWood);
                                    }
                                    // The leaves run on separate tracks with a brass pull
                                    // on the sliding leaf. Both stacks face away from the corner.
                                    float x=hand*w*stack;
                                    block(v(hand*w*.331f,-.119f,.021f),v(w*.33f,.030f,.655f),panel.tint(.72f));
                                    block(v(x,-.152f,.021f),v(w*.322f,.026f,.655f),panel);
                                    for(float rail:{-.204f,.244f})
                                        block(v(x,-.169f,rail),v(w*.324f,.024f,.052f),panel.tint(1.17f));
                                    block(v(x-hand*w*.123f,-.174f,.012f),v(.037f,.034f,.184f),brass(0xd49d56));
                                }else{
'''+''.join('    '+line for line in s[a:b].splitlines(True))+'                                }\n'+s[b:]
(HERE/'改动.patch').write_text(''.join(unified_diff(f.splitlines(True),s.splitlines(True),'a/Game/CityArt.cpp','b/Game/CityArt.cpp')))

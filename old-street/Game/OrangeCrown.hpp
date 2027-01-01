#pragma once
#include "Grove.hpp"

namespace alley::grove {
// A grafted citrus crown. The hanging centres also drive the release impulses
// in Grove.cpp. Build the boughs in the gaps between them, not through them.
inline void citrusCrown(Builder& mesh,bool high){
    const Mat bark=wood(0x995528,.32f),light=wood(0xc47b39,.29f);
    auto leaf=[&](V start,V end,float span,int color,float tilt){
        const Mat skin=Mat(color,Leaf,.12f,.72f);
        V along=end-start,side=unit(crossp(along,Z));
        V ridge=mix(start,end,.44f)+Z*(span*.416f);
        V ridge2=mix(start,end,.71f)+Z*(span*.235f);
        for(float sign:{-1.f,1.f}){
            V rim=side*(span*sign)+Z*(span*(sign*tilt-.48f));
            V a=ridge+rim,b=ridge2+rim*.66f;
            V normal=unit(crossp(along,rim)*(-sign));
            Mat m=sign<0?skin:skin.tint(.852f);
            mesh.tri(start,ridge,a,m,normal);
            mesh.quad(ridge,ridge2,b,a,m,normal);
            mesh.tri(ridge2,end,b,m,normal);
        }
    };
    // Roots and trunk keep the old footprint, including the low sloping cut.
    mesh.rod(Z*.01f,Z*.68f,.097f,bark,9,.043f,true);
    for(int t=0;t<6;++t){
        V side=heading(t*tau/6.f);
        mesh.rod(Z*.207f,side*.21f,.053f,bark,6,.018f,true);
        V elbow=side*.139f+Z*(.356f+(t&1)*.029f);
        V tip=side*.283f+Z*(.56f+(t%3)*.024f);
        if(high){
            mesh.rod(Z*.236f,elbow,.044f,bark,7,.032f);
            mesh.rod(elbow-Z*.013f,tip,.035f,t&1?light:bark,6,.018f);
            V e=side*.093f+Z*.035f;
            mesh.rod(e,e*.73f+Z*.229f,.011f,t&1?light:bark.tint(.61f),5,.003f);
        }else mesh.rod(Z*.236f,tip,.043f,bark,5,.018f);
    }

    // Rounded shoulders, a scalloped hem and shaded folds underneath. Use
    // a few large sweeps of colour that survive a long moving street view.
    auto bough=[&](V centre,float az,float rad,float half,float dz,int lower,int upper,int lobes,int seed){
        V axis=heading(az),side=across(az);
        int n=lobes*(high?4:2);
        constexpr float z[]={-.92f,-.61f,-.135f,.41f,.824f,1.f};
        constexpr float ring[]={0,.735f,1,.941f,.61f,0};
        constexpr float lift[]={-1.f,-.755f,-.17f,.458f,.88f,1.f};
        uint32_t prev[33]={};
        float phi=.53f*seed;
        for(int j=0;j<6;++j){
            if(!high&&(j==1||j==4))continue;
            uint32_t row[33];
            for(int i=0;i<=n;++i){
                float u=tau*(i%n)/n,cr=cosf(u),sr=sinf(u);
                float a=lobes*u+.37f*sinf(2*u+phi);
                float tooth=cosf(a),curl=sinf(a),lilt=.084f*sinf(3*u+phi)+.053f*cr;
                V h=axis*(cr*rad)+side*(sr*half);
                float rim=ring[j]*(.973f+.093f*tooth+.05f*sinf(3*u+.63f*seed));
                V p=centre+h*rim+Z*(dz*(z[j]+ring[j]*(lilt-.135f*tooth*(1.f-j*.15f))));
                V out=unit(axis*((cr-.246f*sr*curl)/rad)+side*((sr+.246f*cr*curl)/half));
                V norm=unit(out*ring[j]+Z*lift[j]);
                float sun=clamp(.44f+.503f*z[j]+ring[j]*(.087f*tooth+.081f*cr+.041f*sr));
                Mat m=Mat(blend(lower,upper,sun),Leaf,.176f,.812f).edge(high?.704f:0.f);
                V2 st=uv(u*rad,-dz*z[j]);
                row[i]=mesh.vertex(p,norm,st,m,.766f+.234f*sun);
                if(i&&j){
                    if(j!=5)mesh.triI(prev[i-1],row[i-1],row[i]);
                    if(j!=(high?1:2))mesh.triI(prev[i-1],row[i],prev[i]);
                }
            }
            std::copy(row,row+n+1,prev);
        }
        if(!high)return;
        for(int j=0;j<lobes;++j){
            float u=tau*j/lobes;
            V out=axis*cosf(u)+side*sinf(u);
            V edge=axis*(cosf(u)*rad)+side*(sinf(u)*half);
            V anchor=centre+edge*.749f+Z*(dz*(j%2?.375f:.706f));
            V acrossLeaf=unit(crossp(out,Z));
            V tip=anchor+out*(.431f*rad)+acrossLeaf*(.054f*cosf(j*3.7f+seed))+Z*(dz*(.24f*sinf(j*4.71f+seed)-.13f));
            int tint=blend(lower,upper,.48f+.36f*cosf(j*1.71f+seed));
            leaf(anchor,tip,rad*.157f,tint,.225f*sinf(1.72f*j));
            if(j%3==seed%3)leaf(anchor,tip-out*.022f-acrossLeaf*.063f+Z*.016f,rad*.121f,upper,-.16f);
        }
    };
    for(int t=0;t<9;++t){
        float a=(t+.5f)*tau/9;
        int i=t%3;
        float height=(i==0?.774f:i==1?.679f:.582f)+.021f*sinf(3.71f*t);
        float reach=i==1?.231f:i==0?.19f:.225f;
        V base=heading(a)*(i==0?.218f:.246f)+Z*height;
        int shade=i==2?0x134630:0x164c2f;
        int sun=i==0?0x799733:i==1?0x689634:0x548637;
        bough(base,a,reach,.147f,i==0?.147f:.148f,shade,sun,5,t+3);
    }
    bough(Z*.65f,.513f,.302f,.286f,.24f,0x1c4328,0x588629,7,4);
    bough(Z*.836f,.71f,.291f,.305f,.166f,0x325b29,0x899f30,7,2);
    if(high)for(int i=0;i<13;++i){
        // Rim shoots lie across the grain. Their bent tips catch the sun
        // when the camera rides above the fruit.
        float a=i*2.39996f;
        V h=heading(a),side=across(a);
        float f=(i%3)*.106f;
        V stem=h*(.059f+f*.651f)+Z*(.976f-f*.20f);
        V tip=stem+h*.104f+side*(i&1?.038f:-.051f)+Z*(.022f-.243f*f);
        leaf(stem,tip,.034f,i%3==0?0x617d27:0x93ac3a,.19f);
        if(i%3)leaf(stem,tip-h*.031f+side*(i&1?-.081f:.081f)+Z*.012f,.031f,0x587728,-.23f);
    }
    for(int k=0;k<9;k++){
        V p=tangerine(k);
        V u=unit(xy(p)),t=unit(crossp(u,Z));
        float phase=.73f*k;
        V knot=p-u*.033f+Z*.082f,tie=p-u*.13f+Z*.111f;
        if(high){
            mesh.rod(tie,knot,.0084f,bark,5,.005f);
            mesh.rod(knot,p+Z*.038f,.0054f,light,5,.0037f);
        }
        mesh.ball(p,v(.068f,.068f,.046f),Mat(k%3==2?0xf56810:0xff7511,Skin,.16f,.432f),high?11:6,high?6:4);
        if(high){
            V a=p+Z*.044f;
            mesh.ball(a,v(.018f,.018f,.006f),Mat(0x426125,Leaf),6,3);
            leaf(a,a+u*.05f+t*(k&1?.096f:-.096f)+Z*(.021f+.013f*cosf(phase)),.034f,0x638923,.19f);
            leaf(knot,knot-u*.01f+t*(k&1?-.084f:.084f)+Z*.027f,.028f,0x88aa27,-.25f);
        }
    }
}
}

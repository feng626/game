#pragma once
#include "../Game/Math.hpp"

namespace alley::desk {
constexpr int scan[]={13,0,1,2,38,40,49,11,12,14,3,36,7,8,34,32};
constexpr const char* action[]={"前进","向左","后退","向右","咬合","夹住","起跳","特技",
                              "向左看","向右看","回正","弹珠炮","回头","换形","俯视","仰视"};
constexpr int entries=int(std::size(scan));
static_assert(std::size(action)==entries);
constexpr const char* label(int code){
    switch(code){
        case 13:return "W";case 0:return "A";case 1:return "S";case 2:return "D";
        case 38:return "J";case 40:return "K";case 49:return "空格";case 11:return "B";
        case 12:return "Q";case 14:return "E";case 3:return "F";case 36:return "回车";
        case 7:return "X";case 8:return "C";case 34:return "I";case 32:return "U";
        case 18:return "1";case 19:return "2";case 20:return "3";case 21:return "4";
        case 22:return "6";case 24:return "+";case 27:return "−";case 39:return "’";
        case 41:return "；";case 42:return "反斜线";case 50:return "～";case 51:return "删除";
        case 82:return "数字 0";case 83:return "数字 1";case 84:return "数字 2";
        case 85:return "数字 3";case 86:return "数字 4";case 87:return "数字 5";
        case 88:return "数字 6";case 89:return "数字 7";case 91:return "数字 8";case 92:return "数字 9";
        default:return nullptr;
    }
}
enum Row {Mouse,Follow,Shake,Snap,Chain,Effects,Bed,Music,Zoom,Rows};
struct Slider {const char *title;int lo,hi,step;};
constexpr Slider options[Rows]={
    {"鼠标灵敏度",30,200,10},{"镜头跟随",55,180,5},{"冲击震动",0,140,10},
    {"目标辅助",0,150,10},{"连咬辅助",0,150,10},{"音效",0,100,5},
    {"环境",0,100,5},{"配乐",0,100,5},{"界面大小",80,120,5}
};
struct Preferences {
    int values[Rows]{};
    int keys[entries]{};
    Preferences(){defaults();}
    void defaults(){
        std::fill_n(values,Rows,100);
        std::copy_n(scan,entries,keys);
    }
    bool valid()const{
        for(int row=0;row<Rows;row++){
            auto& s=options[row];
            if(values[row]<s.lo||values[row]>s.hi||(values[row]-s.lo)%s.step!=0)return false;
        }
        for(int i=0;i<entries;i++){
            if(!label(keys[i]))return false;
            for(int b=0;b<i;b++)if(keys[i]==keys[b])return false;
        }
        return true;
    }
    bool assign(int item,int physical){
        if(!label(physical)||item<0||item>=entries)return false;
        // Rebinding to an occupied key is an atomic swap. No action is lost.
        for(auto& k:keys)if(k==physical){std::swap(k,keys[item]);return true;}
        keys[item]=physical;return true;
    }
    int logical(int physical)const{
        if(!label(physical))return physical;
        for(int i=0;i<entries;i++)if(keys[i]==physical)return scan[i];
        return -1;
    }
    float factor(int row)const{return values[row]*.01f;}
    void change(int row,int direction){
        if(row<0||row>=Rows)return;
        auto& opt=options[row];
        values[row]=std::clamp(values[row]+opt.step*direction,opt.lo,opt.hi);
    }
};
struct Pad {
    enum Button:unsigned {Chomp=1,Clamp=2,Jump=4,Ability=8,Dash=16,Face=32,Reset=64,
        Next=128,Previous=256,Launch=512,Pause=1024,North=2048,South=4096,West=8192,East=16384,Signal=32768};
    V move=O,view=O;
    unsigned down=0,edge=0,ignore=0;
    bool connected=false;
    static V filtered(V xy,float zone){
        float mag=len(xy);
        if(mag<=zone)return O;
        float t=clamp((mag-zone)/(1-zone));
        return xy*(t*(.64f+.36f*t)/mag);
    }
    void poll(V left,V right,unsigned bits,bool present){
        if(!present){*this={};return;}
        if(!connected){connected=true;ignore=bits;}
        ignore&=bits;bits&=~ignore;
        move=filtered(left,.154f);
        view=filtered(right,.162f);
        edge|=bits&~down;down=bits;
    }
    void clear(){ignore|=down;down=edge=0;move=view=O;}
    bool pressed(Button b)const{return ((down|edge)&b)!=0;}
    bool once(Button b)const{return (edge&b)!=0;}
};
}

NSString* binding(HUDView *ui,int id){
    if(id<0||id>=desk::entries)return @"";
    int k=ui.controls?ui.controls->keys[id]:desk::scan[id];
    return str(desk::label(k));
}
void controlPanel(HUDView* ui,const Game& g){
    const auto& settings=*ui.controls;
    panel({34,91,447,427},11,ink(0xf7e7c5),ink(rule));
    text(@"操控与声音",56,122,font(20,NSFontWeightBold),ink(green));
    text(@"上下选择   左右微调",459,122,font(13),ink(mid),1);
    for(int i=0;i<desk::Rows;i++){
        const auto& opt=desk::options[i];
        CGFloat y=167.+i*40;
        bool selected=i==ui.controlRow&&ui.rebinding<0;
        if(selected)panel({45,y-17,425,34},6,ink(0xfdefd2),ink(0xc5ae7a,.56),.8);
        bool muted=(i==desk::Music&&ui.musicOff)||(i>=desk::Effects&&i<=desk::Music&&ui.soundOff)||
                   (i==desk::Shake&&g.relaxed);
        text(str(opt.title),58,y,font(14.4,NSFontWeightSemibold),ink(selected?green:night));
        CGFloat k=CGFloat(settings.values[i]-opt.lo)/(opt.hi-opt.lo);
        bookButton(ui,PanelItem+2*i,@"−",{156,y-14,29,28},0,17);
        panel({197,y-2,146,5},2,ink(0xdcc89f));
        if(k>.001)panel({197,y-2,k*146,5},2,ink(muted?mid:green));
        circle(197+k*146,y+.5,5.67,ink(selected?red:green),ink(sheet),1.07);
        bookButton(ui,PanelItem+2*i+1,@"+",{355,y-14,29,28},0,16);
        text(muted?(i==desk::Shake?@"平稳":@"静音"):fmt(@"%d%%",settings.values[i]),454,y,
             digits(14),ink(muted?mid:selected?red:green),1);
    }
    text(@"自定键位",509,114,font(20,NSFontWeightBold),ink(green));
    text(@"点键帽后按新键，重复时交换",964,115,font(13.1),ink(mid),1);
    for(int i=0;i<desk::entries;i++){
        CGFloat x=506+(i%4)*116,y=151+(i/4)*59;
        bool selected=ui.rebinding==i;
        text(str(desk::action[i]),x+51,y,font(12.7,NSFontWeightSemibold),ink(mid),.5);
        bookButton(ui,Rebind+i,selected?@"按新键":binding(ui,i),{x+10,y+12,82,27},
                   selected?1:settings.keys[i]==desk::scan[i]?0:2,14);
    }
    if(ui.rebinding>=0){
        panel({506,389,457,124},9,ink(0xfff6e1),ink(rule));
        text(ui.controlError?@"这个键有固定用途，请换一个":@"等你按下新键",528,416,font(16,NSFontWeightSemibold),ink(red));
        text(@"可以选上面的操作键、数字 1 到 4、6、小键盘数字、",528,449,font(13.4),ink(mid));
        text(@"删除或标点键。按 Esc 取消这次修改。",528,481,font(13.4),ink(mid));
    }else{
        panel({506,389,457,124},9,ink(green));
        circle(531,414,4,ink(ui.padPresent?0x96e3a9:0xd6b873));
        text(ui.padPresent?@"手柄已接入":@"手柄操作",546,414,font(15,NSFontWeightBold),ink(warm));
        text(@"左摇杆移动，右摇杆转镜头。右扳机咬，左扳机夹。",528,443,font(13.4),ink(warm));
        text(@"A 跳，B 特技，Y 弹珠炮，左肩加速，右肩看正面。",528,469,font(13.4),ink(warm));
        text(@"十字键左右换形，上寻宝，下回头。菜单键暂停。",528,494,font(13.1),ink(gold));
    }
    bookButton(ui,ResetDesk,@"还原本页默认值",{36,551,157,42},0,14.1);
    bookButton(ui,ToggleMouse,ui.dragMouse?@"鼠标环视   关":@"鼠标环视   开",{205,551,156,42},ui.dragMouse?0:2,14);
    text(ui.dragMouse?@"按住右键拖动转向":@"Tab 释放或收回鼠标",376,572,font(13.4),ink(mid));
    bookButton(ui,HomePage,@"旅程   1",{594,551,128,42},2,14.6);
}

void photoFrame(CGFloat w,CGFloat h,HUDView *ui){
    Photo& photo=*ui.photo;
    if(photo.hidden)return;
    if(photo.grid)for(float q:{1.f/3,2.f/3}){
        segment(0,h*q,w,0,ink(warm,.44),.8);
        segment(w*q,0,0,h,ink(warm,.44),.8);
    }
    panel({28,24,234,47},12,ink(night,.89),ink(warm,.48));
    circle(54,47,14,ink(red),ink(gold),1.3);
    circle(54,47,7,nil,ink(warm),1.6);
    text(@"江桥照相馆",81,47,font(18,NSFontWeightBold),ink(warm));
    text([NSString stringWithUTF8String:photo.pose.district()],248,47,font(13.6,NSFontWeightBold),ink(gold),1);
    CGFloat c=w/2;
    auto value=[NSString stringWithFormat:@"%.2f×      EV %+.2f",photo.optic,photo.stops];
    panel({w-202,24,174,46},12,ink(night,.89),ink(warm,.48));
    text(value,w-115,47,digits(15),ink(warm),.5);
    if(ui.photoStatus){
        panel({c-139,25,278,41},10,ink(night,.94));
        text(ui.photoStatus,c,45,font(15.6,NSFontWeightSemibold),ink(gold),.5);
    }
    panel({c-490,h-85,980,61},15,ink(night,.93),ink(warm,.43));
    text(@"拖动环绕   ·   滚轮变焦   ·   [ ] 曝光   ·   G 格线   ·   H 净屏   ·   F 复位",c-465,h-54,font(14.4),ink(warm));
    bookButton(ui,TiltCamera,@"正反面   X",{c+88,h-73,114,38},2,14.2);
    bookButton(ui,SaveShot,@"导出 PNG   ↵",{c+214,h-73,135,38},1,14.2);
    bookButton(ui,EndShot,photo.inTicket?@"成绩单  Esc":@"继续   Esc",{c+361,h-73,116,38},2,14.2);
}

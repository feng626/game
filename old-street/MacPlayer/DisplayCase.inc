void displayCaseHUD(CGFloat w,CGFloat h,HUDView* ui,const Game& g){
    auto b=Body(std::clamp(ui.chosen,0,bodyCount-1));
    const auto& info=power(b);
    const CGFloat x=w*.5,y=h-52;
    panel({31,27,296,108},12,ink(sheet,.94),ink(0x91693c,.81),1);
    panel({38,34,282,94},8,nil,ink(rule,.77),.87);
    NSString* name=[NSString stringWithFormat:@"江桥藏品    Nº %03d",int(b)+1];
    text(name,55,54,digits(13,NSFontWeightSemibold),ink(red));
    bool lion=b==Body::Toy&&g.lionReady()&&!g.movie.all();
    text(lion?@"橘狮号  ·  发条小巴":str(info.name),54,81,font(22.5,NSFontWeightHeavy),ink(green));
    bool movie=b==Body::Workshop&&g.movie.all();
    text(lion?@"B 抛果，按住 J 空接能加快连咬":movie?@"B 放映定格，车后也能看皮影":str(info.ability),55,109,font(13.4,NSFontWeightSemibold),ink(mid));
    if(b==Body::Workshop){
        NSString* keepsakes[4]={g.has(Body::LionTrain)?@"醒狮小火车":g.has(Body::WindMouse)?@"橘子发条鼠":nil,
            g.route07.count()==3?@"07 路小巴":nil,movie?@"车尾电影院":nil,g.inset.departed>=0?@"送货门上的牙印":nil};
        CGFloat y0=144;
        for(NSString *label:keepsakes)if(label){
            CGFloat ww=width(label,font(13,NSFontWeightSemibold))+48;
            panel({32,y0,ww,27},8,ink(night,.86),ink(gold,.63),.86);
            bolt(48,y0+13,6.42,ink(gold));
            text(label,63,y0+13,font(13,NSFontWeightSemibold),ink(warm));y0+=32;
        }
    }
    stampMark(279,76,23,@"入藏");
    bookButton(ui,ReturnAlbum,@"返回图鉴    Esc",{w-209,29,173,43},2,14);
    if(g.formCount()>1){
        for(int d:{-1,1}){
            int action=d<0?PreviousModel:NextModel;
            CGFloat x=d<0?66:w-66;
            circle(x,h*.49,27,ink(ui.hover==action?green:night,.87),ink(gold,.84),1.21);
            path({{x-d*4,h*.49-11},{x+d*7,h*.49},{x-d*4,h*.49+11},{x-d*1,h*.49}},ink(warm));
            [ui hot:action rect:{x-30,h*.49-30,60,60}];
        }
    }
    panel({x-348,y-29,696,58},14,ink(sheet,.944),ink(0xa27d4d),1.13);
    bookButton(ui,SpinModel,ui.spinning?@"停转     空格":@"旋转     空格",{x-338,y-20,148,40},2,14.1);
    bookButton(ui,BiteModel,@"试咬     J",{x-181,y-20,122,40},0,14.1);
    bookButton(ui,FrontModel,@"正面     F",{x-50,y-20,121,40},0,14.1);
    bookButton(ui,Use,b==g.body?@"回到旅程    ↵":@"换成这个形态    ↵",{x+80,y-20,257,40},1,14.4);
    panel({x-215,y-66,430,29},10,ink(night,.84));
    text(@"拖动旋转    ·    滚轮放大    ·    左右键切换藏品",x,y-51,font(13.7,NSFontWeightMedium),ink(warm),.5);
}

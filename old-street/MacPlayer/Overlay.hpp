#pragma once
#import <AppKit/AppKit.h>
#include "../Game/Trials.hpp"
#include "../Game/Photo.hpp"
#include "Preferences.hpp"
#include "Atlas.hpp"
#include "../Game/Passport.hpp"
namespace book {
enum Page { Pause,Map,Album,Records,Challenges,Arrival,Result,Options,Passbook };
enum Act {None=-1,Open=0,Resume,Restart,Sound,Music,Quality,Swap,Forget,Next,Previous,MapIn,MapOut,Center,Use,Confirm,Cancel,HomePage=20,TabMap,TabAlbum,TabRecords,TabTrials,FlipMap,FlipRecords,BeginTrial,EndTrial,Shoot,SaveShot,EndShot,TiltCamera,SwitchNight,PrevRecords,BiteAssist,FindSignal,PaperChase,TrialChoice=40,ViewForm=60,ReturnAlbum,PreviousModel,NextModel,SpinModel,BiteModel,FrontModel,CalmView,VisitIntro,ShopMap,LoftMap,CourtMap,TownMap,AtHome,RoomMark=76,Form=100,OpenDesk=220,ResetDesk,OpenPass,ToggleMouse,PanelItem=230,Rebind=260,Extra=300,Pin=1000};
enum TravelButton {
    LaunchLine=Extra,LeaveLine,RepeatLine,SetKeep,AgainLine,DrawLine,SelectAuto,SwapFirst,SwapLast,
    PageMenu=315,PageIndex,PageRecipes,PageAwards,PageReview,PageShapes,
    StopLine=330,ModeLine=342,IndexGroup=355,IndexFilter=365,OlderItems=372,NewerItems,PinItem,HideReport,
    GroupFirst=381,FoodFirst=400,TryBody=680,RefreshLine=790,ArchiveLine,ReviewLine,PracticeBody,
    FormGroup=810,ReturnStamp,OlderModels=824,NewerModels,JumpShape,WildStart
};
static_assert(FoodFirst+alley::passes::entries<TryBody&&TryBody+alley::bodyCount<RefreshLine);
struct Hit {NSRect rect;int id;};
}
@interface HUDView : NSView {
    std::vector<book::Hit> areas;
}
@property(assign) alley::Game* game;
@property(assign) alley::Trial* trial;
@property(nonatomic) alley::V4 catchMark;
@property(assign) alley::Photo* photo;
@property(nonatomic,copy) NSString* photoStatus;
@property int trialChoice;
@property(assign) alley::desk::Preferences *controls;
@property(assign) alley::passes::Pass *pass;
@property int rebinding;
@property int controlRow;
@property BOOL controlError;
@property BOOL padPresent;
-(CGFloat)interfaceScale;
@property BOOL trialError;
@property BOOL paused;
@property BOOL dragMouse;
@property BOOL cursorReleased;
@property BOOL soundOff;
@property BOOL musicOff;
@property BOOL clean;
@property BOOL scoreOnly;
@property BOOL assisted;
@property BOOL relaxed;
@property int quality;
@property CGFloat restarting;
@property int hover;
@property int page;
@property CGFloat mapLevel;
@property BOOL seaChart;
@property int floorPage;
@property int floorChoice;
@property int stampPage;
@property NSPoint mapShift;
@property int chosen;
@property BOOL displayCase;
@property BOOL spinning;
@property int saveStatus;
@property BOOL confirm;
@property BOOL restored;
@property BOOL visiting;
@property BOOL showStats;
@property(nonatomic,copy) NSString *details;
@property(nonatomic,strong) NSCache<NSNumber*,NSImage*> *specimens;
@property(nonatomic,strong) NSArray<NSImage*> *portraits;
@property(nonatomic,strong) NSArray<NSImage*> *places;
@property(nonatomic,strong) NSImage *moment;
@property int momentTick;
- (int)actionAt:(NSPoint)windowPoint;
- (void)hot:(int)action rect:(NSRect)r;
- (void)loadPortraits:(NSString*)directory;
@end

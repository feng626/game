#include "Play.hpp"
namespace alley {
void Game::discover(){
    for(const auto& pair:recipes){
        if(has(pair.reward)||caught[int(pair.item)]<pair.quantity)continue;
        unlocked.set(int(pair.reward));
        recipe=int(pair.reward);recipeTime=time;charge=1;
        emit(Sound::Metal,.39,1.46);
        spray(p+Z*size*.45,Z,Glint,12,1.39f);
    }
}
int Game::findItem(K k,bool onlyNear)const{
    int target=-1;float distance=1e9f;
    for(int j=0;j<int(town.size());j++){
        if(town[j].gone()||scene->sites[j].kind!=k)continue;
        float d=len2(xy(town[j].pos-p));
        if(onlyNear&&d>size*size*30)continue;
        if(d<distance){target=j;distance=d;}
    }
    return target;
}
int Game::findForm(Body form)const{
    if(has(form))return -1;
    if(form==Body::Toy&&isBus()&&!brokenShop())return scene->shopID;
    if(form==Body::Peafowl&&!has(Body::BucketWheel))form=Body::BucketWheel;
    if(form==Body::BucketWheel&&irrigation()<3)return findItem(K::Pinwheel);
    for(int i=0;i<kindCount;i++)if(goods(K(i)).form==form)return findItem(K(i));
    for(auto& r:recipes)if(r.reward==form)return findItem(r.item);
    return -1;
}
float Game::memory(Body form)const{
    if(has(form))return 1;
    if(form==Body::Telly)return movie.total()/float(cinema::cans);
    if(form==Body::Radio)return ((radioBox.pulled[0]>=0)+(radioBox.pulled[1]>=0))/3.f;
    for(auto& r:recipes)if(r.reward==form)return clamp(float(caught[int(r.item)])/r.quantity);
    return 0;
}
void Game::pin(int i){
    paper={};
    if(i>=int(town.size()))return;
    if(i<0||i==manualGoal||gone(i)){
        manualGoal=-1;vine.follow=false;notify("已恢复主线指引",1.57);return;
    }
    manualGoal=i;vine.follow=false;
    if(i>=seaLayout&&i<clockLayout&&streetTime<0){notify(town[i].pos.y<backWall?"身后柜底有条小路，按住 J 咬开木栅":"玩具已标记，靠近后按住 J",2.45);return;}
    notify(stage()==Stage::Complete?"地图已标记   ·   再次点选可取消":"目标已记下，吃够八个橘子后开始指路",2.52);
}
void Game::pinForm(Body form){
    if(circuit.indoors()){
        if(has(form))selectBody(form);
        else circuit.note("在通票中选择「随心吞」可以试用全部形态",2.31f);
        return;
    }
    if(has(form)){
        if(isBus()||pocketForm(form)||form==Body::Case){selectBody(form);notify(powerTip()?powerTip():power(form).ability,2.46);}
        else notify("先把玩具公交吃掉",1.74);
    }else if(int id=indoorLead(form);id>=0){
        pinRoom(id);
    }else{
        int j=findForm(form);
        if(j>=0)pin(j);else notify(power(form).clue,2.08);
    }
}
bool Game::challenge(int i)const{
    switch(i){
        case 0:return freeExit()&&streetTime>=0;
        case 1:return keys==3;
        case 2:return burstCount()==2;
        case 3:return has(Body::Coach);
        case 4:return brokenShop();
        case 5:return bestChain>=30;
        case 6:return has(Body::Pavilion)&&has(Body::Clock);
        case 7:return has(Body::Dragon)&&has(Body::Liner);
        case 8:return buildingCount>=50;
        case 9:return win>=0;
        case 10:return swallowed>=1000;
        case 11:return formCount()>=24;
        case 12:return passed;
        case 13:return parkOpen();
        case 14:return has(Body::Ferris);
        case 15:return has(Body::Seaplane)&&skyTime>0;
        case 16:return rings==3;
        case 17:return has(Body::Palace);
        case 18:return completed();
        case 19:case 20:case 21:case 22:{
            int start=i==19?24:i==20?36:i==21?60:72;
            for(int j=start;j<start+12;j++)if(!has(Body(j)))return false;
            return true;
        }
        case 23:return formCount()==bodyCount;
        case 24:return miniatures()>=1;
        case 25:return miniatures()>=4;
        case 26:return has(Body::LionTrain);
        case 27:return miniatures()==toyCount;
        case 28:return has(Body::Honeybee)&&has(Body::Mandarin);
        case 29:return caught[int(K::TeaRow)]>=18;
        case 30:return irrigation()==3;
        case 31:return has(Body::Peafowl);
        case 32:{
            for(int k=int(Body::Honeybee);k<=int(Body::Peafowl);k++)if(!has(Body(k)))return false;
            return true;
        }
        case 33:return docks.lanterns>=1;
        case 34:return docks.lanterns>=lightCount;
        case 35:return swallowed>=1500;
        default:return false;
    }
}
int Game::challengeCount()const{int count=0;for(int j=0;j<stampCount;j++)count+=challenge(j);return count;}
}

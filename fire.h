#pragma once
#include "fire_sites.h"
const FirePlan* firePlan=nullptr;
ShuffleBag<std::size(firePlans)> fireBag;
Entity fireTargets[3]{};
int fireStep=0;
V firePoints[3]{},wallNormals[3]{};
const Place* fireSite=nullptr;
bool fixedFire(){
 return firePlan&&fireStep<firePlan->count&&firePlan->steps[fireStep]==FireTask::Hotspot;
}
V firePosition(){return fixedFire()?firePoints[fireStep]:pos(target);}
const char* fireTaskLabel(){
 switch(firePlan->site){
    case FireSite::Forest:return "Contain the forest fire";
    case FireSite::Station:return "Cool the forecourt";
    case FireSite::Brush:return "Put out the brush fire";
    default:return "Extinguish the building exterior";
 }
}
bool buildingFire(){return firePlan&&(firePlan->site==FireSite::Shop||firePlan->site==FireSite::Hotel);}
void clearFireScene(){
 if(!firePlan)return;
 for(int i=0;i<firePlan->count;i++){
    auto& e=fireTargets[i];
    if(exists(e)){
       FIRE::STOP_ENTITY_FIRE(e,0,0);
       if(firePlan->steps[i]==FireTask::Rescue){
          if(!IS_PED_A_PLAYER(e))DELETE_PED(Any(&e));
       }else if(GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(),0)!=e)DELETE_VEHICLE(Any(&e));
       else{
          SET_ENTITY_INVINCIBLE(e,FALSE);
          SET_ENTITY_CAN_BE_DAMAGED(e,TRUE);
          SET_VEHICLE_HANDBRAKE(e,FALSE);
       }
    }
    e={};
 }
 actor=target={};firePlan=nullptr;fireStep=0;
}
bool submergedFirePoint(V point){
 alignas(16) float level[4]{};
 V check=point;check.z+=.7f;
 return nativeExists(0x5D9D3FC0230C96F5ull)&&WATER::GET_WATER_HEIGHT_NO_WAVES(check,Any(level))&&level[0]>=point.z;
}
const Place* nearbyFireSite(FireSite kind,V here,V& approach){
 LocalSite pick;
 if(kind==FireSite::Forest){
    for(auto& place:woodlandSites){
       V node{};
       if(!inCallRange(distanceTo(here,place.at))||!MissionDirections::snap(place.at,node)||indoors(node))continue;
       if(!forestAccess(distanceTo(place.at,node),distanceTo(here,node),submergedFirePoint(node)))continue;
       pick.consider(place,here);
       if(pick.choice==&place)approach=node;
    }
 }else if(kind==FireSite::Hotel){
    for(auto& place:hotelSites)pick.consider(place,here);
 }else{
    for(auto& place:places){
       if(!place.food)continue;
       if(place.fuel==(kind==FireSite::Station))pick.consider(place,here);
    }
 }
 return pick.choice;
}
unsigned buildingRetryAt=0;int buildingPass=0;
bool dispatchFire(){
 buildingRetryAt=0;buildingPass=0;
 V here=pos(service);
 static char description[144];
 for(size_t attempt=0;attempt<=std::size(firePlans);attempt++){
    const auto& plan=firePlans[fireBag.next(pedRandom)];
    V at{};fireSite=nullptr;
    if(plan.site==FireSite::Road||plan.site==FireSite::Brush){
       if(!dispatchRoad(here,at))continue;
    }else{
       fireSite=nearbyFireSite(plan.site,here,at);
       if(!fireSite)continue;
       if(plan.site!=FireSite::Forest){
          at=fireSite->at;
          V node{};
          if(MissionDirections::snap(at,node)&&distanceTo(node,at)<35.f&&inCallRange(distanceTo(here,node)))at=node;
       }
    }
    firePlan=&plan;fireStep=0;phase=EnRoute;
    sprintf_s(description,"%s%s%s",plan.name,fireSite?" - ":"",fireSite?fireSite->name:"");
    mark(at,description);
    started=now();limit=travelTime(distanceTo(here,at))+15000;
    return true;
 }
 return false;
}
bool fireGround(V& point,V road,float spacing=100.f){
 if(nativeExists(0x9CE61954D5D63565ull)){
    alignas(16) float ground[4]{};alignas(16) V normal{};
    V probe=point;probe.z+=3;
    if(!MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(probe,Any(ground),Any(&normal))||
       fabsf(ground[0]-road.z)>5.f||normal.z<.65f)return false;
    point.z=ground[0]+.08f;
 }
 V check=point;check.z+=.7f;
 bool submerged=submergedFirePoint(point);
 return validHotspot(distanceTo(point,road),spacing,indoors(check),submerged);
}
// Cast from the road into the storefront at chest height. Keep both targets
// just outside vertical collision surfaces, away from the road and interior.
bool facadePoints(V road){
 if(!nativeExists(0xC22B06F181160A27ull)||!nativeExists(0xAEF704E212175383ull)){
    logLine("VehicleMissions: wall probe unavailable, checking interior boundary");return false;
 }
 V anchor=fireSite->at;
 float x=anchor.x-road.x,y=anchor.y-road.y,len=std::hypot(x,y);
 if(len<1.f)return false;
 x/=len;y/=len;
 int walls=0,hits=0;
 constexpr float sides[]={0.f,-3.5f,3.5f,-7.f,7.f,-10.f,10.f};
 for(int pass=0;pass<4&&walls<2;pass++){
    if(cancelRequested()||!live(owner))return false;
    int probes[std::size(sides)]{};
    float z=facadeElevation(road.z,anchor.z,pass);
    for(size_t k=0;k<std::size(sides);k++){
       float side=sides[k];
       V from{road.x-y*side,road.y+x*side,z};
       V to{anchor.x+6.f*x-y*side,anchor.y+6.f*y+x*side,z};
       probes[k]=SHAPETEST::START_SHAPE_TEST_LOS_PROBE(from,to,1,service,7);
    }
    for(int f=0;f<6;f++){
       WAIT(0);
       bool pending=false;
       for(auto& probe:probes){
          if(!probe)continue;
          alignas(16) int hit[4]{};
          alignas(16) V point{},normal{};
          alignas(16) Entity entity{};
          Hash state=SHAPETEST::GET_SHAPE_TEST_RESULT(probe,Any(hit),Any(&point),Any(&normal),Any(&entity),FALSE);
          if(state==1){pending=true;continue;}
          probe=0;
          if(walls>=2||state!=2||!hit[0])continue;
          ++hits;
          if(!facadeHit(normal.z,distanceTo(point,anchor),walls?distanceTo(point,firePoints[0]):100.f))continue;
          if(normal.x*x+normal.y*y>0.f){normal.x=-normal.x;normal.y=-normal.y;}
          if(std::hypot(normal.x,normal.y)<.7f)continue;
          for(float offset:{.35f,.65f,.9f}){
             V face{point.x+normal.x*offset,point.y+normal.y*offset,point.z};
             if(indoors(face))continue;
             V base{face.x,face.y,point.z-1.4f};
             V reference=road;
             reference.x=base.x;reference.y=base.y;
             if(!fireGround(base,reference)||!accessibleFireBase(base.z,road.z)||!wallHeight(point.z-base.z)||
                (nativeExists(0x03AC94F6EDA40B54ull)&&PATHFIND::IS_POINT_ON_ROAD(base,{})))continue;
             int slot=walls?firePlan->count-1:0;
             face.z=base.z+1.4f;
             if(indoors(face))continue;
             wallNormals[slot]=normal;firePoints[slot]=face;++walls;break;
          }
       }
       if(!pending)break;
    }
 }
 char msg[180];sprintf_s(msg,"VehicleMissions: facade %s hits=%d usable=%d roadZ=%.1f siteZ=%.1f",fireSite->name,hits,walls,road.z,anchor.z);logLine(msg);
 if(walls==1){
    static FirePlan reduced{};
    reduced=singleFacadePlan(*firePlan);firePlan=&reduced;
 }
 return walls>0;
}
// Find the first transition from exterior to interior on the truck-facing side.
// This path also works when the engine has no road node or shape test at a shop.
bool boundaryFirePoints(V anchor,V here){
 float direction=atan2f(here.y-anchor.y,here.x-anchor.x);
 int found=0;
 for(float offset:{0.f,.55f,-.55f,1.f,-1.f,1.45f,-1.45f}){
    float dx=cosf(direction+offset),dy=sinf(direction+offset);
    for(float z:{anchor.z+1.f,anchor.z,here.z+1.5f}){
       bool outside=false;
       for(int i=18;i>=-4;i--){
          V q{anchor.x+i*dx,anchor.y+i*dy,z};
          if(!indoors(q)){outside=true;continue;}
          if(!outside)break;
          for(float extra:{1.1f,1.7f,2.3f}){
             V ground{q.x+extra*dx,q.y+extra*dy,z-1.f};
             V ref=ground;
             if(!fireGround(ground,ref)||!accessibleFireBase(ground.z,here.z-.5f)||submergedFirePoint(ground)||
                (nativeExists(0x03AC94F6EDA40B54ull)&&PATHFIND::IS_POINT_ON_ROAD(ground,{})))continue;
             V face=ground;face.z+=1.4f;
             if(indoors(face)||!indoors(V{q.x,q.y,face.z})||
                !facadeHit(0,distanceTo(face,anchor),found?distanceTo(face,firePoints[0]):100.f))continue;
             int slot=found?firePlan->count-1:0;
             wallNormals[slot]={dx,dy,0.f};firePoints[slot]=face;
             if(++found==2)return true;
             break;
          }
          break;
       }
    }
 }
 if(!found)return false;
 static FirePlan reduced{};
 reduced=singleFacadePlan(*firePlan);firePlan=&reduced;
 return true;
}
bool planBuilding(V& origin,V anchor){
 V here=pos(service);
 if(nativeExists(0x9D5FCC36F5C8DF0Eull))STREAMING::REQUEST_COLLISION_AT_COORD(anchor);
 if(nativeExists(0xAF2E76B07C5728E9ull))STREAMING::REQUEST_ADDITIONAL_COLLISION_AT_COORD(anchor);
 V road{};float facing=heading;
 bool roadOK=streetNode(anchor,road,facing,false)&&distanceTo(road,anchor)<=35.f&&!submergedFirePoint(road);
 if(roadOK){origin=road;heading=facing;}
 else{
    float a=atan2f(here.y-anchor.y,here.x-anchor.x);
    origin={anchor.x+12.f*cosf(a),anchor.y+12.f*sinf(a),here.z};
    heading=GET_ENTITY_HEADING(service);
 }
 if(roadOK&&facadePoints(road))return true;
 if(cancelRequested()||!live(owner))return false;
 float dir=atan2f(here.y-anchor.y,here.x-anchor.x);
 float angle=dir+(buildingPass==0?0.f:buildingPass==1?.65f:-.65f);
 V approach{anchor.x+20.f*cosf(angle),anchor.y+20.f*sinf(angle),here.z-.5f};
 if(facadePoints(approach))return true;
 if(cancelRequested()||!live(owner))return false;
 bool ok=boundaryFirePoints(anchor,here);
 char msg[180];sprintf_s(msg,"VehicleMissions: %s exterior pass=%d road=%d boundary=%d distance=%.1f",fireSite->name,buildingPass+1,roadOK,ok,distanceTo(here,anchor));logLine(msg);
 return ok;
}
bool planFirePoints(V& origin){
 V anchor=fireSite&&firePlan->site!=FireSite::Forest?fireSite->at:origin;
 if(buildingFire())return planBuilding(origin,anchor);
 if(fireSite){
    alignas(16) V node{};alignas(16) float angles[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(anchor,Any(&node),Any(angles),1,3.f,0)||
       distanceTo(node,anchor)>75.f||indoors(node))return false;
    heading=angles[0];origin=node;

 }
 bool wild=firePlan->site==FireSite::Forest||firePlan->site==FireSite::Brush;
 bool station=firePlan->site==FireSite::Station;
 float dx=anchor.x-origin.x,dy=anchor.y-origin.y,len=std::hypot(dx,dy);
 if(len<1.f){dx=cosf(heading*.017453293f);dy=sinf(heading*.017453293f);}
 else{dx/=len;dy/=len;}
 int placed=0;
 for(int i=0;i<firePlan->count;i++){
    if(firePlan->steps[i]!=FireTask::Hotspot)continue;
    bool found=false;
    for(int attempt=0;attempt<54&&!found;attempt++){
       float along=placed==0?0.f:placed==1?7.f:-7.f;
       along+=(attempt%3-1)*2.f;
       float depth=wild?8.f+(attempt/3)%5*2.f:std::min(22.f,len)-(attempt/3)*1.25f;
       if(wild&&attempt>=27)depth=-depth;
       if(!wild&&depth<3.f)continue;
       V point{origin.x+dx*depth-dy*along,origin.y+dy*depth+dx*along,origin.z};
       float spacing=100.f;
       for(int j=0;j<i;j++)if(firePlan->steps[j]==FireTask::Hotspot){
          V prior=firePoints[j];prior.z=point.z;
          spacing=std::min(spacing,distanceTo(point,prior));
       }
       if(!fireGround(point,origin,spacing))continue;
       if(wild&&nativeExists(0x03AC94F6EDA40B54ull)&&PATHFIND::IS_POINT_ON_ROAD(point,{}))continue;
       if(!wild&&!station&&distanceTo(point,anchor)>17.f)continue;
       if(station&&distanceTo(point,origin)<6.f)continue;
       firePoints[i]=point;found=true;++placed;
    }
    if(!found)return false;
 }
 return true;
}
bool exteriorFireFallback(V& origin){
 // Stay at the dispatched address and search outward around the closest road.
 V node{};float h=heading;
 if(streetNode(goal,node,h,false)){origin=node;heading=h;}
 else origin=goal;
 bool wild=firePlan->site==FireSite::Brush||firePlan->site==FireSite::Forest;
 V chosen[3]{};int count=0;
 for(int i=0;i<firePlan->count;i++){
    if(firePlan->steps[i]!=FireTask::Hotspot)continue;
    bool found=false;
    for(int k=0;k<80;k++){
       float a=h*.017453293f+k*2.39996f,r=7.f+float(k/16)*3.f;
       V q{origin.x+r*cosf(a),origin.y+r*sinf(a),origin.z};
       float spacing=100.f;
       for(int j=0;j<count;j++)spacing=std::min(spacing,distanceTo(q,chosen[j]));
       if(!fireGround(q,origin,spacing))continue;
       if(wild&&nativeExists(0x03AC94F6EDA40B54ull)&&PATHFIND::IS_POINT_ON_ROAD(q,{}))continue;
       chosen[count++]=firePoints[i]=q;found=true;break;
    }
    if(!found)return false;
 }
 return true;
}
bool fireSceneReady(){
 if(!firePlan)return false;
 for(int i=fireStep;i<firePlan->count;i++)if(firePlan->steps[i]!=FireTask::Hotspot&&!live(fireTargets[i]))return false;
 return true;
}
void selectFireTarget(){
 target=fireTargets[fireStep];
 bool rescue=firePlan->steps[fireStep]==FireTask::Rescue;
 actor=rescue?target:Ped{};
 phase=Approach;fireCheck={};nextNotice=0;
 mark(firePosition(),fixedFire()?fireTaskLabel():rescue?"Approach the civilian":"Approach the burning vehicle");
}
bool spawnFireTaxi(V at,float facing,Vehicle& taxi){
 const uint64_t models[]={registeredTaxi,modelKey("allander")};
 for(auto taxiModel:models){
    if(cancelRequested()||!live(owner))return false;

    taxi={};
    bool ok=spawnVehicle(taxiModel,at,facing,&taxi)&&live(taxi);
    char msg[128];sprintf_s(msg,"VehicleMissions: fire taxi %016llX %s",taxiModel,ok?"ready":"unavailable");
    logLine(msg);
    if(ok)return true;
    if(exists(taxi))DELETE_VEHICLE(Any(&taxi));
 }
 return false;
}
bool placeRescuePed(V origin,Vehicle avoid,int index,Ped& e){
 V tried[4]{};int attempts=0;
 float angle=heading*.017453293f;
 for(int i=0;i<64&&attempts<4;i++){
    if(cancelRequested()||!live(owner)||driverCar(owner)!=service)return false;
    float a=angle+i*2.39996f,r=7.f+float(i%6)*2.f;
    V q{origin.x+r*cosf(a),origin.y+r*sinf(a),origin.z};
    alignas(16) V safe{};
    if(PATHFIND::GET_SAFE_COORD_FOR_PED(q,1,Any(&safe),0)&&distanceTo(q,safe)<7.f)q=safe;
    else if(i<32)continue;
    if(!streetSpawnFloor(q,avoid,true)||indoors(q))continue;
    float nearest=100.f;
    for(int j=0;j<firePlan->count;j++){
       if(firePlan->steps[j]==FireTask::Hotspot)nearest=std::min(nearest,distanceTo(q,firePoints[j]));
       else if(j!=index&&exists(fireTargets[j]))nearest=std::min(nearest,distanceTo(q,pos(fireTargets[j])));
    }
    if(!rescueSiteClear(distanceTo(q,origin),distanceTo(q,pos(service)),nearest,q.z-origin.z))continue;
    if(nativeExists(0x03AC94F6EDA40B54ull)&&PATHFIND::IS_POINT_ON_ROAD(q,{}))continue;
    bool repeat=false;
    for(int j=0;j<attempts;j++)if(distanceTo(q,tried[j])<3.f)repeat=true;
    if(repeat)continue;
    tried[attempts++]=q;
    if(spawnPerson(q,heading,e,avoid,false,0,true))return true;
    if(exists(e)&&!IS_PED_A_PLAYER(e))DELETE_PED(Any(&e));
    e={};
 }
 char line[144];sprintf_s(line,"VehicleMissions: rescue placement exhausted at %.1f %.1f, attempted %d distinct sites",origin.x,origin.y,attempts);logLine(line);
 return false;
}
bool redirectFireScene(){
 if(cancelRequested()||!live(owner)||driverCar(owner)!=service)return false;
 stopRescueFire();clearFireScene();directions.reset();removeMapIcon(marker);
 fireCheck={};phase=Dispatch;
 logLine("VehicleMissions: fire location unavailable, retaining service");
 return true;
}
V fireOrigin{};
bool placeFireVehicle(V origin,Vehicle& vehicle){
 V tried[3]{};int attempts=0;
 for(int i=0;i<25&&attempts<3;i++){
    if(cancelRequested()||!live(owner)||driverCar(owner)!=service)return false;
    float a=i*2.39996f,r=i?9.f+7.f*((i-1)/8):0.f;
    V q{origin.x+r*cosf(a),origin.y+r*sinf(a),origin.z};
    alignas(16) V at{};alignas(16) float facing[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(q,Any(&at),Any(facing),1,3.f,0)||indoors(at))continue;
    float nearest=100.f;
    for(int j=0;j<firePlan->count;j++){
       if(exists(fireTargets[j]))nearest=std::min(nearest,distanceTo(at,pos(fireTargets[j])));
       if(firePlan->steps[j]==FireTask::Hotspot)nearest=std::min(nearest,distanceTo(at,firePoints[j])+4.f);
    }
    if(!fireVehicleSite(distanceTo(at,pos(service)),nearest,distanceTo(at,origin),at.z-origin.z))continue;
    if(nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(at,5.f,0,70)))continue;
    bool repeat=false;
    for(int j=0;j<attempts;j++)if(distanceTo(tried[j],at)<5.f)repeat=true;
    if(repeat)continue;
    tried[attempts++]=at;
    vehicle={};
    bool ok=false;
    if(!firePlan->model)ok=spawnGetaway(at,facing[0],vehicle);
    else if(std::string(firePlan->model)=="taxi")ok=spawnFireTaxi(at,facing[0],vehicle);
    else{
       const char* name=attempts>1&&std::string(firePlan->model)=="bus2"?"coach":firePlan->model;
       ok=spawnVehicle(modelKey(name),at,facing[0],&vehicle);
    }
    if(ok&&live(vehicle)&&distanceTo(at,pos(vehicle))<6.f){
       SET_ENTITY_AS_MISSION_ENTITY(vehicle,TRUE,TRUE);
       SET_ENTITY_VISIBLE(vehicle,TRUE);
       SET_VEHICLE_HANDBRAKE(vehicle,TRUE);
       SET_ENTITY_INVINCIBLE(vehicle,TRUE);
       SET_ENTITY_CAN_BE_DAMAGED(vehicle,FALSE);
       return true;
    }
    if(exists(vehicle))DELETE_VEHICLE(Any(&vehicle));
    vehicle={};
 }
 logLine("VehicleMissions: exhausted fire vehicle sites");
 return false;
}
// Snapshot before scene cleanup invalidates the victim and damage records.
struct RescueTrace {
 int hp=0;
 unsigned last=0;
 void sample(Ped e,unsigned t){
    if(!exists(e))return;
    bool dead=IS_ENTITY_DEAD(e);
    if(!dead&&t-last<250u)return;
    last=t;
    int current=GET_ENTITY_HEALTH(e);
    bool truck=exists(service);
    bool contact=truck&&nativeExists(0xB3C37BDC65DCFB59ull)&&IS_ENTITY_TOUCHING_ENTITY(service,e);
    bool fromDriver=HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,owner,TRUE,FALSE);
    bool fromTruck=truck&&HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,service,TRUE,FALSE);
    bool ragdoll=nativeExists(0xA7E3A4AAB81B1688ull)&&PED::IS_PED_RAGDOLL(e);
    bool heat=nativeExists(0x2308366D5BBABA6Dull)&&FIRE::_IS_ENTITY_BEING_DAMAGED_BY_FIRE(e);
    Entity source=dead&&nativeExists(0x147B8D736C3749B2ull)?PED::GET_PED_SOURCE_OF_DEATH(e):Entity{};
    unsigned cause=dead&&nativeExists(0x4D2D23A6E9001BD5ull)?PED::GET_PED_CAUSE_OF_DEATH(e):0;
    char line[300];
    sprintf_s(line,"VehicleMissions: rescue hp=%d->%d fire=%d heat=%d ragdoll=%d driverDamage=%d truckDamage=%d contact=%d firingSeen=%d dead=%d source=%s cause=%08X",
       hp,current,int(FIRE::IS_ENTITY_ON_FIRE(e)),heat,ragdoll,fromDriver,fromTruck,contact,fireCheck.firing,dead,
       !source.valid()?"unknown":source==owner?"driver":source==service?"truck":source==e?"self":"other",cause);
    logLine(line);hp=current;
 }
} rescueTrace;
bool prepareRescue(int index){
 auto& e=fireTargets[index];
 if(!placeRescuePed(fireOrigin,{},index,e))return false;
 TASK::TASK_STAND_STILL(e,-1);
 SET_ENTITY_INVINCIBLE(e,FALSE);
 SET_ENTITY_CAN_BE_DAMAGED(e,TRUE);
 // Keep fire damage and the real extinguishment check intact.
 if(nativeExists(0x16F545DA2066C11Aull))PED::SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT(e,FALSE);
 SET_PED_MAX_HEALTH(e,rescueHealth);
 if(nativeExists(0x7A68274AE9918309ull))SET_ENTITY_MAX_HEALTH(e,rescueHealth);
 SET_ENTITY_HEALTH(e,rescueHealth,{},FALSE,FALSE);
 return live(e);
}
bool startFireScene(){
 if(!firePlan)return false;
 if(buildingFire()&&buildingPass&&int(now()-buildingRetryAt)<0)return true;
 V origin=goal;
 if(firePlan->site!=FireSite::Road&&!planFirePoints(origin)&&(buildingFire()||!exteriorFireFallback(origin))){
    if(cancelRequested()||!live(owner))return false;
    if(buildingFire()&&buildingPass<2){
       ++buildingPass;buildingRetryAt=now()+1200u;
       return true;
    }
    logLine("VehicleMissions: no verified exterior after search, redirecting");
    return redirectFireScene();
 }
 fireOrigin=origin;
 for(int pass=0;pass<2;pass++)for(int i=0;i<firePlan->count;i++){
    if(fireSpawnPass(firePlan->steps[i])!=pass)continue;
    if(cancelRequested()||!live(owner)||driverCar(owner)!=service)return false;
    bool placed=pass==0?placeFireVehicle(origin,fireTargets[i]):prepareRescue(i);
    if(!placed)return redirectFireScene();
 }
 if(!fireSceneReady())return redirectFireScene();
 started=now();limit=fireResponseTime(firePlan->count,run.difficulty());
 selectFireTarget();
 return true;
}
unsigned ignitionAttempts=0,lastIgnition=0;
void lightFire(unsigned t){
 ++ignitionAttempts;lastIgnition=t;fireCheck={};
 rescuePoint=firePosition();
 if(actor.valid()){
    // Ignite the civilian once. Health is set at spawn and never replenished.
    rescueFlames=false;
    if(nativeExists(0x9D8C4DD8A91F8CA2ull))ENTITY::_SET_ENTITY_DISABLE_FIRE(actor,FALSE);
    rescueTrace={GET_ENTITY_HEALTH(actor),t};
    FIRE::START_ENTITY_FIRE(actor,.35f,0,0);
    char info[96];sprintf_s(info,"VehicleMissions: civilian ignition health=%d",GET_ENTITY_HEALTH(actor));logLine(info);
 }else{
    if(!fixedFire()){
       if(nativeExists(0x9D8C4DD8A91F8CA2ull))ENTITY::_SET_ENTITY_DISABLE_FIRE(target,FALSE);
       SET_ENTITY_INVINCIBLE(target,FALSE);
       SET_ENTITY_CAN_BE_DAMAGED(target,TRUE);
       if(nativeExists(0x5BB297DD3B238BE7ull))FIRE::START_ENTITY_FIRE(target,1.f,0,0);
       float angle=GET_ENTITY_HEADING(target)*.017453293f;
       rescuePoint.x-=1.5f*sinf(angle);rescuePoint.y+=1.5f*cosf(angle);
       rescuePoint.z+=.35f;
    }
    rescueFlames=nativeExists(0xFBAFC777947C9E81ull)&&nativeExists(0x0519E1F7069E8439ull)&&nativeExists(0x42BDE8F724C70DB8ull);
    if(rescueFlames){
       // Retry against the same surface, without spawning scenery.
       V source=rescuePoint;
       if(fixedFire()&&buildingFire()){
          auto normal=wallNormals[fireStep];
          float offset=wallRetryOffset(ignitionAttempts);
          source.x+=offset*normal.x;source.y+=offset*normal.y;
          if(indoors(source))source=rescuePoint;
       }else if(fixedFire()&&ignitionAttempts>1){
          source.z+=ignitionAttempts==2?.12f:-.05f;
       }
       int id=FIRE::START_SCRIPT_FIRE(source,1.f,0,1.f,0);
       char line[160];sprintf_s(line,"VehicleMissions: ignition %u id=%d at %.1f %.1f %.1f",ignitionAttempts,id,source.x,source.y,source.z);logLine(line);
       if(buildingFire()&&fixedFire()){
          auto normal=wallNormals[fireStep];
          // Start on the ground at the foot of the wall too. Floating fires
          // can return a handle without ever producing persistent flames.
          V foot=source;foot.z-=1.4f;
          if(!indoors(foot)&&!submergedFirePoint(foot))
             FIRE::START_SCRIPT_FIRE(foot,1.f,0,1.f,0);
          for(float side:{-.75f,.75f}){
             V wall=source;
             wall.x-=normal.y*side;wall.y+=normal.x*side;
             wall.z+=.32f;
             if(!indoors(wall))FIRE::START_SCRIPT_FIRE(wall,1.f,0,1.f,0);
          }
       }else if(fixedFire()){
          float a=heading*.017453293f;
          for(float offset:{-1.f,1.f}){
             V point=rescuePoint;
             point.x-=sinf(a)*offset;point.y+=cosf(a)*offset;
             if(fireGround(point,rescuePoint))FIRE::START_SCRIPT_FIRE(point,1.f,0,1.f,0);
          }
       }
    }
    else logLine("VehicleMissions: native ground fire unavailable");

 }
 phase=Burning;nextNotice=0;
}
bool fightFire(unsigned t,float gap){
 if(phase==Approach&&actor.valid()&&gap>17.f)instruction="Move within 17 m of the civilian";
 if(phase==Approach&&gap<=(actor.valid()?17.f:fixedFire()?32.f:26.f)){
    ignitionAttempts=0;lightFire(t);
 }
 if(phase!=Burning)return false;
 if(actor.valid())rescuePoint=pos(actor);
 bool burning=!fixedFire()&&FIRE::IS_ENTITY_ON_FIRE(target);
 if(rescueFlames)burning=burning||FIRE::GET_NUMBER_OF_FIRES_IN_RANGE(rescuePoint,2.5f)>0;
 bool shot=distanceTo(pos(service),rescuePoint)<=40.f&&nativeExists(0x32F80E5ECB9E97D7ull)&&IS_PED_SHOOTING(owner);
 bool hadFire=fireCheck.seen,hadShot=fireCheck.firing,wasCooling=fireCheck.cooling;
 auto state=fireCheck.update(burning,shot,t,t-lastIgnition,actor.valid());
 if(!hadFire&&fireCheck.seen){
    char msg[192];
    sprintf_s(msg,"VehicleMissions: %s task=%d native fire confirmed after %u ms, truck distance=%.1f m",
       firePlan->name,fireStep+1,t-lastIgnition,distanceTo(pos(service),rescuePoint));
    logLine(msg);
 }
 if(!hadShot&&fireCheck.firing)logLine("VehicleMissions: truck driver firing observed");
 if(!wasCooling&&fireCheck.cooling)logLine(fireCheck.qualified?
    "VehicleMissions: fire out after truck firing":"VehicleMissions: fire out without firing signal");
 switch(state){
 case FireState::Lighting:instruction="Checking ignition";break;
 case FireState::Active:
    instruction=actor.valid()?"Spray the burning civilian":fixedFire()?fireTaskLabel():"Spray the burning vehicle";
    break;
 case FireState::Cooling:instruction="Checking for remaining flames";break;
 case FireState::Retry:
    if(!actor.valid()&&ignitionAttempts<3){
       lightFire(t);return false;
    }
    logLine("VehicleMissions: ignition did not persist, redirecting without credit");
    redirectFireScene();return false;
 case FireState::Uncredited:
    logLine("VehicleMissions: flame disappeared without confirmed suppression, no reignition");
    notifyPlayer("Fire out - hose contact unconfirmed. Rerouting");
    redirectFireScene();return false;
 case FireState::Out:
    // The engine has already put out the fire. Never stop a fire to grant progress.
    rescueFlames=false;
    if(!fixedFire()&&!actor.valid()){
       SET_ENTITY_INVINCIBLE(target,TRUE);
       SET_ENTITY_CAN_BE_DAMAGED(target,FALSE);
    }
    logLine("VehicleMissions: target extinguished in game");
    if(++fireStep>=firePlan->count)return true;
    selectFireTarget();return false;
 }
 return false;
}

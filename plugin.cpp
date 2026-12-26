#include <sstream>
#include <windows.h>
#include <fstream>
#include <cstdio>
#include <random>
#include "core.h"
#include "main.h"
#include "natives.h"
#include "RunnerApi.h"
#include "model.h"
#include "hud.h"
using namespace ENTITY;
using namespace VEHICLE;
using namespace PED;
using V=Vector3;
HMODULE module;
volatile LONG key;
// 0 disabled, 1 armed for current driver, 2 requested. Independent of M.
volatile LONG fuelKey;
std::string file,ini;
Progress progress;
Run run;
PaySettings paySettings;
std::string payoutFile;
void loadPay(Job job){
 static const char* sections[]={"","Vigilante","Paramedic","","Taxi","FoodDelivery","Bus"};
 auto read=[&](const char* key,int fallback,int maximum=1000000){
    char value[64]{};
    auto n=GetPrivateProfileStringA(sections[job],key,"",value,sizeof value,payoutFile.c_str());
    return n>=sizeof(value)-1?fallback:payValue(value,fallback,maximum);
 };
 paySettings=PaySettings{};
 auto& rate=paySettings.rates[job];
 rate.base=read("BasePay",rate.base);
 rate.multiplier=read("LevelMultiplier",rate.multiplier);
 rate.levelBonus=read("LevelCompletionBonus",0);
 if(job==Police)paySettings.nonlethal=read("NonlethalBonus",paySettings.nonlethal);
 if(job==Courier){
    paySettings.early=read("EarlyDeliveryBonus",paySettings.early);
    paySettings.earlySeconds=read("EarlyDeliverySeconds",paySettings.earlySeconds,3600);
 }
}
const char* names[]={"Off","Vigilante","Paramedic","Firefighter","Taxi Driver","Food Delivery","Bus Driver"};
bool saveOK=true;
unsigned now(){return MISC::GET_GAME_TIMER();}
bool exists(Entity e){return e.valid()&&DOES_ENTITY_EXIST(e);}
bool live(Entity e){return exists(e)&&!IS_ENTITY_DEAD(e);}
V pos(Entity e){return GET_ENTITY_COORDS(e,FALSE);}
float distanceTo(V a,V b){return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);}
Vehicle driverCar(Ped p){
 if(!live(p)||!IS_PED_IN_ANY_VEHICLE(p,0,0,0))return {};
 auto v=GET_VEHICLE_PED_IS_USING(p,0);
 return live(v)&&GET_PED_IN_VEHICLE_SEAT(v,-1)==p?v:Vehicle{};
}
uint64_t model(Entity e){return vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,e);}
constexpr uint64_t registeredTaxi=0xAFB9906D03F76A66ull;
bool patrolVariant(uint64_t id){
 // Stanier G2, Buffalo, Montagne and Gauntlet variants share civilian model keys.
 for(uint64_t key:{0xBF0A70C52349C98Full,0x006FB8715D528CAEull,0x4A107770FE63D53Aull,
                   0x1E4C5B339626C217ull,0x89A0FB6C8537830Eull,0xAB8A9425D879B1C4ull})
    if(id==key||id==uint32_t(key))return true;
 return false;
}
Vehicle confirmedPatrol{};
bool enabledJobs[Bus+1]{};
int patientRetries=4;
Job assignedJob(Vehicle v){
 auto id=model(v);
 if(!id||id==0x7F6580222551992Eull)return Off; // Wheelchair, including legacy Models entries
 // Check the individual patrol vehicle. Ignore legacy model assignments.
 if(patrolVariant(id)){
    if(v==confirmedPatrol)return Police;
    if((nativeExists(0x2BD8340A7E0612F6ull)&&IS_VEHICLE_SIREN_ON(v))||
       (nativeExists(0xC32047AEEAF9E21Bull)&&IS_VEHICLE_SIREN_AUDIO_ON(v))){
       confirmedPatrol=v;
       return Police;
    }
    return Off;
 }
 char k[32];sprintf_s(k,"%016llX",id);
 int j=GetPrivateProfileIntA("Models",k,0,ini.c_str());
 if(j>=1&&j<=6)return Job(j);
 switch(id){
 case registeredTaxi:return Taxi;
 case 0x81C17FD1616D25F4ull:case 0xA4E829B7E368EF47ull:case 0x8EA8FC103C513F9Aull:return Courier;
 case 0xE72C86983FEF4C16ull:case 0x813B4B530E463889ull:return Police;
 }
 auto match=[&](std::initializer_list<const char*> list){
    for(auto s:list){auto h=modelKey(s);if(id==h||id==uint32_t(h))return true;}
    return false;
 };
 if(match({"zoot","fane","fan_e","zooter","zooter2","zoomer","faggio","faggio2"}))return Courier;
 if(match({"bus","bus2","coach","rentalbus","airbus"}))return Bus;
 if(match({"ambulance","ambulance2"}))return Medic;

 if(match({"taxi","allander","chavosxs","granger"}))return Taxi;
 if(match({"police","riot","bison900","bison1800","landstalker2","patriot3"}))return Police;
 return Off;
}
Job detect(Vehicle v){
 auto job=assignedJob(v);
 return releasedJob(job)&&enabledJobs[job]?job:Off;
}
#include "law.h"
bool cancelRequested(){
 if(key!=9)return false;
 auto ride=driverCar(owner);
 if(ride.valid()&&detect(ride)!=Off)return true;
 InterlockedCompareExchange(&key,0,9);
 return false;
}
enum Phase{Dispatch,Restaurant,WalkIn,ReturnBike,Handoff,EnRoute,Pickup,Boarding,Delivery,Exiting,Chase,Approach,Burning};
Phase phase;
Vehicle service;
Ped actor;
Entity target;
V goal;
int marker,seat;
unsigned nextNotice,started,limit,lastMap;

FireCheck fireCheck;
V rescuePoint;
bool rescueFlames=false;
void stopRescueFire(){
 if(rescueFlames)FIRE::STOP_FIRE_IN_RANGE(rescuePoint,2.5f);
 rescueFlames=false;
}
const char* instruction;
#include "places.h"
#include "pursuit.h"
bool prisonRiotActive(){
 return untimedRiot(run.job,incident,manhunt,phase!=Dispatch);
}
#include "suspect_tags.h"
#include "directions.h"
Driving driving;
// Only stop a preload that this service successfully started.
struct FootPreload {
 bool active=false;
 int attempted=0;
 unsigned began=0;
 void stop(){
    if(active&&STREAMING::IS_LOAD_SCENE_ACTIVE())STREAMING::NEW_LOAD_SCENE_STOP();
    active=false;
 }
 void update(V point,float gap){
    if(active){
       if(gap>policePreloadRange||now()-began>=1500u||!STREAMING::IS_LOAD_SCENE_ACTIVE()||
          STREAMING::IS_LOAD_SCENE_LOADED())stop();
       return;
    }
    int pass=footLoadPass(gap);
    if(pass<=attempted||!nativeExists(0x40D0E830AEC0755Aull)||
       !nativeExists(0x3888A0D530BA20AFull)||!nativeExists(0xA3F8F868F6F608E4ull)||
       !nativeExists(0x63C1863CA574FEE6ull)||STREAMING::IS_LOAD_SCENE_ACTIVE())return;
    attempted=pass;
    active=STREAMING::NEW_LOAD_SCENE_START_SPHERE(point,65.f,0)!=FALSE;
    began=now();
    char msg[128];sprintf_s(msg,"VehicleMissions: foot geometry pass=%d distance=%.0f m started=%d",pass,gap,int(active));logLine(msg);
 }
} footPreload;
int pinnedBank=0;
void releaseBank(){
 if(pinnedBank)INTERIOR::UNPIN_INTERIOR(pinnedBank);
 pinnedBank=0;
}
RescueClock rescueClock;
void clearFireScene();
Ped medicWitness{};
Vehicle wreck{};
void releaseMedicalScene(){
 if(exists(medicWitness))retainSceneEntity(medicWitness);
 if(exists(wreck)){
    SET_VEHICLE_HANDBRAKE(wreck,FALSE);
    retainSceneEntity(wreck,true);
 }
 wreck={};medicWitness={};
}
void restoreGuards();
void clear(){
 footPreload.stop();footPreload={};
 if(prisonRiotActive())outSince=0;
 if(run.job==Police)restoreGuards();
 releaseMedicalScene();
 rescueClock={};

 stopRescueFire();
 directions.reset();
 removeExtras();
 releaseBank();
 removeMapIcon(marker);
 if(run.job==Fire)clearFireScene();
 if(exists(actor)&&!IS_PED_A_PLAYER(actor))DELETE_PED(Any(&actor));
 actor=target={};phase=Dispatch;fireCheck={};
}
void endRun(const char* msg){
 InterlockedExchange(&fuelKey,0);
 const char* title=names[run.job];
 restoreLaw(owner);clear();run={};owner={};serviceMessages={};
 serviceEndScene.show(msg,title,now());
}
bool road(V from,float radius,V& result,float& angle,bool sidewalk){
 static std::mt19937 rng(GetTickCount());
 float offset=std::uniform_real_distribution<float>(0,6.28f)(rng);
 for(int i=0;i<16;i++){
    float a=offset+i*2.4f,r=radius*(1-i%4*.12f);
    V q{from.x+r*cosf(a),from.y+r*sinf(a),from.z};
    alignas(16) V node{},safe{};alignas(16) float h[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(q,Any(&node),Any(h),1,3.f,0))continue;
    if(!(distanceTo(node,q)<80&&distanceTo(node,from)>radius*.5f))continue;
    if(sidewalk){
       if(!PATHFIND::GET_SAFE_COORD_FOR_PED(node,1,Any(&safe),0)||!(distanceTo(safe,node)<15))continue;
       node=safe;
    }
    result=node;angle=h[0];return true;
 }
 return false;
}
void mark(V point,const char* text){
 if(marker&&phase!=Chase&&distanceTo(point,goal)>65)directions.reset();
 goal=point;instruction=text;
 moveMapIcon(marker,goal);
}
const Place* restaurant=nullptr;
#include "bus.h"
#include "spawn.h"
void courierStop(Ped p,bool riding){
 unsigned t=now();
 if(riding){
    if(phase==WalkIn){missingShopSince=0;phase=Restaurant;mark(restaurant->at,restaurant->name);}
    if(phase==ReturnBike){
       V dest{};const char* label=nullptr;
       if(!routeStop(pos(service),false,dest,label))return endRun("Customer unavailable");
       stops[stopCount++]=dest;
       phase=EnRoute;started=t;limit=travelTime(distanceTo(pos(service),dest))+25000u;
       mark(dest,label);
    }
    return;
 }
 if(!outSince&&phase!=WalkIn){outSince=t;nextNotice=0;directions.reset();}
 if(phase==Restaurant&&distanceTo(pos(service),goal)<50&&distanceTo(pos(p),goal)<55){
    phase=WalkIn;mark(restaurant->at,"Enter the business");
    outSince=0;
 }
 if(phase==WalkIn){
    if(t-started>=limit)return endRun("Pickup timed out");
    float d=distanceTo(pos(p),goal);
    if(!nativeExists(0xA3B96F8F322C9361ull)||!nativeExists(0xA89B909E4BE89767ull))
       return endRun("Pickup unavailable - interior checks unsupported");
    int room=INTERIOR::GET_INTERIOR_AT_COORDS(restaurant->at);
    // Some catalog points are at floor height. Probe directly above, never a neighboring shop.
    if(room<=0){
       V probe=restaurant->at;probe.z+=1.f;
       room=INTERIOR::GET_INTERIOR_AT_COORDS(probe);
    }
    if(room>0||d>12.f)missingShopSince=0;
    else if(!missingShopSince)missingShopSince=t;
    if(missingInterior(missingShopSince,t)){
       skippedShops.push_back(restaurant);
       V dest{};const char* label=nullptr;
       if(!routeStop(pos(service),true,dest,label))return endRun("No other nearby shop with a pickup available");
       phase=Restaurant;outSince=t;started=t;limit=travelTime(distanceTo(pos(service),dest));
       directions.reset();mark(dest,label);
       notifyPlayer("Shop interior unavailable - return to your scooter for a new pickup");
       return;
    }
    int current=INTERIOR::GET_INTERIOR_FROM_ENTITY(p);
    bool walking=!IS_PED_IN_ANY_VEHICLE(p,0,0,0)&&(!nativeExists(0x4C80A64DFE011982ull)||IS_PED_ON_FOOT(p));
    if(insidePickup(walking,room,current)){
       phase=ReturnBike;outSince=t;mark(pos(service),"Order collected - return to scooter");
    }else{
       {
          char msg[140];sprintf_s(msg,"%s | %.0f m",missingShopSince?"Checking shop interior":"Enter the business",d);
          missionPanel(run,names[run.job],restaurant->name,(limit-(t-started)+999)/1000,msg);
       }
       return;
    }
 }
 if(graceExpired(outSince,t))return endRun("Scooter abandoned");
 {
    char msg[140];sprintf_s(msg,"%s%.0f m",phase==ReturnBike?"Order collected | ":"",distanceTo(pos(p),pos(service)));
    missionPanel(run,names[run.job],"Return to your scooter",scooterSeconds(outSince,t),msg);
 }
}
#include "payments.h"
#include "conduct.h"
bool footGrace=false;
unsigned exitBudget=0;
void finish(bool more=false){
 unsigned elapsed=now()-started;
 unsigned remaining=elapsed<limit?limit-elapsed:0;
 auto total=run.payout(remaining,paySettings);
 int early=run.earlyReward(remaining,paySettings),levelBonus=run.levelReward(paySettings);
 int bonus=0;
 if(run.job==Police){
    for(int i=0;i<crewCount;i++)bonus+=crews[i].bonus;
    total+=bonus;
 }
 if(total>INT_MAX)return endRun("Payout exceeds ledger limit");
 int reward=static_cast<int>(total);
 bool cash=cashJob(run.job);
 auto previous=progress;
 run.complete(progress);
 if(reward){
    int& due=cash?progress.cash:progress.bank;
    if(due>INT_MAX-reward){progress=previous;return endRun("Rewards ledger full");}
    due+=reward;
    if(!saveOK||!saveProgress()){
       progress=previous;return endRun("Could not save earnings - check mods folder");
    }
 }
 if(early){
    char msg[80];sprintf_s(msg,"Early delivery bonus +$%d",early);notifyPlayer(msg);
 }
 if(levelBonus){
    char msg[80];sprintf_s(msg,"Level completion bonus +$%d",levelBonus);notifyPlayer(msg);
 }
 if(run.job==Police&&holdingHostages())notifyPlayer("All hostages rescued");
 if(bonus){
    char msg[96];sprintf_s(msg,"Nonlethal bonus +$%d | Call total $%d",bonus,reward);
    notifyPlayer(msg);
 }
 bool riotReturn=prisonRiotActive()&&outSince&&!more;
 if(!more)clear();
 collect(cash);
 if(riotReturn){
    footGrace=false;
    exitBudget=riotReturnBudget();
    started=outSince=now();
    limit=exitBudget;
 }
 if(more&&!nextPassengerStop())return endRun("No accessible passenger stop");
 if(repairDue(run.job,run.level,run.done)&&live(service)&&nativeExists(0x562E51A9867EED7Dull)){
    SET_VEHICLE_FIXED(service);
    notifyPlayer("Milestone reached - police vehicle repaired");
 }
}
bool drivingViolation(){
 if(run.job!=Taxi&&run.job!=Medic&&run.job!=Bus)return false;
 const bool contact=nativeExists(0x38B06F0020E78AE1ull)&&HAS_ENTITY_COLLIDED_WITH_ANYTHING(service);
 V normal{};
 // VISE identifies this two-cell native as GET_COLLISION_NORMAL_OF_LAST_HIT_FOR_ENTITY.
 if(contact&&nativeExists(0xC4BEC4FE44FB40C6ull))
    normal=vh::invoke<V>(0xC4BEC4FE44FB40C6ull,service);
 auto at=pos(service);
 return driving.check(run.job,GET_ENTITY_SPEED(service),now(),at.x,at.y,contact,normal.x,normal.y,normal.z,nativeExists(0x81CC3E91BDEEC47Aull)?GET_VEHICLE_BODY_HEALTH(service):-1);
}
// VISE petrol fraction setter and capacity/level reader (ViceHook 0.16).
// The shop marker can be across the forecourt. Look for physical pumps
// independently of the location catalog, using full model keys like bus stops.
float nearbyPump(V here){
 constexpr uint64_t closest=0xB6C9BC961EBC05DDull,pumpTest=0x0BE8DEC0405B71D0ull;
 const bool canFind=nativeExists(closest),canTest=nativeExists(pumpTest);
 float best=1e9f;
 for(auto id:pumpModels){
    if(canFind){
       auto obj=vh::invoke<Entity>(closest,here,60.f,id,FALSE,FALSE,FALSE);
       if(exists(obj)&&fuelPump(model(obj))){
          V at=pos(obj);
          if(fabsf(here.z-at.z)<5.f)
             best=std::min(best,std::hypot(here.x-at.x,here.y-at.y));
       }
    }
    // Fixed map objects may be detectable without an entity handle.
    if(best>stationRadius&&canTest&&vh::invoke<BOOL>(pumpTest,here,stationRadius,id,FALSE))
       best=stationRadius;
 }
 return best<1e9f?best:-1.f;
}
struct DutyFuel {
 Vehicle ride{};
 unsigned sampled=0,sent=0,posted=0;
 float fraction=-1,gap=1e9f;
 bool pending=false,full=false;
 const char* message=nullptr;
 void show(const char* text,unsigned t){message=text;posted=t;}
 void update(Ped p){
    if(!run.job||p!=owner||!live(p)||!live(service)||driverCar(p)!=service||serviceHudHidden()){
       InterlockedExchange(&fuelKey,0);
       return;
    }
    bool changed=ride!=service;
    if(changed){*this={};ride=service;}
    bool press=InterlockedExchange(&fuelKey,1)==2&&!changed;
    unsigned t=now();
    if(changed||press||pending||t-sampled>=500){
       sampled=t;
       V here=pos(ride);
       gap=1e9f;
       for(const auto& site:places)if(site.fuel&&fabsf(here.z-site.at.z)<15.f)
          gap=std::min(gap,std::hypot(here.x-site.at.x,here.y-site.at.y));
       if(!pending){
          float mapped=gap,pump=nearbyPump(here);
          gap=refuelGap(mapped,pump);
          if(press){
             char info[200];
             sprintf_s(info,"VehicleMissions: refuel at %.2f %.2f %.2f mapped=%.1f pump=%.1f speed=%.2f",
                here.x,here.y,here.z,mapped,pump,GET_ENTITY_SPEED(ride));
             logLine(info);
          }
       }
       alignas(16) float capacity[4]{},level[4]{};
       if(nativeExists(0x9D3825FF88C2ACF0ull))
          VEHICLE::_0x9D3825FF88C2ACF0(ride,Any(capacity),Any(level));
       fraction=fuelFraction(capacity[0],level[0]);
       full=tankFull(capacity[0],level[0]);
    }
    float speed=GET_ENTITY_SPEED(ride);
    bool ready=refuelAllowed(run.job,speed,gap);
    if(pending){
       if(full||t-sent>=1500){
          pending=false;
          show(full?"Tank filled":"Refill unconfirmed",t);
       }
    }else if(press){
       if(fraction<0)show("Fuel reading unavailable",t);
       else if(full)show("Tank already full",t);
       else if(gap>stationRadius)show("Refuel at a gas station",t);
       else if(!ready)show("Stop to refuel",t);
       else if(!nativeExists(0x27AF2B2CB362AC7Bull))show("Refueling unavailable",t);
       else{
          vh::invoke<void>(0x27AF2B2CB362AC7Bull,ride,1.f);
          pending=true;sent=t;
       }
    }
    if(message&&t-posted>=2600)message=nullptr;
    char label[80];
    const char* status=nullptr;
    bool prompt=false;
    if(pending)status="Refueling...";
    else if(message)status=message;
    else if(fraction<0)status="Fuel reading unavailable";
    else if(full)status="Tank full";
    else if(ready){status="Refuel at station";prompt=true;}
    else if(gap<=stationRadius)status="Stop to refuel";
    else if(gap>=1e9f)status="Find a gas station";
    else{
       sprintf_s(label,"%sStation  /  %.0f m",fraction<=.10f?"Critical  /  ":fraction<=.20f?"Low fuel  /  ":"",gap);
       status=label;
    }
    fuelTab(fraction,status,prompt);
 }
} dutyFuel;
void tick(Ped p){
 if(p!=owner||!live(p)||(run.job!=Police&&!live(service)))return endRun(!live(p)?"You died":p!=owner?"Character changed":"Service vehicle destroyed");
 auto current=driverCar(p);
 bool carrying=false;
 if(transport(run.job)&&current==service){
    for(int i=0;i<=countExtra;i++){
       Ped rider=i?extra[i-1]:actor;
       if(live(rider)&&IS_PED_IN_ANY_VEHICLE(rider,0,0,0)&&GET_VEHICLE_PED_IS_USING(rider,FALSE)==service){carrying=true;break;}
    }
    if(!carrying){driving.resetSamples();witnesses.clear();}
 }
 static unsigned lastStrike=0;
 bool pedStrike=carrying&&civilianDown(p,current)&&now()-lastStrike>=1500u;
 if(pedStrike){lastStrike=now();driving.resetSamples();++driving.strikes;}
 if(run.job==Police)prisonStandDown(p,now());
 if(run.job==Police&&civilianDown(p,current)){
    if(policeConduct.strike()){
       endRun("Three civilian strikes");
       PLAYER::VI_RAISE_PLAYER_WANTED_LEVEL(p,1);
       return;
    }
 }
 if(run.job==Courier){
    if(current!=service)return courierStop(p,false);
    if(outSince||phase==WalkIn){
       if(outSince&&phase!=ReturnBike&&phase!=Dispatch)started+=now()-outSince;
       outSince=0;nextNotice=0;
       courierStop(p,true);return;
    }
 }
 if(!live(service)||current!=service){
    if(run.job!=Police)return endRun("You left your service vehicle");
    if(current.valid()&&detect(current)==Police){service=current;outSince=0;}
    else{
       unsigned t=now();
       if(!outSince){outSince=t;exitBudget=0;}
       if(!prisonRiotActive()){
          footGrace=footPursuit();
          exitBudget=policeBudget(t-outSince,footGrace,exitBudget);
          if(!policeSeconds(t-outSince,exitBudget))return endRun("Police vehicle abandoned");
          if(phase!=Chase&&!(phase==EnRoute&&interiorCall(layoutCall()))){
             unsigned elapsed=t-started;
             unsigned remaining=phase==Dispatch?policeSeconds(t-outSince,exitBudget):
                (elapsed>=limit?0:(limit-elapsed+999)/1000);
             missionPanel(run,names[run.job],"Return to a police vehicle",remaining);
             return;
          }
       }
    }
 }else outSince=0;
 if(carrying&&(pedStrike||(now()-lastStrike>=1000u&&drivingViolation()))){
    if(driving.impact)logLine("VehicleMissions: collision violation");
    if(driving.strikes>=3)return endRun("Unsafe driving - three violations");
 }
 if(run.job==Police&&givePistolAmmo)supply();
 if(phase==Dispatch){
    if(!dispatch()){
       bool cancelled=InterlockedExchange(&key,0)==9;
       endRun(cancelled?"Service cancelled":run.job==Courier?"No nearby pickup - start closer to a shop":"Dispatch failed - try another street");
    }
    return;
 }
 unsigned t=now(),elapsed=t-started;
 if(!prisonRiotActive()&&elapsed>=limit&&!rescueClock.active)return endRun("Time expired");
 if((transport(run.job)||run.job==Courier)&&(phase==EnRoute||phase==Delivery))resolveCurb();
 if(phase==Restaurant){
    // Keep the marker and shop name at the actual walk-in destination.
 }else if(phase==EnRoute){
    bool ready=run.job==Police?policeReady():distanceTo(pos(service),goal)<=60.f;
    if(run.job==Fire&&buildingFire()&&buildingPass)
       ready=int(t-buildingRetryAt)>=0&&distanceTo(pos(service),goal)<=buildingRetryRange(buildingPass);
    if(ready){
       if(transport(run.job)||run.job==Courier){
          alignas(16) V node{};alignas(16) float h[4]{};
          if(PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(goal,Any(&node),Any(h),1,3.f,0)&&
             !indoors(node)&&distanceTo(goal,node)<65&&(!transport(run.job)||!nearFoodPickup(node))){
             heading=h[0];mark(node,instruction);
          }
       }
       if(!arrive()){
          bool cancelled=cancelRequested();
          if(cancelled)InterlockedCompareExchange(&key,0,9);
          endRun(cancelled?"Service cancelled":"Could not place mission characters");
       }
       return;
    }
 }else{
 if(phase==Chase){
    bankStandDown(t);
    int remaining=updateChase(p,t);
    if(remaining>0)suspectTags::draw();
    if(remaining==-5)return endRun("Rescue deadline missed");
    if(remaining==-4)return endRun("Hostage killed");
    if(remaining==-3)return endRun("Hostage lost");
    if(remaining==-2)return endRun("Suspect vehicle escaped - over 1000 m away");
    if(remaining<0)return endRun("Suspect escaped");
    if(!remaining){
       for(int i=0;i<crewCount;i++)if(crews[i].credited)return finish();
       return endRun("Suspects lost without player credit");
    }
 }else{
    if(run.job==Fire&&phase==Burning&&actor.valid())rescueTrace.sample(actor,t);
    if(run.job==Fire&&!fireSceneReady()){
       if(phase==Burning&&actor.valid()&&exists(actor)&&!live(actor))return endRun("Civilian lost");
       if(!redirectFireScene())endRun(cancelRequested()?"Service cancelled":"Fire crew unavailable");
       return;
    }
    if(run.job==Medic&&phase==Pickup){
       if(exists(actor)&&!live(actor))return endRun("Patient lost");
       if(!patientRendered()){
          if(!patientMissingSince)patientMissingSince=t;
          if(t-patientMissingSince<1200u)return;
          if(!placePatient(medicalOrigin))endRun(cancelRequested()?"Service cancelled":"Patient placement unavailable");
          return;
       }
       patientMissingSince=0;
    }
    if(phase==Handoff&&!exists(actor)){
       if(!replaceCustomer())endRun("Customer unavailable");
       return;
    }
    if(!(run.job==Fire&&fixedFire())&&!live(target))return endRun("Target lost");
 }
 if(phase!=Delivery&&phase!=Exiting&&phase!=Boarding&&!(run.job==Fire&&fixedFire())&&exists(target)&&trackPassenger(run.job)&&t-lastMap>250){mark(pos(target),instruction);lastMap=t;}
 }
 V here=pos(outSince?p:service);
 bool mobile=phase==Chase||phase==Handoff||(phase==Pickup&&trackPassenger(run.job))||
    (phase==Burning&&!fixedFire());
 directions.tick(here,goal,t,mobile&&exists(target)?target:Entity{});
 float d=distanceTo(here,goal);
 bool stopped=GET_ENTITY_SPEED(service)<1.1f;
 if(phase==Handoff){
    V actual=pos(actor);
    float gap=distanceTo(here,actual);
    bool drawn=renderable(actor)&&(!nativeExists(0xB050D415E44AFE9Dull)||GET_ENTITY_ALPHA(actor)>0);
    bool onscreen=IS_ENTITY_ON_SCREEN(actor)!=FALSE;
    bool blockedView=onscreen&&nativeExists(0x7B9BA9DBEBFE7717ull)&&IS_ENTITY_OCCLUDED(actor);
    bool visible=drawn&&onscreen&&!blockedView&&fabsf(actual.z-here.z)<2.5f;
    if(handoff.ready(t,stopped,gap,visible)){
       logLine("VehicleMissions: customer visible through handoff");
       return finish();
    }
    if(handoff.retry(t,!drawn||(gap<12&&stopped&&(blockedView||fabsf(actual.z-here.z)>=2.5f)))){
       if(!replaceCustomer())endRun("Customer could not be displayed");
       return;
    }
    if(!drawn)SET_ENTITY_VISIBLE(actor,TRUE);
    if(gap<=6&&stopped&&!visible&&int(t-nextNotice)>=0){
       notifyPlayer("Face the customer and keep them in view");nextNotice=t+3000;
    }
 }
 if(run.job==Medic&&phase==Pickup&&medicalCase==5&&d<=16.f&&IS_PED_IN_ANY_VEHICLE(actor,0,0,0)==FALSE){
    if(!medicalCalm){medicalCalm=true;TASK::TASK_TURN_PED_TO_FACE_ENTITY(actor,p,3500,0,0,0);}
 }
 if(phase==Pickup&&d<(run.job==Bus?16:10)&&stopped){
    if(busSeats.scan(GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(service),[](int i){return IS_VEHICLE_SEAT_FREE(service,i);})<countExtra+1)
       return endRun("Not enough free passenger seats");
    seat=busSeats.ids[0];phase=Boarding;started=t;limit=45000;
    instruction="Stay stopped while passengers board";nextNotice=0;
    for(int i=0;i<=countExtra;i++){
       auto e=i?extra[i-1]:actor;
       if(!live(e))return endRun("Passenger lost");
       if(run.job==Medic){
          releaseMedicalScene();
          TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
          if(nativeExists(0xA7167B7E74C34F7Eull))PED::_FAKE_SET_PED_LOCO_INJURED(e,FALSE,0.f);
       }
       TASK::TASK_GO_TO_ENTITY(e,service,8000,2.f,1.5f);
    }
    return;
 }
 if(phase==Boarding){
    bool ready=true;
    for(int i=0;i<=countExtra;i++){
       auto e=i?extra[i-1]:actor;
       if(!live(e))return endRun("Passenger lost");
       const int assigned=busSeats.ids[i];
       if(assigned<0)return endRun("Invalid passenger seat");
       if(GET_PED_IN_VEHICLE_SEAT(service,assigned)==e)continue;
       ready=false;
       if(canBoard(assigned,GET_PED_IN_VEHICLE_SEAT(service,-1)==p,stopped,
                   IS_VEHICLE_SEAT_FREE(service,assigned),distanceTo(pos(e),here),elapsed)){
          TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
          SET_PED_INTO_VEHICLE(e,service,assigned);
       }
    }
    if(ready&&!nextPassengerStop())return endRun("No accessible passenger stop");
    return;
 }
 if(phase==Delivery&&d<110&&indoors(goal)){
    V node=curb(goal);
    if(!indoors(node)){mark(node,instruction);return;}
 }
 if(phase==Delivery||phase==Exiting){
    for(int i=0;i<countExtra;i++)
       if(!live(extra[i])||GET_PED_IN_VEHICLE_SEAT(service,busSeats.ids[i+1])!=extra[i])return endRun("Passenger missing");
    if(phase==Delivery){
       if(GET_PED_IN_VEHICLE_SEAT(service,seat)!=actor)return endRun("Passenger missing");
       if(stopped&&d<22){
          phase=Exiting;started=t;limit=30000;instruction="Wait for the passenger to get out";nextNotice=0;
          TASK::TASK_LEAVE_ANY_VEHICLE(actor,0,0);
       }
    }else if(!IS_PED_IN_ANY_VEHICLE(actor,0,0,0)){
       SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(actor,FALSE);
       TASK::TASK_WANDER_STANDARD(actor,1.f,0);
       alignas(16) Ped released=actor;SET_PED_AS_NO_LONGER_NEEDED(Any(&released));
       actor=target={};
       if(!countExtra)return finish();
       actor=target=extra[0];
       for(int i=0;i<countExtra;i++){
          extra[i]=extra[i+1];busSeats.ids[i]=busSeats.ids[i+1];
       }
       extra[--countExtra]={};seat=busSeats.ids[0];
       return finish(true);
    }else if(elapsed>12000&&limit==30000){
       TASK::TASK_LEAVE_ANY_VEHICLE(actor,0,0);limit=32000;
    }
 }
 if(run.job==Fire&&fightFire(t,d))return finish();
 if(phase==Dispatch)return;
 char line[256];
 unsigned left=elapsed>=limit?0:(limit-elapsed+999)/1000;
 if(rescueClock.active)left=rescueClock.seconds(t);
 {
    const char* prefix=phase==Restaurant?(d<45?"Park and enter ":"Food pickup | "):
       phase==EnRoute&&run.job==Courier?"Food drop-off | ":
       phase==EnRoute&&run.job==Medic?"Patient pickup | ":
       phase==EnRoute&&transport(run.job)?"Passenger pickup | ":"";
    char objective[192];
    if(run.job==Fire&&firePlan&&phase!=EnRoute)
       sprintf_s(objective,"%s %d/%d | %s",firePlan->name,fireStep+1,firePlan->count,instruction);
    else sprintf_s(objective,"%s%s",prefix,instruction);
    sprintf_s(line,"%s   %.0f m",direction(goal.x-here.x,goal.y-here.y),d);
    if(transport(run.job)&&(phase==Pickup||phase==Delivery||phase==Boarding)){
       char riders[28];sprintf_s(riders," | %d riders",countExtra+1);strcat_s(line,riders);
    }
    if(directions.matched)strcat_s(line," | GPS");
    else if(directions.hasGuide){
       auto turn=directions.guide;
       char cue[32];sprintf_s(cue," | Road %s",direction(turn.x-here.x,turn.y-here.y));
       strcat_s(line,cue);
    }
    if(run.job==Bus||run.job==Medic||run.job==Taxi){
       char speed[48];sprintf_s(speed," | %g mph max",driving.mph(run.job));
       strcat_s(line,speed);
    }
    missionPanel(run,rescueClock.executing?"Hostages under fire":rescueClock.active?"Execution in":names[run.job],objective,left,line);
 }
}
void script(){
 recoverGuards();
 char path[MAX_PATH]{};GetModuleFileNameA(module,path,MAX_PATH);
 auto base=std::string(path);base.resize(base.find_last_of('.'));
 file=base+".dat";ini=base+".ini";payoutFile=base+".Payouts.ini";
 const char* keys[]={"","Vigilante","Paramedic","","Taxi","FoodDelivery","Bus"};
 for(int i=Police;i<=Bus;i++)
    enabledJobs[i]=releasedJob(i)&&GetPrivateProfileIntA("Services",keys[i],1,ini.c_str())!=0;
 messageDuration=1000u*boundedSetting(GetPrivateProfileIntA("HUD","MessageSeconds",6,ini.c_str()),15);
 patientRetries=boundedSetting(GetPrivateProfileIntA("Paramedic","PlacementRetries",4,ini.c_str()),8);
 char setting[32]{};
 if(!GetPrivateProfileStringA("Police","GivePistolAmmo","",setting,sizeof setting,ini.c_str()))
    WritePrivateProfileStringA("Police","GivePistolAmmo","0",ini.c_str());
 std::ifstream in(file);
 saveOK=in?progress.read(in):GetFileAttributesA(file.c_str())==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND;
 in.close();
 char cap[16]{};
 if(GetEnvironmentVariableA(restoreKey,cap,sizeof cap)){
    savedCap=atoi(cap);restorePending=savedCap>0;
 }
 logLine("VehicleMissions 1.74 - M in a service vehicle");
 for(;;){
    WAIT(0);
    releaseDistantScenes();
    bool showingResult=!run.job&&serviceEndScene.draw(now());
    int k=InterlockedExchange(&key,0);
    static Vehicle lastRide{};
    static Job available=Off;
    auto p=PLAYER::PLAYER_PED_ID();
    auto ride=driverCar(p);
    if(confirmedPatrol.valid()&&!exists(confirmedPatrol))confirmedPatrol={};
    static bool checkSiren=false;
    bool entered=ride!=lastRide;
    if(entered){
       lastRide=ride;
       available=ride.valid()?detect(ride):Off;
       checkSiren=ride.valid()&&available==Off&&patrolVariant(model(ride));
    }else if(checkSiren&&detect(ride)==Police){
       available=Police;
       checkSiren=false;
       entered=true;
    }
    if(k==9&&run.job!=Police&&!canToggle(available))k=0;
    if(restorePending){
       auto me=PLAYER::PLAYER_PED_ID();
       if(!live(me))continue;
       restoreLaw(me);
    }
    objectiveHud::panelBottom=objectiveHud::top;
    static unsigned checkedAt=0;
    static bool locked=false,wasActive=false;
    if(available&&!run.job){
       unsigned t=now();
       if(entered||wasActive||k==9||t-checkedAt>=250){
          locked=blocked(p);checkedAt=t;
       }
       if(!showingResult&&(!k||k==10||(k==9&&locked)))serviceTab(names[available],false,locked);
    }
    wasActive=run.job!=Off;
    if(!run.job&&!showingResult)serviceMessages.draw(now());
    if(!k&&!run.job)continue;
    if(run.job){
       if(missionAction(true,k==9,0,0,false)==Action::Cancel)endRun("Service cancelled");
       else{
          if(p==owner&&live(p))protect(p);
          tick(p);
          dutyFuel.update(p);
          if(run.job)serviceMessages.draw(now());
          if(run.job&&(run.job==Police||transport(run.job)||(available&&driverCar(p)==ride))){
             if(run.job==Police)strikeTab("Strikes",policeConduct.strikes);
             else if(transport(run.job))strikeTab("Violations",driving.strikes);
             serviceTab(names[run.job],true,false);
          }
          if(run.job==Police&&outSince&&!prisonRiotActive()){
             pursuitTab(footGrace,policeSeconds(now()-outSince,exitBudget));
          }
       }
       continue;
    }
    if(k==10){
       if(live(p)&&saveOK){
          if(!progress.cash&&!progress.bank)notifyPlayer("No pending earnings");
          else{collect(true);collect(false);}
       }
       continue;
    }
    if(k==9&&(!live(p)||blocked(p)))continue;
    service=ride;
    if(!service.valid()){notifyPlayer("Drive a service vehicle first");continue;}
    Job job=detect(service);
    if(!job)continue;
    if(!saveOK){notifyPlayer("Earnings save unreadable - check VehicleMissions.dat");continue;}
    loadPay(job);
    givePistolAmmo=pistolSupplyEnabled(job,GetPrivateProfileIntA("Police","GivePistolAmmo",0,ini.c_str()));
    driving={};supplyState={};outSince=0;skippedShops.clear();
    if(job==Police||transport(job))resetConduct(p,service);
    dutyFuel={};
    serviceEndScene.reason.clear();
    serviceMessages={};run=Run{job};
    beginProtection(p);
    phase=Dispatch;
 }
}
void onKey(DWORD k,WORD,BYTE,BOOL,BOOL,BOOL was,BOOL up){

 if(was||up)return;
 if(k=='R')InterlockedCompareExchange(&fuelKey,2,1);
 if(k=='0'&&(GetAsyncKeyState(VK_CONTROL)&0x8000))InterlockedExchange(&key,10);
 if(k=='M')InterlockedExchange(&key,9);
}
BOOL WINAPI DllMain(HMODULE m,DWORD reason,LPVOID){
 if(reason==DLL_PROCESS_ATTACH){module=m;DisableThreadLibraryCalls(m);keyboardHandlerRegister(onKey);scriptRegister(m, [](){
        // Some hosts start fibers before the native table is populated.
        // Bound the delay for hosts without this particular timer hash.
        for (int tries=0; tries<120 && !nativeExists(0x582C0998B0981713ull); ++tries)
            scriptWait(0);
        logLine("VehicleMissions: runner preview entering script");
        script();
    });scriptRegister(m, [](){
        // Some hosts start fibers before the native table is populated.
        // Bound the delay for hosts without this particular timer hash.
        for (int tries=0; tries<120 && !nativeExists(0x582C0998B0981713ull); ++tries)
            scriptWait(0);
        logLine("VehicleMissions: runner preview entering drawPrisonLoading");
        drawPrisonLoading();
    });}
 if(reason==DLL_PROCESS_DETACH){scriptUnregister(m);keyboardHandlerUnregister(onKey);}
 return TRUE;
}










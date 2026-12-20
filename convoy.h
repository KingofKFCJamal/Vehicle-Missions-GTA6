#pragma once
// All escape drivers in one call share a single path, including stolen
// vehicles and replacement drivers. Only the lead chooses a destination.
struct ConvoyDriver {
 Ped ped{};
 Vehicle car{};
 int cursor=-1,aim=-1;
 unsigned lastOrder=0,lastPace=0;
 bool waiting=false,grouped=false;
 EscapeWatch watch{};
};
struct Convoy {
 ConvoyTrail trail;
 std::array<ConvoyDriver,maxSuspectGroups*3> drivers{};
 int count=0;
} convoy;
void resetConvoy(){convoy.count=0;convoy.trail.end=0;}
RouteSample roadPosition(Vehicle car){
 auto v=pos(car);return {v.x,v.y,v.z};
}
void updateConvoy(unsigned t){
 std::array<ConvoyDriver,maxSuspectGroups*3> next{};
 int count=0;
 bool boarding=false;
 for(int j=0;j<crewCount;++j){
    auto& c=crews[j];
    for(int i=0;i<3;++i){
       auto driver=c.group[i];
       if(!driver.valid()||c.dead[i])continue;
       auto& theft=c.thefts[i];
       Vehicle car{};
       if(theft.driving)car=theft.car;
       else if(!i&&incident==Incident::Pursuit&&!c.disabled)car=c.vehicle;
       else if(!i&&!j&&scene==HeistScene::Getaway&&escapeCar.driving&&!escapeCar.abandoned)car=c.vehicle;
       else if(incident==Incident::AutoTheft&&theft.car.valid()&&t-theft.began<3500u)boarding=true;
       if(!car.valid()||!live(car)||!live(driver)||GET_PED_IN_VEHICLE_SEAT(car,-1)!=driver)continue;
       auto& slot=next[count++];
       slot.ped=driver;slot.car=car;
       for(int k=0;k<convoy.count;k++)
          if(convoy.drivers[k].car==car&&convoy.drivers[k].ped==driver){slot=convoy.drivers[k];break;}
    }
 }
 if(!count){resetConvoy();return;}
 // Keep the previous leader in front. New arrivals join at the rear.
 int kept=0;
 for(int k=0;k<convoy.count;k++)for(int j=kept;j<count;j++)
    if(next[j].car==convoy.drivers[k].car){
       std::swap(next[kept++],next[j]);break;
    }
 bool newLead=!convoy.count||convoy.drivers[0].car!=next[0].car||convoy.drivers[0].ped!=next[0].ped;
 auto& trail=convoy.trail;
 if(newLead||count!=convoy.count){
    char msg[96];sprintf_s(msg,"VehicleMissions: shared escape route drivers=%d newLead=%d",count,int(newLead));logLine(msg);
 }
 if(newLead&&(!convoy.count||next[0].car!=convoy.drivers[0].car)){
    // Promote the first surviving follower at its own position on the route.
    if(next[0].cursor>=trail.first()&&next[0].cursor<trail.end){
       int begin=trail.first();
       int last=next[0].cursor;
       if(begin>0){
          ConvoyTrail suffix;
          for(int k=begin;k<=last;k++)suffix.record(trail.at(k));
          trail=suffix;
          for(int k=1;k<count;k++)next[k].cursor-=begin;
       }else trail.end=last+1;
    }else trail.end=0;
    for(int k=1;k<count;k++)next[k].aim=-1;
 }
 convoy.count=count;
 auto lead=roadPosition(next[0].car);
 trail.record(lead);
 float behind=boarding?42.f:0.f;
 for(int rank=count-1;rank>=0;--rank){
    auto& d=next[rank];auto driver=d.ped;auto car=d.car;
    auto here=roadPosition(car);
    float gap=rank?routeGap(here,roadPosition(next[rank-1].car)):0.f;
    bool grouped=count>1||boarding;
    bool changed=d.grouped!=grouped||(!rank&&newLead);
    bool waiting=waitForConvoy(d.waiting,behind);
    float speed=convoySpeed(escapeSpeed(run.difficulty()),gap,behind,waiting);
    if(rank&&gap<8.f)speed=std::min(speed,std::max(3.f,GET_ENTITY_SPEED(next[rank-1].car)-2.f));
    bool stalled=false;
    if(waiting||speed<6.f)d.watch={};
    else stalled=d.watch.stalled(t,GET_ENTITY_SPEED(car));
    unsigned style=grouped?convoyStyle:getawayStyle;
    bool order=changed||stalled;
    int aim=-1;
    if(rank){
       if(d.cursor<0)d.cursor=trail.join(here);
       aim=trail.target(here,d.cursor);
       order|=d.aim<0||(aim!=d.aim&&t-d.lastOrder>=200u);
    }
    if(order){
       SET_DRIVER_ABILITY(driver,1.f);
       SET_DRIVER_AGGRESSIVENESS(driver,rank?.65f:1.f);
       SET_PED_KEEP_TASK(driver,TRUE);
       if(!rank){
          if(nativeExists(0x0EA29A856BABAD72ull))
             TASK::TASK_VEHICLE_MISSION_PED_TARGET(driver,car,owner,8,speed,style,300.f,0.f,FALSE);
          else TASK::TASK_VEHICLE_DRIVE_WANDER(driver,car,speed,style,FALSE);
       }else{
          auto point=trail.at(aim);
          V destination{point.x,point.y,point.z};
          if(nativeExists(0x9A6288581D5D55D0ull))
             TASK::TASK_VEHICLE_DRIVE_TO_COORD(driver,car,destination,speed,0,Hash(model(car)),style,2.f,0.f);
          else if(nativeExists(0x88CE073C0F50DF55ull))
             TASK::TASK_VEHICLE_MISSION_COORS_TARGET(driver,car,destination,4,speed,style,2.f,0.f,FALSE);
          else if(nativeExists(0xF9D91C4903ABA560ull))
             TASK::TASK_VEHICLE_FOLLOW(driver,car,next[rank-1].car,speed,style,8,FALSE);
       }
       d.aim=aim;d.lastOrder=t;
       if(nativeExists(0x827750982531E41Cull))TASK::SET_DRIVE_TASK_DRIVING_STYLE(driver,style);
    }
    if(order||waiting!=d.waiting||(grouped&&t-d.lastPace>=250u)){
       TASK::SET_DRIVE_TASK_MAX_CRUISE_SPEED(driver,speed);
       TASK::SET_DRIVE_TASK_CRUISE_SPEED(driver,speed);
       d.lastPace=t;
    }
    d.waiting=waiting;d.grouped=grouped;
    behind=std::max(behind,gap);
    convoy.drivers[rank]=d;
 }
}
#include "theft.h"
bool placeCrew(Crew& c,V at,float h,int passengers){
 if(!spawnGetaway(at,h,c.vehicle))return false;
 SET_ENTITY_AS_MISSION_ENTITY(c.vehicle,TRUE,TRUE);
 SET_ENTITY_VISIBLE(c.vehicle,TRUE);
 float rad=h*.017453293f;
 int available=GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(c.vehicle);
 for(int i=0;i<=std::min(passengers,available);i++){
    int seatIndex=i-1;
    if(!live(c.vehicle)||cancelRequested()||!live(owner))return false;
    if(i&&!IS_VEHICLE_SEAT_FREE(c.vehicle,seatIndex))continue;
    V spot=at;spot.x+=5*cosf(rad)-i*sinf(rad);spot.y+=5*sinf(rad)+i*cosf(rad);
    Ped& e=c.group[i];
    if(!spawnPerson(spot,h,e,c.vehicle)){
       if(!i||cancelRequested()||!live(owner))return false;
       retainSceneEntity(e);
       e={};continue;
    }
    if(!equipSuspect(e,Incident::Pursuit,pedRandom,&c.kits[i],i))return false;
    arm(e);
    if(!live(e)||!live(c.vehicle))return false;
    SET_PED_INTO_VEHICLE(e,c.vehicle,seatIndex);
    WAIT(0);
    if(!live(c.vehicle)||!live(e)||GET_PED_IN_VEHICLE_SEAT(c.vehicle,seatIndex)!=e)return false;
 }
 return live(c.group[0])&&live(c.vehicle);
}
bool nextSpawn(V origin,float h,V& at,float& facing){
 float rad=h*.017453293f;
 for(float offset:{13.f,25.f,37.f,49.f}){
    V q=origin;q.x-=sinf(rad)*offset;q.y+=cosf(rad)*offset;
    alignas(16) V node{};alignas(16) float angles[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(q,Any(&node),Any(angles),1,3.f,0)||
       !(distanceTo(node,q)<12)||fabsf(node.z-origin.z)>5||distanceTo(node,pos(owner))<14)continue;
    bool clear=true;
    for(int j=0;j<crewCount;j++)
       if(exists(crews[j].vehicle)&&distanceTo(node,pos(crews[j].vehicle))<10)clear=false;
    if(clear){at=node;facing=h;return true;}
 }
 return false;
}
bool startChase(V origin,float h){
 int wanted=pursuitSize(run.level,std::uniform_int_distribution<int>(0,99)(pedRandom));
 for(int i=0;i<wanted;i++){
    if(cancelRequested()||!live(owner))return false;
    V at=origin;float facing=h;
    if(i&&!nextSpawn(origin,h,at,facing))break;
    auto& c=crews[crewCount];
    int passengers=i?std::uniform_int_distribution<int>(0,accomplices(run.level))(pedRandom):accomplices(run.level);
    if(!placeCrew(c,at,facing,passengers)){
       discardCrew(c);
       if(!i||cancelRequested()||!live(owner))return false;
       continue;
    }
    ++crewCount;
 }
 if(!crewCount||!live(owner)||cancelRequested())return false;
 resetConvoy();updateConvoy(now());
 started=now();limit=(175-5*run.difficulty())*1000+unsigned(crewCount-1)*60000;
 target=crews[0].group[0];
 if(!exists(target))return false;
 phase=Chase;mark(pos(target),"Intercept the getaway cars");
 char line[128];sprintf_s(line,"VehicleMissions: pursuit level=%d requested=%d spawned=%d speed=%.1f",run.level,wanted,crewCount,escapeSpeed(run.difficulty()));logLine(line);
 return true;
}
bool seatedSurvivor(Crew& c,int i){
 return !c.dead[i]&&!defeated(c.group[i])&&GET_PED_IN_VEHICLE_SEAT(c.vehicle,i-1)==c.group[i];
}
bool disabledVehicle(Vehicle ride){
 if(!live(ride))return true;
 bool driveable=!nativeExists(0xF09D8C864792D64Eull)||IS_VEHICLE_DRIVEABLE(ride,FALSE,FALSE);
 bool onRoof=nativeExists(0x7A7FC329F4A12926ull)&&IS_VEHICLE_STUCK_ON_ROOF(ride);
 return disabledRide(true,driveable,onRoof);
}
bool escapeDisabledRide(Crew& c,int index,Ped e,unsigned t,bool seated){
 auto& state=c.bailout[index];
 auto& theft=c.thefts[index];
 if(!state.active){
    bool original=incident==Incident::Pursuit&&index==0&&c.disabled&&!theft.opportunistic;
    bool stolen=theft.car.valid()&&(theft.driving||
       (seated&&exists(theft.car)&&GET_PED_IN_VEHICLE_SEAT(theft.car,-1)==e))&&disabledVehicle(theft.car);
    if(!original&&!stolen)return false;
    state.active=true;
    c.leaveCar(index,original?c.vehicle:theft.car);theft={};
    logLine("VehicleMissions: disabled vehicle - driver switching to foot pursuit");
 }
 auto order=state.update(t,seated,!seated&&IS_PED_FLEEING(e));
 if(order==EscapeOrder::Exit){
    TASK::TASK_LEAVE_ANY_VEHICLE(e,0,0);
 }else if(order==EscapeOrder::Run){
    SET_PED_FLEE_ATTRIBUTES(e,0,FALSE);
    TASK::TASK_FLEE_PED(e,owner,0,30000);
    nextNotice=0;
 }
 return true;
}
void chooseReplacement(Crew& c,unsigned t){
 if(c.disabled||!live(c.vehicle))return;
 c.takeover.begin(std::uniform_int_distribution<int>(0,99)(pedRandom),
                  seatedSurvivor(c,1),seatedSurvivor(c,2),t);
 if(!c.takeover.candidate)return;
 // Wait for the driver seat to clear naturally.
 logLine("VehicleMissions: passenger attempting takeover");
}
void updateReplacement(Crew& c,unsigned t){
 auto& state=c.takeover;
 const int i=state.candidate;
 if(!i)return;
 if(!live(c.vehicle)||defeated(c.group[i])){state={};return;}
 Ped candidate=c.group[i];
 Ped driver=GET_PED_IN_VEHICLE_SEAT(c.vehicle,-1);
 if(driver==candidate){
    std::swap(c.group[0],c.group[i]);
    std::swap(c.damage[0],c.damage[i]);
    std::swap(c.thefts[0],c.thefts[i]);

    std::swap(c.bailout[0],c.bailout[i]);
    std::swap(c.pinned[0],c.pinned[i]);
    std::swap(c.abandoned[0],c.abandoned[i]);
    std::swap(c.reacted[0],c.reacted[i]);
    std::swap(c.kits[0],c.kits[i]);
    c.dead[0]=false;c.dead[i]=true;
    state={};

    logLine("VehicleMissions: passenger took the wheel");
    return;
 }
 if(!state.waiting(t)){state={};return;}
 if(!state.moved&&!driver.valid()&&IS_VEHICLE_SEAT_FREE(c.vehicle,-1)&&seatedSurvivor(c,i)){
    SET_PED_INTO_VEHICLE(candidate,c.vehicle,-1);
    state.moved=true;
 }
}
void targetCaptive(Crew& c,unsigned t){
 Ped captor=c.group[0],hostage=c.civilian;
 if(c.freed||c.dead[0]||!live(hostage)||!live(captor))return;
 bool firing=c.execution.attacking&&nativeExists(0x32F80E5ECB9E97D7ull)&&IS_PED_SHOOTING(captor);
 if(firing&&!c.execution.observed)logLine("VehicleMissions: captor firing at hostage");
 switch(c.execution.update(t,true,firing)){
 case CaptorOrder::Face:
    TASK::CLEAR_PED_TASKS(captor,TRUE,FALSE);
    TASK::TASK_TURN_PED_TO_FACE_ENTITY(captor,hostage,450,0,0,0);
    break;
 case CaptorOrder::Attack:
    SET_PED_ACCURACY(captor,100);
    SET_PED_KEEP_TASK(captor,TRUE);
    TASK::TASK_COMBAT_PED(captor,hostage,0,16,0,0);
    break;
 case CaptorOrder::Fire:
    if(nativeExists(0xCE08AD99DBE913D0ull)&&IS_PED_IN_COMBAT(captor,hostage))
       TASK::_TASK_FORCE_FIRE_AT_ENTITY_WHILE_AIMING(captor,hostage,900,0,TRUE);
    else TASK::TASK_COMBAT_PED(captor,hostage,0,16,0,0);
    break;
 case CaptorOrder::Wait:break;
 }
}
// One designated car for the whole robbery. Each suspect keeps their own
// takedown credit, marker and seat assignment while the crew escapes.
void runHeistEscape(int index,Ped e,unsigned t,bool seated){
 auto& c=crews[index];auto& leader=crews[0];auto car=leader.vehicle;
 if(!escapeCar.abandoned&&(disabledVehicle(car)||leader.dead[0]||defeated(leader.group[0])||
    (escapeCar.driving&&GET_PED_IN_VEHICLE_SEAT(car,-1)!=leader.group[0])))
    escapeCar.abandoned=true;
 if(escapeCar.abandoned||c.missedCar){
    if(seated)respondToDriverDeath(c,e,0,t);else footFire(c,e,t);
    return;
 }
 if(!escapeCar.leaving){
    // Start boarding on the first active tick, even if the officer is still far away.
    escapeCar.leaving=true;escapeCar.began=t;
    notifyPlayer("Robbers heading for their getaway car");
 }
 unsigned elapsed=t-escapeCar.began;
 bool aboard=seated&&GET_VEHICLE_PED_IS_USING(e,FALSE)==car;
 if(!aboard){
    if(elapsed>=14000||escapeCar.driving){
       c.missedCar=true;
       if(index==0)escapeCar.abandoned=true;
       TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
       footFire(c,e,t);return;
    }
    if(!c.boarding){
       TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
       c.boarding=true;
       if(index==0)TASK::TASK_ENTER_VEHICLE(e,car,13500,-1,3.f,0);
       else TASK::TASK_GO_TO_ENTITY(e,car,13500,2.f,3.f);
    }
    if(index>0){
       const int seat=getawaySeat(index);
       float gap=distanceTo(pos(e),pos(car));
       if(gap<=3.5f)c.escapeMotion[0]={}; // Waiting for the driver is intentional.
       if(boardGetaway(index,GET_PED_IN_VEHICLE_SEAT(car,-1)==leader.group[0],
            IS_VEHICLE_SEAT_FREE(car,seat),gap,GET_ENTITY_SPEED(car))){
          TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
          SET_PED_INTO_VEHICLE(e,car,seat);
          if(GET_PED_IN_VEHICLE_SEAT(car,seat)==e){
             char msg[96];sprintf_s(msg,"VehicleMissions: getaway passenger %d confirmed seat %d",index,seat);
             logLine(msg);
          }
       }
    }
    return;
 }
 if(index){
    if(escapeCar.driving)passengerFire(e,c.kits[0],t);
    return;
 }
 if(GET_PED_IN_VEHICLE_SEAT(car,-1)!=e){escapeCar.abandoned=true;return;}
 if(!escapeCar.driving){
    for(int k=1;k<crewCount&&elapsed<11000;k++){
       auto rider=crews[k].group[0];
       if(!crews[k].dead[0]&&!crews[k].missedCar&&live(rider)&&GET_PED_IN_VEHICLE_SEAT(car,getawaySeat(k))!=rider)return;
    }
    escapeCar.driving=true;
    logLine("VehicleMissions: robbery crew departing");
 }
}
bool dealerDriveOff(Crew& c,Ped e,unsigned t,bool seated,float gap){
 auto& escape=c.thefts[0];
 if(!seated||!live(c.vehicle)||GET_PED_IN_VEHICLE_SEAT(c.vehicle,-1)!=e){
    escape.car={};return false;
 }
 if(!escape.driving){
    if(!dealerLeaves(gap,c.damage[0].hit))return true;
    if(live(c.civilian))TASK::TASK_FLEE_PED(c.civilian,e,0,20000);
    escape.driving=true;escape.began=t;

    logLine("VehicleMissions: dealer fleeing in vehicle");
 }
 return true;
}
#include "pinned.h"
int updateChase(Ped p,unsigned t){
 Ped lead[maxSuspectGroups]{};
 int remaining=0,active=0,selected=-1,newBonus=0,totalBonus=0;
 bool rescue=holdingHostages();
 float rescueGap=1e9f;
 if(rescue)for(int j=0;j<crewCount;j++){
    if(!live(crews[j].civilian)){
       if(!rescueClock.executing||crews[j].freed||!exists(crews[j].civilian))return -3;
       rescueClock.lost=true;
    }else if(!crews[j].freed&&!crews[j].dead[0]){
       rescueGap=std::min(rescueGap,distanceTo(pos(p),pos(crews[j].civilian)));
    }
 }
 float farthest=0;V playerAt=pos(p);
 const bool riot=holdRiotPost(incident,manhunt);
 if(!riot)checkPinnedCars(playerAt,t);
 for(int j=0;j<crewCount;j++){
    Crew& c=crews[j];
    if(c.civilian.valid())guardCivilian(c.civilian);
    if(incident==Incident::Pursuit&&!c.disabled&&disabledVehicle(c.vehicle)){
       c.disabled=true;c.takeover={};
    }
    if(!riot&&!c.disabled)updateReplacement(c,t);

    for(int i=0;i<3;i++){
       Ped e=c.group[i];
       if(!e.valid()||c.dead[i])continue;
       if(!exists(e))return -1;
       if(c.bankProtected&&distanceTo(pos(e),branch)>32.f)releaseBankShield(c);
       bool dead=IS_ENTITY_DEAD(e);
       bool confirmed=!dead&&WAS_PED_KNOCKED_OUT(e);
       int koStatus=7;
       if(!dead&&!confirmed&&nativeExists(0x79CD772A880E4147ull))
          koStatus=TASK::GET_SCRIPT_TASK_STATUS(e,0x4E4613B8u,FALSE); // SCRIPT_TASK_KNOCKED_OUT
       bool ko=activeKnockout(dead,confirmed,koStatus);
       bool fatal=!dead&&!ko&&nativeExists(0xA912A57F27C6BAF8ull)&&IS_PED_FATALLY_INJURED(e);
       bool dying=!dead&&!ko&&nativeExists(0x7736AFC7CCE82124ull)&&IS_PED_DEAD_OR_DYING(e,FALSE);
       bool writhe=!dead&&!ko&&nativeExists(0xD91829BF21492ADEull)&&TASK::IS_PED_IN_WRITHE(e);
       auto outcome=suspectOutcome(dead,ko,fatal,dying,writhe);
       auto& history=c.damage[i];
       bool hit=!history.hit&&(HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,p,TRUE,TRUE)||
             (exists(service)&&HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,service,TRUE,TRUE)));
       auto source=outcome==Outcome::Lethal?GET_PED_SOURCE_OF_DEATH(e):Entity{};
       bool credited=history.observe(hit,source==p||(service.valid()&&source==service));
       if(outcome==Outcome::Active&&interiorCall(incident)&&c.armor.reserve>0){
          int hp=GET_ENTITY_HEALTH(e);
          bool melee=hp<c.armor.previous&&nativeExists(0xE152AEA6B1DF64D3ull)&&IS_PED_IN_MELEE_COMBAT(e);
          int absorbed=c.armor.absorb(hp,melee);
          if(absorbed)SET_ENTITY_HEALTH(e,hp+absorbed,Entity{},FALSE,FALSE);
       }
       bool prone=outcome==Outcome::Active&&nativeExists(0xA7E3A4AAB81B1688ull)&&IS_PED_RAGDOLL(e);
       bool rising=outcome==Outcome::Active&&nativeExists(0x0D0FF113D58B1E2Aull)&&TASK::IS_PED_GETTING_UP(e);
       if(outcome==Outcome::Active){
          bool close=distanceTo(playerAt,pos(e))<4.f;
          bool targeted=close&&nativeExists(0xED6802C6E75C1611ull)&&GET_MELEE_TARGET_FOR_PED(p)==e;
          if(history.melee.update(t,GET_ENTITY_HEALTH(e),targeted,credited,prone,rising)){
             logLine("VehicleMissions: low-health melee finish confirmed before KO flag");
             outcome=Outcome::Knockout;
          }
       }
       if(outcome!=Outcome::Active){
          bool knockout=outcome==Outcome::Knockout;
          char detail[200];
          sprintf_s(detail,"VehicleMissions: crew=%d suspect=%d dead=%d ko=%d task=%d fatal=%d dying=%d writhe=%d playerCredit=%d",
             j,i,dead,confirmed,koStatus,fatal,dying,writhe,credited);
          logLine(detail);
          c.credited|=credited;
          int earned=takedownReward(dead,knockout,credited,paySettings.nonlethal);
          c.bonus+=earned;newBonus+=earned;
          if(rescue)freeHostage(c);
          
          c.dead[i]=true;
          if(incident==Incident::Pursuit&&i==0&&c.dead[0])chooseReplacement(c,t);
          continue;
       }
       bool sight=!prone&&!rising&&c.kits[i].gun&&incident!=Incident::Brawl&&seesOfficer(e);
       c.kits[i].sight.observe(sight);
       if(searchingPrison()&&!c.spotted){
          c.spotted=sight||history.hit||distanceTo(playerAt,pos(e))<=38.f;
          if(!c.spotted){++remaining;continue;}
       }
       if(!lead[j].valid()){lead[j]=e;++active;}
       if(e==target)selected=j;
       ++remaining;
       bool seated=IS_PED_IN_ANY_VEHICLE(e,0,0,0)!=FALSE;
       // Handle both riots before any flight, vehicle theft or chase decisions.
       if(riot){
          if(prone||rising)continue;
          V at=pos(e);
          bool yard=incident==Incident::Prison;
          bool inside=!yard||(facility==Facility::Hamlet?hamletYardSpot(at.x,at.y,at.z):distanceTo(at,prisonYard.at)<=23.f);
          if(seated){
             if(!c.lastAttack||t-c.lastAttack>=1500u){
                TASK::TASK_LEAVE_ANY_VEHICLE(e,0,0);c.lastAttack=t;
             }
             continue;
          }
          if(returnRiotGuard(distanceTo(at,c.riotPost),inside)){
             TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
             V home=c.riotPost;home.z+=.95f;
             if(nativeExists(0x53E25C7ADC65CCAEull))SET_ENTITY_COORDS_NO_OFFSET(e,home,FALSE,FALSE,FALSE,0.f);
             else TASK::TASK_GO_TO_COORD_ANY_MEANS(e,home,3.f,{},FALSE,0,0.f);
             c.kits[0].fire={};c.lastAttack=0;
             continue;
          }
          if(IS_PED_FLEEING(e)){
             TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
             c.kits[0].fire={};c.lastAttack=0;
          }
          float gap=distanceTo(playerAt,at);
          if(gap<100.f)checkFirearm(e,c.kits[i],t);
          if(sight||history.hit||gap<=(yard?55.f:45.f)||c.opponent==owner)footFire(c,e,t);
          else if(!yard)riotBehavior(c,e,t);
          continue;
       }
       if(seated){
          auto ride=GET_VEHICLE_PED_IS_USING(e,FALSE);
          if(exists(ride)){
             float gap=distanceTo(playerAt,pos(ride));
             if(chaseRange(gap,true)==ChaseRange::Escaped)return -2;
             farthest=std::max(farthest,gap);
          }
       }
       // Let a takedown finish before reassigning combat, flight or driving tasks.
       auto& motion=c.escapeMotion[i];
       if(!seated&&(prone||rising)){motion={};continue;}
       if(distanceTo(playerAt,pos(e))<100.f)checkFirearm(e,c.kits[i],t);
       if(interiorCall(incident)){
          auto& response=c.pinned[i];
          auto& theft=c.thefts[i];
          bool running=!seated&&(response.action==PinAction::Run||response.action==PinAction::Steal||
             (theft.car.valid()&&!theft.driving)||(c.boarding&&!escapeCar.abandoned&&!c.missedCar));
          if(!motion.watching)c.escapeOrigin[i]=pos(e);
          if(motion.stuck(t,running,distanceTo(pos(e),c.escapeOrigin[i]))){
             if(nativeExists(0x834CDF67555CB075ull))TASK::CLEAR_PED_TASKS_IMMEDIATELY(e,TRUE,FALSE);
             else TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
             if(c.boarding){
                c.missedCar=true;c.leaveCar(i,crews[0].vehicle);
                if(j==0)escapeCar.abandoned=true;
             }
             c.leaveCar(i,theft.car);theft={};response={};
             response.action=PinAction::Fight;c.reacted[i]=true;
             c.kits[i].fire={};
             if(nativeExists(0x65042FA8B2635EFFull))SET_PED_COMBAT_MOVEMENT(e,2);
             logLine("VehicleMissions: stalled heist escape cleared, switching to combat");
          }
       }
       // Decide once for each captor as the officer reaches the group.
       // Released captives cannot become execution targets later in the chase.
       if(rescue&&!c.freed){
          auto& action=c.pinned[i].action;
          if(captorReady(c.reacted[i],c.freed,history.hit,rescueGap)||
             (!c.reacted[i]&&sight&&c.plan(i)==PinAction::Fight)){
             c.reacted[i]=true;
             action=c.plan(i);
             TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
             if(action!=PinAction::Fight){
                freeHostage(c);
                SET_PED_FLEE_ATTRIBUTES(e,0,FALSE);
                logLine(action==PinAction::Run?"VehicleMissions: captor released hostage and fled":
                   "VehicleMissions: captor released hostage to steal a car");
             }else logLine("VehicleMissions: captor holding hostage and fighting officer");
          }
          if(!c.freed){
             if(threatensHostage(action,c.freed,c.dead[i])){
                if(rescueClock.executing)targetCaptive(c,t);
                else footFire(c,e,t);
             }
             continue;
          }
       }
       if(!seated&&incident==Incident::Pursuit&&c.vehicle.valid())c.leaveCar(i,c.vehicle);
       if(!seated&&scene==HeistScene::Getaway&&(escapeCar.abandoned||c.missedCar))c.leaveCar(i,crews[0].vehicle);
       float officerGap=distanceTo(playerAt,pos(e));
       auto& flight=c.pinned[i];
       if(!flight.seekTraffic&&!seated&&officerGap>=150.f&&
          seekEscapeCar(flight.action,IS_PED_FLEEING(e),seated,c.thefts[i].car.valid()||
             (scene==HeistScene::Getaway&&!escapeCar.abandoned&&!c.missedCar)||
             (rescue&&!c.freed),officerGap)){
          flight.action=PinAction::Run;flight.seekTraffic=true;
          c.reacted[i]=true;
          logLine("VehicleMissions: fleeing suspect reached 150 m, seeking traffic");
       }
       if(handleFootResponse(c,i,e,t,seated))continue;
       auto& ride=c.thefts[i];
       bool bailing=escapeDisabledRide(c,i,e,t,seated);
       if(!seated&&((ride.car.valid()&&!ride.driving)||
          (scene==HeistScene::Getaway&&escapeCar.leaving&&!escapeCar.abandoned&&!c.missedCar)))sprintEscape(e);
       if(ride.opportunistic){
          if(hijack(c,i,e,t,seated))continue;
          if(!seated){
             c.pinned[i].action=PinAction::Run;
             handleFootResponse(c,i,e,t,false);continue;
          }
       }
       bool scripted=ride.car.valid()||(scene==HeistScene::Getaway&&!escapeCar.abandoned&&!c.missedCar)||
                     (incident==Incident::Pursuit&&c.takeover.candidate==i&&i>0);
       if(!seated&&!c.reacted[i]&&(reactOnFoot(incident,officerGap,history.hit,bailing,scripted)||
          (sight&&!scripted&&!bailing&&c.plan(i)==PinAction::Fight))){
          auto& response=c.pinned[i];
          c.reacted[i]=true;
          response.action=c.plan(i);
          if(response.action!=PinAction::Fight){
             TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
             SET_PED_FLEE_ATTRIBUTES(e,0,FALSE);
          }
          logLine(response.action==PinAction::Run?"VehicleMissions: foot response - flee":
             response.action==PinAction::Steal?"VehicleMissions: foot response - steal":"VehicleMissions: foot response - fight");
          handleFootResponse(c,i,e,t,false);continue;
       }
       if(bailing){
          if(!seated&&c.reacted[i]){
             c.pinned[i].action=PinAction::Run;
             handleFootResponse(c,i,e,t,false);
          }
          continue;
       }

       if(incident==Incident::Burglary&&c.vehicle.valid()&&c.thefts[i].car==c.vehicle&&
          hijack(c,i,e,t,seated))continue;
       if(incident==Incident::DrugDeal){
          if(deal==DealScene::Driver&&ride.car==c.vehicle&&dealerDriveOff(c,e,t,seated,officerGap))continue;
          if(!sight&&!history.hit&&c.opponent!=owner&&officerGap>45.f)continue;
       }
       if(scene==HeistScene::Getaway){
          runHeistEscape(j,e,t,seated);continue;
       }
       if(scene==HeistScene::Shootout){
          // Start on a bystander. Switch to the officer on entry, incoming fire or close approach.
          if(!sight&&c.opponent!=owner&&live(c.civilian)&&!history.hit&&!robberyAlert(e)&&
             officerGap>32.f)continue;
          footFire(c,e,t);continue;
       }
       bool engage=engageOfficer(incident,officerGap,history.hit,c.opponent==owner);
       if(engage&&!seated&&!ride.car.valid()){
          footFire(c,e,t);continue;
       }
       if((c.kits[i].trying||c.kits[i].fire.backup)&&(!seated||c.dead[0]||c.disabled||(i==0&&c.kits[i].trying))){
          WEAPON::SET_CURRENT_PED_WEAPON(e,c.kits[i].gun,TRUE,0,FALSE,FALSE,0);
          c.kits[i].trying=false;c.kits[i].fire.backup=false;
       }
       if((!gunfightCall(incident)||c.thefts[i].car.valid())&&
          (!rescue||c.freed)&&hijack(c,i,e,t,seated))continue;

       if(incident!=Incident::Pursuit){streetBehavior(c,t);continue;}
       if(i==0&&seated){
          driverFire(e,c.kits[i],t);
       }else if(i>0&&(c.dead[0]||c.disabled)){
          if(!c.takeover.candidate)respondToDriverDeath(c,e,i-1,t);
       }
       else if(seated)passengerFire(e,c.kits[i],t);
       else if(!IS_PED_IN_COMBAT(e,owner)&&(!c.kits[i].fire.ordered||t-c.kits[i].fire.last>=2500)){
          c.kits[i].fire.ordered=true;c.kits[i].fire.last=t;
          WEAPON::SET_CURRENT_PED_WEAPON(e,c.kits[i].gun,TRUE,0,FALSE,FALSE,0);
          fightOfficer(e);
       }
    }
    totalBonus+=c.bonus;

 }
 if(!riot)updateConvoy(t);
 if(chaseRange(farthest,true)==ChaseRange::Warning&&!escapeWarning){
    escapeWarning=true;notifyPlayer("Suspect pulling away - stay within 1000 m");

 }else if(farthest<600)escapeWarning=false;
 if(newBonus){
    char msg[128];
    sprintf_s(msg,"Nonlethal takedown +$%d | Bonus on success $%d",newBonus,totalBonus);
    notifyPlayer(msg);
 }
 // Resolve takedowns first so a last-frame rescue wins over expiry.
 if(rescue){
    int held=0;
    float nearest=1e9f;
    for(int j=0;j<crewCount;j++){
       auto& c=crews[j];
       if(!threatensHostage(c.pinned[0].action,c.freed,c.dead[0])||!live(c.civilian))continue;
       ++held;
       nearest=std::min(nearest,distanceTo(playerAt,pos(c.civilian)));
    }
    if(rescueClock.lost&&(!held||rescueClock.timedOut(t)))return -4;
    if(held&&rescueClock.timedOut(t))return -5;
    auto event=rescueClock.update(t,held,nearest);
    if(event==RescueEvent::Started){
       limit=std::max(limit,(t-started)+RescueClock::duration+1000u);
       notifyPlayer("Execution in 20 seconds - stop the captors");
    }else if(event==RescueEvent::Warning){
       notifyPlayer("5 seconds left - save the hostages");
    }else if(event==RescueEvent::Expired){
       for(int j=0;j<crewCount;j++){
          auto& c=crews[j];
          if(threatensHostage(c.pinned[0].action,c.freed,c.dead[0]))protectCaptive(c.civilian,false);
       }
       notifyPlayer("Captors targeting hostages - stop them now!");
       logLine("VehicleMissions: rescue countdown expired - captors switching targets");
    }
 }
 if(!remaining)return 0;
 if(searchingPrison()&&!active){
    target={};
    static char searchText[80];
    sprintf_s(searchText,"Manhunt | Search within 75 m | %d remaining",remaining);
    if(facility==Facility::Hamlet){
       for(int j=0;j<crewCount;j++)if(!crews[j].dead[0]&&live(crews[j].group[0])){
          auto point=pos(crews[j].group[0]);
          if(distanceTo(point,prisonCenter)>75.f&&!indoors(point)&&streetSpawnFloor(point,{},true))
             prisonCenter=point;
          break;
       }
    }
    mark(prisonCenter,searchText);return remaining;
 }
 if(selected<0){
    float best=1e10f;
    for(int j=0;j<crewCount;j++)if(lead[j].valid()){
       float d=distanceTo(pos(lead[j]),pos(p));
       if(d<best){best=d;selected=j;}
    }
    if(selected<0)return -1;
    lastMap=t-251;
 }
 target=lead[selected];
 for(int j=0;j<crewCount;j++){
    int& id=crews[j].blip;
    if(j==selected||!lead[j].valid()){
       removeMapIcon(id);
    }else if(t-lastMap>250)moveMapIcon(id,pos(lead[j]));
 }
 static char status[72];

 int freed=0;for(int j=0;j<crewCount;j++)freed+=crews[j].freed;
 if(rescue)sprintf_s(status,"%s | Stop %d suspect%s | %d/%d freed",callName(),remaining,remaining==1?"":"s",freed,crewCount);
 else if(incident==Incident::Prison)sprintf_s(status,"%s | Stop %d",manhunt?"Prison manhunt":"Retake prison yard",remaining);
 else if(dealership)sprintf_s(status,"GTA | %s | Stop %d",dealership->name,remaining);
 else if(incident==Incident::DrugDeal)sprintf_s(status,"Drug deal | %s | Stop %d",dealName(),remaining);
 else if(interiorCall(incident))sprintf_s(status,"%s | %s | Stop %d",callName(),heistAction(),remaining);
 else if(incident!=Incident::Pursuit)sprintf_s(status,"%s | Stop %d suspect%s",callName(),remaining,remaining==1?"":"s");
 else sprintf_s(status,"Stop %d suspect%s | %d crew%s",remaining,remaining==1?"":"s",active,active==1?"":"s");
 instruction=status;
 return remaining;
}

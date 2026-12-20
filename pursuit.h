#include "scene.h"
Ped extra[maxRiders-1]{};
BusSeats busSeats;
int countExtra=0;
unsigned outSince=0;
LevelAmmo supplyState;
bool givePistolAmmo=false;
Incident incident=Incident::Pursuit;
bool manhunt=false;
bool searchingPrison(){return incident==Incident::Prison&&manhunt;}
DealScene deal=DealScene::Solo;
HeistScene scene=HeistScene::None;
bool holdingHostages(){return rescueCall(incident,scene);}
struct HeistEscape {
 bool leaving=false,driving=false,abandoned=false;
 unsigned began=0;
} escapeCar;
struct Theft {
 TheftRoll roll;
 Vehicle car{};
 unsigned began=0;
 bool driving=false,opportunistic=false;


};
bool escapeWarning=false;
struct PinResponse {
 PinWatch watch{};
 V origin{};
 Vehicle abandoned{};
 PinAction action=PinAction::None;
 bool ordered=false;
 unsigned last=0,searchStart=0;
 bool seekTraffic=false;
 unsigned trafficCheck=0;
};
int roll100();
struct Crew {
 V riotPost{};
 FootEscapeWatch escapeMotion[3]{};
 V escapeOrigin[3]{};
 PinResponse pinned[3]{};
 std::vector<Vehicle> abandoned[3];
 bool reacted[3]{};
 PinAction planned[3]{};
 PinAction plan(int i){
    if(planned[i]==PinAction::None)planned[i]=approachAction(roll100());
    return planned[i];
 }
 bool leftBehind(int i,Vehicle v)const{
    const auto& cars=abandoned[i];
    return std::find(cars.begin(),cars.end(),v)!=cars.end();
 }
 void leaveCar(int i,Vehicle v){
    if(v.valid()&&!leftBehind(i,v))abandoned[i].push_back(v);
 }
 HeistArmor armor{};
 bool bankProtected=false;
 bool loadoutReady=false;
 bool spotted=false,missedCar=false,boarding=false;



 Theft thefts[3]{};

 DriverEscape bailout[3]{};
 bool disabled=false;
 CrewKit kits[3]{};
 Ped civilian{},opponent{};
 bool running=false,freed=false,cuffed=false;
 CaptorSequence execution;

 Vehicle vehicle{};
 Ped group[3]{};
 int blip=0;
 unsigned lastAttack=0;

 Takeover takeover;

 bool dead[3]{};
 SuspectCredit damage[3]{};
 bool credited=false;
 int bonus=0;
 PassengerResponse passenger[2]{};
};
Crew crews[maxSuspectGroups]{};
int crewCount=0;
void protectCaptive(Ped hostage,bool enabled){
 if(!exists(hostage)||IS_PED_A_PLAYER(hostage))return;
 if(nativeExists(0xCF6A2BCFB8CA6797ull))
    SET_ENTITY_ONLY_DAMAGED_BY_PLAYER(hostage,enabled);
 else if(enabled)logLine("VehicleMissions: player-only hostage damage unavailable");
}
void releaseCuffs(Crew& c){
 if(c.cuffed&&exists(c.civilian)&&!IS_PED_A_PLAYER(c.civilian))TASK::UNCUFF_PED(c.civilian);
 c.cuffed=false;
}
void restrainHostage(Crew& c){
 if(!live(c.civilian)||c.freed)return;
 TASK::CLEAR_PED_TASKS(c.civilian,TRUE,FALSE);
 if(nativeExists(0x69182E8B867EFC85ull)&&nativeExists(0x707803B098BF90D3ull)){
    TASK::CUFF_PED(c.civilian);
    c.cuffed=true;
 }else if(nativeExists(0x716F71EAC14E0161ull)){
    TASK::TASK_COWER(c.civilian,180000,c.group[0],0);
 }else TASK::TASK_HANDS_UP(c.civilian,180000,c.group[0],0,0);
}
void releaseBankShield(Crew& c){
 if(c.bankProtected&&exists(c.group[0])&&nativeExists(0xCF6A2BCFB8CA6797ull))
    SET_ENTITY_ONLY_DAMAGED_BY_PLAYER(c.group[0],FALSE);
 c.bankProtected=false;
}
void discardCrew(Crew& c){
 releaseBankShield(c);
 if(holdingHostages())protectCaptive(c.civilian,false);
 releaseCuffs(c);
 removeMapIcon(c.blip);
 retainSceneEntity(c.civilian);
 for(int i=0;i<3;i++)retainSceneEntity(c.group[i],false,c.dead[i]);
 retainSceneEntity(c.vehicle,true);
 c={};
}

// Pistol group from the ViceHook 0.16.0 weapon catalog.

void resetConvoy();
void removeExtras(){
 resetConvoy();
 for(auto& e:extra){
    if(exists(e)&&!IS_PED_A_PLAYER(e))DELETE_PED(Any(&e));
    e={};
 }
 escapeWarning=false;countExtra=0;for(auto& c:crews)discardCrew(c);crewCount=0;
}
void supply(){
 auto& a=supplyState;
 unsigned t=now();
 if(!a.due(run.level,t))return;
 ++a.attempts;a.retry=t+750;
 if(!a.pistol){
    alignas(16) Hash equipped[4]{};
    WEAPON::GET_CURRENT_PED_WEAPON(owner,Any(equipped),0,FALSE);
    for(auto gun:pistols)if(WEAPON::HAS_PED_GOT_WEAPON(owner,gun,0,FALSE)){
       if(!a.pistol)a.pistol=gun;
       if(gun==equipped[0]){a.pistol=gun;break;}
    }
    if(!a.pistol&&giveWeapon(owner,pistols[0]))a.pistol=pistols[0];
 }
 if(!live(owner))return;
 if(a.pistol&&!a.type){
    a.type=WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(owner,a.pistol);
    if(!a.type&&nativeExists(0x70CEED7D1368EFE5ull))
       a.type=WEAPON::_GET_AMMO_RECOMMENDED_TYPE_FOR_WEAPON(a.pistol);
 }
 if(a.type){
    int ammo=WEAPON::GET_PED_AMMO_BY_TYPE(owner,a.type);
    if(ammo>=0&&ammo<10000){
       if(a.before<0)a.before=ammo;
       if(!a.added(ammo)&&a.attempts<6){
          // Reuse the original target if the game applies the update asynchronously.
          WEAPON::SET_PED_AMMO_BY_TYPE(owner,a.type,a.target(),0);
          ammo=WEAPON::GET_PED_AMMO_BY_TYPE(owner,a.type);
       }
       if(int added=a.added(ammo)){
          a.complete=true;
          char msg[96];sprintf_s(msg,"Police level %d | Pistol ammo +%d",run.level,added);
          notifyPlayer(msg);return;
       }
    }
 }
 if(a.attempts==6)notifyPlayer("Pistol ammo full or resupply unavailable");
}
void stockFirearm(Ped e,Hash weapon){
 if(std::find(vehicleGuns.begin(),vehicleGuns.end(),weapon)==vehicleGuns.end())return;
 auto type=WEAPON::GET_PED_AMMO_TYPE_FROM_WEAPON(e,weapon);
 if(!type&&nativeExists(0x70CEED7D1368EFE5ull))type=WEAPON::_GET_AMMO_RECOMMENDED_TYPE_FOR_WEAPON(weapon);
 if(type&&WEAPON::GET_PED_AMMO_BY_TYPE(e,type)<90)WEAPON::SET_PED_AMMO_BY_TYPE(e,type,90,0);
}
void revealFirearm(Ped e){
 if(nativeExists(0x0212658FF8DA5B33ull))WEAPON::SET_PED_CURRENT_WEAPON_VISIBLE(e,TRUE,FALSE,FALSE);
}
// Limit recovery to the gun actually drawn by a mission suspect. Never take
// a weapon object from a ped or reissue draw tasks while the gun is holstered.
void checkFirearm(Ped e,CrewKit& kit,unsigned t){
 if(!kit.gun||t-kit.view.checkedAt<450u||!IS_ENTITY_ON_SCREEN(e)||
    !nativeExists(0x650F4A03C4C6F56Cull))return;
 kit.view.checkedAt=t;
 alignas(16) uint64_t current[2]{};
 WEAPON::GET_CURRENT_PED_WEAPON(e,Any(current),0,FALSE);
 Hash gun=Hash(current[0]);
 if(!gun||(gun!=kit.gun&&gun!=kit.sidearm)||
    std::find(vehicleGuns.begin(),vehicleGuns.end(),gun)==vehicleGuns.end())return;
 Entity object=WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(e,0);
 if(exists(object)){
    if(object==e||!nativeExists(0x5C8A0210F5D85AB9ull)||!IS_ENTITY_AN_OBJECT(object))return;
    if(IS_ENTITY_VISIBLE(object)&&(!nativeExists(0xB050D415E44AFE9Dull)||GET_ENTITY_ALPHA(object)>0))return;
    revealFirearm(e);
    SET_ENTITY_VISIBLE(object,TRUE);
    if(nativeExists(0xB88626548BB4610Bull))RESET_ENTITY_ALPHA(object);
    logLine("VehicleMissions: restored hidden suspect weapon object");
 }else if(kit.view.retryMissing(nativeExists(0x32F80E5ECB9E97D7ull)&&IS_PED_SHOOTING(e),true)){
    WEAPON::SET_CURRENT_PED_WEAPON(e,gun,TRUE,0,FALSE,FALSE,0);
    revealFirearm(e);
    logLine("VehicleMissions: missing firing weapon object, retried draw once");
 }
}
GunHistory gunHistory;
bool equipSuspect(Ped e,Incident origin,std::mt19937& rng,CrewKit* kit=nullptr,int index=0){
 int roll=std::uniform_int_distribution<int>(0,99)(rng);
 Hash selected=gunHistory.choose(origin,roll,rng());
 if(!selected||!live(e)||cancelRequested())return false;
 if(!giveWeapon(e,selected)){
    if(!live(e)||cancelRequested())return false;
    bool granted=false;
    unsigned start=rng();
    for(unsigned i=0;i<5&&!granted;i++){
       selected=gunHistory.choose(Incident::Pursuit,0,start+i*7);
       granted=giveWeapon(e,selected);
       if(!live(e)||cancelRequested())return false;
    }
    if(!granted){selected=pistols[0];if(!giveWeapon(e,selected))return false;}
 }
 if(!live(e)||cancelRequested())return false;
 gunHistory.remember(selected);
 for(auto& c:crews)for(int i=0;i<3;i++)if(c.group[i]==e)c.kits[i].gun=selected;
 if(kit){
    kit->gun=selected;
    if(std::find(std::begin(pistols),std::end(pistols),selected)!=std::end(pistols))kit->sidearm=selected;
    else{
       Hash backup=pistols[std::uniform_int_distribution<int>(0,int(std::size(pistols))-1)(rng)];
       if(giveWeapon(e,backup))kit->sidearm=backup;
       else if(live(e)&&giveWeapon(e,pistols[0]))kit->sidearm=pistols[0];
    }
    if(!live(e)||cancelRequested())return false;
    auto secondary=passengerThrowable(index,std::uniform_int_distribution<int>(0,99)(rng));
    if(secondary&&giveWeapon(e,secondary))kit->throwable=secondary;
    if(!live(e)||cancelRequested())return false;
 }
 stockFirearm(e,selected);
 if(kit&&kit->sidearm&&kit->sidearm!=selected)stockFirearm(e,kit->sidearm);
 WEAPON::SET_CURRENT_PED_WEAPON(e,selected,TRUE,0,FALSE,FALSE,0);
 if(std::find(vehicleGuns.begin(),vehicleGuns.end(),selected)!=vehicleGuns.end())revealFirearm(e);
 char msg[120];sprintf_s(msg,"VehicleMissions: suspect origin=%s weapon=%08X",origin==Incident::Pursuit?"vehicle":"foot",selected);
 logLine(msg);
 return true;
}
void arm(Ped e){
 SET_PED_COMBAT_ATTRIBUTES(e,2,!holdRiotPost(incident,manhunt));
 SET_PED_COMBAT_ATTRIBUTES(e,8,FALSE);
 SET_PED_COMBAT_ATTRIBUTES(e,15,FALSE);
 SET_PED_COMBAT_ATTRIBUTES(e,36,TRUE);
 SET_PED_COMBAT_ATTRIBUTES(e,64,FALSE);
 SET_PED_COMBAT_ATTRIBUTES(e,65,FALSE);
 SET_PED_COMBAT_ATTRIBUTES(e,122,FALSE);
 SET_PED_FLEE_ATTRIBUTES(e,0x7FF,FALSE);
 if(holdRiotPost(incident,manhunt)){
    SET_PED_COMBAT_ATTRIBUTES(e,17,FALSE);
    SET_PED_COMBAT_ATTRIBUTES(e,43,TRUE);
    if(nativeExists(0x65042FA8B2635EFFull))SET_PED_COMBAT_MOVEMENT(e,0);
 }
 SET_PED_ACCURACY(e,12+2*run.difficulty());
}
void fightOfficer(Ped e){
 arm(e);
 SET_PED_COMBAT_ATTRIBUTES(e,7,TRUE);
 bool hold=holdingHostages()||holdRiotPost(incident,manhunt);
 SET_PED_COMBAT_ATTRIBUTES(e,17,!hold);
 if(hold&&nativeExists(0x65042FA8B2635EFFull))SET_PED_COMBAT_MOVEMENT(e,0);
 SET_PED_COMBAT_ATTRIBUTES(e,43,TRUE);
 SET_PED_KEEP_TASK(e,TRUE);
 TASK::TASK_COMBAT_PED(e,owner,0,16,0,0);
}
bool seesOfficer(Ped e){
 return nativeExists(0xD2DC5E5303200848ull)&&HAS_ENTITY_CLEAR_LOS_TO_ENTITY(e,owner,17,FALSE);
}
void openingBurst(Ped e,CrewKit& kit){
 if(!kit.sight.pending||!nativeExists(0xCE08AD99DBE913D0ull))return;
 bool shooting=nativeExists(0x32F80E5ECB9E97D7ull)&&IS_PED_SHOOTING(e);
 bool reload=nativeExists(0x739BA6AEDB4EFF39ull)&&IS_PED_RELOADING(e);
 if(kit.sight.trigger(shooting,reload,IS_PED_IN_COMBAT(e,owner))){
    TASK::_TASK_FORCE_FIRE_AT_ENTITY_WHILE_AIMING(e,owner,650,0,TRUE);
    logLine("VehicleMissions: clear sightline - opening fire");
 }
}
void footFire(Crew& c,Ped e,unsigned t){
 auto& fire=c.kits[0].fire;
 if(nativeExists(0x32F80E5ECB9E97D7ull)&&IS_PED_SHOOTING(e)&&c.opponent==owner){
    if(!fire.observed)logLine("VehicleMissions: on-foot firing observed against player");
    c.kits[0].sight.pending=false;
    fire.observed=true;fire.last=t;
    return;
 }
 if(c.opponent!=owner||!fire.ordered||t-fire.last>=
     (IS_PED_FLEEING(e)||!IS_PED_IN_COMBAT(e,owner)?1200u:5000u)){
    if(!fire.ordered){
       alignas(16) uint64_t current[2]{};
       WEAPON::GET_CURRENT_PED_WEAPON(e,Any(current),0,FALSE);
       auto gun=c.kits[0].gun;
       if(gun&&Hash(current[0])!=gun&&WEAPON::HAS_PED_GOT_WEAPON(e,gun,0,FALSE))
          WEAPON::SET_CURRENT_PED_WEAPON(e,gun,TRUE,0,FALSE,FALSE,0);
       char msg[120];sprintf_s(msg,"VehicleMissions: engaging officer drawn=%08X assigned=%08X",unsigned(current[0]),gun);
       logLine(msg);
    }
    c.opponent=owner;c.running=false;
    fire.ordered=true;fire.last=t;
    fightOfficer(e);
 }
 openingBurst(e,c.kits[0]);
}
bool defeated(Ped e){return !exists(e)||suspectStopped(IS_ENTITY_DEAD(e),WAS_PED_KNOCKED_OUT(e));}
void driverFire(Ped e,CrewKit& kit,unsigned t){
 auto& fire=kit.driverFire;
 float gap=distanceTo(pos(e),pos(owner));
 bool shooting=nativeExists(0x32F80E5ECB9E97D7ull)&&IS_PED_SHOOTING(e);
 if(shooting&&!fire.observed)logLine("VehicleMissions: driver firing observed");
 bool reload=nativeExists(0x739BA6AEDB4EFF39ull)&&IS_PED_RELOADING(e);
 bool active=nativeExists(0xE4070D404D3F7933ull)&&IS_PED_DOING_DRIVEBY(e);
 bool ready=nativeExists(0x0D0D98B647F35D6Bull)&&WEAPON::IS_PED_WEAPON_READY_TO_SHOOT(e);
 const bool sight=kit.sight.clear;
 const float range=sight?std::max(65.f,gap+2.f):65.f;
 auto order=fire.update(t,gap,shooting,reload,active,ready,sight);
 if(order==DriverOrder::Wait)return;
 if(order==DriverOrder::Prepare){
    // Select once per driver. Retrying the weapon switch interrupts the draw.
    alignas(16) uint64_t current[2]{};
    WEAPON::GET_CURRENT_PED_WEAPON(e,Any(current),0,FALSE);
    Hash gun=kit.sidearm?kit.sidearm:kit.gun;
    if(gun&&Hash(current[0])!=gun)WEAPON::SET_CURRENT_PED_WEAPON(e,gun,TRUE,0,FALSE,FALSE,0);
    logLine("VehicleMissions: driver sidearm prepared");
    if(!sight||!ready||Hash(current[0])!=gun)return;
    order=fire.update(t,gap,false,false,active,true,true);
 }
 if(order==DriverOrder::Shoot&&nativeExists(0x778DEB27EF54EF84ull)){
    TASK::TASK_VEHICLE_SHOOT_AT_PED(e,owner,range);
 }else{
    logLine("VehicleMissions: driver switching to drive-by task");
    TASK::TASK_DRIVE_BY(e,owner,{},V{},range,18,TRUE,0);
 }
}
void passengerFire(Ped e,CrewKit& kit,unsigned t){
 float gap=distanceTo(pos(e),pos(owner));
 bool shooting=nativeExists(0x32F80E5ECB9E97D7ull)&&IS_PED_SHOOTING(e);
 auto& fire=kit.fire;
 if(shooting&&!fire.observed)logLine("VehicleMissions: passenger firing observed");
 bool previousBackup=fire.backup;
 const float range=kit.sight.clear?std::max(65.f,gap+2.f):65.f;
 if(!fire.due(t,gap,shooting,kit.sight.clear))return;
 if(!previousBackup&&fire.backup)logLine("VehicleMissions: retry passenger fire - no shot observed");
 auto weapon=kit.next(true,gap);
 bool compact=std::find(compactWeapons.begin(),compactWeapons.end(),weapon)!=compactWeapons.end();
 if(!kit.trying&&kit.sidearm&&(!compact||fire.backup))weapon=kit.sidearm;
 if(weapon)WEAPON::SET_CURRENT_PED_WEAPON(e,weapon,TRUE,0,FALSE,FALSE,0);
 if(!kit.trying&&fire.backup&&nativeExists(0x778DEB27EF54EF84ull)){
    TASK::TASK_VEHICLE_SHOOT_AT_PED(e,owner,range);
    return;
 }
 TASK::TASK_DRIVE_BY(e,owner,{},V{},range,18,TRUE,0);
}
void respondToDriverDeath(Crew& crew,Ped e,int index,unsigned t){
 bool seated=IS_PED_IN_ANY_VEHICLE(e,0,0,0)!=FALSE;
 auto order=crew.passenger[index].update(t,seated,!seated&&IS_PED_IN_COMBAT(e,owner));
 if(order==PassengerOrder::Exit){
    TASK::TASK_LEAVE_ANY_VEHICLE(e,0,0);
    logLine("VehicleMissions: suspect ordered out after driver death");
 }else if(order==PassengerOrder::Fight){
    fightOfficer(e);
    logLine("VehicleMissions: suspect engaging on foot");
 }
}

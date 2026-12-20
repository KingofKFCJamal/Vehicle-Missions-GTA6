#pragma once
bool footPursuit(){
 if(phase==EnRoute&&interiorCall(layoutCall())&&distanceTo(pos(owner),branch)<60)return true;
 if(phase!=Chase)return false;
 for(auto& c:crews)for(int i=0;i<3;i++){
    auto e=c.group[i];
    if(!c.dead[i]&&live(e)&&!IS_PED_IN_ANY_VEHICLE(e,0,0,0))return true;
 }
 return false;
}
PoliceConduct policeConduct;
struct Witness {Ped id;CivilianState state;CivilianHit attribution{};FirearmHistory firearm{};PedImpact impact{};};
bool drawnGun(Ped e){
 alignas(16) uint64_t out[2]{};
 WEAPON::GET_CURRENT_PED_WEAPON(e,Any(out),0,FALSE);
 Hash weapon=Hash(out[0]);
 if(!weapon||weapon==fists)return false;
 return (nativeExists(0x114246A28FA41D68ull)&&WEAPON::IS_WEAPON_A_GUN(weapon))||
    std::find(vehicleGuns.begin(),vehicleGuns.end(),weapon)!=vehicleGuns.end();
}
bool carriesGun(Ped e){
 for(auto gun:vehicleGuns)if(WEAPON::HAS_PED_GOT_WEAPON(e,gun,0,FALSE))return true;
 return false;
}
// Only interrupt ambient armed defenders actively fighting this bank's crew.
// A short surrender task expires naturally without changing inventory or factions.
void bankStandDown(unsigned t){
 static unsigned last=0;
 if(phase!=Chase||incident!=Incident::Bank||t-last<250||
    !nativeExists(0x8173B594DC070A03ull)||!nativeExists(0x865806EF0D154CE6ull))return;
 last=t;
 Ped anchor{};
 for(auto& c:crews)if(!c.dead[0]&&live(c.group[0])&&distanceTo(pos(c.group[0]),branch)<32.f){
    anchor=c.group[0];break;
 }
 if(!anchor.valid())return;
 int room=INTERIOR::GET_INTERIOR_FROM_ENTITY(anchor);
 if(!room)room=INTERIOR::GET_INTERIOR_AT_COORDS(pos(anchor));
 if(room<=0|| (pinnedBank&&room!=pinnedBank))return;
 alignas(16) Any result[8]{};
 GET_PED_NEARBY_PEDS(anchor,Any(result),-1);
 uint64_t base=result[0],n=0;Entity list[512]{};
 if(!base||!wallet::peek(base+16,&n,8)||!n||n>512||!wallet::peek(base+40,list,n*sizeof(Entity)))return;
 for(size_t i=0;i<n;i++){
    Ped e=list[i];
    if(e==owner||!live(e)||!IS_ENTITY_A_PED(e)||IS_PED_A_PLAYER(e)||IS_ENTITY_A_MISSION_ENTITY(e)||
       distanceTo(pos(e),branch)>32.f||!bankDefenderRoom(room,INTERIOR::GET_INTERIOR_FROM_ENTITY(e),
          INTERIOR::GET_INTERIOR_AT_COORDS(pos(e)))||!drawnGun(e))continue;
    for(auto& c:crews){
       auto robber=c.group[0];
       if(c.dead[0]||!live(robber)||!IS_PED_IN_COMBAT(e,robber))continue;
       TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
       TASK::TASK_HANDS_UP(e,6500,robber,0,0);
       logLine("VehicleMissions: armed bank defender ordered to surrender");
       break;
    }
 }
}
// Preserve guard state across a ViceHook hot reload in this process.
struct HiddenGuard {Ped ped;uint64_t kit;};
std::vector<HiddenGuard> hiddenGuards;
constexpr char guardKey[]="VEHICLE_MISSIONS_HIDDEN_GUARDS";
void restoreGuards(){
 for(auto g:hiddenGuards){
    if(!exists(g.ped)||!IS_ENTITY_A_PED(g.ped)||IS_PED_A_PLAYER(g.ped)||model(g.ped)!=g.kit)continue;
    SET_ENTITY_COLLISION(g.ped,TRUE,TRUE,FALSE);
    FREEZE_ENTITY_POSITION(g.ped,FALSE);
    SET_ENTITY_VISIBLE(g.ped,TRUE);
 }
 hiddenGuards.clear();
 SetEnvironmentVariableA(guardKey,nullptr);
}
void recoverGuards(){
 char buf[8192]{};
 auto len=GetEnvironmentVariableA(guardKey,buf,sizeof buf);
 if(!len||len>=sizeof buf)return;
 std::istringstream input(buf);
 HiddenGuard g{};
 while(input>>g.ped.a>>g.ped.b>>g.kit)hiddenGuards.push_back(g);
 restoreGuards();
}
bool hideGuard(Ped e){
 if(!nativeExists(0xA848BFF0F7C2B682ull)||!nativeExists(0xF0BA562555D0522Cull)||
    !nativeExists(0x294E68AB82610485ull)||!nativeExists(0xF6BAC47309907DF6ull))return false;
 for(auto g:hiddenGuards)if(e==g.ped){
    if(IS_ENTITY_VISIBLE(e))SET_ENTITY_VISIBLE(e,FALSE);
    return true;
 }
 if(hiddenGuards.size()>=100||!IS_ENTITY_VISIBLE(e)||_IS_ENTITY_FROZEN(e)||
    GET_ENTITY_COLLISION_DISABLED(e)||IS_PED_IN_ANY_VEHICLE(e,0,0,0))return false;
 hiddenGuards.push_back({e,model(e)});
 std::ostringstream out;
 for(auto g:hiddenGuards)out<<g.ped.a<<' '<<g.ped.b<<' '<<g.kit<<' ';
 if(!SetEnvironmentVariableA(guardKey,out.str().c_str())){hiddenGuards.pop_back();return false;}
 FREEZE_ENTITY_POSITION(e,TRUE);
 SET_ENTITY_COLLISION(e,FALSE,TRUE,FALSE);
 SET_ENTITY_VISIBLE(e,FALSE);
 return true;
}
void prisonStandDown(Ped p,unsigned t){
 static unsigned last=0;
 if(t-last<150u)return;
 last=t;
 V here=pos(p);
 bool hamlet=distanceTo(here,hamletCorrectional)<=380.f;
 bool state=std::min(distanceTo(here,prisonYard.at),distanceTo(here,prisonGate.at))<=380.f;
 if(!hamlet&&!state)return;
 static std::vector<Entity> list(1024);
 int n=worldGetAll(VH_WORLD_PEDS,list.data(),int(list.size()));
 if(n>int(list.size())){
    list.resize(n);
    n=worldGetAll(VH_WORLD_PEDS,list.data(),int(list.size()));
 }
 if(n<0){
    if(!nativeExists(0x8173B594DC070A03ull))return;
    alignas(16) Any result[8]{};
    GET_PED_NEARBY_PEDS(p,Any(result),-1);
    uint64_t base=result[0],count=0;
    if(!base||!wallet::peek(base+16,&count,8)||!count||count>512||
       !wallet::peek(base+40,list.data(),count*sizeof(Entity)))return;
    n=int(count);
 }
 static std::vector<Ped> held;
 static unsigned refresh=0;
 if(t-refresh>=650u){held.clear();refresh=t;}
 int stopped=0;
 for(int i=0;i<std::min(n,int(list.size()));++i){
    Ped e=list[i];
    if(e==p||!live(e)||IS_PED_A_PLAYER(e))continue;
    V at=pos(e);
    float gap=hamlet?distanceTo(at,hamletCorrectional):
       std::min(distanceTo(at,prisonYard.at),distanceTo(at,prisonGate.at));
    if(gap>380.f||!IS_PED_HUMAN(e))continue;
    bool suspect=false;
    for(auto& c:crews){
       if(e==c.civilian)suspect=true;
       for(auto who:c.group)if(who==e)suspect=true;
    }
    if(suspect)continue;
    bool attacking=IS_PED_IN_COMBAT(e,p);
    bool riot=incident==Incident::Prison&&!manhunt&&phase!=Dispatch&&
       ((hamlet&&facility==Facility::Hamlet)||(state&&facility==Facility::Leonida));
    if(!riot&&!attacking&&std::find(held.begin(),held.end(),e)!=held.end())continue;
    bool armed=gap<=210.f&&((nativeExists(0xF5C1568E3496F097ull)&&WEAPON::IS_PED_ARMED(e,6))||drawnGun(e));
    bool officer=riot&&gap<=210.f&&model(e)==modelKey("cmp_cpris_m_00");
    if(!officer&&!prisonDefender(suspect,attacking,armed,gap))continue;
    if(riot&&(officer||armed||attacking)){
       bool hidden=hideGuard(e);
       if(hidden&&!attacking&&std::find(held.begin(),held.end(),e)!=held.end())continue;
    }
    TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
    TASK::TASK_STAND_STILL(e,1100);
    if(std::find(held.begin(),held.end(),e)==held.end()){held.push_back(e);++stopped;}
 }
 static unsigned report=0;
 if(stopped&&t-report>=5000u){
    report=t;
    char msg[144];sprintf_s(msg,"VehicleMissions: %s stand-down, %d armed or hostile non-suspects, %d peds scanned",hamlet?"Hamlet":"State Prison",stopped,n);
    logLine(msg);
 }
}
std::vector<Witness> witnesses;
std::vector<Ped> suspectIds;
unsigned lastScan=0;
bool civilianDown(Ped p,Vehicle ride,bool baseline=false){
 unsigned t=now();
 for(auto& c:crews)for(auto e:c.group)
    if(e.valid()&&std::find(suspectIds.begin(),suspectIds.end(),e)==suspectIds.end())suspectIds.push_back(e);
 auto track=[&](Ped e){
    if(e==p||!exists(e)||!IS_ENTITY_A_PED(e)||IS_PED_A_PLAYER(e))return;
    for(auto& w:witnesses)if(w.id==e)return;
    // Streaming an existing casualty into range is not a new takedown.
    bool vehicleHit=ride.valid()&&HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,ride,TRUE,FALSE);
    witnesses.push_back({e,{defeated(e)},{vehicleHit||HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,p,TRUE,FALSE)}});
 };
 for(auto& c:crews)track(c.civilian);
 bool passengerJob=transport(run.job);
 if(passengerJob){track(actor);for(int i=0;i<countExtra;i++)track(extra[i]);}
 bool scanning=baseline||t-lastScan>=100;
 if(scanning){
    lastScan=t;
    if(nativeExists(0x8173B594DC070A03ull)){
       alignas(16) Any result[8]{};
       GET_PED_NEARBY_PEDS(p,Any(result),-1);
       uint64_t base=result[0],n=0;
       Entity list[512]{};
       if(base&&wallet::peek(base+16,&n,8)&&n&&n<=512&&wallet::peek(base+40,list,n*sizeof(Entity)))
          for(size_t i=0;i<n;i++)track(list[i]);
    }
    suspectIds.erase(std::remove_if(suspectIds.begin(),suspectIds.end(),[](Ped e){return !exists(e);}),suspectIds.end());
    auto here=pos(p); witnesses.erase(std::remove_if(witnesses.begin(),witnesses.end(),[&](const Witness& w){
       return !exists(w.id)||distanceTo(pos(w.id),here)>220.f;
    }),witnesses.end());
 }
 auto vehicleAt=passengerJob?pos(ride):V{};
 float speed=passengerJob?GET_ENTITY_SPEED(ride):0.f;
 for(auto& w:witnesses){
    Ped e=w.id;
    if(!exists(e))continue;
    if(passengerJob){
       float gap=distanceTo(vehicleAt,pos(e));
       bool close=gap<=10.f&&!IS_PED_IN_ANY_VEHICLE(e,0,0,0);
       bool hit=close&&HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,ride,TRUE,FALSE);
       int hp=close?GET_ENTITY_HEALTH(e):0;
       bool contact=close&&nativeExists(0xB3C37BDC65DCFB59ull)&&IS_ENTITY_TOUCHING_ENTITY(ride,e);
       if(w.impact.observe(t,close,gap,speed,hit,hp,contact)){
          char msg[180];
          sprintf_s(msg,"VehicleMissions: pedestrian strike confirmed, gap %.1f m, speed %.1f m/s, contact age %u ms, damage age %u ms, injury age %u ms",gap,speed,t-w.impact.touchAt,t-w.impact.damageAt,t-w.impact.injuryAt);
          logLine(msg);
          return true;
       }
       continue;
    }
    if(w.attribution.penalized||std::find(suspectIds.begin(),suspectIds.end(),e)!=suspectIds.end())continue;
    bool down=w.state.newlyDown(defeated(e));
    bool dead=down&&IS_ENTITY_DEAD(e);
    if(down||(scanning&&!w.state.down))w.firearm.record(t,drawnGun(e));
    auto source=dead?GET_PED_SOURCE_OF_DEATH(e):Entity{};
    bool hit=HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,p,TRUE,FALSE)||
       (ride.valid()&&HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,ride,TRUE,FALSE));
    if(w.attribution.observe(t,hit,down,source.valid(),source==p||(ride.valid()&&source==ride))){
       // Only scan the inventory for an otherwise attributable death.
       if(w.firearm.exempt(t,dead,dead&&carriesGun(e))){
          logLine("VehicleMissions: armed pedestrian killed - civilian strike waived");
          continue;
       }
       logLine(dead?"VehicleMissions: new civilian death attributed to player or vehicle":"VehicleMissions: new civilian knockout attributed to player or vehicle");
       return true;
    }
 }
 return false;
}
void resetConduct(Ped p,Vehicle ride){
 policeConduct={};
 witnesses.clear();suspectIds.clear();
 civilianDown(p,ride,true);
}



void drawPrisonLoading(){
 for(;;){
    WAIT(0);
    if(!prisonLoading.total||run.job!=Police||incident!=Incident::Prison||phase!=EnRoute)continue;
    if(!manhunt&&live(owner))prisonStandDown(owner,now());
    char loading[80];
    sprintf_s(loading,"%s | Placing suspects %d/%d",manhunt?"Manhunt":"Prison riot",prisonLoading.placed,prisonLoading.total);
    unsigned elapsed=now()-started;
    missionPanel(run,names[Police],instruction,elapsed>=limit?0:(limit-elapsed+999)/1000,loading);
    strikeTab("Strikes",policeConduct.strikes);
    serviceTab(names[Police],true,false);
 }
}

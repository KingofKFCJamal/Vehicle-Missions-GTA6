#pragma once
// A single driver watch triggers all occupants, including heist passengers
// stored in other crews. Stop convoy and boarding orders before issuing exits.
void abandonPinnedCar(Vehicle car){
 if(scene==HeistScene::Getaway&&crews[0].vehicle==car)escapeCar.abandoned=true;
 for(auto& c:crews){
    if(c.vehicle==car&&incident==Incident::Pursuit){c.disabled=true;c.takeover={};}
    for(int i=0;i<3;i++){
       auto e=c.group[i];
       if(c.dead[i]||!live(e)||!IS_PED_IN_ANY_VEHICLE(e,0,0,0)||GET_VEHICLE_PED_IS_USING(e,FALSE)!=car)continue;
       auto& state=c.pinned[i];
       c.leaveCar(i,car);c.reacted[i]=true;state={};state.abandoned=car;state.action=pinAction(roll100());
       c.thefts[i]={};c.bailout[i]={};
       logLine(state.action==PinAction::Run?"VehicleMissions: pinned - flee":
          state.action==PinAction::Steal?"VehicleMissions: pinned - seek another car":"VehicleMissions: pinned - fight");
    }
 }
}
void checkPinnedCars(V playerAt,unsigned t){
 for(int j=0;j<crewCount;j++){
    auto& c=crews[j];
    for(int i=0;i<3;i++){
       auto e=c.group[i];auto& s=c.pinned[i];
       if(c.dead[i]||s.action!=PinAction::None||!live(e)||!IS_PED_IN_ANY_VEHICLE(e,0,0,0)){
          s.watch={};continue;
       }
       auto car=GET_VEHICLE_PED_IS_USING(e,FALSE);
       bool escaping=(incident==Incident::Pursuit&&car==c.vehicle&&!c.disabled)||
          (c.thefts[i].driving&&c.thefts[i].car==car)||
          (scene==HeistScene::Getaway&&escapeCar.driving&&!escapeCar.abandoned&&crews[0].vehicle==car);
       if(!escaping||!live(car)||GET_PED_IN_VEHICLE_SEAT(car,-1)!=e){s.watch={};continue;}
       V at=pos(car);
       if(!s.watch.tracking)s.origin=at;
       if(s.watch.update(t,distanceTo(playerAt,at),GET_ENTITY_SPEED(car),distanceTo(s.origin,at)))
          abandonPinnedCar(car);
    }
 }
}
void sprintEscape(Ped e){
 if(nativeExists(0xBD882D146BFE0D2Dull))SET_PED_MAX_MOVE_BLEND_RATIO(e,3.f);
 if(nativeExists(0x8E96ED3AE167D537ull))TASK::SET_PED_DESIRED_MOVE_BLEND_RATIO(e,3.f);
 if(nativeExists(0x5AF5C62EF7A407F0ull))SET_PED_MOVE_RATE_OVERRIDE(e,1.15f);
}
bool handleFootResponse(Crew& c,int i,Ped e,unsigned t,bool seated){
 auto& s=c.pinned[i];
 if(s.action==PinAction::None)return false;
 if(seated){
    auto car=GET_VEHICLE_PED_IS_USING(e,FALSE);
    if(!live(car))return true;
    auto order=escapeSeat(c.leftBehind(i,car),GET_PED_IN_VEHICLE_SEAT(car,-1)==e,s.action);
    if(order==EscapeSeat::Drive){
       auto& a=c.thefts[i];a={};a.car=car;a.opportunistic=true;a.began=t;a.roll.decided=true;
       s={};c.bailout[i]={};
       logLine("VehicleMissions: fleeing suspect took driver seat");
       return hijack(c,i,e,t,true);
    }
    if(order==EscapeSeat::ExitPinned&&(!s.ordered||t-s.last>=2500u)){
       TASK::TASK_LEAVE_ANY_VEHICLE(e,0,0);
       s.ordered=true;s.last=t;
    }
    return true;
 }
 if(!s.searchStart){
    s.searchStart=t;s.ordered=false;
    if(holdingHostages()&&s.action!=PinAction::Fight&&nativeExists(0x65042FA8B2635EFFull))
       SET_PED_COMBAT_MOVEMENT(e,2);
 }
 if(s.action!=PinAction::Fight){
    sprintEscape(e);
    auto entering=GET_VEHICLE_PED_IS_ENTERING(e,FALSE);
    if(entering.valid()&&c.leftBehind(i,entering)){
       TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);s.action=PinAction::Run;s.ordered=false;
    }else if(entering.valid())return true;
 }
 if(s.action==PinAction::Run&&s.seekTraffic&&(!s.trafficCheck||t-s.trafficCheck>=1000u)){
    s.trafficCheck=t;
    auto car=pickTraffic(e,true,s.abandoned);
    if(car.valid()){
       auto& a=c.thefts[i];a={};a.car=car;a.opportunistic=true;a.began=t;a.roll.decided=true;
       c.bailout[i]={};
       TASK::TASK_ENTER_VEHICLE(e,car,9000,-1,3.f,0);
       s={};
       logLine("VehicleMissions: distant runner attempting carjacking");
       return true;
    }
 }
 if(s.action==PinAction::Run&&s.ordered&&t-s.last<2500u)return true;
 if(s.action==PinAction::Steal){
    if(s.ordered&&t-s.last<1000u)return true;
    auto car=meetupRide(e);
    if(!car.valid()||car==s.abandoned)car=pickTraffic(e,true,s.abandoned);
    if(car.valid()){
       auto& a=c.thefts[i];a={};a.car=car;a.opportunistic=true;a.began=t;a.roll.decided=true;
       TASK::TASK_ENTER_VEHICLE(e,car,9000,-1,3.f,0);
       s={};return true;
    }
    if(t-s.searchStart>=6000u)s.action=PinAction::Run;
 }
 if(s.action==PinAction::Fight){
    if(i==0&&gunfightCall(incident)&&c.kits[i].gun){
       footFire(c,e,t);return true;
    }
    if(!s.ordered||(t-s.last>=3000u&&!IS_PED_IN_COMBAT(e,owner))){

       auto& gun=c.kits[i].gun;
       if(!gun){
          gun=pistols[roll100()%std::size(pistols)];
          if(!giveWeapon(e,gun)){gun=0;s.action=PinAction::Run;return true;}
          if(!live(e)||cancelRequested())return true;
          stockFirearm(e,gun);
       }
       WEAPON::SET_CURRENT_PED_WEAPON(e,gun,TRUE,0,FALSE,FALSE,0);
       fightOfficer(e);s.ordered=true;s.last=t;
    }
    openingBurst(e,c.kits[i]);
 }else{
    if(!s.ordered||!IS_PED_FLEEING(e)){
       SET_PED_FLEE_ATTRIBUTES(e,0,FALSE);
       if(s.action==PinAction::Run&&nativeExists(0x8705C177A43BB734ull)){
          V away=pos(e),source=pos(owner);
          float len=std::max(1.f,distanceTo(away,source));
          away.x+=35.f*(away.x-source.x)/len;away.y+=35.f*(away.y-source.y)/len;
          alignas(16) V safe{};
          if(PATHFIND::GET_SAFE_COORD_FOR_PED(away,1,Any(&safe),0)&&distanceTo(away,safe)<15.f)away=safe;
          TASK::TASK_GO_TO_COORD_ANY_MEANS(e,away,3.f,{},FALSE,0,0.f);
       }else TASK::TASK_FLEE_PED(e,owner,0,30000);
    }
    s.ordered=true;s.last=t;
 }
 return true;
}

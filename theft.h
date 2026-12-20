#pragma once
bool abandonedRide(Ped e,Vehicle v){
 for(auto& c:crews)for(int i=0;i<3;i++)if(c.group[i]==e)return c.leftBehind(i,v);
 return false;
}
bool availableTraffic(Vehicle v,Ped suspect){
 if(abandonedRide(suspect,v)||!exists(v)||!IS_ENTITY_A_VEHICLE(v)||IS_ENTITY_DEAD(v)||v==service||
    IS_ENTITY_A_MISSION_ENTITY(v)||!IS_VEHICLE_DRIVEABLE(v,FALSE,FALSE)||
    GET_ENTITY_SPEED(v)>7.f||distanceTo(pos(v),pos(suspect))>32.f)return false;
 if(waterModel(model(v))||(nativeExists(0x53BB98DC221A3EDAull)&&IS_ENTITY_IN_WATER(v)))return false;
 if(GET_VEHICLE_PED_IS_USING(owner,FALSE)==v||GET_VEHICLE_PED_IS_ENTERING(owner,FALSE)==v)return false;
 for(auto& crew:crews){
    if(crew.vehicle==v)return false;
    for(auto& a:crew.thefts)if(a.car==v)return false;
 }
 auto driver=GET_PED_IN_VEHICLE_SEAT(v,-1);
 return !exists(driver)||(!IS_PED_A_PLAYER(driver)&&!IS_ENTITY_A_MISSION_ENTITY(driver));
}
Vehicle pickTraffic(Ped e,bool preferOccupied,Vehicle exclude={}){
 if(!nativeExists(0xC9BAE7E4AD0BA2FCull))return {};
 std::array<Vehicle,12> options{};
 int count=0;
 V origin=pos(e);
 for(int i=0;i<12;i++){
    float a=i*2.4f,r=i%2?12.f:23.f;
    V q{origin.x+cosf(a)*r,origin.y+sinf(a)*r,origin.z};
    Vehicle v=GET_CLOSEST_VEHICLE(q,16.f,0,i%3?70:0);
    if(v==exclude||std::find(options.begin(),options.end(),v)!=options.end()||!availableTraffic(v,e))continue;
    options[count++]=v;
 }
 if(!count)return {};
 if(preferOccupied){
    auto end=std::partition(options.begin(),options.begin()+count,[](Vehicle v){
       return live(GET_PED_IN_VEHICLE_SEAT(v,-1));
    });
    if(end!=options.begin())count=int(end-options.begin());
 }
 return options[std::uniform_int_distribution<int>(0,count-1)(pedRandom)];
}
Vehicle meetupRide(Ped e){
 if(incident!=Incident::DrugDeal||deal!=DealScene::Meetup)return {};
 Vehicle best{};float nearest=32.f;
 for(auto& crew:crews){
    auto v=crew.vehicle;
    if(abandonedRide(e,v)||!live(v)||!IS_VEHICLE_DRIVEABLE(v,FALSE,FALSE)||!IS_VEHICLE_SEAT_FREE(v,-1)||
       GET_VEHICLE_PED_IS_USING(owner,FALSE)==v||GET_VEHICLE_PED_IS_ENTERING(owner,FALSE)==v)continue;
    bool reserved=false;
    for(auto& other:crews)for(auto& theft:other.thefts)if(theft.car==v)reserved=true;
    float gap=distanceTo(pos(e),pos(v));
    if(!reserved&&gap<nearest){nearest=gap;best=v;}
 }
 return best;
}
bool hijack(Crew& c,int index,Ped e,unsigned t,bool seated){
 auto& a=c.thefts[index];
 if(a.car.valid()){
    if(live(a.car)&&GET_PED_IN_VEHICLE_SEAT(a.car,-1)==e){
       if(!a.driving){
          if(incident==Incident::AutoTheft&&live(c.civilian)&&!IS_PED_IN_ANY_VEHICLE(c.civilian,0,0,0))
             TASK::TASK_FLEE_PED(c.civilian,e,0,20000);
          a.driving=true;
          logLine("VehicleMissions: suspect driving stolen vehicle");
       }
       return true;
    }
    if((incident==Incident::AutoTheft||incident==Incident::Burglary)&&!a.driving&&a.car==c.vehicle&&live(a.car)&&
       GET_VEHICLE_PED_IS_USING(owner,FALSE)!=a.car&&GET_VEHICLE_PED_IS_ENTERING(owner,FALSE)!=a.car){
       Ped driver=GET_PED_IN_VEHICLE_SEAT(a.car,-1);
       if(!c.running&&clearTheftSeat(t-a.began,live(c.civilian)&&driver==c.civilian)){
          TASK::TASK_LEAVE_ANY_VEHICLE(c.civilian,0,0);c.running=true;
       }
       if(finishTheft(t-a.began,!driver.valid()&&IS_VEHICLE_SEAT_FREE(a.car,-1),distanceTo(pos(e),pos(a.car)))){
          SET_PED_INTO_VEHICLE(e,a.car,-1);
       }
    }
    if(!a.driving&&live(a.car)&&t-a.began<10000&&a.car!=service&&
       GET_VEHICLE_PED_IS_USING(owner,FALSE)!=a.car&&GET_VEHICLE_PED_IS_ENTERING(owner,FALSE)!=a.car)return true;
    if(!a.driving){
       TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
       if(incident==Incident::AutoTheft)a.roll.decided=false;
    }
    c.leaveCar(index,a.car);a.car={};a.opportunistic=false;c.running=false;c.opponent={};c.lastAttack=0;
    return false;
 }
 if(incident==Incident::AutoTheft){
    if(a.roll.decided||seated||t-started>30000)return false;
    if(a.roll.walking&&t-a.roll.since<1500)return true;
    a.roll.walking=true;a.roll.since=t;
 }else return false;
 a.car=pickTraffic(e,false);
 if(!a.car.valid())return false;
 a.roll.decided=true;a.began=t;
 TASK::TASK_ENTER_VEHICLE(e,a.car,9000,-1,3.f,0);
 logLine("VehicleMissions: on-foot suspect attempting vehicle theft");
 return true;
}

#pragma once
const char* dealName(){
 switch(deal){
    case DealScene::Meetup:return "Dealer meetup";
    case DealScene::Driver:return "Vehicle deal";
    default:return "Lone dealer";
 }
}
// Probe before creating any entities. Vehicle collision can hide the street
// from the short ground probes, especially while the road is streaming.
struct DealLayout {
 V center{},spots[maxSuspectGroups]{};
 float h=0;
};
bool planDeal(DealLayout& plan){
 float a=heading*.017453293f,x=cosf(a),y=sinf(a);
 if(deal==DealScene::Driver){
    for(float shift:{0.f,7.f,-7.f,12.f,-12.f}){
       V at{goal.x-shift*y,goal.y+shift*x,goal.z};
       if(!streetSpawnFloor(at,{},true)||distanceTo(at,pos(owner))<7.f||
          (nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(at,5.f,0,70))))continue;
       for(float side:{1.f,-1.f}){
          V door{at.x-side*3.f*x,at.y-side*3.f*y,at.z};
          V buyer{at.x-side*(1.9f*x+.35f*y),at.y-side*(1.9f*y-.35f*x),at.z};
          if(!streetSpawnFloor(door,{},true)||!streetSpawnFloor(buyer,{},true)||
             fabsf(door.z-at.z)>.65f||fabsf(buyer.z-at.z)>.65f)continue;
          plan.center=at;plan.spots[0]=door;plan.spots[1]=buyer;
          plan.h=side>0?heading:fmodf(heading+180.f,360.f);
          return true;
       }
    }
    return false;
 }
 V walk=waitingArea(goal,heading);
 float radius=dealSize==1?0.f:dealSize<=3?1.45f:2.35f;
 for(float side:{0.f,5.f,-5.f,8.f,-8.f}){
    V center=side==0.f?walk:V{goal.x+side*x,goal.y+side*y,goal.z};
    center.z=goal.z;
    if(!streetSpawnFloor(center,{},true))continue;
    bool ok=true;
    for(int j=0;j<dealSize;j++){
       float angle=a+6.2831853f*j/dealSize;
       V spot{center.x+radius*cosf(angle),center.y+radius*sinf(angle),center.z};
       if(!streetSpawnFloor(spot,{},true)||fabsf(spot.z-center.z)>.65f){ok=false;break;}
       plan.spots[j]=spot;
    }
    if(ok){plan.center=center;return true;}
 }
 return false;
}
bool stageDealerCar(const DealLayout& plan){
 auto& c=crews[0];
 if(!spawnGetaway(plan.center,plan.h,c.vehicle))return false;
 SET_ENTITY_AS_MISSION_ENTITY(c.vehicle,TRUE,TRUE);
 SET_ENTITY_VISIBLE(c.vehicle,TRUE);
 auto& dealer=c.group[0];
 if(!spawnPerson(plan.spots[0],plan.h,dealer,c.vehicle,false,0,true)||!live(c.vehicle))return false;
 if(!equipSuspect(dealer,incident,pedRandom)||!live(c.vehicle)||!live(dealer))return false;
 SET_PED_INTO_VEHICLE(dealer,c.vehicle,-1);
 WAIT(0);
 if(!live(c.vehicle)||!live(dealer)||GET_PED_IN_VEHICLE_SEAT(c.vehicle,-1)!=dealer)return false;
 if(!spawnPerson(plan.spots[1],plan.h,c.civilian,{},true,0,true)||!live(dealer)||!live(c.vehicle)||
    GET_PED_IN_VEHICLE_SEAT(c.vehicle,-1)!=dealer||distanceTo(pos(c.civilian),pos(dealer))>4.f)return false;
 TASK::TASK_TURN_PED_TO_FACE_ENTITY(c.civilian,dealer,120000,0,0,0);
 SET_PED_KEEP_TASK(dealer,TRUE);
 c.thefts[0].car=c.vehicle;
 c.thefts[0].roll.decided=true;
 crewCount=1;
 return true;
}
void parkMeetupCars(V center){
 float a=heading*.017453293f,x=cosf(a),y=sinf(a);
 float side=(center.x-goal.x)*x+(center.y-goal.y)*y<0?-1.f:1.f;
 int parked=0;
 // Try both ends of the group first. Skip blocked spaces without losing the call.
 for(float along:{7.f,-7.f,14.f,-14.f}){
    if(parked>=meetupCars(crewCount))break;
    for(float curb:{3.5f,2.f,5.f}){
       if(cancelRequested()||!live(owner))return;
       V at{goal.x+side*curb*x-along*y,goal.y+side*curb*y+along*x,goal.z};
       if(distanceTo(at,center)>19.f)continue;
       if(nativeExists(0x9CE61954D5D63565ull)){
          alignas(16) float z[4]{};alignas(16) V normal{};
          at.z+=2.f;
          if(!MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(at,Any(z),Any(&normal))||
             !streetFloor(z[0],goal.z,normal.z))continue;
          at.z=z[0];
       }
       V body=at;body.z+=.8f;
       if(indoors(body)||distanceTo(at,pos(owner))<6.f||
          (nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(at,5.f,0,70))))continue;
       bool clearSpace=true;
       for(int j=0;j<crewCount;j++){
          auto e=crews[j].group[0];
          if(!live(e)||distanceTo(at,pos(e))<4.5f)clearSpace=false;
       }
       if(!clearSpace)continue;
       auto& car=crews[parked].vehicle;
       if(!spawnGetaway(at,heading,car))return;
       SET_ENTITY_AS_MISSION_ENTITY(car,TRUE,TRUE);
       SET_ENTITY_VISIBLE(car,TRUE);
       if(nativeExists(0xF8A2AA2669087595ull))SET_VEHICLE_DOORS_LOCKED(car,1);
       ++parked;
       break;
    }
 }
 char info[80];sprintf_s(info,"VehicleMissions: meetup parked cars=%d",parked);logLine(info);
}
bool stageDrugDeal(){
 DealLayout plan;
 if(!planDeal(plan)){
    bool retry=outdoorRetry.failed(now(),distanceTo(pos(owner),goal));
    char msg[140];sprintf_s(msg,"VehicleMissions: %s ground check %d at %.0f m - %s",
       dealName(),outdoorRetry.attempts,distanceTo(pos(owner),goal),retry?"retry on approach":"no valid layout");
    logLine(msg);return retry;
 }
 if(deal==DealScene::Driver){
    if(!stageDealerCar(plan))return false;
 }else{
    int count=dealSize;
    V center=plan.center;
    for(int j=0;j<count;j++){
       V spot=plan.spots[j];
       auto& e=crews[j].group[0];
       if(!spawnPerson(spot,heading,e,{},false,0,true)||!equipSuspect(e,incident,pedRandom))return false;
       SET_PED_KEEP_TASK(e,TRUE);
       if(count>1)TASK::TASK_TURN_PED_TO_FACE_COORD(e,center,120000);
       else TASK::TASK_STAND_STILL(e,-1);
       ++crewCount;
    }
    if(deal==DealScene::Meetup)parkMeetupCars(center);
 }
 if(!live(owner)||cancelRequested())return false;
 target=crews[0].group[0];phase=Chase;started=now();limit=120000;
 mark(pos(target),callName());
 char msg[112];sprintf_s(msg,"VehicleMissions: drug deal | %s | suspects=%d",dealName(),crewCount);
 logLine(msg);
 return true;
}

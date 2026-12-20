#include "people.h"
bool renderable(Ped e){
 return live(e)&&IS_ENTITY_VISIBLE(e)&&(!nativeExists(0x273014C35F437051ull)||IS_PED_READY_TO_RENDER(e));
}
// Only used for mission-created police civilians. Never touch ambient pedestrians.
void guardCivilian(Ped e,bool spawning=false){
 if(!live(e)||IS_PED_A_PLAYER(e))return;
 if(spawning)SET_PED_COMBAT_ATTRIBUTES(e,134,FALSE);
 alignas(16) uint64_t out[2]{};
 WEAPON::GET_CURRENT_PED_WEAPON(e,Any(out),0,FALSE);
 Hash weapon=Hash(out[0]);
 bool melee=incident==Incident::Brawl&&weapon&&weapon!=fists&&
    nativeExists(0x2BDFBF256A6C7C23ull)&&WEAPON::IS_WEAPON_MELEE_WEAPON(weapon);
 bool armed=!civilianWeaponAllowed(incident,weapon,melee)||
    ((!weapon||holdingHostages())&&nativeExists(0xF5C1568E3496F097ull)&&WEAPON::IS_PED_ARMED(e,7));
 if(armed&&nativeExists(0x1AFD2C98310B39A2ull)){
    auto item=WEAPON::MAKE_PED_DROP_WEAPON(e,TRUE,0,FALSE,FALSE);
    if(exists(item)&&IS_ENTITY_AN_OBJECT(item))OBJECT::DELETE_OBJECT(Any(&item));
 }
 if(armed||(spawning&&!melee))WEAPON::SET_CURRENT_PED_WEAPON(e,fists,TRUE,0,FALSE,FALSE,0);
}
// Ambient models can arrive with a holstered weapon even if fists are selected.
// Only inspect newly created captives, never a player or street bystander.
bool unarmedCaptive(Ped e){
 if(!live(e)||IS_PED_A_PLAYER(e))return false;
 alignas(16) uint64_t held[2]{};
 WEAPON::GET_CURRENT_PED_WEAPON(e,Any(held),0,FALSE);
 bool armed=nativeExists(0xF5C1568E3496F097ull)&&WEAPON::IS_PED_ARMED(e,7);
 bool gun=false;
 if(nativeExists(0x7477751D7B7C1671ull)&&nativeExists(0x114246A28FA41D68ull)){
    Hash best=WEAPON::GET_BEST_PED_WEAPON(e,FALSE,FALSE);
    gun=best&&best!=fists&&WEAPON::IS_WEAPON_A_GUN(best);
 }
 for(auto w:vehicleGuns)if(WEAPON::HAS_PED_GOT_WEAPON(e,w,0,FALSE)){gun=true;break;}
 for(auto w:explosiveWeapons)if(WEAPON::HAS_PED_GOT_WEAPON(e,w,0,FALSE)){gun=true;break;}
 return hostageClear(Hash(held[0]),armed,gun);
}
bool spawnScenePed(uint64_t& id,V at,float h,Ped& e,bool captive){
 if(!captive)return spawnPed(id,at,h,&e)&&live(e);
 for(int attempt=0;attempt<5;attempt++){
    if(cancelRequested()||!live(owner))return false;
    if(attempt)id=modelKey(civilians[riders.next(pedRandom)]);
    if(!spawnPed(id,at,h,&e)||!live(e))return false;
    if(IS_PED_A_PLAYER(e))return false;
    SET_ENTITY_AS_MISSION_ENTITY(e,TRUE,TRUE);
    SET_ENTITY_VISIBLE(e,FALSE);
    SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e,TRUE);
    protectCaptive(e,true);
    guardCivilian(e,true);
    for(int frame=0;frame<3;frame++)WAIT(0);
    if(unarmedCaptive(e)){
       logLine("VehicleMissions: unarmed hostage inventory verified");
       return true;
    }
    logLine("VehicleMissions: rejected armed or invalid hostage candidate");
    if(exists(e)&&!IS_PED_A_PLAYER(e))DELETE_PED(Any(&e));
    e={};
 }
 return false;
}
// Search near road height, below awnings and overhead walkways.
// Sweep across the standing volume from outside in both axes. Include map
// collision and objects (doors), excluding peds and vehicles.
bool footClear(V floor){
 if(!nativeExists(0x5CE1AA79C886F927ull)||!nativeExists(0xAEF704E212175383ull))return true;
 for(int i=0;i<8;++i){
    float angle=(i%4)*.78539816f,dx=.82f*cosf(angle),dy=.82f*sinf(angle);
    float z=floor.z+(i<4?.65f:1.42f);
    V a{floor.x-dx,floor.y-dy,z},b{floor.x+dx,floor.y+dy,z};
    int ray=SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(a,b,17,{},0);
    if(!ray)return false;
    alignas(16) int hit[4]{};
    alignas(16) V point{},normal{};
    alignas(16) Entity object{};
    if(SHAPETEST::GET_SHAPE_TEST_RESULT(ray,Any(hit),Any(&point),Any(&normal),Any(&object),FALSE)!=2||hit[0])return false;
 }
 return true;
}
// Trace from the intended level, never from above the building. Ignore
// characters and traffic. Both a floor and an unobstructed standing volume
// are required, even when the navigation mesh supplied a safe point.
bool policeRay(V a,V b,int flags,bool wantHit,V& point,V& normal){
 if(!nativeExists(0x5CE1AA79C886F927ull)||!nativeExists(0xAEF704E212175383ull))return false;
 int ray=SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(a,b,flags,{},0);
 if(!ray)return false;
 alignas(16) int hit[4]{};
 alignas(16) Entity object{};
 return SHAPETEST::GET_SHAPE_TEST_RESULT(ray,Any(hit),Any(&point),Any(&normal),Any(&object),FALSE)==2&&
    (hit[0]!=0)==wantHit;
}
bool policeFloor(V& q,float reference,int room){
 V a{q.x,q.y,reference+.9f},b{q.x,q.y,reference-1.65f};
 alignas(16) V point{},normal{};
 if(!policeRay(a,b,1,true,point,normal)||!suspectSupport(point.z,reference,normal.z,room>0))return false;
 V floor{q.x,q.y,point.z};
 if(!nativeExists(0xA3B96F8F322C9361ull))return false;
 for(float height:{.25f,.95f,1.75f}){
    V sample=floor;sample.z+=height;
    if(INTERIOR::GET_INTERIOR_AT_COORDS(sample)!=room)return false;
 }
 if(!room){
    if(run.job!=Police||incident!=Incident::Prison||manhunt){
       V road{};
       if(!MissionDirections::snap(floor,road)||
          !suspectStreetLevel(floor.z,road.z,std::hypot(floor.x-road.x,floor.y-road.y)))return false;
    }
    alignas(16) float water[4]{};
    if(nativeExists(0x5D9D3FC0230C96F5ull)&&WATER::GET_WATER_HEIGHT_NO_WAVES(a,Any(water))&&water[0]>=floor.z)return false;
 }
 // Check the full height at the center and both shoulders, including doors and props.
 for(float dx:{0.f,-.24f,.24f}){
    a={floor.x+dx,floor.y,floor.z+.17f};b=a;b.z=floor.z+2.02f;
    if(!policeRay(a,b,17,false,point,normal))return false;
 }
 if(!footClear(floor))return false;
 q=floor;return true;
}
bool groundedActor(Ped e,V floor,int room){
 if(!live(e))return false;
 V actual=pos(e);
 if(!standingOnFloor(actual.z,floor.z)||std::hypot(actual.x-floor.x,actual.y-floor.y)>.85f||
    (nativeExists(0xB68DFF497791C813ull)&&IS_ENTITY_IN_AIR(e))||
    (nativeExists(0x53BB98DC221A3EDAull)&&IS_ENTITY_IN_WATER(e)))return false;
 V under{actual.x,actual.y,floor.z};
 return policeFloor(under,floor.z,room)&&fabsf(under.z-floor.z)<=.25f&&standingOnFloor(actual.z,under.z);
}
bool streetSpawnFloor(V& at,Vehicle avoid,bool exact=false){
 const V origin=at;
 const bool probeGround=nativeExists(0x9CE61954D5D63565ull);
 if(nativeExists(0x9D5FCC36F5C8DF0Eull))STREAMING::REQUEST_COLLISION_AT_COORD(origin);
 for(int i=exact?1:0;i<(exact?2:10);i++){
    V q=origin;
    if(i==0){
       // Keep the meetup ring and the buyer at the window instead of snapping
       // the whole scene to the same pedestrian node.
       if(run.job==Police&&incident==Incident::DrugDeal)continue;
       alignas(16) V safe{};
       if(!PATHFIND::GET_SAFE_COORD_FOR_PED(origin,1,Any(&safe),0)||distanceTo(origin,safe)>5.f)continue;
       q.x=safe.x;q.y=safe.y;
    }else if(i>1){
       float a=(i-2)*.78539816f;
       q.x+=1.8f*cosf(a);q.y+=1.8f*sinf(a);
    }
    if(exists(avoid)&&distanceTo(pos(avoid),q)<2.5f)continue;
    if(run.job==Police){
       if(!policeFloor(q,origin.z,0))continue;
    }else if(probeGround){
       alignas(16) float z[4]{};alignas(16) V normal{};
       V probe=q;probe.z+=1.6f;
       if(!MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(probe,Any(z),Any(&normal))||
          !streetFloor(z[0],origin.z,normal.z))continue;
       q.z=z[0];
    }
    V torso=q;torso.z+=.95f;
    if(indoors(torso))continue;
    if(run.job==Police&&incident==Incident::DrugDeal){
       bool occupied=false;
       for(int j=0;j<crewCount;j++)if(live(crews[j].group[0])){
          V other=pos(crews[j].group[0]);
          if(std::hypot(q.x-other.x,q.y-other.y)<1.25f)occupied=true;
       }
       if(occupied)continue;
    }
    at=q;return true;
 }
 return false;
}
bool spawnPerson(V at,float heading,Ped& actor,Vehicle avoid={},bool civilian=false,int lobby=0,bool floorChecked=false,bool keepCandidate=false){
 const bool onFoot=!lobby&&(run.job==Police||((run.job==Fire||run.job==Medic)&&floorChecked));
 if(onFoot){
    if(!floorChecked&&!streetSpawnFloor(at,avoid)){
       logLine("VehicleMissions: no walkable street floor near scene");return false;
    }
 }else{
 alignas(16) V safe{},normal{};
 if(!lobby&&run.job!=Bus&&PATHFIND::GET_SAFE_COORD_FOR_PED(at,1,Any(&safe),0)&&distanceTo(at,safe)<12&&
    (!exists(avoid)||distanceTo(pos(avoid),safe)>3))at=safe;
 alignas(16) float height[4]{};
 V probe=at;probe.z+=4;
 if(!lobby&&nativeExists(0x9CE61954D5D63565ull)&&MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(probe,Any(height),Any(&normal))&&fabsf(height[0]-at.z)<4)at.z=height[0];
 at.z+=.25f;
 }
 bool police=run.job==Police&&!civilian;
 if(police&&onFoot&&floorChecked&&!policeFloor(at,at.z,0))return false;
 bool prisoner=police&&incident==Incident::Prison;
 unsigned first=prisoner?std::uniform_int_distribution<unsigned>(0,1)(pedRandom):0u;
 for(unsigned i=0;i<(police?4u:7u);i++){
    if(cancelRequested()||!live(owner)||(run.job!=Police&&run.job!=Courier&&driverCar(owner)!=service))return false;
    auto id=prisoner?modelKey(prisonerModel(first,i)):police?modelKey(suspects[offenders.next(pedRandom)]):
       modelKey(civilians[riders.next(pedRandom)]);
    actor={};
    if(spawnScenePed(id,at,heading,actor,run.job==Police&&civilian&&holdingHostages())){
       if(prisoner)logLine((first+i)&1u?"VehicleMissions: inmate s_f_x_aa_prisoner_00":"VehicleMissions: inmate s_m_x_aa_prisoner_00");
       SET_ENTITY_AS_MISSION_ENTITY(actor,TRUE,TRUE);
       if(run.job==Police&&civilian){
          if(holdingHostages())protectCaptive(actor,true);
          guardCivilian(actor,true);
       }
       SET_ENTITY_VISIBLE(actor,TRUE);
       SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(actor,TRUE);
       if(onFoot&&nativeExists(0x12B7F8D164611CE5ull))SET_ENTITY_LOAD_COLLISION_FLAG(actor,TRUE);
       bool corrected=false;
       unsigned start=now();
       do{
          WAIT(0);
          if(cancelRequested()||!live(owner)||(run.job!=Police&&run.job!=Courier&&driverCar(owner)!=service))return false;
          if(!live(actor))break;
          if(onFoot){
             if(now()-start<250)continue;
             V actual=pos(actor);
             if(!standingOnFloor(actual.z,at.z)||std::hypot(actual.x-at.x,actual.y-at.y)>1.5f||
                (police&&!groundedActor(actor,at,0))){
                if(!corrected&&now()-start>=450&&nativeExists(0x53E25C7ADC65CCAEull)){
                   V standing=at;
                   if(police&&!policeFloor(standing,at.z,0))break;
                   standing.z+=.95f;
                   SET_ENTITY_COORDS_NO_OFFSET(actor,standing,FALSE,FALSE,FALSE,0.f);
                   corrected=true;
                   logLine("VehicleMissions: adjusted street actor to ground height");
                }
                continue;
             }
          }
          if((renderable(actor)||(run.job==Police&&distanceTo(pos(owner),at)>60&&now()-start>=250))&&IS_PED_HUMAN(actor)&&(!lobby||(INTERIOR::GET_INTERIOR_FROM_ENTITY(actor)==lobby&&distanceTo(pos(actor),at)<1.8f))&&distanceTo(at,pos(actor))<12&&fabsf(at.z-pos(actor).z)<3){
             char info[120];sprintf_s(info,"VehicleMissions: ped %llX ready at %.1f %.1f %.1f",id,at.x,at.y,at.z);logLine(info);
             if(run.job==Police&&civilian)guardCivilian(actor);
             if(run.job==Courier||transport(run.job))TASK::TASK_STAND_STILL(actor,-1);
             return true;
          }
          SET_ENTITY_VISIBLE(actor,TRUE);
       }while(now()-start<2200);
    }
    char msg[140];sprintf_s(msg,"VehicleMissions: ped %llX rejected or unrendered at %.1f %.1f %.1f",id,at.x,at.y,at.z);logLine(msg);
    if(onFoot&&live(actor)){
       if(police&&!keepCandidate&&!IS_PED_A_PLAYER(actor)){DELETE_PED(Any(&actor));actor={};}
       return false;
    }
    if(run.job==Police){
       if(civilian&&holdingHostages())protectCaptive(actor,false);
       retainSceneEntity(actor);actor={};
    }
    else if(exists(actor)&&!IS_PED_A_PLAYER(actor))DELETE_PED(Any(&actor));
 }
 return false;
}
float heading;
bool waterModel(uint64_t id){
 static const uint64_t water[]={modelKey("cretacean"),modelKey("fortune"),modelKey("hemming"),modelKey("inflatableflamingo"),modelKey("inflatabletowring"),modelKey("kayak"),modelKey("marquis"),modelKey("bombora"),modelKey("dinghy"),modelKey("lurepredator"),modelKey("skivvy"),modelKey("tao"),modelKey("blade500"),modelKey("clarion"),modelKey("nepa"),modelKey("rhode"),modelKey("speeder700gt"),modelKey("squalo"),modelKey("azure"),modelKey("seashark"),modelKey("sedna"),modelKey("airgator"),modelKey("seacab"),modelKey("flatdeck"),modelKey("pontoon"),modelKey("calder"),modelKey("dibnah"),modelKey("seaenchantress"),modelKey("shasa"),modelKey("torlan"),modelKey("yakuruna"),modelKey("coastguard"),modelKey("seasparrow"),modelKey("dodo")};
 for(auto key:water)if(id==key||id==uint32_t(key))return true;
 return false;
}
bool spawnGetaway(V at,float h,Vehicle& ride){
 for(int i=0;i<5;i++){
    if(cancelRequested()||!live(owner))return false;
    auto name=i==4?"allander":getawayCars[getawayBag.next(pedRandom)];
    ride={};
    if(waterModel(modelKey(name)))continue;
    if(spawnVehicle(modelKey(name),at,h,&ride)&&live(ride)){
       char info[96];sprintf_s(info,"VehicleMissions: getaway model %s",name);logLine(info);
       return true;
    }
    if(exists(ride))return false;
 }
 return false;
}
#include "incidents.h"
#include "routes.h"
#include "convoy.h"
#include "fire.h"
bool policeReady(){
 const bool foot=incident!=Incident::Pursuit;
 const bool interior=foot&&interiorCall(layoutCall())&&!exteriorOnly;
 float gap=distanceTo(pos(owner),interior?branch:goal);
 if(foot&&gap>policePreloadRange){footPreload.stop();return false;}
 if(!foot&&gap>600.f)return false;
 // Warm up the site before the actor threshold, including elevated store pins.
 if(interior)alignStoreHeight();
 V point=interior?branch:goal;
 gap=distanceTo(pos(owner),point);
 if(nativeExists(0x9D5FCC36F5C8DF0Eull))STREAMING::REQUEST_COLLISION_AT_COORD(point);
 if(foot){
    if(nativeExists(0xAF2E76B07C5728E9ull))STREAMING::REQUEST_ADDITIONAL_COLLISION_AT_COORD(point);
    footPreload.update(point,gap);
 }
 int room=interior?storeRoom(point):0;
 if(room>0&&!pinnedBank&&nativeExists(0x4097FE9742C2CC15ull)&&nativeExists(0x7EB09FAAF802E5F4ull)){
    INTERIOR::PIN_INTERIOR_IN_MEMORY(room);
    pinnedBank=room;
 }
 if(!stagePolice(incident,gap,true))return false;
 if(outdoorRetry.attempts&&!outdoorRetry.ready(now(),gap))return false;
 if(exteriorOnly)return true;
 if(interior){
    if(!storeRetry.ready(now(),gap))return false;
    // The surrounding district can still be streaming after the shop is usable.
    // bankLayout and placeInteriorActor validate the actual floor and each ped.
    bool ready=room>0&&(!nativeExists(0x2BA240376BEA9F2Dull)||INTERIOR::IS_INTERIOR_READY(room));
    return stagePolice(layoutCall(),gap,ready);
 }
 if(foot&&gap>35.f&&nativeExists(0xEC63BA54940423B9ull)&&!HAS_COLLISION_LOADED_AROUND_POSITION(point)){
    // A local ground hit is enough to start the existing per-spawn safety checks.
    alignas(16) float z[4]{};alignas(16) V normal{};
    V probe=point;probe.z+=2.f;
    if(!nativeExists(0x9CE61954D5D63565ull)||
       !MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(probe,Any(z),Any(&normal))||
       !streetFloor(z[0],point.z,normal.z))return false;
 }
 return true;
}
bool startPoliceScene(){
 footPreload.stop();
 if(cancelRequested()||!live(owner))return false;
 char msg[112];sprintf_s(msg,"VehicleMissions: staging %s at %.0f m",callName(),distanceTo(pos(owner),goal));logLine(msg);
 auto requested=incident;
 bool ok=incident==Incident::Pursuit?startChase(goal,heading):startStreet();
 if(!ok&&requested==Incident::AutoTheft&&!cancelRequested()&&live(owner)){
    for(auto& c:crews){
       if(exists(c.civilian)&&!IS_PED_A_PLAYER(c.civilian))DELETE_PED(Any(&c.civilian));
       if(exists(c.vehicle)&&!GET_PED_IN_VEHICLE_SEAT(c.vehicle,-1).valid()&&
          GET_VEHICLE_PED_IS_USING(owner,FALSE)!=c.vehicle&&GET_VEHICLE_PED_IS_ENTERING(owner,FALSE)!=c.vehicle)
          DELETE_VEHICLE(Any(&c.vehicle));
       discardBankPair(c);
    }
    crewCount=0;target={};
    float gap=distanceTo(pos(owner),goal);
    if(retryTheft(outdoorRetry,now(),gap)){
       logLine("VehicleMissions: retrying vehicle theft on approach");
       return true;
    }
 }
 if(!ok&&outdoorPairs&&!cancelRequested()&&live(owner)){
    // Preserve all assigned roles until the same dispatch succeeds or ends.
    crewCount=0;target={};
    if(outdoorRetry.failed(now(),distanceTo(pos(owner),goal))){
       logLine("VehicleMissions: retaining dispatch for a wider exterior retry");
       return true;
    }
 }
 if(!ok&&!cancelRequested()&&live(owner)){
    // A missing road or unusable spawn at a named site must not forfeit the run.
    if(interiorCall(layoutCall())&&robberySite)unavailableStores.push_back(robberySite);
    clear();
    notifyPlayer("Scene blocked - dispatch redirecting patrol");
    return true;
 }
 return ok;
}
struct MedicalPickup {
 const char* call;
 int healthPercent;
 float lateral,forward;
};
constexpr MedicalPickup medicalCalls[]={
 {"Fall | Help the patient up",65,0,0},
 {"Assault | Reassure the victim",55,1,2},
 {"Heat exhaustion | Collect the patient",72,0,-2},
 {"Road accident | Collect the injured pedestrian",48,-1,3},
 {"Ankle injury | Assist the limping patient",82,1,-3},
 {"Panic attack | Approach the distressed patient",90,2,1}
};
ShuffleBag<std::size(medicalCalls)> medicalBag;
size_t medicalCase=0;
bool medicalCalm=false;
void medicalProps(Ped e){
 V at=pos(e);
 float a=heading*.017453293f;
 if(medicalCase==3){
    V q{goal.x-7.f*sinf(a),goal.y+7.f*cosf(a),goal.z};
    if(streetSpawnFloor(q,{},true)&&distanceTo(q,pos(service))>8.f&&distanceTo(q,at)>4.f&&
       nativeExists(0xC9BAE7E4AD0BA2FCull)&&!exists(GET_CLOSEST_VEHICLE(q,5.f,0,70))&&
       spawnVehicle(modelKey("allander"),q,heading+30.f,&wreck)&&live(wreck)){
       SET_ENTITY_AS_MISSION_ENTITY(wreck,TRUE,TRUE);
       SET_VEHICLE_HANDBRAKE(wreck,TRUE);
       if(nativeExists(0x74B9AB107423A466ull))SET_VEHICLE_ENGINE_HEALTH(wreck,220.f);
    }
 }else if(medicalCase==0||medicalCase==2){
    V q{at.x-2.f*sinf(a),at.y+2.f*cosf(a),at.z-.9f};
    if(streetSpawnFloor(q,{},true)&&spawnPerson(q,heading,medicWitness,{},true,0,true)&&live(medicWitness)){
       if(medicalCase==0)TASK::TASK_TURN_PED_TO_FACE_ENTITY(medicWitness,e,60000,0,0,0);
       else TASK::TASK_TURN_PED_TO_FACE_ENTITY(medicWitness,service,60000,0,0,0);
    }
 }
}
void patientPose(Ped e){
 auto& call=medicalCalls[medicalCase];
 SET_ENTITY_HEALTH(e,std::max(1,GET_ENTITY_HEALTH(e)*call.healthPercent/100),{},0,0);
 if((medicalCase==0||medicalCase==3||medicalCase==4)&&nativeExists(0xA7167B7E74C34F7Eull))
    PED::_FAKE_SET_PED_LOCO_INJURED(e,TRUE,1.f);
 if((medicalCase==1||medicalCase==5)&&nativeExists(0x716F71EAC14E0161ull))
    TASK::TASK_COWER(e,60000,{},0);
 else if(medicalCase==4)TASK::TASK_GO_TO_ENTITY(e,service,12000,6.f,1.f);
 else TASK::TASK_STAND_STILL(e,60000);
}
V medicalOrigin{};
unsigned patientMissingSince=0;
int medicalAttempts=0;
bool patientRendered(){
 return renderable(actor)&&(!nativeExists(0xB050D415E44AFE9Dull)||GET_ENTITY_ALPHA(actor)>0);
}
bool placePatient(V at){
 while(medicalAttempts<=patientRetries){
    if(cancelRequested()||!live(owner)||driverCar(owner)!=service|| (exists(actor)&&!live(actor)))return false;
    int attempt=medicalAttempts++;
    if(attempt){
       logLine("VehicleMissions: retrying patient at alternate curb");
       if(nativeExists(0x9D5FCC36F5C8DF0Eull))STREAMING::REQUEST_COLLISION_AT_COORD(medicalOrigin);
       WAIT(150);
       if(cancelRequested()||driverCar(owner)!=service)return false;
    }
    for(int i=0;i<8;i++){
       V q=at;
       if(i||attempt){
          float a=heading*.017453293f+((i+attempt)%8)*.78539816f;
          float r=6.f+2.f*attempt;
          V probe{medicalOrigin.x+r*cosf(a),medicalOrigin.y+r*sinf(a),medicalOrigin.z};
          alignas(16) V safe{};
          if(!PATHFIND::GET_SAFE_COORD_FOR_PED(probe,1,Any(&safe),0)||distanceTo(safe,probe)>6.f||
             fabsf(safe.z-medicalOrigin.z)>2.5f)continue;
          q=safe;
       }
       if(distanceTo(q,pos(service))<3.f||!policeFloor(q,medicalOrigin.z,0))continue;
       if(!exists(actor))actor={};
       if(placeOutside(actor,true,q)&&patientRendered()&&groundedActor(actor,q,0)){
          patientMissingSince=0;medicalCalm=false;
          target=actor;patientPose(actor);
          if(!attempt)medicalProps(actor);
          if(cancelRequested()||!live(owner)||!live(actor))return false;
          phase=Pickup;mark(pos(actor),medicalCalls[medicalCase].call);
          return true;
       }
       break;
    }
 }
 if(cancelRequested()||!live(owner)||driverCar(owner)!=service||(exists(actor)&&!live(actor)))return false;
 // As with police, a blocked scene never consumes a patient or awards money.
 clear();
 notifyPlayer("Pickup blocked - dispatch assigning another patient");
 return true;
}
bool dispatch(){
 if(run.job==Police){
    auto site=selectCall(pos(service));
    if(incident==Incident::Pursuit){
       V at{};
       if(!dispatchRoad(pos(service),at))return false;
       mark(at,"Intercept the suspect");limit=travelTime(distanceTo(pos(service),at))+15000;
       started=now();phase=EnRoute;
    }else if(!streetDispatch(site))return false;
    // Count each assigned call once, even when cancelled before arrival.
    dispatchHistory.remember(incident);
    if(incident==Incident::Prison){
       logLine(instruction);
       missionPanel(run,names[Police],instruction,(limit+999)/1000);
       return true;
    }
    return !policeReady()||startPoliceScene();
 }
 if(transport(run.job)||run.job==Courier){
    auto here=pos(service);
    if(!run.batch){
       run.batch=std::uniform_int_distribution<int>(run.job==Courier?1:2,3)(pedRandom);
       levelOrigin=here;stopCount=0;
    }
    V stop{};const char* label=nullptr;
    if(!routeStop(here,true,stop,label))return false;
    phase=run.job==Courier?Restaurant:EnRoute;
    if(run.job==Medic){
       medicalCase=medicalBag.next(pedRandom);medicalCalm=false;medicalAttempts=0;patientMissingSince=0;
       static char text[180];sprintf_s(text,"%s | %s",medicalCalls[medicalCase].call,label);
       label=text;
    }
    mark(stop,label);started=now();limit=travelTime(distanceTo(here,goal));
    return true;
 }

 return run.job==Fire&&dispatchFire();
}
bool arrive(){
 if(run.job==Police)return startPoliceScene();
 if(run.job==Fire)return startFireScene();
 V at=waitingArea(goal,heading);
 if(run.job==Medic){
    const auto& m=medicalCalls[medicalCase];float a=heading*.017453293f;
    V q{at.x+m.lateral*cosf(a)-m.forward*sinf(a),at.y+m.lateral*sinf(a)+m.forward*cosf(a),at.z};
    if(!indoors(q))at=q;
    medicalOrigin=goal;
    return placePatient(at);
 }
 if(!spawnPerson(at,heading,actor))return false;
 if(run.job==Courier){
    customerSpot=at;handoff={};replacements=0;
    target=actor;phase=Handoff;mark(pos(actor),"Stop within 6m facing the customer");return true;
 }
 if(transport(run.job)){
    int seats=GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(service);
    int available=busSeats.scan(seats,[&](int index){return IS_VEHICLE_SEAT_FREE(service,index);});
    int wanted=std::min(available,run.quota()-run.done)-1;
    for(int i=0;i<wanted;i++){
       V offset=at;
       {
          float rad=heading*.017453293f;
          // Spread the queue along the curb on either side of the first rider.
          float step=(i%2?-1.f:1.f)*(1+i/2)*1.25f;
          offset.x-=sinf(rad)*step;offset.y+=cosf(rad)*step;
          if(indoors(offset))offset=at;
       }
       if(!spawnPerson(offset,heading,extra[i])){
          if(exists(extra[i]))DELETE_PED(Any(&extra[i]));
          if(cancelRequested()||!live(owner))return false;
          break;
       }
       ++countExtra;
    }
 }
 target=actor;

 phase=Pickup;
 if(run.job==Bus)mark(goal,"Stop within 16m for boarding");
 else mark(pos(actor),"Stop beside the passenger");
 return true;
}


bool replaceCustomer(){
 if(replacements>=3)return false;
 if(exists(actor)){
    if(IS_PED_A_PLAYER(actor))return false;
    DELETE_PED(Any(&actor));
 }
 ++replacements;
 V spot=customerSpot;
 spot.x+=(replacements%2?1.f:-1.f)*(2+replacements);
 spot.y+=replacements;
 logLine("VehicleMissions: retrying customer placement");
 if(!spawnPerson(spot,heading,actor))return false;
 handoff={};target=actor;
 mark(pos(actor),"Stop within 6m facing the customer");
 nextNotice=0;return true;
}

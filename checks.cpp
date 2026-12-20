#include "gps.h"
bool verifyGps(){
 missionGps::Request request;
 int calls=0;
 request.submit(-203,415,7,[&](bool init,uintptr_t* cell){
    if(*cell!=reinterpret_cast<uintptr_t>(request.bytes))return;
    if(init){request.bytes[32]=47;++calls;}
    else{
       uint32_t slot=0,color=0;
       const uint64_t** header=nullptr;
       std::memcpy(&slot,request.bytes+8,4);std::memcpy(&color,request.bytes+28,4);
       std::memcpy(&header,request.bytes+48,8);
       if(slot==2&&color==missionGps::pink&&request.bytes[32]==47&&header==&request.target.type&&
          request.target.x==-203&&request.target.y==415&&request.target.z==7&&
          !request.target.entity[0]&&!request.target.entity[1])++calls;
    }
 });
 if(missionGps::freeSlot([](int n){return n!=1;})!=1||missionGps::freeSlot([](int){return false;})!=2||
    missionGps::freeSlot([](int n){return n<4;})!=4||
    missionGps::freeSlot([](int){return true;})!=-1)return false;
 missionGps::Request tracking;
 tracking.submit(3,4,5,[](bool,uintptr_t*){},0x123456789abcdef0ull,0xfedcba9876543210ull,4);
 int chosenSlot=0;std::memcpy(&chosenSlot,tracking.bytes+8,4);
 if(chosenSlot!=4)return false;
 if(tracking.target.entity[0]!=0x123456789abcdef0ull||tracking.target.entity[1]!=0xfedcba9876543210ull)return false;
 if(missionGps::changed(true,true,500)||!missionGps::changed(false,true,0)||
    !missionGps::changed(true,false,23)||missionGps::changed(true,false,1))return false;
 missionGps::RouteHealth health;
 if(health.retry(0,false,false,true,100)||health.retry(1200,false,false,true,100)||
    !health.retry(1250,false,false,true,100)||health.retry(1300,true,false,true,100))return false;
 if(health.retry(2000,false,true,true,100)||health.retry(9999,false,true,true,100)||
    !health.retry(10000,false,true,true,100)||health.retry(11000,false,false,true,10)||
    health.retry(20000,false,false,false,100))return false;
 return calls==2&&missionGps::shouldStart(false,false,false,false,344)&&
   !missionGps::shouldStart(false,true,false,false,344)&&!missionGps::shouldStart(false,false,true,false,344)&&
   !missionGps::shouldStart(false,false,false,false,10);
}
#include "street.h"
#include "core.h"
#include <sstream>
#include <iostream>
#define CHECK(x) if(!(x)) return __LINE__
int main(){
 {
    PaySettings pay;
    for(Job j:{Police,Medic,Taxi,Courier,Bus}){
       pay.rates[j]={100+j,15,75};
       Run sample{j,3,0,2};
       CHECK(sample.payout(0,pay)==145+j);
       sample.done=1;
       CHECK(sample.payout(0,pay)==220+j);
    }
    pay.early=80;pay.earlySeconds=30;
    Run order{Courier,3,1,2};
    CHECK(order.payout(30000,pay)==305&&order.payout(29999,pay)==225);
    pay.rates[Courier]={0,0,0};pay.early=0;
    CHECK(order.payout(80000,pay)==0);
    CHECK(takedownReward(false,true,true,17)==17&&takedownReward(true,true,true,17)==0);
    CHECK(payValue("-5",9)==9&&payValue("bad",9)==9&&payValue("",9)==9&&payValue("0",9)==0);
    CHECK(payValue("1000001",9)==9&&payValue("1000000",9)==1000000);
    pay.rates[Courier].multiplier=1000000;order.level=3000;
    CHECK(order.payout(0,pay)==3000000000LL);
 }

 CHECK(!releasedJob(Off)&&!releasedJob(Fire)&&!releasedJob(7));
 CHECK(releasedJob(Police)&&releasedJob(Medic)&&releasedJob(Taxi)&&releasedJob(Bus)&&releasedJob(Courier));
 CHECK(boundedSetting(-1,8)==1&&boundedSetting(5,8)==5&&boundedSetting(99,8)==8);
 CHECK(buildingRetryRange(1)==40.f&&buildingRetryRange(2)==25.f);
 CHECK(facadeElevation(8.f,10.92f,1)>12.f&&facadeElevation(8.f,10.92f,0)<10.f);
 for(auto plan:firePlans){
    auto single=singleFacadePlan(plan);
    if(plan.site==FireSite::Hotel)CHECK(single.count==2&&single.steps[1]==FireTask::Rescue);
    else if(plan.site==FireSite::Shop)CHECK(single.count==1&&single.steps[0]==FireTask::Hotspot);
    else CHECK(single.count==plan.count);
 }
 CHECK(forestAccess(3,1200,false)&&!forestAccess(36,1200,false));
 CHECK(!forestAccess(3,1200,true)&&!forestAccess(3,2001,false));
 CHECK(wallRetryOffset(1)==0.f&&wallRetryOffset(2)>0.f&&wallRetryOffset(3)<0.f);
 for(unsigned i=1;i<=3;i++)CHECK(.18f+wallRetryOffset(i)>0.f&&std::abs(wallRetryOffset(i))<.95f);
 CHECK(fireVehicleSite(12,11,15,2)&&!fireVehicleSite(5,11,15,2)&&!fireVehicleSite(12,5,15,2));
 for(auto& plan:firePlans){
    int placed=0;
    for(int pass=0;pass<2;++pass)for(int i=0;i<plan.count;++i){
       if(fireSpawnPass(plan.steps[i])!=pass)continue;
       CHECK(plan.steps[i]==(pass?FireTask::Rescue:FireTask::Vehicle));++placed;
    }
    CHECK(placed+std::count(plan.steps,plan.steps+plan.count,FireTask::Hotspot)==plan.count);
 }
 CHECK(rescueSiteClear(11,8,6,1)&&!rescueSiteClear(11,4,6,1));
 CHECK(!rescueSiteClear(11,8,3,1)&&!rescueSiteClear(11,8,6,5)&&!rescueSiteClear(24,8,7,1));
 CHECK(!wallHeight(.1f)&&!wallHeight(1.f)&&wallHeight(1.8f)&&!wallHeight(3.5f));
 CHECK(facadeHit(.1f,9,6)&&!facadeHit(.95f,9,6)&&!facadeHit(.1f,22,6)&&!facadeHit(.1f,9,2));
 CHECK(rescueHealth==30000&&accessibleFireBase(5.3f,5.f)&&!accessibleFireBase(10.f,5.f));
 CHECK(riotReturnBudget()==150000u);
 CHECK(policeSeconds(120000,policeBudget(120000,false,riotReturnBudget()))==30);
 CHECK(policeSeconds(150000,riotReturnBudget())==0);
 int slots[3]={10,8,7},used[3]={},next=0;
 for(int i=0;i<18;i++){int k=nextRiotSector(slots,next);CHECK(k>=0);--slots[k];++used[k];next=(k+1)%3;}
 CHECK(used[0]==6&&used[1]==6&&used[2]==6);
 int sparse[3]={0,3,0};CHECK(nextRiotSector(sparse,2)==1);
 CHECK(returnRiotGuard(2,false)&&returnRiotGuard(10,true)&&!returnRiotGuard(8,true));
 {
    std::mt19937 rng(37);ShuffleBag<3> sectors;
    int previous=-1;
    for(int round=0;round<100;round++){
       int seen=0;
       for(int i=0;i<3;i++){
          int sector=int(sectors.next(rng));CHECK(sector!=previous);
          seen|=1<<sector;previous=sector;
       }
       CHECK(seen==7);
    }
    CHECK(hamletYardSpot(-2821.6f,-2858.f,11.f)&&hamletYardSpot(-2764.9f,-2838.f,11.f));
    CHECK(!hamletYardSpot(-2811.f,-2900.f,11.f));
 }
 CHECK(!riotGroupReady(0)&&!riotGroupReady(3)&&riotGroupReady(4)&&riotGroupReady(6));
 CHECK(holdRiotPost(Incident::Riot,false)&&holdRiotPost(Incident::Riot,true));
 CHECK(holdRiotPost(Incident::Prison,false)&&!holdRiotPost(Incident::Prison,true));
 CHECK(!holdRiotPost(Incident::Shooting,false)&&!holdRiotPost(Incident::Pursuit,false));
 CHECK(!reactOnFoot(Incident::Riot,10,true,true,false));
 CHECK(reactOnFoot(Incident::Prison,10,false,false,false));
 CHECK(untimedRiot(Police,Incident::Prison,false,true));
 CHECK(!untimedRiot(Police,Incident::Prison,true,true));
 CHECK(!untimedRiot(Police,Incident::Prison,false,false));
 CHECK(!untimedRiot(Police,Incident::Riot,false,true));
 CHECK(!untimedRiot(Medic,Incident::Prison,false,true));
 for(unsigned roll=0;roll<100;++roll)for(unsigned attempt=0;attempt<4;++attempt){
    std::string kit=prisonerModel(roll,attempt);
    CHECK(kit=="s_f_x_aa_prisoner_00"||kit=="s_m_x_aa_prisoner_00");
    CHECK(kit!=prisonerModel(roll,attempt+1));
 }
 DispatchHistory cancelledCalls;
 cancelledCalls.remember(Incident::Prison);
 for(auto call:{Incident::Pursuit,Incident::Shooting,Incident::DrugDeal}){
    CHECK(!cancelledCalls.allowed(Incident::Prison,false,false,false,false));
    cancelledCalls.remember(call);
 }
 CHECK(cancelledCalls.allowed(Incident::Prison,false,false,false,false));
 CHECK(prisonMinimum(true,30)==2&&prisonMinimum(false,150)==8&&prisonMinimum(false,151)==16);
 for(auto gap:{19.f,18.f,11.f,5.f})CHECK(prisonMinimum(false,gap)<=7);
 CHECK(prisonMinimum(false,75)==4&&prisonMinimum(false,76)==8);
 CHECK(hamletYardSpot(-2774,-2857,11)&&hamletYardSpot(-2761.3f,-2857.2f,11));
 CHECK(!hamletYardSpot(-2775.4f,-2902.2f,13.1f)&&!hamletYardSpot(-2765.2f,-3010.2f,11));
 CHECK(!hamletYardSpot(-2774,-2857,20));
 CHECK(!prisonApproach(0,0,0)&&prisonApproach(85,10,1)&&!prisonApproach(85,40,1));
 CHECK(prisonFooting(65,5,.2f,75)&&!prisonFooting(10,4,0,0));
 CHECK(!prisonFooting(65,9,0,20)&&!prisonFooting(65,4,3,20)&&!prisonFooting(65,4,0,76));
 CHECK(prisonDefender(false,false,true,210));
 CHECK(prisonDefender(false,true,false,380));
 CHECK(!prisonDefender(true,true,true,10));
 CHECK(!prisonDefender(false,false,false,5));
 CHECK(!prisonDefender(false,false,true,211));
 CHECK(!prisonDefender(false,true,true,381));
 CHECK(prisonSite(5100,5100,0)==Facility::Hamlet);
 CHECK(prisonSite(5100,5100,2000)==Facility::Hamlet);
 CHECK(prisonSite(5100,5100,2001)==Facility::None);
 CHECK(prisonSite(250,0,5100)==Facility::Leonida);
 CHECK(prisonSite(2001,1900,5100)==Facility::None); CHECK(verifyGps());
 CHECK(policeSeconds(59999,policeBudget(0,true))==1&&policeSeconds(60000,60000)==0);
 CHECK(repairDue(Police,5,0)&&repairDue(Police,10,0)&&!repairDue(Police,4,0)&&!repairDue(Police,5,1)&&!repairDue(Bus,5,0));
 PedImpact pedestrian;
 CHECK(!pedestrian.observe(100,true,5,12,false,100,false));
 CHECK(!pedestrian.observe(130,true,80,12,true,50,true));
 CHECK(!pedestrian.observe(160,true,4,12,true,50,false));
 CHECK(!pedestrian.observe(190,true,4,12,true,45,false));
 CHECK(!pedestrian.observe(220,false,2,12,true,30,true));
 CHECK(!pedestrian.observe(250,true,2,12,true,30,false));
 CHECK(!pedestrian.observe(280,true,2,12,false,30,false));
 CHECK(!pedestrian.observe(310,true,2,12,true,30,true));
 CHECK(pedestrian.observe(340,true,2,0,true,15,false));
 PedImpact parked;
 CHECK(!parked.observe(10,true,3,0,false,100,false));
 CHECK(!parked.observe(40,true,3,0,true,10,true));
 PedImpact delayed;
 CHECK(!delayed.observe(10,true,6,9,false,100,false));
 CHECK(!delayed.observe(40,true,5,8,false,65,true));
 CHECK(delayed.observe(70,true,4,7,true,65,false));
 PedImpact indirect;
 CHECK(!indirect.observe(10,true,3,12,false,100,false));
 CHECK(!indirect.observe(40,true,3,12,true,50,false));
 CHECK(!indirect.observe(280,true,3,12,true,50,true));
 PedImpact direct;
 CHECK(!direct.observe(10,true,5,10,false,100,false));
 CHECK(direct.observe(40,true,4,10,true,55,true));
 CivilianState streamed{true},standing{false};
 CHECK(!streamed.newlyDown(true));
 CHECK(!streamed.newlyDown(false)&&streamed.newlyDown(true));
 CHECK(standing.newlyDown(true)&&!standing.newlyDown(true));
 for(Job job:{Off,Police,Medic,Fire,Taxi,Courier,Bus}){
    for(bool enabled:{false,true}){
       std::vector<unsigned> sent;
       suppressDutyCrimes(job,enabled,[&](unsigned id){sent.push_back(id);});
       CHECK(sent.size()==(job==Police&&enabled?7u:0u));
       std::sort(sent.begin(),sent.end());
       CHECK(std::adjacent_find(sent.begin(),sent.end())==sent.end());
       CHECK(std::find(sent.begin(),sent.end(),0u)==sent.end());
    }
 }
 PoliceConduct penalties;
 CHECK(!penalties.strike()&&!penalties.strike()&&penalties.strike());
 FirearmHistory armedPed;
 CHECK(!armedPed.exempt(10,true,false));
 CHECK(armedPed.exempt(10,true,true)&&!armedPed.exempt(10,false,true));
 armedPed.record(100,true);armedPed.record(500,false);
 CHECK(armedPed.exempt(3100,true,false)&&!armedPed.exempt(3101,true,false));
 CHECK(!armedPed.exempt(501,false,false));
 CivilianHit oldHit{true},recentHit,thirdParty,expired;
 CHECK(!oldHit.observe(10,true,true,false,false));
 CHECK(!recentHit.observe(10,true,false,false,false));
 CHECK(recentHit.observe(500,false,true,false,false));
 CHECK(!recentHit.observe(800,true,true,true,true));
 CHECK(!thirdParty.observe(20,true,true,true,false));
 CHECK(!expired.observe(10,true,false,false,false)&&!expired.observe(2000,true,true,false,false));
 FootEscapeWatch escapeTest;
 CHECK(!escapeTest.stuck(1,true,0)&&!escapeTest.stuck(4900,true,0));
 CHECK(!escapeTest.stuck(5001,true,1)&&!escapeTest.stuck(6000,true,0));
 CHECK(escapeTest.stuck(11000,true,.2f)&&!escapeTest.stuck(18000,false,0));
 CHECK(std::size(pumpModels)==10);
 for(auto id:pumpModels)CHECK(fuelPump(id)&&fuelPump(static_cast<unsigned>(id)));
 CHECK(!fuelPump(0x9B42AFB84ACCD6A2ull)&&!fuelPump(0x5E578829C304D74Aull));
 CHECK(refuelAllowed(Police,0,refuelGap(420,6)));
 CHECK(refuelAllowed(Bus,0,refuelGap(32,10)));
 CHECK(!refuelAllowed(Taxi,0,refuelGap(32,10.1f)));
 CHECK(refuelGap(8,-1)==8&&refuelGap(20,-1)==20);
 CHECK(!refuelAllowed(Off,0,0));
 for(Job job:{Police,Medic,Fire,Taxi,Courier,Bus}){
    CHECK(refuelAllowed(job,0,0)&&refuelAllowed(job,0,10));
    CHECK(!refuelAllowed(job,0,10.1f)&&!refuelAllowed(job,.5f,5)&&!refuelAllowed(job,0,-1));
 }
 CHECK(fuelFraction(0,0)<0&&fuelFraction(40,-1)<0&&fuelFraction(40,42)<0);
 CHECK(fuelFraction(40,0)==0&&fuelFraction(40,20)==.5f&&fuelFraction(40,40)==1);
 CHECK(suspectSupport(8.3f,9.23f,1,true)&&!suspectSupport(10.63f,9.23f,1,true));
 CHECK(!suspectSupport(5,5,-1,false)&&!suspectSupport(5,5,.4f,true));
 CHECK(!suspectSupport(9,5,1,false)&&!suspectSupport(2,5,1,true));
 CHECK(suspectStreetLevel(4.4f,4,10)&&!suspectStreetLevel(8,4,8));
 CHECK(!suspectStreetLevel(7,4,60)&&!suspectStreetLevel(4,4,90));
 CHECK(!bankPoint(3,3,1.4f,2,2));
 CHECK(standingOnFloor(6,5)&&!standingOnFloor(6.95f,5)&&!standingOnFloor(5,5));
 CHECK(streetFloor(4.2f,4.f,1.f)&&!streetFloor(7.f,4.f,1.f)&&!streetFloor(4.f,4.f,.2f));
 for(auto call:{Incident::AutoTheft,Incident::Burglary,Incident::Shooting,Incident::Brawl,Incident::Mugging,Incident::Hostage})
    CHECK(groundFootActor(Police,call)&&!groundFootActor(Taxi,call));
 for(auto call:{Incident::Bank,Incident::Jewelry,Incident::Robbery,Incident::Pursuit})
    CHECK(!groundFootActor(Police,call));
 CHECK(sameLobbyFloor(5.2f,5)&&!sameLobbyFloor(6,5));
 CHECK(tankFull(50,50)&&!tankFull(50,25)&&!tankFull(0,0));
 CHECK(getawayReady(Incident::Burglary,34)&&!getawayReady(Incident::Burglary,35)&&!getawayReady(Incident::Bank,0));
 CHECK(storefrontHeight(11.68f,3.3f)<4.1f&&storefrontHeight(4.f,3.3f)==4.f);
 CHECK(storeCall(Incident::Jewelry)&&interiorCall(Incident::Jewelry)&&!rescueCall(Incident::Jewelry));
 MeleeFinish melee,fall,unrelated;
 CHECK(!melee.update(100,90,true,false,false,false));
 CHECK(!melee.update(200,10,false,true,true,false));
 CHECK(melee.update(850,10,false,true,true,false));
 CHECK(!fall.update(100,90,true,false,false,false));
 CHECK(!fall.update(200,50,true,true,true,false)&&!fall.update(950,50,true,true,true,false));
 CHECK(!unrelated.update(100,90,false,false,false,false));
 CHECK(!unrelated.update(150,10,false,true,true,false)&&!unrelated.update(850,10,false,true,true,false));
 DispatchHistory foodOnly;
 CHECK(foodOnly.allowed(Incident::Robbery,true,false,false,false));
 CHECK(!foodOnly.allowed(Incident::Hostage,true,false,false,false));
 std::mt19937 dispatchRng(73);
 for(int mask=0;mask<16;mask++){
    DispatchHistory history;
    for(int i=0;i<500;i++){
       auto call=history.choose(mask&1,mask&2,mask&4,mask&3,dispatchRng,mask&8);
       CHECK((mask&8)||call!=Incident::Jewelry);
       CHECK(std::find(history.recent.begin(),history.recent.end(),int(call))==history.recent.end());
       CHECK((mask&1)||call!=Incident::Robbery);
       CHECK((mask&2)||call!=Incident::Burglary);
       CHECK((mask&4)||call!=Incident::Bank);
       CHECK((mask&3)||call!=Incident::Hostage);
       history.remember(call);
    }
 }
 CHECK(!seekEscapeCar(PinAction::Run,true,false,false,149.9f));
 CHECK(seekEscapeCar(PinAction::Run,false,false,false,150.f));
 CHECK(seekEscapeCar(PinAction::None,true,false,false,151.f));
 CHECK(!seekEscapeCar(PinAction::None,false,false,false,180.f));
 CHECK(!seekEscapeCar(PinAction::Fight,true,false,false,180.f));
 CHECK(!seekEscapeCar(PinAction::Run,true,true,false,180.f));
 CHECK(!seekEscapeCar(PinAction::Run,true,false,true,180.f));
 CHECK(getawaySeat(0)==-1&&getawaySeat(1)==0&&getawaySeat(2)==1);
 CHECK(!boardGetaway(0,true,true,1,0)&&!boardGetaway(1,false,true,1,0));
 CHECK(!boardGetaway(1,true,false,2,0)&&!boardGetaway(2,true,true,3.6f,0));
 CHECK(!boardGetaway(1,true,true,2,1)&&boardGetaway(2,true,true,3.5f,0));
 CHECK(escapeSeat(true,true,PinAction::Run)==EscapeSeat::ExitPinned);
 CHECK(escapeSeat(false,true,PinAction::Run)==EscapeSeat::Drive);
 CHECK(escapeSeat(false,true,PinAction::Steal)==EscapeSeat::Drive);
 CHECK(escapeSeat(false,false,PinAction::Run)==EscapeSeat::Wait);
 DispatchHistory riotHistory;bool riotSeen=false;
 for(int i=0;i<500;i++){
    auto call=riotHistory.choose(false,false,false,false,dispatchRng);
    if(call==Incident::Riot)riotSeen=true;
    riotHistory.remember(call);
 }
 CHECK(riotSeen);
 for(int roll=0;roll<100;roll++){
    CHECK(footCount(Incident::Riot,1,roll)>=6&&footCount(Incident::Riot,1,roll)<=8);
    CHECK(footCount(Incident::Riot,100,roll)>=8&&footCount(Incident::Riot,100,roll)<=maxSuspectGroups);
 }
 for(unsigned i=0;i<52;i++){
    CHECK(suspectKit(Incident::Shooting,i<21?52:7,i<21?i:i-21)==vehicleGuns[i]);
    CHECK(suspectKit(Incident::Riot,i<21?52:7,i<21?i:i-21)==vehicleGuns[i]);
 }
 CHECK(!disabledRide(true,true,false));
 CHECK(disabledRide(false,true,false)&&disabledRide(true,false,false)&&disabledRide(true,true,true));
 DriverEscape escapeDriver;
 CHECK(escapeDriver.update(10,true,false)==EscapeOrder::Wait);
 escapeDriver.active=true;
 CHECK(escapeDriver.update(20,true,false)==EscapeOrder::Exit);
 CHECK(escapeDriver.update(200,true,false)==EscapeOrder::Wait);
 CHECK(escapeDriver.update(3020,true,false)==EscapeOrder::Exit);
 CHECK(escapeDriver.update(3040,false,false)==EscapeOrder::Run);
 CHECK(escapeDriver.update(6100,false,true)==EscapeOrder::Wait);
 CHECK(escapeDriver.update(6200,false,false)==EscapeOrder::Run);
 CHECK(dealershipThieves(0)==1&&dealershipThieves(49)==1&&dealershipThieves(50)==2&&dealershipThieves(99)==2);
 CHECK(!dealershipRange(274)&&dealershipRange(275)&&dealershipRange(2000)&&!dealershipRange(2001));
 CHECK(inCallRange(2000.f)&&!inCallRange(2000.1f));
 std::mt19937 radiusRng(42);
 bool distantCall=false,localCall=false;
 for(int i=0;i<1000;i++){
    float radius=callRadius(radiusRng);
    CHECK(inCallRange(radius)&&radius>=150.f);
    distantCall|=radius>1950.f;localCall|=radius<200.f;
 }
 CHECK(distantCall&&localCall);
 CHECK(stagePolice(Incident::Pursuit,100,false)&&stagePolice(Incident::AutoTheft,155,false));
 CHECK(stagePolice(Incident::AutoTheft,200,false)&&!stagePolice(Incident::AutoTheft,201,false));
 CHECK(tripTime(0,1)==54000u&&tripTime(100,1)==62000u&&tripTime(1000,1)==134000u&&tripTime(2000,10)==205000u);
 for(auto call:{Incident::Pursuit,Incident::Shooting,Incident::Brawl,Incident::Burglary,Incident::Mugging,Incident::Hostage,Incident::DrugDeal,Incident::Riot,Incident::Prison})
    CHECK(call==Incident::Pursuit?(stagePolice(call,400,false)&&!stagePolice(call,401,false)):
       (stagePolice(call,200,false)&&!stagePolice(call,201,false)));
 CHECK(policePreloadRange==400.f&&policeStageRange==200.f);
 CHECK(footLoadPass(401)==0&&footLoadPass(400)==1&&footLoadPass(226)==1);
 CHECK(footLoadPass(225)==2&&footLoadPass(150)==2&&footLoadPass(34)==0);
 CHECK(!stagePolice(Incident::Jewelry,201,true)&&stagePolice(Incident::Jewelry,200,true));
 WeaponView visual;
 CHECK(!visual.retryMissing(false,true)&&!visual.retryMissing(true,false));
 CHECK(visual.retryMissing(true,true)&&!visual.retryMissing(true,true));
 StoreRetry early;
 CHECK(early.failed(100,580)&&early.ready(1300,500)&&!early.ready(1300,501));
 StoreRetry farRetry;
 CHECK(farRetry.failed(100,390)&&farRetry.ready(1400,300)&&!farRetry.ready(1400,310));
 CHECK(stagePolice(Incident::Bank,200,true)&&!stagePolice(Incident::Bank,201,true));
 CHECK(!stagePolice(Incident::Bank,70,false)&&stagePolice(Incident::Bank,30,false));
 // Fleeca trace: four visible positions with a missing entity room.
 for(float gap:{.70f,.70f,.09f,.04f})
    CHECK(interiorActorReady(Incident::Bank,125441,0,125441,gap,true,true));
 // 24/7 trace: visible robber with delayed entity room, stable spatial room.
 for(float gap:{.64f,.61f,.70f,.60f}){
    CHECK(interiorActorReady(Incident::Robbery,305921,0,305921,gap,true,true));
    CHECK(interiorActorInside(Incident::Robbery,305921,0,305921));
 }
 CHECK(!interiorActorReady(Incident::Bank,125441,0,125442,.7f,true,true));
 CHECK(!interiorActorReady(Incident::Bank,125441,0,125441,.7f,false,true));
 CHECK(!interiorActorInside(Incident::Bank,0,0,0));
 CHECK(bankDefenderRoom(125441,0,125441)&&bankDefenderRoom(125441,125441,0));
 CHECK(!bankDefenderRoom(125441,0,0)&&!bankDefenderRoom(125441,22,125441));
 CHECK(placementCall(Incident::Hostage,true)==Incident::Robbery);
 CHECK(placementCall(Incident::Hostage,false)==Incident::Hostage);
 CHECK(placementCall(Incident::Bank,true)==Incident::Bank);
 CHECK(interiorActorReady(Incident::Bank,8,8,8,.8f,true,true)&&interiorActorReady(Incident::Bank,8,0,8,1,true,true));
 CHECK(!interiorActorReady(Incident::Bank,8,0,0,.5f,true,true)&&!interiorActorReady(Incident::Bank,8,9,8,.5f,true,true));
 CHECK(!interiorActorReady(Incident::Bank,8,8,8,2,true,true)&&!interiorActorReady(Incident::Bank,8,8,8,.5f,false,true));
 CHECK(clearTheftSeat(600,true)&&!clearTheftSeat(599,true)&&!clearTheftSeat(2000,false));
 CHECK(!finishTheft(1799,true,3)&&finishTheft(1800,true,3)&&!finishTheft(3500,false,3)&&!finishTheft(5000,true,6));
 CHECK(footCount(Incident::AutoTheft,100,0)==1);
 CHECK(chaseRange(1001,false)==ChaseRange::Normal);
 CHECK(chaseRange(649,true)==ChaseRange::Normal);
 CHECK(chaseRange(650,true)==ChaseRange::Warning);
 CHECK(chaseRange(1000,true)==ChaseRange::Warning);
 CHECK(chaseRange(1000.1f,true)==ChaseRange::Escaped);
 int throwableCount=0;
 for(int roll=0;roll<100;++roll){
    CHECK(!passengerThrowable(0,roll));
    auto item=passengerThrowable(1,roll);
    CHECK(!item||item==explosiveWeapons[0]||item==explosiveWeapons[1]);
    throwableCount+=item!=0;
 }
 CHECK(throwableCount==20);
 CHECK((getawayStyle&(1u|2u|128u|16384u))==0);
 for(unsigned flag:{4u,8u,16u,32u,256u,512u,262144u,524288u})CHECK(getawayStyle&flag);
 CHECK(!waitForConvoy(false,20)&&waitForConvoy(false,21));
 CHECK(waitForConvoy(true,14)&&!waitForConvoy(true,13));
 CHECK((convoyStyle&(256u|512u|262144u|524288u))==0);
 CHECK(convoySpeed(32,0,70,true)==4&&convoySpeed(32,8,32,true)==12);
 CHECK(convoySpeed(32,48,0,false)==40&&convoySpeed(32,8,0,false)==32);
 {
    ConvoyTrail path;
    path.record({0,0,0});path.record({3,0,0});CHECK(path.end==1);
    for(int i=1;i<=5;i++)path.record({6.f*i,0,0});
    for(int i=1;i<=5;i++)path.record({30,6.f*i,0});
    for(int i=1;i<=5;i++)path.record({30-6.f*i,30,0});
    for(int i=1;i<=5;i++)path.record({0,30-6.f*i,0});
    int first=0,second=0;
    CHECK(path.target({6,0,0},first)==5);
    CHECK(path.target({-12,0,0},second)<=5&&second<first);
    CHECK(path.target({30,0,0},first)==10);
    CHECK(path.target({0,0,0},second)<=5);
    CHECK(path.target({30,30,0},first)<=10);
    CHECK(path.join({30,18,0})==8);
    ConvoyTrail longPath;
    for(int i=0;i<700;i++)longPath.record({float(i*6),0,0});
    int late=0;
    CHECK(longPath.target({0,0,0},late)==longPath.first());
    CHECK(longPath.at(699).x==4194.f);
 }
 CHECK(hostageClear(fists,false,false)&&hostageClear(0,false,false));
 CHECK(!hostageClear(fists,false,true)&&!hostageClear(0,true,false));
 for(auto gun:vehicleGuns)CHECK(!hostageClear(gun,false,false));
 for(auto gun:explosiveWeapons)CHECK(!hostageClear(gun,false,false));
 for(int i=0;i<=int(Incident::Prison);i++){
    auto call=Incident(i);
    CHECK(civilianWeaponAllowed(call,fists,false));
    CHECK(!civilianWeaponAllowed(call,0x5875B5DCu,false));
    CHECK(civilianWeaponAllowed(call,0x29E48687u,true)==(call==Incident::Brawl));
 }
 CHECK(interiorCall(Incident::Robbery)&&!interiorCall(Incident::Burglary));
 CHECK(interiorActorInside(Incident::Robbery,5,5,5)&&interiorActorInside(Incident::Robbery,5,0,5)&&!interiorActorInside(Incident::Robbery,5,5,0));
 CHECK(!interiorActorInside(Incident::Robbery,0,0,0)&&!interiorActorInside(Incident::Robbery,5,6,5));
 StoreRetry storeAttempt;
 CHECK(storeAttempt.ready(10,55)&&storeAttempt.failed(10,55));
 CHECK(!storeAttempt.ready(1000,30)&&!storeAttempt.ready(1500,40));
 CHECK(storeAttempt.ready(1500,35)&&storeAttempt.failed(1500,35));
 CHECK(storeAttempt.ready(2800,25)&&storeAttempt.failed(2800,25));
 CHECK(!storeAttempt.ready(4200,20)&&storeAttempt.ready(4200,18));
 CHECK(storeAttempt.failed(4200,18)&&storeAttempt.failed(5500,12)&&storeAttempt.failed(6800,8));
 CHECK(!storeAttempt.failed(8100,8));
 CHECK(!stagePolice(Incident::Robbery,201,true)&&stagePolice(Incident::Robbery,200,true));
 CHECK(!stagePolice(Incident::Robbery,40,false)&&stagePolice(Incident::Robbery,35,false));
 DriverFire driverShots;
 auto driverTick=[&](unsigned time,float gap=30.f,bool shot=false,bool reload=false,bool active=false,bool ready=false){
    return driverShots.update(time,gap,shot,reload,active,ready);
 };
 CHECK(driverTick(1,80)==DriverOrder::Wait);
 CHECK(driverTick(100)==DriverOrder::Prepare);
 CHECK(driverTick(600)==DriverOrder::Wait);
 CHECK(driverTick(1100)==DriverOrder::Shoot);
 CHECK(driverTick(2600)==DriverOrder::Wait);
 CHECK(driverTick(6100,30,false,true)==DriverOrder::Wait);
 CHECK(driverTick(6200,30,false,false,true)==DriverOrder::Wait);
 CHECK(driverTick(6300)==DriverOrder::DriveBy);
 CHECK(driverTick(7100,30,true)==DriverOrder::Wait);
 CHECK(driverTick(8000,75)==DriverOrder::Wait&&driverTick(8200)==DriverOrder::Wait);
 CHECK(driverTick(12100)==DriverOrder::Shoot);
 DriverFire replacement;
 CHECK(replacement.update(10,50,false,false,false,false)==DriverOrder::Prepare);
 CHECK(replacement.update(260,50,false,false,false,true)==DriverOrder::Shoot);
 SightFire burst;
 CHECK(!burst.trigger(false,false,true));
 burst.observe(true);
 CHECK(!burst.trigger(false,true,true)&&!burst.trigger(false,false,false));
 CHECK(burst.trigger(false,false,true));
 burst.observe(true);CHECK(!burst.trigger(false,false,true));
 burst.observe(false);burst.observe(true);
 CHECK(!burst.trigger(true,false,true)&&!burst.trigger(false,false,true));
 burst.observe(false);burst.observe(true);CHECK(burst.trigger(false,false,true));
 DriverFire visibleDriver;
 CHECK(visibleDriver.update(10,90,false,false,false,true,true)==DriverOrder::Prepare);
 CHECK(visibleDriver.update(10,90,false,false,false,true,true)==DriverOrder::Shoot);
 ReturnFire visiblePassenger;
 CHECK(visiblePassenger.due(10,90,false,true));
 ReturnFire silent,shooting;
 CHECK(!silent.due(10,90,false)&&silent.due(100,40,false));
 CHECK(!silent.due(1599,40,false)&&silent.due(1600,40,false)&&silent.backup);
 CHECK(shooting.due(100,50,false)&&!shooting.due(2000,40,true));
 CHECK(!shooting.due(3000,40,false)&&shooting.due(4500,40,false)&&!shooting.backup);
 CrewKit kit{vehicleGuns[0],explosiveWeapons[0]};
 CHECK(kit.next(false,20)==kit.gun&&kit.next(true,50)==kit.gun);
 CHECK(kit.next(true,20)==explosiveWeapons[0]&&kit.trying);
 CHECK(kit.next(true,20)==kit.gun&&!kit.trying);
 for(auto call:{Incident::Mugging,Incident::Burglary,Incident::Shooting,Incident::Robbery,Incident::Bank,Incident::Hostage,Incident::Brawl,Incident::DrugDeal,Incident::AutoTheft,Incident::Pursuit,Incident::Jewelry}){
    CHECK(reactOnFoot(call,10,false,false,false)&&reactOnFoot(call,80,true,false,false));
    CHECK(!reactOnFoot(call,10,true,false,true)&&!reactOnFoot(call,80,false,false,false));
 }
 CHECK(!reactOnFoot(Incident::Brawl,17,false,false,false));
 CHECK(!reactOnFoot(Incident::Bank,33,false,false,false));
 CHECK(reactOnFoot(Incident::DrugDeal,45,false,false,false));
 CHECK(engageOfficer(Incident::Shooting,45,false,false)&&engageOfficer(Incident::Hostage,200,false,false));
 CHECK(!engageOfficer(Incident::Brawl,1,true,false)&&!engageOfficer(Incident::AutoTheft,10,false,false));
 StoreRetry dealRetry;
 CHECK(dealRetry.failed(100,184)&&!dealRetry.ready(1600,150)&&dealRetry.ready(1600,120));
 CHECK(dealRetry.failed(1600,120)&&dealRetry.ready(3000,65));
 CHECK(dealRetry.failed(3000,18)&&dealRetry.failed(4400,18)&&dealRetry.failed(5800,18)&&!dealRetry.failed(7200,18));
 CHECK(exteriorPairFits(2.5f,.2f,2.f)&&exteriorPairFits(7,0,5));
 CHECK(!exteriorPairFits(1,0,5)&&!exteriorPairFits(2,1.2f,5)&&!exteriorPairFits(2,0,1));
 CHECK(exteriorSearchRadius(0)==18&&exteriorSearchRadius(3)==65&&exteriorSearchRadius(9)==65);
 CHECK(lotSpotAllowed(85,8,9)&&!lotSpotAllowed(86,10,10));
 CHECK(!lotSpotAllowed(30,7,12)&&!lotSpotAllowed(30,9,8));
 StoreRetry imports;
 CHECK(retryTheft(imports,100,265)&&imports.closeFailures==0);
 StoreRetry streetTheft;
 CHECK(!beachDuty(Police,-2804.1f,-6222.1f));
 CHECK(retryTheft(streetTheft,100,254)&&streetTheft.nextRange==190.f);
 CHECK(!streetTheft.ready(1300,200)&&streetTheft.ready(1300,190));
 CHECK(retryTheft(streetTheft,1300,190)&&streetTheft.ready(2500,120));
 for(int i=0;i<4;i++)CHECK(retryTheft(streetTheft,2500+i*1300,15)==(i<3));
 CHECK(!imports.ready(1500,200)&&imports.ready(1500,190));
 CHECK(imports.failed(1500,190)&&imports.ready(3000,120));
 StoreRetry meridian;
 unsigned meridianTime=100;
 for(float gap:{177.f,120.f,65.f,35.f,24.f,18.f,10.f,11.f,11.f}){
    CHECK(meridian.ready(meridianTime,gap));
    bool retryMeridian=meridian.failed(meridianTime,gap);
    CHECK(retryMeridian==(meridian.closeFailures<4));
    meridianTime+=1300;
 }
 CHECK(meridian.closeFailures==4);
 StoreRetry outside;
 CHECK(outside.failed(100,161)&&!outside.ready(1500,139)&&outside.ready(1500,120));
 CHECK(outside.failed(1500,120)&&outside.ready(2800,65));
 CHECK(footCount(Incident::Hostage,100,0)==2&&footCount(Incident::Hostage,1,99)==1);
 CHECK(escapeAlert(45,false,false,false)&&!escapeAlert(46,false,false,false));
 CHECK(escapeAlert(100,true,false,false)&&escapeAlert(100,false,true,false));
 CHECK(!escapeAlert(5,true,true,true));
 CHECK(!releaseSceneEntity(0,false)&&!releaseSceneEntity(200,false));
 CHECK(!releaseSceneEntity(500,true)&&releaseSceneEntity(201,false));
 std::mt19937 meleeRng(23);
 auto original=brawlPool(meleeRng);
 bool varied=false;
 for(int i=0;i<100;i++){
    auto pool=brawlPool(meleeRng);
    varied|=pool!=original;
    CHECK(std::is_permutation(pool.begin(),pool.end(),original.begin()));
    std::sort(pool.begin(),pool.end());
    CHECK(std::adjacent_find(pool.begin(),pool.end())==pool.end());
 }
 CHECK(varied);
 for(int level:{1,2,5,6,100}){
    int counts[4]{};
    for(int roll=0;roll<100;roll++)++counts[footCount(Incident::Robbery,level,roll)];
    CHECK(counts[1]==(level==1?100:55));
    CHECK(counts[2]==(level==1?0:level<6?45:30));
    CHECK(counts[3]==(level<6?0:15));
 }
 CHECK(captorReady(false,false,false,35)&&!captorReady(false,false,false,35.1f));
 CHECK(captorReady(false,false,true,100)&&!captorReady(true,false,true,10));
 CHECK(!captorReady(false,true,false,10));
 for(int r=0;r<100;r++){
    auto action=approachAction(r);
    CHECK(threatensHostage(action,false,false)==(action==PinAction::Fight));
    CHECK(!threatensHostage(action,true,false)&&!threatensHostage(action,false,true));
 }
 RescueClock rescueTimer;
 CHECK(rescueTimer.update(0,3,35.1f)==RescueEvent::None&&!rescueTimer.active);
 CHECK(rescueTimer.update(1000,3,35)==RescueEvent::Started&&rescueTimer.seconds(1000)==20);
 CHECK(rescueTimer.update(11000,2,90)==RescueEvent::None&&rescueTimer.seconds(11000)==10);
 CHECK(rescueTimer.update(15999,1,3)==RescueEvent::None);
 CHECK(rescueTimer.update(16000,1,3)==RescueEvent::Warning);
 CHECK(rescueTimer.update(20999,1,50)==RescueEvent::None&&rescueTimer.seconds(20999)==1);
 auto saved=rescueTimer;
 CHECK(saved.update(21000,0,0)==RescueEvent::None&&!saved.active);
 CHECK(rescueTimer.update(21000,1,80)==RescueEvent::Expired);
 CHECK(rescueTimer.executing&&rescueTimer.update(21001,1,80)==RescueEvent::None);
 CHECK(!rescueTimer.timedOut(26999)&&rescueTimer.timedOut(27000));
 CHECK(rescueTimer.update(22000,0,1)==RescueEvent::None&&!rescueTimer.executing);
 CaptorSequence captor;
 CHECK(captor.update(0,false,false)==CaptorOrder::Wait);
 CHECK(captor.update(100,true,false)==CaptorOrder::Face);
 CHECK(captor.update(549,true,false)==CaptorOrder::Wait);
 CHECK(captor.update(550,true,false)==CaptorOrder::Attack);
 CHECK(captor.update(1600,true,true)==CaptorOrder::Wait&&captor.observed);
 CHECK(captor.update(2699,true,false)==CaptorOrder::Wait);
 CHECK(captor.update(2700,true,false)==CaptorOrder::Fire);
 CHECK(captor.update(4000,false,false)==CaptorOrder::Wait);
 CHECK(rescueCall(Incident::Hostage)&&!rescueCall(Incident::Robbery));
 for(auto type:{Incident::Robbery,Incident::Bank,Incident::Jewelry}){
    int totals[4]{};
    for(int roll=0;roll<100;roll++){
       auto variant=chooseScene(type,roll);++totals[int(variant)];
       CHECK(rescueCall(type,variant)==(variant==HeistScene::Hostages));
       CHECK(heistCapacity(variant,5)==(variant==HeistScene::Getaway?5:2));
    }
    CHECK(totals[0]==0&&totals[1]==34&&totals[2]==33&&totals[3]==33);
 }
 CHECK(chooseScene(Incident::Burglary,10)==HeistScene::None);
 for(auto call:{Incident::Bank,Incident::Robbery})CHECK(stagePolice(call,200.f,true));
 CHECK(!heistSiteAllowed(true,false,false,false));
 CHECK(heistSiteAllowed(false,false,true,true)&&!heistSiteAllowed(false,true,true,true));
 int scenes[3]{},sizes[maxSuspectGroups+1]{};
 for(int roll=0;roll<100;roll++){
    ++scenes[int(dealScene(roll))];
    CHECK(meetupCars(1)==0&&meetupCars(2)==2&&meetupCars(4)==2&&meetupCars(5)==3&&meetupCars(6)==3);
    int n=dealerCount(DealScene::Meetup,roll);
    CHECK(n>=2&&n<=maxSuspectGroups);++sizes[n];
    CHECK(dealerCount(DealScene::Driver,roll)==1&&dealerCount(DealScene::Solo,roll)==1);
 }
 CHECK(scenes[0]==34&&scenes[1]==33&&scenes[2]==33);
 for(int i=2;i<=6;i++)CHECK(sizes[i]==20);
 CHECK(dealerLeaves(175,false)&&!dealerLeaves(176,false)&&dealerLeaves(200,true));
 CHECK(groundFootActor(Police,Incident::DrugDeal)&&!rescueCall(Incident::DrugDeal));
 DispatchHistory recentDeal;
 CHECK(recentDeal.allowed(Incident::DrugDeal,false,false,false,false));
 recentDeal.remember(Incident::DrugDeal);
 CHECK(!recentDeal.allowed(Incident::DrugDeal,false,false,false,false));
 CHECK(!heistSiteAllowed(false,false,true,false)&&!heistSiteAllowed(false,true,false,false));
 CHECK(heistSiteAllowed(false,false,true,true)&&heistSiteAllowed(false,false,false,false));
 HeistArmor armor;armor.previous=250;
 CHECK(armor.absorb(150,false)==50&&armor.reserve==25);
 CHECK(armor.absorb(200,false)==0&&armor.absorb(190,true)==0);
 CHECK(armor.absorb(110,false)==25&&armor.absorb(95,false)==0);
 HeistArmor finished;finished.previous=100;
 CHECK(!finished.absorb(15,false)&&!finished.absorb(0,false));
 int cases[9]{};
 for(int roll=0;roll<100;roll++){
    auto call=incidentFor(roll);++cases[int(call)];
    for(int level:{1,4,10,100}){
       int n=footCount(call,level,roll);
       CHECK(n>=1&&n<=3);
       if(call==Incident::Bank){CHECK(n>=2&&n<=3&&rescueCall(call,HeistScene::Hostages));}
       if(call==Incident::Hostage){CHECK(n>=1&&n<=2&&rescueCall(call));}
       if(call==Incident::Mugging){CHECK(n==1);}
       if(call==Incident::Robbery)CHECK(n==footCount(Incident::Shooting,level,roll));
    }
 }
 for(int roll=0;roll<100;++roll){
    for(int level:{1,4,100}){
       int bank=footCount(Incident::Bank,level,roll);
       int rescue=footCount(Incident::Hostage,level,roll);
       CHECK(bank>=2&&bank<=3&&rescue>=1&&rescue<=2);
    }
 }
 CHECK(cases[6]==8&&cases[0]==36&&cases[7]==8&&cases[8]==8&&cases[1]==10&&cases[2]==8&&cases[3]==8&&cases[4]==7&&cases[5]==7);
 for(auto origin:{Incident::Riot,Incident::Jewelry,Incident::Pursuit,Incident::Shooting,Incident::Brawl,Incident::Robbery,Incident::Burglary,Incident::Mugging,Incident::AutoTheft,Incident::Bank,Incident::Hostage}){
    int explosive=0;
    for(int roll=0;roll<100;roll++){
       for(unsigned pick=0;pick<90;pick++){
          auto w=suspectKit(origin,roll,pick);
          CHECK((w==0)==(origin==Incident::Brawl));
          if(origin==Incident::Pursuit||interiorCall(origin)||rescueCall(origin))CHECK(w&&std::find(vehicleGuns.begin(),vehicleGuns.end(),w)!=vehicleGuns.end());
          if(std::find(explosiveWeapons.begin(),explosiveWeapons.end(),w)!=explosiveWeapons.end())++explosive;
       }
    }
    CHECK(explosive==((origin==Incident::Pursuit||interiorCall(origin)||rescueCall(origin)||origin==Incident::Brawl)?0:7*90));
 }
 CHECK(policeSeconds(29999,policeBudget(0,false))==1&&policeSeconds(30000,30000)==0);
 CHECK(policeBudget(12000,false,60000)==42000&&policeBudget(45000,false,60000)==60000);
 CHECK(policeBudget(25000,true,30000)==60000&&policeSeconds(0,30000)==30);
 GunHistory guns;
 for(int i=0;i<52;i++){
    auto gun=guns.choose(Incident::Bank,0,0);
    CHECK(std::find(guns.recent.begin(),guns.recent.end(),gun)==guns.recent.end());
    guns.remember(gun);
    CHECK(suspectKit(Incident::DrugDeal,0,i)==vehicleGuns[i]);
 }
 CHECK(!graceExpired(100,20100));
 Takeover choice;
 int attempts=0;
 for(int roll=0;roll<100;++roll){
    choice.begin(roll,true,true,100);
    if(choice.candidate)++attempts;
 }
 CHECK(attempts==30);
 choice.begin(29,false,true,100);CHECK(choice.candidate==2&&choice.waiting(2599)&&!choice.waiting(2600));
 choice.begin(0,false,false,100);CHECK(!choice.candidate);
 choice.begin(0,true,false,100);CHECK(choice.candidate==1);
 int previousMultiple=0,previousThree=0;
 for(int level=1;level<=100;level++){
    int multiple=0,three=0;
    for(int roll=0;roll<100;roll++){
       int count=pursuitSize(level,roll);
       CHECK(count>=1&&count<=3);
       multiple+=count>1;three+=count==3;
    }
    CHECK(multiple>=previousMultiple&&three>=previousThree&&multiple<100);
    if(level==1){CHECK(!multiple);}
    if(level>=10){CHECK(three==14&&multiple==45);}
    previousMultiple=multiple;previousThree=three;
 }
 int approach[4]{};
 for(int i=0;i<100;i++)++approach[int(approachAction(i))];
 CHECK(approach[1]==15&&approach[2]==15&&approach[3]==70);
 for(int i=0;i<100;i++){
    CHECK(prisonCount(true,1,i)>=2&&prisonCount(true,1,i)<=4);
    CHECK(prisonCount(false,1,i)>=16&&prisonCount(false,100,i)<=maxSuspectGroups);
 }
 Driving emptyRide;emptyRide.strikes=1;emptyRide.pending=true;emptyRide.speeding=250;
 emptyRide.resetSamples();CHECK(emptyRide.strikes==1&&!emptyRide.pending&&!emptyRide.speeding);
 PinWatch pin;
 CHECK(!pin.update(100,45,0,0)&&!pin.update(4099,45,0,1)&&pin.update(4100,45,0,1));
 CHECK(!pin.update(4200,46,0,0)&&!pin.update(9000,20,0,0));
 CHECK(!pin.update(13000,20,0,1.5f)&&!pin.update(18000,20,4,0));
 int actions[4]{};
 for(int i=0;i<100;i++)++actions[int(pinAction(i))];
 CHECK(actions[1]==34&&actions[2]==33&&actions[3]==33);
 EscapeWatch watch;
 CHECK(!watch.stalled(100,0)&&!watch.stalled(2599,3)&&watch.stalled(2600,1));
 CHECK(!watch.stalled(2700,12)&&!watch.stalled(5800,1));
 CHECK(escapeSpeed(1)==31&&escapeSpeed(20)==40);
 PassengerResponse a,b;
 CHECK(a.update(100,true,false)==PassengerOrder::Exit);
 CHECK(b.update(100,false,false)==PassengerOrder::Fight);
 CHECK(a.update(200,true,false)==PassengerOrder::Wait);
 CHECK(a.update(3600,true,false)==PassengerOrder::Exit);
 CHECK(a.update(3650,false,false)==PassengerOrder::Fight);
 CHECK(a.update(7200,false,true)==PassengerOrder::Wait);
 CHECK(a.update(7300,false,false)==PassengerOrder::Fight);
 CHECK(b.update(7500,true,false)==PassengerOrder::Exit);
 CHECK(!canBoard(-1,true,true,true,1,9000));
 CHECK(!canBoard(0,false,true,true,1,9000));
 CHECK(!canBoard(1,true,false,true,1,9000));
 CHECK(!canBoard(2,true,true,false,1,9000));
 CHECK(canBoard(0,true,true,true,3,1000));
 CHECK(!canBoard(1,true,true,true,10,7999));
 CHECK(canBoard(2,true,true,true,10,8000));
 CHECK(!canBoard(2,true,true,true,23,9000));
 BusSeats seats;
 CHECK(seats.scan(14,[](int i){return i!=0&&i!=4;})==9);
 CHECK(seats.ids[0]==1&&seats.ids[3]==5&&seats.ids[8]==10);
 CHECK(seats.scan(3,[](int){return true;})==3);
 CHECK(seats.scan(12,[](int){return false;})==0);
 CHECK(seats.scan(9,[](int){return true;})==9&&seats.ids[8]==8);
 CHECK(!validBusStop(false,false,0,200,true));
 CHECK(!validBusStop(true,true,5,200,true));
 CHECK(validBusStop(true,false,90,160,true));
 CHECK(validBusStop(true,false,110,500,false));
 CHECK(!validBusStop(true,false,61,20,false));
 CHECK(!trackPassenger(Bus)&&trackPassenger(Taxi)&&trackPassenger(Medic));
 std::mt19937 random(42);ShuffleBag<17> bag;size_t last=17;
 for(int round=0;round<10;round++){
    bool seen[17]{};
    for(int i=0;i<17;i++){auto n=bag.next(random);CHECK(n<17&&!seen[n]&&last!=n);seen[n]=true;last=n;}
 }
 HandoffCheck h;
 CHECK(!h.ready(0,true,5,false)&&!h.ready(2000,true,5,false));
 CHECK(!h.ready(2100,true,7,true)&&!h.ready(2200,false,4,true));
 CHECK(!h.ready(2500,true,4,true)&&!h.ready(3300,true,4,false));
 CHECK(!h.ready(3400,true,4,true)&&!h.ready(4299,true,4,true)&&h.ready(4300,true,4,true));
 CHECK(!h.retry(100,true)&&!h.retry(2200,false)&&!h.retry(3000,true)&&h.retry(5200,true));
 CHECK(insidePickup(true,7,7));
 CHECK(!insidePickup(false,7,7)&&!insidePickup(true,7,8));
 CHECK(!insidePickup(true,0,0)&&!insidePickup(true,7,0)&&!insidePickup(true,0,7));
 CHECK(!missingInterior(0,8000)&&!missingInterior(100,6099)&&missingInterior(100,6100));
 CHECK(scooterSeconds(100,100)==45&&scooterSeconds(100,45099)==1&&scooterSeconds(100,45100)==0);
 CHECK(!destinationMatches(false,0,0));
 CHECK(!destinationMatches(true,100,0));
 CHECK(destinationMatches(true,18,24));
 struct Point {float x,y,z;};
 static StreetSearch<Point> route;
 Point drop{1800,2400,0};
 auto leg=routeSegment(Point{},drop,220);
 CHECK(std::abs(leg.x-132)<.01&&std::abs(leg.y-176)<.01);
 CHECK(routeSegment(Point{1790,2400,0},drop,220).x==1800);
 CHECK(routeSegment(drop,drop,220).y==2400);
 auto street=[](Point q,Point& v){v=q;return q.x==0||q.y==60;};
 route.start({0,0,0},{100,60,0});
 route.advance(street,1);CHECK(route.running);
 while(route.running)route.advance(street);
 CHECK(!route.path.empty());
 for(auto q:route.path){CHECK(q.x==0||q.y==60);}
 CHECK(route.dist(route.path.back(),route.end)<15);
 route.start({0,0,0},{100,0,0});
 route.advance([](Point,Point&){return false;});
 CHECK(!route.running&&route.path.empty());
 route.start({0,0,0},{-90,-40,0});
 while(route.running)route.advance([](Point q,Point& v){v=q;return true;});
 CHECK(!route.path.empty()&&route.dist(route.path.back(),route.end)<15);
 CHECK(!graceExpired(55,45054)&&graceExpired(55,45055)&&!graceExpired(0,50000));
 CHECK(accomplices(1)==0&&accomplices(2)==1&&accomplices(5)==2);
 CHECK(std::string(direction(0,1))=="N"&&std::string(direction(-1,-1))=="SW");
 for(Job j:{Bus,Taxi,Medic}){
    Driving d;
    float limit=j==Bus?67.5f:j==Medic?112.5f:90.f;
    CHECK(d.mph(j)==limit);
    float below=(limit-0.1f)/2.23694f,above=(limit+0.1f)/2.23694f;
    Driving cruise;
    CHECK(!cruise.check(j,below,1,0,0));
    CHECK(!cruise.check(j,below,6000,0,0));
    CHECK(!d.check(j,above,100,0,0));
    CHECK(!d.check(j,above,5099,0,0));
    CHECK(d.check(j,above,5100,0,0));
    auto hit=[&](float initial,float after,float nx,float ny,float nz,float dx){
       Driving v;
       v.check(j,initial,100,0,0);
       v.check(j,initial,200,dx,0);
       return v.check(j,after,220,dx,0,true,nx,ny,nz);
    };
    CHECK(!hit(0,5,-1,0,0,0));
    CHECK(!hit(12,9,1,0,0,1.2f));
    CHECK(!hit(12,9,0,1,0,1.2f));
    CHECK(!hit(12,9,0,0,1,1.2f));
    CHECK(hit(12,9,0,0,0,1.2f));
    CHECK(!hit(12,11.5f,-1,0,0,1.2f));
    CHECK(hit(12,8,-1,0,0,1.2f));
    CHECK(hit(6,2,1,0,0,-.6f));
    Driving v;
    for(unsigned t:{100u,500u,3000u}){
       v.check(j,10,t,0,0);v.check(j,10,t+100,1,0);
       v.check(j,4,t+120,1,0,true,-1,0,0);
    }
    CHECK(v.strikes==2);
    for(int mode=0;mode<4;mode++){
       Driving crash;
       crash.check(j,12,100,0,0);
       crash.check(j,12,150,.6f,0,mode==1,-1);
       crash.check(j,0,180,.8f,0);
       crash.check(j,0,205,.8f,0,mode==0||mode==3,mode==3?1.f:-1.f);
       crash.check(j,0,290,.8f,0);
       CHECK(crash.strikes==(mode==3?0:1));
    }
    Driving brake;
    for(unsigned i=0;i<30;i++)brake.check(j,12-.4f*i,100+30*i,.2f*i,0);
    CHECK(brake.strikes==0);
 }
 Progress balance;
 std::istringstream vm2("VM2 7 1000 3000 3");
 CHECK(balance.read(vm2)&&balance.fares==0);
 CHECK(!balance.settle(true,1001)&&balance.locked==3);
 CHECK(balance.settle(true,400)&&balance.cash==600&&balance.bank==3000&&balance.locked==2);
 CHECK(balance.settle(false,3000)&&!balance.bank&&!balance.locked);
 CHECK(serviceRange==2000.f&&inCallRange(2000)&&!inCallRange(2001));

 CHECK(std::size(firePlans)==12);
 CHECK(validHotspot(24.f,5.5f,false,false));
 CHECK(!validHotspot(25.f,7.f,false,false)&&!validHotspot(15.f,5.f,false,false));
 CHECK(!validHotspot(12.f,9.f,true,false)&&!validHotspot(12.f,9.f,false,true));
 int forestCalls=0,buildingCalls=0;
 for(const auto& plan:firePlans){
    int spots=std::count(plan.steps,plan.steps+plan.count,FireTask::Hotspot);
    if(plan.site==FireSite::Forest){++forestCalls;CHECK(spots==3);}
    if(plan.site==FireSite::Shop||plan.site==FireSite::Hotel){++buildingCalls;CHECK(spots==2);}
    if(plan.site==FireSite::Road)CHECK(!spots);
 }
 CHECK(forestCalls==1&&buildingCalls==2);
 ShuffleBag<std::size(firePlans)> fireDeck;
 std::mt19937 fireRng(7);
 for(int round=0;round<20;round++){
    bool seen[std::size(firePlans)]{};
    for(size_t i=0;i<std::size(firePlans);i++){
       auto index=fireDeck.next(fireRng);CHECK(!seen[index]);seen[index]=true;
       const auto& plan=firePlans[index];
       CHECK(plan.count>=1&&plan.count<=3);
       CHECK(fireResponseTime(plan.count,10)>=95000u);
    }
 }
 CHECK(fireResponseTime(3,1)==fireResponseTime(1,1)+60000u);
 FireCheck f;
 CHECK(f.update(false,true,1500,1500,false)==FireState::Retry);
 f={};
 CHECK(f.update(true,false,0,0,false)==FireState::Lighting);
 CHECK(f.update(true,true,310,310,false)==FireState::Active);
 CHECK(f.update(true,true,5000,5000,false)==FireState::Active);
 CHECK(f.update(false,false,5100,5100,false)==FireState::Cooling);
 CHECK(f.update(true,false,5200,5200,false)==FireState::Active);
 CHECK(f.update(false,false,5300,5300,false)==FireState::Cooling);
 CHECK(f.update(false,false,5900,5900,false)==FireState::Out);
 f={};f.update(true,false,0,0,false);f.update(true,false,400,400,false);
 f.update(false,false,450,450,false);
 CHECK(f.update(false,true,1100,1100,false)==FireState::Uncredited);
 f={};f.update(true,true,0,0,false);
 CHECK(f.update(false,false,80,80,false)==FireState::Cooling);
 CHECK(f.update(false,false,680,680,false)==FireState::Out);
 f={};f.update(true,false,0,0,false);
 CHECK(f.update(false,false,80,80,false)==FireState::Lighting);
 CHECK(f.update(false,false,1500,1500,false)==FireState::Retry);
 f={};f.update(true,true,0,0,false);
 CHECK(f.update(false,false,20,20,false)==FireState::Lighting);
 CHECK(f.update(false,false,1500,1500,false)==FireState::Uncredited);
 f={};f.update(true,true,0,0,false);f.update(true,false,1800,1800,false);
 f.update(false,false,1900,1900,false);
 CHECK(f.update(false,false,2500,2500,false)==FireState::Uncredited);
 f={};f.update(true,true,0xffffff00u,0,true);f.update(true,true,0xffffff40u,64,true);
 f.update(false,false,0xffffff80u,128,true);
 CHECK(f.update(false,false,20,276,true)==FireState::Out);
 CHECK(takedownReward(false,true,true)==250);
 CHECK(takedownReward(false,true,false)==0);
 CHECK(takedownReward(false,false,true)==0);
 CHECK(takedownReward(true,true,true)==0);
 CHECK(takedownReward(true,false,true)==0);
 CHECK(suspectOutcome(false,false,false,false,false)==Outcome::Active);
 CHECK(suspectOutcome(true,true,false,false,false)==Outcome::Lethal);
 CHECK(suspectOutcome(false,true,true,true,true)==Outcome::Knockout);
 CHECK(suspectOutcome(false,false,true,false,false)==Outcome::Lethal);
 CHECK(suspectOutcome(false,false,false,true,false)==Outcome::Lethal);
 CHECK(suspectOutcome(false,false,false,false,true)==Outcome::Incapacitated);
 SuspectCredit pair[2]{};
 CHECK(pair[0].observe(true,false)&&pair[0].observe(false,false));
 CHECK(!pair[1].observe(false,false)&&pair[1].observe(false,true));
 CHECK(activeKnockout(false,false,1)&&activeKnockout(false,true,7));
 CHECK(!activeKnockout(true,true,1)&&!activeKnockout(false,false,7)&&!activeKnockout(false,false,0));
 CHECK(!pistolSupplyEnabled(Police,0)&&pistolSupplyEnabled(Police,1));
 CHECK(!pistolSupplyEnabled(Police,2)&&!pistolSupplyEnabled(Taxi,1));
 LevelAmmo rounds;
 CHECK(rounds.due(1,100));
 rounds.before=20;rounds.attempts=1;rounds.retry=850;
 CHECK(rounds.target()==56&&rounds.added(56)==36&&rounds.added(25)==5);
 CHECK(!rounds.due(1,849)&&rounds.due(1,850));
 rounds.complete=true;
 CHECK(!rounds.due(1,3000)&&rounds.due(2,3000)&&rounds.before==-1);
 CHECK(!suspectStopped(false,false));
 CHECK(suspectStopped(false,true));
 CHECK(suspectStopped(true,false));
 CHECK(suspectStopped(true,true));
 CHECK(outdoorPlacement(false,false,false)==Placement::Create);
 CHECK(outdoorPlacement(true,true,false)==Placement::Move);
 CHECK(outdoorPlacement(true,false,false)==Placement::Unavailable);
 CHECK(outdoorPlacement(true,true,true)==Placement::Unavailable);
 CHECK(requiredOutdoorGroups(1,3)==3&&requiredOutdoorGroups(2,1)==2);
 int spareSpot=2;
 CHECK(spareHeistSpot(2,14,spareSpot,0)==2&&spareHeistSpot(2,14,spareSpot,1)==3);
 CHECK(spareHeistSpot(2,14,spareSpot,2)==-1&&spareSpot==4);
 CHECK(spareHeistSpot(4,4,spareSpot,0)==-1&&spareHeistSpot(6,14,spareSpot,0)==-1);
 CHECK(bankPoint(3,3,.25f,6,1.5f));
 CHECK(!bankPoint(0,0,0,0,2)&&!bankPoint(1,2,0,1,2));
 CHECK(!bankPoint(1,1,3,5,2)&&!bankPoint(1,1,0,5,.5f));
 CHECK(visibleTag(.5f,.5f)&&!visibleTag(-1,.5f)&&!visibleTag(.5f,1.1f));
 CHECK(inCallRange(0)&&inCallRange(2000)&&!inCallRange(2000.1f));
 for(bool pickup:{false,true}){
    CHECK(validBusStop(true,false,10,2000,pickup));
    CHECK(!validBusStop(true,false,10,2001,pickup));
 }
 for(bool scooter:{false,true})
    for(int age=0;age<8;age++)CHECK(pickupScore(2000,age+1,99,scooter)<pickupScore(0,age,0,scooter));
 CHECK(pickupScore(100,8,50,true)<pickupScore(2000,8,50,true));
 CHECK(pickupAllowed(Courier,true)&&!pickupAllowed(Courier,false));
 for(Job j:{Medic,Taxi,Bus})CHECK(!pickupAllowed(j,true)&&pickupAllowed(j,false));
 CHECK(beachDuty(Police,-2351.63f,-5522.83f));
 CHECK(beachDuty(Police,-2101.63f,-5522.83f));
 CHECK(!beachDuty(Police,-1850.f,-5522.83f)&&beachDuty(Police,-2151.63f,-5322.83f));
 for(Job job:{Off,Medic,Fire,Taxi,Courier,Bus})CHECK(!beachDuty(job,-2351.63f,-5522.83f));
 CHECK(!canToggle(Off));
 for(Job j:{Police,Medic,Fire,Taxi,Courier,Bus})CHECK(canToggle(j));
 CHECK(missionAction(false,true,0,0,false)==Action::Start);
 CHECK(missionAction(false,true,1,0,false)==Action::Idle);
 CHECK(missionAction(false,true,0,1,false)==Action::Idle);
 CHECK(missionAction(false,true,0,0,true)==Action::Idle);
 CHECK(missionAction(true,true,3,25,true)==Action::Cancel);
 CHECK(missionAction(true,false,0,0,false)==Action::Continue);
 for(Job j:{Police,Medic,Fire,Bus,Courier,Taxi}){
    Progress p;Run r{j};
    CHECK(cashJob(j)==(j==Bus||j==Courier||j==Taxi));
    for(int level=1;level<=100;level++){
       if(transport(j))r.batch=2+level%2;
       if(j==Courier)r.batch=1+level%3;
       int count=r.quota();
       for(int i=0;i<count;i++){
          CHECK(r.level==level&&r.done==i&&r.payout()==(j==Courier?140+level*25:500+level*100));
          CHECK(r.payout(59999)==r.payout()&&r.payout(60000)==r.payout()+(j==Courier?60:0));
          r.complete(p);
       }
       CHECK(!r.batch);
    }
    CHECK(r.level==101&&p.fares==0);
 }
 Driving damage;
 damage.check(Bus,8,100,0,0,false,0,0,0,1000);
 CHECK(damage.check(Bus,6,140,.3f,0,false,0,0,0,995));
 Progress p;
 std::istringstream old("VM2 250 111 222 0");
 CHECK(p.read(old)&&p.fares==0&&p.cash==111&&p.bank==222);
 for(auto bad:{"VM1 -1","VM2 -1 0 0 0","VM1 5x","","VM2 2"}){std::istringstream s(bad);CHECK(!p.read(s)&&p.fares==0);}
 CHECK(nearest(-800,900).x==-1100.25f && nearest(900,1900).x==773.3f);
 CHECK(nearest(-2193.6f,-5813.6f).y==-5193.9f);
 CHECK(nearest(-3065.7f,-6573.4f).x==-2000.8f);
 CHECK(nearest(1210,2140).x==1194.f);
 CHECK(std::size(hospitals)==11);
 for(const auto& h:hospitals){
    auto chosen=nearest(h.x,h.y);
    CHECK(chosen.x==h.x&&chosen.y==h.y);
    CHECK(std::hypot(h.x+3065.7f,h.y+6573.4f)>100.f); // Key Lento animal hospital
    CHECK(std::hypot(h.x+6873.4f,h.y+9.f)>100.f); // Pet Pep Veterinary
 }
 CHECK(nearest(-6800,-100).x==-6866.2f);
 CHECK(nearest(-3100,4500).x==-2983.9f);
 CHECK(nearest(-1400,2800).x==-1417.6f);
 CHECK(nearest(-1662,-2362).x==-1716.4f);
 CHECK(nearest(1610,-1100).x==1686.2f);
 std::cout<<"Police-only crime suppression, escape distances, vehicle theft rolls, scene retention, melee randomization, incident distribution, police timeout, takeover selection, pursuit scaling, stall recovery, suspect exit and combat, uncapped levels, scaled payouts and early bonuses, bus seats, bus stops, ped pool, visible handoff, walk-in pickup, scooter grace, GPS request, rewards, collision attribution and grouping, street routing, driving, police grace, bearings, fire timing, progression, legacy fare resets, malformed saves and hospital selection passed\n";
}







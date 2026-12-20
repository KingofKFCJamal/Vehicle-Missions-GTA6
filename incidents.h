// Outdoor dispatch points from the local location catalog.
constexpr Place homes[]={
 {{-648,-554,3},"BAM Condos"},{{-465,1229,4},"Vice City Heights"},
 {{-573,30,4},"Meridian Apartments"},{{-854,-803,5},"Neo Paloma"},
 {{-615,-1360,4},"Dock of the Bay"},{{-1179,-1438,3},"Eternity Apartments"},
 {{1719,2144,5},"Jia Condos"},{{-384,1343,5},"Bayside Lofts"},
 {{1780,215,5},"Shiloh Apartments"},{{1944,137,3},"Hathaway Apartments"},
 {{-1311,635,4},"Venture Apartments"},{{-1043,262,3},"Vista al Mar"},
 {{-1383,-448,4},"Aguilar Apartments"},{{1304,908,9},"Beach Rose Apartments"},
 {{2038,964,4},"Ocean Bay Apartments"}
};
constexpr Place banks[]={
 {{-941.90f,-1102.50f,2.60f},"Fleeca Bank"},
 {{1796.36f,506.68f,3.80f},"Fleeca Bank"},
 {{1679.38f,56.89f,3.30f},"Fleeca Bank"},
 {{1500.06f,1811.45f,6.10f},"Fleeca Bank"},
 {{-722.34f,-176.60f,5.07f},"Fleeca Bank"},
 {{-1263.99f,-1696.23f,4.10f},"Fleeca Bank"},
 {{-1726.90f,-487.60f,4.70f},"Fleeca Bank"},
 {{-585.52f,-309.92f,3.40f},"LOM Bank"},
 {{-940.00f,-1250.22f,8.00f},"Sin Frontera National Bank"},
 {{-1318.90f,-1800.26f,4.10f},"LOM Bank"},
 {{1654.69f,32.32f,3.30f},"LOM Bank"},
 {{1744.46f,1316.76f,4.00f},"LOM Bank"},
 {{1409.88f,354.33f,3.80f},"LOM Bank"},
 {{-347.07f,1616.09f,3.10f},"LOM Bank"},
 {{-1393.40f,2803.20f,10.80f},"Druthers State Bank"},
 {{-6933.60f,269.80f,15.00f},"Gibson Brothers Co-op Bank"},
 {{-2687.87f,-6150.73f,5.00f},"Fleeca Bank"},
};
constexpr Place jewelers[]={
 {{1566.75f,228.88f,9.1f},"Legendary Custom Jewelry"},
 {{1658.74f,1340.81f,3.2f},"Ayoka Jewelers"},
 {{-680.4f,-100.3f,4.82f},"Richardson Jewelry"},
 {{-1215.54f,-1715.02f,4.1f},"Donovan Banks Jewelry"},
 {{-333.51f,2254.95f,3.2f},"Roval Jewelry"},
 {{-1761.57f,-2210.5f,5.5f},"Joyeria"},
 {{-6860.f,228.89f,14.f},"Victoria Lee Jeweler"},
 {{1536.52f,2091.48f,6.5f},"Caliber Jewelry"}
};
constexpr const char* calls[]={"Pursuit","Street shooting","Street brawl","Store robbery","Burglary","Mugging","Grand theft auto","Bank robbery","Hostage rescue","Jewelry heist","Drug deal","Armed riot","State prison"};
static_assert(std::size(calls)==int(Incident::Prison)+1);
Facility facility=Facility::None;
const char* callName(){
 if(incident==Incident::Prison&&facility==Facility::Hamlet)return "Hamlet Correctional";
 return calls[int(incident)];
}
int roll100(){return std::uniform_int_distribution<int>(0,99)(pedRandom);}
DispatchHistory dispatchHistory;
// Police-only retail locations from common.rpf/7a4b597030b89851.xml.
constexpr Place retailCalls[]={
 {{1619.66f,212.91f,11.08f},"Podium Sports",false,true},
 {{-279.69f,3962.72f,6.8f},"Podium Sports",false,true},
 {{1454.63f,1293.86f,3.3f},"Podium Sports",false,true},
 {{-1738.93f,-2419.39f,12.01f},"Podium Sports",false,true},
 {{1587.26f,240.43f,17.74f},"Alpha Sports",false,true},
 {{-666.19f,-281.95f,2.8f},"Alpha Sports",false,true},
 {{-154.28f,3953.71f,6.8f},"Alpha Sports",false,true},
 {{1718.01f,-145.1f,4.0f},"Alpha Sports",false,true},
 {{1726.14f,1181.11f,5.1f},"Alpha Sports",false,true},
 {{1815.0f,1314.53f,4.0f},"Alpha Sports",false,true},
 {{-6362.7f,3890.2f,17.8f},"We Have Shoes",false,true},
 {{-318.2f,243.9f,8.3f},"We Have Shoes",false,true},
 {{-563.85f,-63.83f,4.31f},"We Have Shoes",false,true},
 {{1572.84f,1224.87f,3.7f},"We Have Shoes",false,true},
 {{-1184.32f,57.55f,1.41f},"We Have Shoes",false,true},
 {{-318.0f,117.4f,8.3f},"Podium Sports",false,true},
 {{-912.5f,-997.5f,2.6f},"Podium Sports",false,true},
 {{-857.62f,100.27f,4.82f},"Simply Sound",false,true},
 {{-548.36f,-45.03f,5.8f},"Suburban",false,true},
 {{1876.91f,854.51f,4.6f},"Deluge Swimwear",false,true},
 {{1789.3f,1317.78f,4.0f},"Beta Audio Electronics",false,true},
 {{-2947.48f,-6376.89f,3.3f},"Moonstone Boutique",false,true},
 {{-408.82f,1914.94f,3.6f},"Sound4Sound",false,true},
};
const Place* robberySite=nullptr;
constexpr Place prisonYard{{-5211.97f,1638.49f,22.8f},"State Prison yard"};
constexpr Place prisonGate{{-4967.7f,1738.08f,27.f},"State Prison perimeter"};
// TW2_01_PRN_1_GFA_BESPOKE is a building anchor. Search outside after streaming.
constexpr V hamletCorrectional{-2775.38f,-2902.23f,13.0613f};
V prisonCenter{};
// Previously observed pedestrian ground north of the locked reception.
constexpr V hamletYard{-2774.f,-2857.f,10.5f};
constexpr V hamletSectors[]={hamletYard,{-2811.f,-2857.f,10.5f},{-2765.f,-2842.f,10.5f}};
ShuffleBag<3> hamletRotation,stateRotation;
int riotSector=0;
V riotOrigin(bool hamlet,int sector){
 if(hamlet)return hamletSectors[sector];
 V q=prisonYard.at;
 float a=sector*2.094395f;
 q.x+=12.f*cosf(a);q.y+=12.f*sinf(a);return q;
}
bool hamletApproach(V here,V& result){
 float angle=atan2f(here.y-hamletCorrectional.y,here.x-hamletCorrectional.x);
 for(float radius:{85.f,135.f,170.f}){
    for(float delta:{0.f,.7854f,-.7854f,1.5708f,-1.5708f,2.3562f,-2.3562f,3.14159f}){
       V q=hamletCorrectional,node{};
       q.x+=radius*cosf(angle+delta);q.y+=radius*sinf(angle+delta);
       if(!MissionDirections::snap(q,node)||!prisonApproach(distanceTo(node,hamletCorrectional),
          distanceTo(q,node),node.z-hamletCorrectional.z)||!inCallRange(distanceTo(here,node))||indoors(node))continue;
       result=node;return true;
    }
 }
 return false;
}
int prisonSize=0;
Incident layoutCall(){return placementCall(incident,robberySite&&robberySite->store);}
StoreRetry storeRetry,outdoorRetry;
int outdoorPairs=0,dealSize=0,riotSize=0;
bool exteriorOnly=false;
// Remember unusable sites until plugin reload, including between patrols.
std::vector<const Place*> unavailableStores;
int storeRoom(V at){
 if(!nativeExists(0xA3B96F8F322C9361ull))return 0;
 int room=INTERIOR::GET_INTERIOR_AT_COORDS(at);
 if(room>0)return room;
 at.z+=1.f;
 return INTERIOR::GET_INTERIOR_AT_COORDS(at);
}
struct LocalSite {
 const Place* choice=nullptr;
 int eligible=0;
 void consider(const Place& site,V here){
    float gap=distanceTo(here,site.at);
    if(!inCallRange(gap))return;
    if(std::uniform_int_distribution<int>(1,++eligible)(pedRandom)==1)choice=&site;
 }
};
bool siteUnavailable(const Place& s){
 return std::find(unavailableStores.begin(),unavailableStores.end(),&s)!=unavailableStores.end();
}
// Exterior dealership locations from common.rpf/7a4b597030b89851.xml.
constexpr Place dealerships[]={
 {{-1625.12f,-1876.75f,5.3f},"Southside Ubermacht"},
 {{-1638.53f,-1787.65f,5.58f},"Sunrise Premium Autos"},
 {{-1646.22f,-1745.43f,5.5f},"Marlin Motors"},
 {{-587.61f,1457.f,5.f},"Status Auto Imports"},
 {{-2642.02f,826.13f,3.5f},"Leonida Autoworld"},
 {{-1621.2f,412.14f,3.5f},"VC Imports"}
};
const Place* dealership=nullptr;
int lotCount=0;
const Place* selectCall(V here){
 dealership=nullptr;
 outdoorRetry={};outdoorPairs=0;exteriorOnly=false;
 LocalSite shop,home,bank,jewelry,robbery;
 auto check=[&](LocalSite& pool,const Place& s){
    float gap=distanceTo(s.at,here);
    if(!inCallRange(gap))return;
    // A distant unstreamed room cannot be classified until approach.
    bool nearby=gap<45.f;
    if(heistSiteAllowed(s.skipPolice,siteUnavailable(s),nearby,!nearby||storeRoom(s.at)>0))
       pool.consider(s,here);
 };
 for(auto& s:places){
    if(s.store)check(shop,s);
    if(s.food||s.store)check(robbery,s);
 }
 for(auto& s:retailCalls){check(shop,s);check(robbery,s);}
 for(auto& s:homes)home.consider(s,here);
 for(auto& s:banks)check(bank,s);
 for(auto& s:jewelers)check(jewelry,s);
 incident=dispatchHistory.choose(robbery.choice,home.choice,bank.choice,shop.choice||home.choice,pedRandom,jewelry.choice);
 facility=prisonSite(distanceTo(here,prisonYard.at),distanceTo(here,prisonGate.at),distanceTo(here,hamletCorrectional));
 if(facility!=Facility::None&&dispatchHistory.allowed(Incident::Prison,false,false,false,false)&&roll100()<20){
    manhunt=roll100()<50;
    if(facility==Facility::Hamlet&&manhunt&&!hamletApproach(here,prisonCenter)){
       logLine("VehicleMissions: no Hamlet perimeter road, retaining original dispatch");
    }else{
    incident=Incident::Prison;
    if(!manhunt){
       bool hamlet=facility==Facility::Hamlet;
       riotSector=int((hamlet?hamletRotation:stateRotation).next(pedRandom));
       prisonCenter=riotOrigin(hamlet,riotSector);
    }else if(facility==Facility::Leonida)prisonCenter=prisonGate.at;
    prisonSize=prisonCount(manhunt,run.level,roll100());
    }
 }
 // Dispatch history and weights belong to the original call, never the variant.
 escapeCar={};
 if(incident==Incident::Riot)riotSize=footCount(incident,run.level,roll100());
 if(incident==Incident::DrugDeal){deal=dealScene(roll100());dealSize=dealerCount(deal,roll100());}
 scene=interiorCall(incident)?chooseScene(incident,roll100()):HeistScene::None;
 robberySite=nullptr;
 switch(incident){
    case Incident::Bank:robberySite=bank.choice;break;
    case Incident::Burglary:robberySite=home.choice;break;
    case Incident::Jewelry:robberySite=jewelry.choice;break;
    case Incident::Robbery:robberySite=robbery.choice;break;
    case Incident::Hostage:robberySite=(!shop.choice||(home.choice&&roll100()<50))?home.choice:shop.choice;break;
    default:break;
 }
 if(incident==Incident::Hostage&&storeCall(layoutCall()))scene=HeistScene::Hostages;
 return robberySite;
}
bool dispatchRoad(V here,V& at,bool theft=false){
 for(int i=0;i<12;i++){
    float radius=i<9?callRadius(pedRandom):150.f;
    if(!road(here,radius,at,heading,false))continue;
    float gap=distanceTo(here,at);
    if(!inCallRange(gap)||indoors(at))continue;
    if(theft&&(gap<(i<9?theftDispatchDistance:100.f)||(nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(at,6.f,0,70)))))continue;
    return true;
 }
 return false;
}
V branch;
void alignStoreHeight(){
 if(!storeCall(layoutCall())||pinnedBank)return;
 V street{};
 if(!MissionDirections::snap(branch,street)||distanceTo(street,branch)>45.f||indoors(street))return;
 float z=storefrontHeight(branch.z,street.z);
 if(z==branch.z)return;
 branch.z=z;
 mark(branch,instruction);
 logLine("VehicleMissions: corrected elevated store marker using nearby street");
}
bool streetDispatch(const Place* site){
 V here=pos(service),at{};
 if(incident==Incident::Prison){
    phase=EnRoute;started=now();limit=manhunt?travelTime(distanceTo(here,prisonCenter))+30000:0;
    if(facility==Facility::Hamlet)
       mark(prisonCenter,manhunt?"Hamlet Correctional - locate the escapees":"Hamlet Correctional - stop the riot");
    else mark(prisonCenter,manhunt?"State Prison - locate the escapees":"State Prison - retake the yard");
    return true;
 }
 if(incident==Incident::DrugDeal&&deal==DealScene::Driver){
    if(!dispatchRoad(here,at,true))return false;
    phase=EnRoute;started=now();limit=travelTime(distanceTo(here,at))+15000;
    mark(at,callName());return true;
 }
 if(incident==Incident::AutoTheft){
    if(nativeExists(0x9CE61954D5D63565ull)&&roll100()<40){
       LocalSite lots;
       for(auto& lot:dealerships)if(dealershipRange(distanceTo(here,lot.at)))lots.consider(lot,here);
       if((dealership=lots.choice)){
          lotCount=dealershipThieves(roll100());
          static char label[96];
          sprintf_s(label,"Grand theft auto - %s",dealership->name);
          phase=EnRoute;started=now();limit=travelTime(distanceTo(here,dealership->at))+15000;
          mark(dealership->at,label);return true;
       }
    }
    if(!dispatchRoad(here,at,true))return false;
    phase=EnRoute;started=now();limit=travelTime(distanceTo(here,at))+15000;
    mark(at,"Grand theft auto");return true;
 }
 static char msg[112];
 if(site){
    if(interiorCall(layoutCall())){branch=site->at;storeRetry={};at=branch;}
    else if(!MissionDirections::snap(site->at,at)||!inCallRange(distanceTo(here,at))||distanceTo(at,site->at)>=115||indoors(at))
       at=site->at;
    sprintf_s(msg,"%s - %s",callName(),site->name);
 }else{
    if(!dispatchRoad(here,at))return false;
    sprintf_s(msg,"%s reported",callName());
 }
 phase=EnRoute;mark(at,msg);started=now();limit=travelTime(distanceTo(here,at))+15000;
 return true;
}
// Reject doors and exterior edges even if the center probe overlaps the shop.
bool storeClearance(V center,int room,float radius){
 for(int i=0;i<8;i++){
    float a=i*.78539816f;
    V probe{center.x+cosf(a)*radius,center.y+sinf(a)*radius,center.z};
    if(INTERIOR::GET_INTERIOR_AT_COORDS(probe)!=room)return false;
 }
 return true;
}
// Sample walkable points on the same floor as the branch location.
int bankLayout(V (&points)[18],int& count,int& n){
 if(!nativeExists(0xA3B96F8F322C9361ull)||!nativeExists(0xA89B909E4BE89767ull))return 0;
 bool store=storeCall(layoutCall());
 int room=0;n=0;
 if(store){
    room=storeRoom(branch);
    if(room<=0){logLine("VehicleMissions: store interior ID not loaded");return 0;}
 }
 for(int i=0;i<25&&!room;i++){
    float r=i?1.5f*(1+(i-1)/8):0.f,a=i*.78539816f;
    V q{branch.x+r*cosf(a),branch.y+r*sinf(a),branch.z};
    int found=INTERIOR::GET_INTERIOR_AT_COORDS(q);
    if(found>0)room=found;
 }
 if(!room)return 0;
 if(!pinnedBank&&nativeExists(0x4097FE9742C2CC15ull)&&nativeExists(0x7EB09FAAF802E5F4ull)){
    INTERIOR::PIN_INTERIOR_IN_MEMORY(room);pinnedBank=room;
 }
 if(store&&nativeExists(0x2BA240376BEA9F2Dull)&&!INTERIOR::IS_INTERIOR_READY(room)){
    logLine("VehicleMissions: store interior still loading");return 0;
 }
 unsigned begin=now();
 while(now()-begin<2200&&nativeExists(0x2BA240376BEA9F2Dull)&&!INTERIOR::IS_INTERIOR_READY(room)){
    if(cancelRequested()||!live(owner))return 0;
    WAIT(0);
 }
 bool retry=store&&storeRetry.attempts>0;
 int safe=0;
 for(int i=0;i<(retry?161:97)&&n<18;i++){
    float r=i?(retry?.75f:1.25f)*(1+(i-1)/16):0.f;
    float a=i*2.39996f+(retry?storeRetry.attempts*.41f:0.f);
    V q{branch.x+r*cosf(a),branch.y+r*sinf(a),branch.z};
    if(retry)q.z+=(i%3==0?1.f:i%3==1?.45f:0.f);
    alignas(16) V floor{};
    if(!PATHFIND::GET_SAFE_COORD_FOR_PED(q,FALSE,Any(&floor),0))continue;
    ++safe;
    // A nav node may be at body height or on another storey.
    if(std::hypot(floor.x-branch.x,floor.y-branch.y)>8.f)continue;
    bool duplicate=false;
    for(int k=0;k<n;k++)if(std::hypot(floor.x-points[k].x,floor.y-points[k].y)<1.35f)duplicate=true;
    if(duplicate)continue;
    float navZ=floor.z;
    if(!policeFloor(floor,branch.z,room)||fabsf(navZ-floor.z)>1.35f)continue;
    V check=floor;check.z+=.65f;
    float spacing=100;
    for(int k=0;k<n;k++)spacing=std::min(spacing,distanceTo(points[k],floor));
    if(!bankPoint(room,INTERIOR::GET_INTERIOR_AT_COORDS(check),floor.z-branch.z,distanceTo(floor,branch),spacing))continue;
    if(!storeClearance(check,room,retry?1.f:1.35f))continue;
    points[n++]=floor;
 }
 // A shop navmesh can return the same exterior sidewalk for every query.
 // Probe floor collision inside the footprint, keeping the same room and spacing tests.
 if(store&&heistCapacity(scene,n)<count){
    for(int i=0;i<65&&heistCapacity(scene,n)<count;i++){
       float a=i*2.39996f,r=i?1.5f*(1+(i-1)/16):0.f;
       V floor{branch.x+r*cosf(a),branch.y+r*sinf(a),branch.z};
       if(!policeFloor(floor,branch.z,room))continue;
       V check=floor;check.z+=.65f;
       float spacing=100.f;
       for(int k=0;k<n;k++)spacing=std::min(spacing,distanceTo(points[k],floor));
       if(!bankPoint(room,INTERIOR::GET_INTERIOR_AT_COORDS(check),floor.z-branch.z,distanceTo(floor,branch),spacing))continue;
       V head=check;head.z+=1.f;
       if(!storeClearance(check,room,1.f)||INTERIOR::GET_INTERIOR_AT_COORDS(head)!=room)continue;
       alignas(16) V walk{};
       if(!PATHFIND::GET_SAFE_COORD_FOR_PED(floor,FALSE,Any(&walk),0)||
          std::hypot(walk.x-floor.x,walk.y-floor.y)>.85f||fabsf(walk.z-floor.z)>1.3f)continue;
       points[n++]=floor;
    }
 }
 // Keep the largest set of points sharing one floor. Prefer the lower plane on a tie.
 if(n){
    int best=0;float reference=points[0].z;
    for(int i=0;i<n;i++){
       int matches=0;
       for(int j=0;j<n;j++)matches+=sameLobbyFloor(points[i].z,points[j].z);
       if(matches>best||(matches==best&&points[i].z<reference)){best=matches;reference=points[i].z;}
    }
    n=int(std::remove_if(points,points+n,[&](V q){return !sameLobbyFloor(q.z,reference);})-points);
 }
 if(store){
    char details[180];sprintf_s(details,"VehicleMissions: %s attempt=%d interior=%d walkable=%d usable=%d",
       robberySite->name,storeRetry.attempts+1,room,safe,n);logLine(details);
    // Prefer the nearest points within each clearance tier.
    std::stable_sort(points,points+n,[&](V a,V b){return distanceTo(a,branch)<distanceTo(b,branch);});
    std::stable_partition(points,points+n,[&](V q){q.z+=.65f;return storeClearance(q,room,2.5f);});
 }
 count=std::min(count,heistCapacity(scene,n));
 if(count<(store?1:2))return 0;
 if(scene!=HeistScene::Hostages)return room;
 for(int i=0;i<count*2;i+=2){
    for(int j=i+2;j<count*2;j++)
       if(distanceTo(points[i],points[j])<distanceTo(points[i],points[i+1]))std::swap(points[i+1],points[j]);
 }
 return room;
}
// Stage the entire group before handing any of them weapons or AI tasks.
void discardBankPair(Crew& c){
 if(c.vehicle.valid())retainSceneEntity(c.vehicle,true);
 releaseCuffs(c);
 for(auto ref:{&c.group[0],&c.civilian}){
    if(exists(*ref)&&!IS_PED_A_PLAYER(*ref))DELETE_PED(Any(ref));
    *ref={};
 }
 c={};
}
// One creation per slot. Allow the actor to settle while the
// game is still resolving their interior ownership.
bool placeInteriorActor(Ped& e,bool civilian,int lobby,V* spots,int slot,int reserved,int n,int& next){
 V& floor=spots[slot];
 if(cancelRequested()||!live(owner)||e.valid())return false;
 V at=floor; // spawnPed applies the standing offset.
 auto id=civilian?modelKey(civilians[riders.next(pedRandom)]):modelKey(suspects[offenders.next(pedRandom)]);
 if(!spawnScenePed(id,at,heading,e,civilian&&holdingHostages()))return false;
 SET_ENTITY_AS_MISSION_ENTITY(e,TRUE,TRUE);
 if(!civilian&&incident==Incident::Bank&&nativeExists(0xCF6A2BCFB8CA6797ull)){
    SET_ENTITY_ONLY_DAMAGED_BY_PLAYER(e,TRUE);
    for(auto& c:crews)if(c.group[0]==e)c.bankProtected=true;
 }
 if(civilian){if(holdingHostages())protectCaptive(e,true);guardCivilian(e,true);}
 SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e,TRUE);
 if(nativeExists(0x12B7F8D164611CE5ull))SET_ENTITY_LOAD_COLLISION_FLAG(e,TRUE);
 SET_ENTITY_VISIBLE(e,TRUE);
 TASK::TASK_STAND_STILL(e,30000);
 unsigned start=now();
 int validFrames=0,moves=0;
 for(;;){
    WAIT(0);
    if(cancelRequested()||!live(owner)||!live(e))return false;
    unsigned elapsed=now()-start;
    if(elapsed<80)continue;
    V actual=pos(e);
    int entityRoom=INTERIOR::GET_INTERIOR_FROM_ENTITY(e);
    int spatialRoom=INTERIOR::GET_INTERIOR_AT_COORDS(actual);
    V expected=floor;expected.z+=.95f;
    float gap=distanceTo(actual,expected);
    bool ok=interiorActorReady(layoutCall(),lobby,entityRoom,spatialRoom,gap,renderable(e),IS_PED_HUMAN(e))&&
       groundedActor(e,floor,lobby)&&storeClearance(actual,lobby,1.f);
    validFrames=ok?validFrames+1:0;
    // Keep the original ped and all previously accepted slots. Only move a
    // failed staging candidate to an unused floor point before the call starts.
    if(!ok&&elapsed>=1000&&nativeExists(0x53E25C7ADC65CCAEull)){
       int spare=spareHeistSpot(reserved,n,next,moves);
       if(spare>=0){
          std::swap(floor,spots[spare]);
          V standing=floor;standing.z+=.95f;
          SET_ENTITY_COORDS_NO_OFFSET(e,standing,FALSE,FALSE,FALSE,0.f);
          ++moves;start=now();validFrames=0;
          char msg[128];sprintf_s(msg,"VehicleMissions: moving existing %s slot=%d to spare floor %d",civilian?"civilian":"suspect",slot,spare);
          logLine(msg);
          continue;
       }
    }
    if(validFrames>=2||elapsed>=3000){
       char msg[192];sprintf_s(msg,"VehicleMissions: %s slot=%d lobby=%d entity=%d spatial=%d gap=%.2f floor=%.2f actorZ=%.2f %s",
          callName(),slot,lobby,entityRoom,spatialRoom,gap,floor.z,actual.z,ok?"accepted":"invalid");
       logLine(msg);
       return ok;
    }
 }
}
const char* heistAction(){
 switch(scene){
    case HeistScene::Hostages:return "Hostages";
    case HeistScene::Getaway:return "Getaway";
    case HeistScene::Shootout:return "Shootout";
    default:return "";
 }
}
bool streetNode(V center,V& node,float& h,bool parking){
 for(int i=0;i<17;i++){
    float radius=i?12.f*(1+(i-1)/8):0.f;
    V q{center.x+radius*cosf(i*.7854f),center.y+radius*sinf(i*.7854f),center.z};
    alignas(16) V candidate{};alignas(16) float dir[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(q,Any(&candidate),Any(dir),1,3.f,0)||
       distanceTo(center,candidate)>(parking?48.f:85.f)||indoors(candidate))continue;
    if(parking&&(distanceTo(pos(owner),candidate)<9.f||
       (nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(candidate,5.f,0,70)))))continue;
    node=candidate;h=dir[0];return true;
 }
 return false;
}
bool prepareCar(int count){
 V at{};float h=0;
 if(!streetNode(branch,at,h,true))return false;
 auto& car=crews[0].vehicle;
 if(!spawnGetaway(at,h,car)||!live(car))return false;
 SET_ENTITY_AS_MISSION_ENTITY(car,TRUE,TRUE);
 if(nativeExists(0xF8A2AA2669087595ull))SET_VEHICLE_DOORS_LOCKED(car,1);
 return GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(car)>=count-1&&IS_VEHICLE_SEAT_FREE(car,-1);
}
void equipHeistArmor(Crew& c){
 auto e=c.group[0];
 int hp=GET_ENTITY_HEALTH(e);
 SET_PED_MAX_HEALTH(e,GET_ENTITY_MAX_HEALTH(e,FALSE)+50);
 SET_ENTITY_HEALTH(e,hp+50,Entity{},FALSE,FALSE);
 c.armor.previous=GET_ENTITY_HEALTH(e);
}
// An exterior retry changes only the floor point. Never replace an assigned
// character, reset its health, or convert a casualty into a fresh objective.
bool placeOutside(Ped& who,bool civilian,V floor){
 if(cancelRequested()||!live(owner)||!policeFloor(floor,floor.z,0))return false;
 auto action=outdoorPlacement(who.valid(),live(who),exists(who)&&IS_PED_A_PLAYER(who));
 if(action==Placement::Unavailable)return false;
 if(action==Placement::Create)return spawnPerson(floor,heading,who,{},civilian,0,true,true);
 if(!nativeExists(0x53E25C7ADC65CCAEull)||WAS_PED_KNOCKED_OUT(who))return false;
 TASK::CLEAR_PED_TASKS(who,TRUE,FALSE);
 SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(who,TRUE);
 if(run.job==Police&&civilian){
    if(holdingHostages())protectCaptive(who,true);
    guardCivilian(who,true);
 }
 V standing=floor;standing.z+=.95f;
 SET_ENTITY_COORDS_NO_OFFSET(who,standing,FALSE,FALSE,FALSE,0.f);
 SET_ENTITY_VISIBLE(who,TRUE);
 TASK::TASK_STAND_STILL(who,30000);
 unsigned began=now();
 int stable=0;
 do{
    WAIT(0);
    if(cancelRequested()||!live(owner)||!live(who))return false;
    if(now()-began<80u)continue;
    bool ready=groundedActor(who,floor,0)&&IS_PED_HUMAN(who)&&
       (renderable(who)||(run.job==Police&&distanceTo(pos(owner),floor)>60.f));
    stable=ready?stable+1:0;
    if(stable>=2){
       logLine(civilian?"VehicleMissions: reused civilian outside":"VehicleMissions: reused suspect outside");
       return true;
    }
 }while(now()-began<1600u);
 return false;
}
bool stageInterior(int lobby,V* spots,int count,int n,bool exterior=false){
 if(scene==HeistScene::Getaway&&!live(crews[0].vehicle)&&!prepareCar(count)){
    auto& car=crews[0].vehicle;
    retainSceneEntity(car,true);car={};
    if(cancelRequested()||!live(owner)||n<2)return false;
    scene=HeistScene::Shootout;
    count=std::min(count,n/2);
    if(!exterior&&incident==Incident::Bank&&count<2)return false;
 }
 bool paired=scene!=HeistScene::Getaway;
 int stride=paired?2:1;
 outdoorPairs=count;
 int next=count*stride;
 for(int j=0;j<count;j++){
    Crew& c=crews[j];int k=j*stride;
    auto place=[&](Ped& who,bool civilian,int slot){
       if(!exterior)return placeInteriorActor(who,civilian,lobby,spots,slot,count*stride,n,next);
       return placeOutside(who,civilian,spots[slot]);
    };
    if((paired&&!place(c.civilian,true,k+1))||!place(c.group[0],false,k)){
       return false;
    }
 }
 for(int j=0;j<count;j++){
    auto& c=crews[j];Ped e=c.group[0];
    if(!live(e)||(paired&&!live(c.civilian)))return false;
    if(c.loadoutReady)continue;
    if(!equipSuspect(e,incident,pedRandom))return false;
    c.loadoutReady=true;
    c.bankProtected=incident==Incident::Bank;
    if(exterior&&c.bankProtected&&nativeExists(0xCF6A2BCFB8CA6797ull))SET_ENTITY_ONLY_DAMAGED_BY_PLAYER(e,TRUE);
    arm(e);equipHeistArmor(c);
    if(scene!=HeistScene::Getaway&&nativeExists(0x65042FA8B2635EFFull))SET_PED_COMBAT_MOVEMENT(e,0);
    if(paired)guardCivilian(c.civilian);
 }
 for(int j=0;j<count;j++){
    auto& c=crews[j];Ped e=c.group[0];
    for(int slot=0;slot<stride;slot++){
       Ped actor=slot?c.civilian:e;
       if(exterior){if(!live(actor))return false;continue;}
       if(!renderable(actor))return false;
       V at=pos(actor);
       if(!groundedActor(actor,spots[j*stride+slot],lobby)||
          !interiorActorInside(layoutCall(),lobby,INTERIOR::GET_INTERIOR_FROM_ENTITY(actor),INTERIOR::GET_INTERIOR_AT_COORDS(at))||
          !storeClearance(at,lobby,1.f))return false;
    }
    if(holdingHostages()&&!unarmedCaptive(c.civilian))return false;
 }
 // No live hostage or combat tasks until every role is placed.
 for(int j=0;j<count;j++){
    auto& c=crews[j];Ped e=c.group[0];
    SET_PED_KEEP_TASK(e,TRUE);
    if(holdingHostages()){
       restrainHostage(c);
       TASK::TASK_TURN_PED_TO_FACE_ENTITY(e,c.civilian,180000,0,0,0);
    }else if(scene==HeistScene::Shootout){
       c.opponent=c.civilian;
       TASK::TASK_COMBAT_PED(e,c.civilian,0,16,0,0);
       TASK::TASK_FLEE_PED(c.civilian,e,0,20000);
    }else TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
 }
 crewCount=count;target=crews[0].group[0];phase=Chase;started=now();limit=120000;
 mark(pos(target),callName());
 char msg[160];sprintf_s(msg,"VehicleMissions: %s at %s | %s | room=%d points=%d suspects=%d",
    callName(),robberySite->name,heistAction(),lobby,n,count);logLine(msg);
 return true;
}
struct LotSpot {V at,door;float facing;};
int planLot(LotSpot (&spots)[2]){
 int found=0,nodes=0;
 int pass=outdoorRetry.attempts;
 V officer=pos(owner);
 // Prefer the showroom frontage. On later passes include adjacent streets.
 for(int k=0;k<(pass?16:6)&&found<lotCount;k++){
    float r=k?12.f+float(k/4)*12.f:0.f,theta=k*2.39996f+pass*.85f;
    V probe{goal.x+r*cosf(theta),goal.y+r*sinf(theta),goal.z};
    alignas(16) V node{};alignas(16) float facing[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(probe,Any(&node),Any(facing),1,3.f,0)||
       distanceTo(node,goal)>85.f||fabsf(node.z-goal.z)>10.f||indoors(node))continue;
    ++nodes;
    float h=facing[0],a=h*.017453293f,x=cosf(a),y=sinf(a);
    float nearSide=((goal.x-node.x)*x+(goal.y-node.y)*y)<0?-1.f:1.f;
    for(float side:{nearSide,-nearSide}){
       if(side!=nearSide&&!pass)break;
       for(float shift:{0.f,10.f,-10.f,19.f,-19.f}){
          for(float offset:{5.f,3.f,1.8f}){
             V at{node.x+side*offset*x-shift*y,node.y+side*offset*y+shift*x,node.z};
             if(!lotSpotAllowed(distanceTo(goal,at),distanceTo(officer,at),found?distanceTo(spots[0].at,at):100.f))continue;
             if(nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(at,5.f,0,70)))continue;
             if(!streetSpawnFloor(at,{},true))continue;
             for(float sign:{1.f,-1.f}){
                V door{at.x-3.f*sign*x,at.y-3.f*sign*y,at.z};
                if(!streetSpawnFloor(door,{},true)||fabsf(door.z-at.z)>.75f||
                   (nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(door,2.f,0,70))))continue;
                spots[found++]={at,door,sign>0?h:fmodf(h+180.f,360.f)};
                if(found==lotCount)return found;
                break;
             }
          }
       }
    }
 }
 char msg[150];sprintf_s(msg,"VehicleMissions: %s lot check pass=%d roads=%d valid=%d/%d",dealership->name,pass+1,nodes,found,lotCount);
 logLine(msg);return found;
}
bool stageDealership(){
 LotSpot spots[2]{};
 int count=planLot(spots);
 if(!count||(count<lotCount&&distanceTo(pos(owner),goal)>65.f))return false;
 for(int j=0;j<count;j++){
    auto& c=crews[j];auto& spot=spots[j];
    if(j)spot.facing=spots[0].facing;
    if(!spawnGetaway(spot.at,spot.facing,c.vehicle))return false;
    SET_ENTITY_AS_MISSION_ENTITY(c.vehicle,TRUE,TRUE);
    SET_ENTITY_VISIBLE(c.vehicle,TRUE);
    if(nativeExists(0xF8A2AA2669087595ull))SET_VEHICLE_DOORS_LOCKED(c.vehicle,1);
    auto& e=c.group[0];
    if(!spawnPerson(spot.door,spot.facing,e,c.vehicle,false,0,true)||!equipSuspect(e,incident,pedRandom))return false;
 }
 for(int j=0;j<count;j++){
    auto& c=crews[j];auto e=c.group[0];
    if(!live(e)||!live(c.vehicle)||!IS_VEHICLE_SEAT_FREE(c.vehicle,-1))return false;
    SET_PED_KEEP_TASK(e,TRUE);
    auto& theft=c.thefts[0];
    theft.car=c.vehicle;theft.began=now();theft.roll.decided=true;
    TASK::TASK_ENTER_VEHICLE(e,c.vehicle,9000,-1,3.f,0);
 }
 crewCount=count;target=crews[0].group[0];phase=Chase;started=now();limit=120000;
 mark(pos(target),"Grand theft auto - dealership theft");
 char info[112];sprintf_s(info,"VehicleMissions: dealership theft at %s, suspects=%d",dealership->name,count);
 logLine(info);return true;
}
// Probe all three positions before a spawned car can obstruct ground tests.
bool theftLayout(V& at,float& h,V& passengerSide,V& driverSide){
 float a=h*.017453293f;
 for(float shift:{0.f,9.f,-9.f,18.f,-18.f,30.f,-30.f}){
    V q{goal.x-shift*sinf(a),goal.y+shift*cosf(a),goal.z};
    alignas(16) V node{};alignas(16) float direction[4]{};
    float facing=h;
    if(shift!=0.f){
       if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(q,Any(&node),Any(direction),1,3.f,0)||
          distanceTo(q,node)>12.f||fabsf(node.z-goal.z)>5.f)continue;
       q=node;facing=direction[0];
    }
    if(distanceTo(q,pos(owner))<8.f||!streetSpawnFloor(q,{},true)||
       (nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(q,5.f,0,70))))continue;
    float angle=facing*.017453293f,x=cosf(angle),y=sinf(angle);
    auto side=[&](float sign,V& result){
       for(float width:{3.f,4.f,2.65f}){
          for(float along:{0.f,1.5f,-1.5f}){
             V point{q.x+sign*width*x-along*y,q.y+sign*width*y+along*x,q.z};
             if(!streetSpawnFloor(point,{},true)||fabsf(point.z-q.z)>.85f)continue;
             if(nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(point,1.8f,0,70)))continue;
             result=point;return true;
          }
       }
       return false;
    };
    if(!side(-1.f,driverSide)||!side(1.f,passengerSide))continue;
    at=q;h=facing;return true;
 }
 logLine("VehicleMissions: carjacking - no clear road and door positions");
 return false;
}
bool stageCarjacking(Crew& c,V at,float h){
 V passengerSide{},driverSide{};
 if(!theftLayout(at,h,passengerSide,driverSide))return false;
 if(!spawnGetaway(at,h,c.vehicle))return false;
 SET_ENTITY_AS_MISSION_ENTITY(c.vehicle,TRUE,TRUE);
 SET_ENTITY_VISIBLE(c.vehicle,TRUE);
 if(!spawnPerson(passengerSide,h,c.civilian,c.vehicle,true,0,true)||!live(c.vehicle))return false;
 SET_PED_INTO_VEHICLE(c.civilian,c.vehicle,-1);
 WAIT(0);
 if(!live(c.vehicle)||!live(c.civilian)||GET_PED_IN_VEHICLE_SEAT(c.vehicle,-1)!=c.civilian)return false;
 auto& thief=c.group[0];
 if(!spawnPerson(driverSide,h,thief,c.vehicle,false,0,true)||!live(c.vehicle)||!live(c.civilian))return false;
 if(!equipSuspect(thief,incident,pedRandom)||!live(c.vehicle)||!live(c.civilian))return false;
 SET_PED_KEEP_TASK(thief,TRUE);
 auto& theft=c.thefts[0];
 theft.car=c.vehicle;theft.began=now();theft.roll.decided=true;
 TASK::TASK_ENTER_VEHICLE(thief,c.vehicle,9000,-1,3.f,0);
 crewCount=1;target=thief;phase=Chase;started=now();limit=120000;
 mark(pos(thief),"Grand theft auto - intercept the thief");
 logLine("VehicleMissions: carjacking started with a civilian driver");
 return true;
}
void burglaryCar(Crew& c,V at,float h){
 if(!getawayReady(incident,roll100())||!live(c.group[0])||indoors(at)||
    distanceTo(pos(c.group[0]),at)>22.f||distanceTo(pos(owner),at)<12.f||
    !nativeExists(0xC9BAE7E4AD0BA2FCull)||exists(GET_CLOSEST_VEHICLE(at,6.f,0,70)))return;
 if(!spawnGetaway(at,h,c.vehicle)||!live(c.group[0])||!live(owner)||cancelRequested())return;
 SET_ENTITY_AS_MISSION_ENTITY(c.vehicle,TRUE,TRUE);
 if(nativeExists(0xF8A2AA2669087595ull))SET_VEHICLE_DOORS_LOCKED(c.vehicle,1);
 auto& escape=c.thefts[0];
 escape.car=c.vehicle;escape.began=now();escape.roll.decided=true;
 TASK::TASK_ENTER_VEHICLE(c.group[0],c.vehicle,9000,-1,3.f,0);
 logLine("VehicleMissions: burglar running to staged getaway vehicle");
}
#include "deals.h"
#include "riot.h"
#include "prison.h"
#include "exterior.h"
bool startStreet(){
 if(incident==Incident::Prison)return stagePrison();
 if(incident==Incident::Riot)return stageRiot();
 if(incident==Incident::DrugDeal)return stageDrugDeal();
 if(incident==Incident::AutoTheft)return dealership?stageDealership():stageCarjacking(crews[0],goal,heading);
 if(!outdoorPairs)outdoorPairs=footCount(incident,run.level,roll100());
 if(interiorCall(layoutCall())&&!exteriorOnly){
    V spots[18]{};int n=0,count=outdoorPairs;
    int lobby=bankLayout(spots,count,n);
    if(!lobby){
       if(cancelRequested()||!live(owner)){releaseBank();return false;}
       if(storeRetry.failed(now(),distanceTo(pos(owner),branch))){
          logLine("VehicleMissions: waiting for interior floor points before spawning");
          return true;
       }
    }else{
       if(stageInterior(lobby,spots,count,n))return true;
       // Retain the same crew, including partially placed pairs, across the move.
       if(cancelRequested()||!live(owner)){releaseBank();return false;}
    }
    exteriorOnly=true;
    logLine("VehicleMissions: interior failed, looking for exterior placement");
 }
 int count=outdoorPairs;
 V anchor=goal,pairPoints[2*maxSuspectGroups]{};
 if(!exteriorLayout(pairPoints,count,anchor))return false;
 if(exteriorOnly){
    if(!stageInterior(0,pairPoints,count,count*2,true))return false;
    releaseBank();
    notifyPlayer("Dispatch update - suspects outside the building");
    return true;
 }
 auto melee=brawlPool(pedRandom);
 size_t nextMelee=0;
 for(int j=0;j<count;j++){
    auto& c=crews[j];
    V spot=pairPoints[2*j];
    auto& e=c.group[0];
    if(!placeOutside(e,false,spot))return false;
    if(!c.loadoutReady&&incident==Incident::Brawl){
       Hash equipped=0x5595784Fu;
       while(nextMelee<melee.size()&&live(e)&&!cancelRequested()){
          Hash item=melee[nextMelee++];
          if(giveWeapon(e,item)){equipped=item;break;}
       }
       if(!live(e)||cancelRequested())return false;
       WEAPON::SET_CURRENT_PED_WEAPON(e,equipped,TRUE,0,FALSE,FALSE,0);
       char line[96];sprintf_s(line,"VehicleMissions: brawl suspect %d kit %08X",j+1,equipped);logLine(line);
    }else if(!c.loadoutReady&&!equipSuspect(e,incident,pedRandom))return false;
    c.loadoutReady=true;
    SET_PED_KEEP_TASK(e,TRUE);
    if(incident!=Incident::Burglary&&incident!=Incident::AutoTheft){
       spot=pairPoints[2*j+1];
       if(!placeOutside(c.civilian,true,spot))return false;
       guardCivilian(c.civilian);
       if(holdingHostages()){
          if(!unarmedCaptive(c.civilian))return false;
          restrainHostage(c);
          TASK::TASK_TURN_PED_TO_FACE_ENTITY(e,c.civilian,180000,0,0,0);
       }
    }
    ++crewCount;
 }
 if(!live(owner)||cancelRequested())return false;
 if(incident==Incident::Burglary)burglaryCar(crews[0],anchor,heading);
 if(cancelRequested()||!live(owner))return false;
 started=now();limit=120000;phase=Chase;target=crews[0].group[0];
 if(!live(target))return false;
 mark(pos(target),callName());logLine(callName());
 return true;
}
void freeHostage(Crew& c){
 if(c.freed||!live(c.civilian))return;
 c.freed=true;
 releaseCuffs(c);
 TASK::CLEAR_PED_TASKS(c.civilian,TRUE,FALSE);
 TASK::TASK_FLEE_PED(c.civilian,c.group[0],0,20000);
 nextNotice=0;
}
bool robberyAlert(Ped e){
 int playerRoom=INTERIOR::GET_INTERIOR_FROM_ENTITY(owner);
 if(playerRoom<=0)playerRoom=INTERIOR::GET_INTERIOR_AT_COORDS(pos(owner));
 int suspectRoom=INTERIOR::GET_INTERIOR_FROM_ENTITY(e);
 if(interiorCall(incident)&&suspectRoom==0)suspectRoom=INTERIOR::GET_INTERIOR_AT_COORDS(pos(e));
 return (playerRoom>0&&playerRoom==suspectRoom)||
    HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,owner,TRUE,TRUE)||IS_PED_IN_COMBAT(e,owner);
}
void streetBehavior(Crew& c,unsigned t){
 auto e=c.group[0],b=c.civilian;
 bool civilian=live(b)&&!WAS_PED_KNOCKED_OUT(b);
 bool engaged=incident==Incident::Brawl&&(distanceTo(pos(e),pos(owner))<16||HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,owner,TRUE,TRUE));
 bool first=!c.lastAttack;
 if(holdingHostages())return; // Captors fight through footFire.
 if(incident==Incident::AutoTheft||incident==Incident::Burglary||incident==Incident::Mugging){
    if(!c.running&&incident==Incident::AutoTheft){
       c.running=true;
       TASK::TASK_FLEE_PED(e,owner,0,30000);
    }else if(first){
       if(civilian){
          TASK::TASK_HANDS_UP(b,5000,e,0,0);
          TASK::TASK_TURN_PED_TO_FACE_ENTITY(e,b,4000,0,0,0);
       }else TASK::TASK_STAND_STILL(e,4500);
    }else if(c.running&&t-c.lastAttack>4000&&!IS_PED_FLEEING(e))TASK::TASK_FLEE_PED(e,owner,0,30000);
 }else{
    Ped opponent=engaged||!civilian||storeCall(incident)?owner:b;
    if(c.opponent!=opponent||(!IS_PED_IN_COMBAT(e,opponent)&&t-c.lastAttack>3000)){
       c.opponent=opponent;
       TASK::TASK_COMBAT_PED(e,opponent,0,16,0,0);
       if(first&&civilian&&incident==Incident::Brawl)TASK::TASK_COMBAT_PED(b,e,0,16,0,0);
       if(first&&civilian&&incident==Incident::Shooting)TASK::TASK_FLEE_PED(b,e,0,18000);
    }
 }
 if(first||t-c.lastAttack>4000)c.lastAttack=t;
}


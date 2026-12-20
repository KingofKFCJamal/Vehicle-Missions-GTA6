#pragma once
// ViceHook clears drawing commands every frame. A separate script fiber
// keeps the panel visible while spawnPed and giveWeapon yield.
struct PrisonLoading {
 int placed=0,total=0;
 struct Scope {
    PrisonLoading& state;
    Scope(PrisonLoading& s,int count):state(s){state.placed=0;state.total=count;}
    ~Scope(){state.total=0;}
 };
} prisonLoading;
bool stagePrison(){
 V points[maxSuspectGroups]{};int n=0;
 bool hamlet=facility==Facility::Hamlet;
 float gap=distanceTo(pos(owner),goal);
 bool yard=!manhunt;
 if(yard){
    const V officer=pos(owner);
    std::array<std::vector<V>,3> groups;
    auto accept=[&](V safe,float spacing){
       if(distanceTo(safe,officer)<6.f||indoors(safe))return;
       if(!hamlet&&distanceTo(prisonYard.at,safe)>23.f)return;
       for(auto& group:groups)for(auto at:group)
          if(std::hypot(at.x-safe.x,at.y-safe.y)<spacing)return;
       if(!streetSpawnFloor(safe,{},true))return;
       if(!hamlet&&fabsf(safe.z-prisonYard.at.z)>1.8f)return;
       if(hamlet&&!hamletYardSpot(safe.x,safe.y,safe.z))return;
       if(nativeExists(0x03AC94F6EDA40B54ull)&&PATHFIND::IS_POINT_ON_ROAD(safe,{}))return;
       int section=0;
       for(int k=1;k<3;k++)if(distanceTo(safe,riotOrigin(hamlet,k))<
          distanceTo(safe,riotOrigin(hamlet,section)))section=k;
       groups[section].push_back(safe);
    };
    float rotation=std::uniform_real_distribution<float>(0.f,6.283185f)(pedRandom);
    for(int pass=0;pass<3;pass++){
       int section=(riotSector+pass)%3;
       V origin=riotOrigin(hamlet,section);
       for(int i=0;i<112&&groups[section].size()<size_t(prisonSize);i++){
          float a=rotation+i*2.39996f,r=1.f+float(i%17)*1.12f;
          V q{origin.x+r*cosf(a),origin.y+r*sinf(a),origin.z};
          alignas(16) V safe{};
          if(PATHFIND::GET_SAFE_COORD_FOR_PED(q,1,Any(&safe),0)&&distanceTo(q,safe)<=6.f)
             accept(safe,2.3f);
       }
    }
    // Sample the smaller sections again before assigning overflow elsewhere.
    for(int k=0;k<3;k++){
       auto anchors=groups[k];
       for(auto q:anchors){
          if(groups[k].size()>=size_t((prisonSize+2)/3))break;
          for(int i=0;i<12;i++){
             float a=rotation+i*.5235988f;
             V probe{q.x+2.1f*cosf(a),q.y+2.1f*sinf(a),q.z};
             alignas(16) V safe{};
             if(PATHFIND::GET_SAFE_COORD_FOR_PED(probe,1,Any(&safe),0)&&distanceTo(probe,safe)<2.f)
                accept(safe,1.7f);
          }
       }
    }
    int available[3]{},used[3]{};
    for(int k=0;k<3;k++){
       std::shuffle(groups[k].begin(),groups[k].end(),pedRandom);
       available[k]=int(groups[k].size());
    }
    int next=riotSector;
    while(n<prisonSize){
       int k=nextRiotSector(available,next);
       if(k<0)break;
       points[n++]=groups[k][--available[k]];++used[k];next=(k+1)%3;
    }
    char report[120];sprintf_s(report,"VehicleMissions: riot spread %d / %d / %d",used[0],used[1],used[2]);logLine(report);
 }
 for(int k=0;manhunt&&k<112&&n<prisonSize;k++){
    float radius=22.f+float(k%6)*8.f;
    if(hamlet)radius=8.f+float(k%7)*7.f;
    V q{prisonCenter.x+radius*cosf(2.4f*k),prisonCenter.y+radius*sinf(2.4f*k),prisonCenter.z};
    alignas(16) V safe{};
    bool nav=PATHFIND::GET_SAFE_COORD_FOR_PED(q,1,Any(&safe),0)&&distanceTo(q,safe)<=10.f;
    if(!nav&&!hamlet)continue;
    if(!nav)safe=q;
    if(fabsf(safe.z-prisonCenter.z)>6.f||distanceTo(pos(owner),safe)<6.f)continue;
    if(hamlet){
       V road{};
       if(!MissionDirections::snap(safe,road)||indoors(safe))continue;
       if(!nav&&(!nativeExists(0x03AC94F6EDA40B54ull)||!PATHFIND::IS_POINT_ON_ROAD(safe,{})))continue;
       float fromFirst=n?distanceTo(points[0],safe):0.f;
       if(!prisonFooting(distanceTo(safe,hamletCorrectional),distanceTo(safe,road),safe.z-road.z,fromFirst))continue;
    }
    if(!streetSpawnFloor(safe,{},true))continue;
    bool spaced=true;
    for(int j=0;j<n;j++)if(distanceTo(safe,points[j])<16.f)spaced=false;
    if(spaced)points[n++]=safe;
 }
 char msg[160];sprintf_s(msg,"VehicleMissions: prison %s points=%d requested=%d gap=%.0f",yard?"yard":"perimeter",n,prisonSize,gap);logLine(msg);
 if(n<prisonMinimum(manhunt,gap))return outdoorRetry.failed(now(),gap);
 if(hamlet)prisonCenter=points[0];
 PrisonLoading::Scope loading(prisonLoading,n);
 for(int j=0;j<n;j++){
    auto& e=crews[j].group[0];
    if(!spawnPerson(points[j],float(roll100()*3),e,{},false,0,true)||!equipSuspect(e,incident,pedRandom))return false;
    if(yard){
       crews[j].riotPost=points[j];
       SET_PED_FLEE_ATTRIBUTES(e,0,FALSE);
       if(nativeExists(0x65042FA8B2635EFFull))SET_PED_COMBAT_MOVEMENT(e,0);
    }
    SET_PED_KEEP_TASK(e,TRUE);arm(e);
    TASK::TASK_STAND_STILL(e,-1);
    ++crewCount;
    prisonLoading.placed=j+1;
 }
 phase=Chase;started=now();limit=manhunt?210000:0;target=crews[0].group[0];
 mark(prisonCenter,manhunt?"Search the perimeter for escapees":"Retake the prison yard");
 return true;
}

#pragma once
constexpr int riotBystanders=4;
constexpr int riotSpares=3;
int riotLayout(V* spots){
 const int wanted=riotSize+riotBystanders+riotSpares;
 float a=heading*.017453293f,x=cosf(a),y=sinf(a);
 int found=0;
 for(float shift:{0.f,7.f,-7.f}){
    for(int row=0;row<12&&found<wanted;row++){
       float along=shift+(row%2?-1.f:1.f)*((row+1)/2)*3.5f;
       for(float side:{1.f,-1.f}){
          if(found>=wanted)break;
          for(float curb:{5.f,7.f,3.f}){
             V q{goal.x+side*curb*x-along*y,goal.y+side*curb*y+along*x,goal.z};
             if(std::any_of(spots,spots+found,[&](V other){return std::hypot(other.x-q.x,other.y-q.y)<2.5f;}))break;
             if(!streetSpawnFloor(q,{},true)||distanceTo(pos(owner),q)<5.f||
                (nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(q,2.f,0,70))))continue;
             spots[found++]=q;break;
          }
       }
    }
    if(found>=wanted)break;
 }
 return found;
}
// Only discard an unaccepted staging candidate. Active suspects are never replaced.
void rejectRiotCandidate(Ped& e){
 if(exists(e)&&!IS_PED_A_PLAYER(e))DELETE_PED(Any(&e));
 e={};
}

void riotBehavior(Crew& c,Ped e,unsigned t){
 if(c.lastAttack&&t-c.lastAttack<1800u)return;
 c.lastAttack=t;
 if(!live(c.opponent)||WAS_PED_KNOCKED_OUT(c.opponent)){
    c.opponent=owner;
    for(int j=0;j<riotBystanders;j++){
       auto b=crews[j].civilian;
       if(live(b)&&!WAS_PED_KNOCKED_OUT(b)&&distanceTo(pos(e),pos(b))<40.f){
          c.opponent=b;break;
       }
    }
 }
 if(!IS_PED_IN_COMBAT(e,c.opponent))TASK::TASK_COMBAT_PED(e,c.opponent,0,16,0,0);
}
bool stageRiot(){
 V spots[maxSuspectGroups+riotBystanders+riotSpares]{};
 const int available=riotLayout(spots);
 auto retry=[](){
    for(auto& c:crews)discardBankPair(c);
    crewCount=0;target={};
    return outdoorRetry.failed(now(),distanceTo(pos(owner),goal));
 };
 if(!riotGroupReady(available))return retry();
 // Fill consecutive crew slots. A rejected spot consumes no crew slot.
 int next=0;
 while(crewCount<riotSize&&next<available){
    if(cancelRequested()||!live(owner))return false;
    V spot=spots[next++];
    auto& c=crews[crewCount];auto& e=c.group[0];
    if(!spawnPerson(spot,heading,e,{},false,0,true)||!equipSuspect(e,incident,pedRandom)||!live(e)){
       if(cancelRequested()||!live(owner))return false;
       rejectRiotCandidate(e);c={};
       logLine("VehicleMissions: riot slot failed, trying next clear spot");
       continue;
    }
    c.riotPost=spot;
    SET_PED_KEEP_TASK(e,TRUE);arm(e);
    TASK::TASK_STAND_STILL(e,15000);
    ++crewCount;
 }
 if(!riotGroupReady(crewCount))return retry();
 int civiliansPlaced=0;
 while(civiliansPlaced<riotBystanders&&next<available){
    if(cancelRequested()||!live(owner))return false;
    auto& b=crews[civiliansPlaced].civilian;
    if(!spawnPerson(spots[next++],heading,b,{},true,0,true)){
       if(cancelRequested()||!live(owner))return false;
       rejectRiotCandidate(b);
       continue;
    }
    ++civiliansPlaced;
 }
 if(cancelRequested()||!live(owner))return false;
 for(int j=0;j<crewCount;j++){
    auto& c=crews[j];
    if(live(c.group[0]))TASK::CLEAR_PED_TASKS(c.group[0],TRUE,FALSE);
    c.opponent=civiliansPlaced?crews[j%civiliansPlaced].civilian:owner;
 }
 for(int j=0;j<civiliansPlaced;j++){
    auto b=crews[j].civilian;
    if(live(b)&&live(crews[j].group[0])&&nativeExists(0x716F71EAC14E0161ull))
       TASK::TASK_COWER(b,20000,crews[j].group[0],0);
 }
 target=crews[0].group[0];phase=Chase;started=now();limit=120000+10000*crewCount;
 mark(pos(target),callName());
 char msg[128];sprintf_s(msg,"VehicleMissions: armed riot staged suspects=%d/%d bystanders=%d spots=%d",crewCount,riotSize,civiliansPlaced,available);
 logLine(msg);return true;
}

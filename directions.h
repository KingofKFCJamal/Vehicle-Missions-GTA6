#include "street.h"
#include "gps.h"
struct MissionDirections {
 StreetSearch<V> search;
 V destination{},from{},guide{};
 Entity follow{};
 int slot=missionGps::slot;
 bool blocked=false,pointFallback=false;
 std::vector<V> roadLine;
 // Keep the last complete road path visible while the next search runs.
 void drawRoadLine(V here){
    if(matched||roadLine.empty()||outSince||!nativeExists(0x3374F13934AF2850ull))return;
    size_t begin=0;float best=40.f;
    for(size_t i=0;i<roadLine.size();i++){
       float gap=distanceTo(here,roadLine[i]);
       if(gap<best){begin=i;best=gap;}
    }
    if(best>=40.f)return;
    float x=0,y=0;bool previous=false;
    for(size_t i=begin;i<roadLine.size();i++){
       auto q=roadLine[i];q.z+=.25f;
       alignas(16) float u[4]{},v[4]{};
       if(distanceTo(here,q)>175.f||!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(q,Any(u),Any(v))||
          u[0]<0||u[0]>1||v[0]<0||v[0]>1){previous=false;continue;}
       if(previous&&std::hypot(x-u[0],y-v[0])<.35f){
          drawLine(x,y,u[0],v[0],.005f,0x341226aa);
          drawLine(x,y,u[0],v[0],.0028f,0xff76adeb);
       }
       x=u[0];y=v[0];previous=true;
    }
 }
 V routedPoint{};
 missionGps::RouteHealth health;
 unsigned retry=0,pollAt=0,attempt=0;
 bool active=false,hasGuide=false,matched=false,owned=false;
 static constexpr uint64_t init=0x899A7A8AEDA43CE7ull,start=0x4099BB3CF947ADCEull,
  stop=0xFD65655FBAC675BEull,has=0xA62271C0366ECBA9ull,pending=0x985F76BAEAD4B959ull,
  render=0xA6B3CD9B125884DCull;
 static bool available(){
    static const bool ok=getGameVersion()==1794606036u&&nativeExists(init)&&nativeExists(start)&&
       nativeExists(stop)&&nativeExists(has)&&nativeExists(pending)&&nativeExists(render);
    return ok;
 }
 void release(){
    if(owned){
       vh::invoke<void>(stop,slot);
       SetEnvironmentVariableA("VehicleMissionsRouteSlot",nullptr);
    }
    owned=matched=pointFallback=false;
 }
 void reset(){
    release();roadLine.clear();pollAt=0;blocked=false;health={};attempt=0;follow={};
    search.running=false;search.path.clear();active=hasGuide=false;retry=0;
 }
 void monitor(V goal,unsigned t,float range){
    if(pollAt&&int(t-pollAt)<0)return;
    pollAt=t+500;
    if(!available()){
       static bool warned=false;
       if(!warned){logLine("VehicleMissions GPS: game build or route natives unavailable");warned=true;}
       return;
    }
    static bool checkedPrevious=false;
    if(!checkedPrevious){
       checkedPrevious=true;
       char previous[8]{};
       if(GetEnvironmentVariableA("VehicleMissionsRouteSlot",previous,sizeof previous)==1){
          int old=previous[0]-'0';
          if(old>=1&&old<=5)vh::invoke<void>(stop,old);
          SetEnvironmentVariableA("VehicleMissionsRouteSlot",nullptr);
       }
    }
    if(owned){
       bool existsRoute=vh::invoke<BOOL>(has,slot)!=0;
       bool waiting=vh::invoke<BOOL>(pending,slot)!=0;
       bool drawing=existsRoute&&vh::invoke<BOOL>(render,slot);
       if(matched!=drawing){
          char msg[140];sprintf_s(msg,"VehicleMissions GPS: slot %d route=%d pending=%d render=%d",slot,int(existsRoute),int(waiting),int(drawing));
          logLine(msg);
       }
       matched=drawing;
       if(drawing)attempt=0;
       if(health.retry(t,drawing,waiting,!outSince,range)){
          logLine(waiting?"VehicleMissions GPS: pending route stalled":"VehicleMissions GPS: lost route, retrying");
          release();health={};++attempt;pollAt=t+250;
       }
       return;
    }
    if(!missionGps::shouldStart(owned,false,false,outSince!=0,range))return;
    int selected=missionGps::freeSlot([](int candidate){
       return vh::invoke<BOOL>(has,candidate)||vh::invoke<BOOL>(pending,candidate);
    });
    if(selected<0){
       if(!blocked)logLine("VehicleMissions GPS: slots 1-5 busy, using local road line");
       blocked=true;return;
    }
    blocked=false;slot=selected;
    // Keep the actual objective marker untouched. Retry failed fixed routes
    // from road approaches, cycling back to the exact point after three tries.
    V endpoint=goal;
    pointFallback=follow.valid()&&attempt%4!=0;
    Entity linked=pointFallback?Entity{}:follow;
    routedPoint=goal;
    if(attempt%4){
       V query=goal,node{};
       if(attempt%4==2)query.x+=24.f;
       if(attempt%4==3)query.y-=24.f;
       if(snap(query,node)&&distanceTo(node,goal)<=55.f&&std::abs(node.z-goal.z)<=9.f)
          endpoint=node;
    }
    missionGps::Request request;
    request.submit(endpoint.x,endpoint.y,endpoint.z,[](bool first,uintptr_t* cell){
       vh::invoke<void>(first?init:start,reinterpret_cast<Any>(cell));
    },linked.a,linked.b,slot);
    owned=true;health={};
    char claimed[2]={char('0'+slot),0};
    SetEnvironmentVariableA("VehicleMissionsRouteSlot",claimed);
    char msg[256];sprintf_s(msg,"VehicleMissions GPS: slot %d %s attempt=%u at %.1f %.1f %.1f for %.140s",slot,
       linked.valid()?"entity":"point",attempt+1,endpoint.x,endpoint.y,endpoint.z,instruction);logLine(msg);
 }
 static bool snap(V at,V& out){
    alignas(16) V n{};alignas(16) float heading[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(at,Any(&n),Any(heading),1,3.f,0))return false;
    out=n;return true;
 }
 void tick(V here,V dest,unsigned t,Entity moving){
    float range=distanceTo(here,dest);
    if(!active||missionGps::changed(moving==follow,moving.valid(),distanceTo(dest,destination))){
       reset();active=true;destination=dest;follow=moving;
    }else if(moving.valid()&&distanceTo(dest,destination)>22.f){
       // Only refresh the local road guide. The game follows the entity itself.
       destination=dest;search.running=false;search.path.clear();retry=0;hasGuide=false;
    }
    if(owned&&pointFallback&&distanceTo(dest,routedPoint)>55.f){
       release();attempt=0;pollAt=0;health={};
    }
    monitor(dest,t,range);
    if(matched){roadLine.clear();hasGuide=false;search.running=false;retry=0;return;}
    if(range<25){roadLine.clear();hasGuide=false;search.running=false;retry=0;return;}
    drawRoadLine(here);
    if(!search.running&&(!retry||int(t-retry)>=0)){
       from=here;V a{},b{};
       retry=t+2500;
       if(!snap(here,a)||distanceTo(here,a)>45){hasGuide=false;return;}
       bool ok=false;
       for(float reach:{220.f,145.f,90.f}){
          V q=routeSegment(here,dest,reach);
          if(snap(q,b)&&distanceTo(q,b)<48){ok=true;break;}
       }
       if(!ok){hasGuide=false;return;}
       search.start(a,b);
    }
    if(search.running){
       search.advance(snap);
       if(search.running)return;
       if(!search.path.empty())roadLine=search.path;
       retry=t+(search.path.empty()?1800:3500);
    }
    hasGuide=false;
    size_t start=0;float nearest=distanceTo(here,from);
    for(size_t i=0;i<search.path.size();++i){
       float d=distanceTo(here,search.path[i]);
       if(d<nearest){nearest=d;start=i+1;}
    }
    if(nearest>32){retry=0;return;}
    for(size_t i=start;i<search.path.size();++i){
       V point=search.path[i];
       if(distanceTo(point,here)<24||distanceTo(point,dest)<14)continue;
       guide=point;hasGuide=true;break;
    }
 }
} directions;


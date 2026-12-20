#include <array>
#include <random>
#pragma once
#include <algorithm>
#include <cmath>
#include <istream>
#include <string>
enum Job {Off,Police,Medic,Fire,Taxi,Courier,Bus};
constexpr bool releasedJob(int job){return job>=Police&&job<=Bus&&job!=Fire;}
constexpr int boundedSetting(int value,int high){return value<1?1:value>high?high:value;}
// KY35_HSE_1_GFA_BESPOKE and KY35_LOK_1_BESPOKE share this map point.
constexpr float beachDutyRadius=500.f;
inline bool beachDuty(Job job,float x,float y){
 if(job!=Police)return false;
 float dx=x+2351.63f,dy=y+5522.83f;
 return dx*dx+dy*dy<=beachDutyRadius*beachDutyRadius;
}
struct Progress {
 int fares=0,cash=0,bank=0,locked=0;
 bool settle(bool wallet,int amount){
    int& due=wallet?cash:bank;
    if(amount<0||amount>due)return false;
    due-=amount;locked&=~(wallet?1:2);return true;
 }
 bool read(std::istream& in){
    Progress p;std::string tag,extra;
    if(!(in>>tag>>p.fares)||p.fares<0)return false;
    p.fares=0; // Ignore legacy lifetime totals.
    if(tag=="VM2"){
       if(!(in>>p.cash>>p.bank>>p.locked)||p.cash<0||p.bank<0||p.locked<0||p.locked>3)return false;
    }else if(tag!="VM1")return false;
    if(in>>extra)return false;
    *this=p;return true;
 }
};
inline bool transport(Job j){return j==Bus||j==Taxi||j==Medic;}
constexpr float serviceRange=2000.f;
inline bool inCallRange(float gap){return gap>=0.f&&gap<=serviceRange;}
inline int pickupScore(float distance,int age,int roll,bool scooter){
 // Rotate shops first. Favor shorter scooter trips without excluding distant shops.
 return (8-age)*200+(scooter?int(distance/25.f):0)+roll;
}
inline bool pickupAllowed(Job job,bool food){
 return job==Courier?food:transport(job)&&!food;
}
inline bool cashJob(Job job){return job==Taxi||job==Bus||job==Courier;}
struct ServicePay {int base=500,multiplier=100,levelBonus=0;};
struct PaySettings {
 ServicePay rates[Bus+1]{};
 int nonlethal=250,early=60,earlySeconds=60;
 PaySettings(){rates[Courier]={140,25,0};}
};
inline int payValue(const std::string& text,int fallback,int maximum=1000000){
 if(text.empty())return fallback;
 int n=0;
 for(char c:text){
    if(c<'0'||c>'9'||n>(maximum-(c-'0'))/10)return fallback;
    n=n*10+c-'0';
 }
 return n;
}
struct Run {
 Job job=Off;
 int level=1,done=0,batch=0;
 int quota()const{return batch?batch:1+(level-1)/3;}
 int difficulty()const{return std::min(level,10);}
 int levelReward(const PaySettings& pay)const{
    return job!=Off&&done+1>=quota()?pay.rates[job].levelBonus:0;
 }
 int earlyReward(unsigned remaining,const PaySettings& pay)const{
    return job==Courier&&remaining>=1000u*pay.earlySeconds?pay.early:0;
 }
 long long payout(unsigned remaining=0,const PaySettings& pay=PaySettings{})const{
    if(job==Off)return 0;
    const auto& rate=pay.rates[job];
    return rate.base+1LL*rate.multiplier*level+levelReward(pay)+earlyReward(remaining,pay);
 }
 void complete(Progress&){
    if(job!=Off&&++done>=quota()){done=0;++level;batch=0;}
 }
};
struct Hospital {float x,y,z; const char* name;};
// Ambulance receiving points only. Local LOCATION records plus map markers below.
constexpr Hospital hospitals[]={
 {-1100.25f,947.03f,6.6f,"Vice City Hospital"},
 {1026.84f,2078.56f,3.2f,"St. Vitus Medical Center"},
 // Northern Key Lento marker only. The southern site is veterinary. https://six.mics.dev/places/hospitals
 {-2000.8f,-5193.9f,8.1f,"Key Lento Hospital"},
 {1194.f,2139.03f,2.9f,"St. Vitus Perpetual Treatment Center"},
 // https://six.mics.dev/places/hospitals (retain existing Rockridge and St. Vitus entrances)
 {-2983.9f,4487.8f,26.1f,"Ambrosia Hospital"},
 {-1417.6f,2878.2f,13.2f,"Belville Hospital"},
 {-6866.2f,-132.f,7.9f,"Capri Regional Medical Center"},
 {773.3f,2047.7f,10.4f,"Penmarch Isle Hospital - West"},
 {1273.9f,1868.4f,5.3f,"Penmarch Isle Hospital - Southeast"},
 // Approximate road anchors from LibertyCity map offsets, ~1.075 world m per map unit.
 // Southside Pee Wee's + (-50,67) and Ocean Beach Liquor + (0,-1411).
 {-1716.4f,-2290.4f,5.1f,"Brooks Health Care"},
 {1686.2f,-1126.9f,3.4f,"Dalton Island Medical Center"}
};
inline Hospital nearest(float x,float y){
 auto dist=[=](Hospital h){return std::hypot(x-h.x,y-h.y);};
 return *std::min_element(std::begin(hospitals),std::end(hospitals),[&](auto a,auto b){return dist(a)<dist(b);});
}
inline bool canToggle(Job driverJob){return driverJob!=Off;}
enum class Action {Idle,Start,Cancel,Continue};
inline Action missionAction(bool active,bool pressed,int stars,int score,bool witnesses){
 if(active)return pressed?Action::Cancel:Action::Continue;
 return pressed&&stars==0&&score==0&&!witnesses?Action::Start:Action::Idle;
}
enum class FireTask {Vehicle,Rescue,Hotspot};
enum class FireSite {Road,Shop,Hotel,Forest,Station,Brush};
struct FirePlan {
 const char* name;
 const char* model;
 int count;
 FireTask steps[3];
 FireSite site=FireSite::Road;
};
constexpr FirePlan firePlans[]={
 {"Engine fire",nullptr,1,{FireTask::Vehicle}},
 {"Taxi fire","taxi",2,{FireTask::Vehicle,FireTask::Rescue}},
 {"Van fire","burrito",2,{FireTask::Rescue,FireTask::Vehicle}},
 {"Two civilians in danger",nullptr,2,{FireTask::Rescue,FireTask::Rescue}},
 {"Two-car collision",nullptr,2,{FireTask::Vehicle,FireTask::Vehicle}},
 {"Pileup rescue",nullptr,3,{FireTask::Vehicle,FireTask::Rescue,FireTask::Vehicle}},
 {"Storefront fire",nullptr,2,{FireTask::Hotspot,FireTask::Hotspot},FireSite::Shop},
 {"Hotel evacuation",nullptr,3,{FireTask::Hotspot,FireTask::Rescue,FireTask::Hotspot},FireSite::Hotel},
 {"Forest fire",nullptr,3,{FireTask::Hotspot,FireTask::Hotspot,FireTask::Hotspot},FireSite::Forest},
 {"Gas station fire",nullptr,2,{FireTask::Vehicle,FireTask::Hotspot},FireSite::Station},
 {"Bus evacuation","bus2",3,{FireTask::Rescue,FireTask::Vehicle,FireTask::Rescue}},
 {"Roadside brush fire",nullptr,2,{FireTask::Hotspot,FireTask::Rescue},FireSite::Brush}
};
inline int fireSpawnPass(FireTask task){
 return task==FireTask::Vehicle?0:task==FireTask::Rescue?1:-1;
}
inline bool fireVehicleSite(float truck,float other,float radius,float elevation){
 return truck>=9.f&&other>=10.f&&radius<=32.f&&std::abs(elevation)<=4.f;
}
inline bool forestAccess(float fromLandmark,float fromTruck,bool wet){
 return fromLandmark<35.f&&inCallRange(fromTruck)&&!wet;
}
inline FirePlan singleFacadePlan(FirePlan plan){
 // Both building plans end with a second wall. Keep the hotel rescue.
 if((plan.site==FireSite::Hotel||plan.site==FireSite::Shop)&&plan.count>1&&
    plan.steps[plan.count-1]==FireTask::Hotspot)--plan.count;
 return plan;
}
inline float buildingRetryRange(int pass){return pass==1?40.f:25.f;}
inline float facadeElevation(float road,float site,int pass){
 float rise=std::clamp(site-road,-3.f,4.f);
 return road+(pass==0?1.8f:pass==1?rise+1.8f:pass==2?2.8f:rise+.9f);
}
inline bool validHotspot(float gap,float spacing,bool interior,bool submerged){
 return gap<=24.f&&spacing>=5.5f&&!interior&&!submerged;
}
inline unsigned fireResponseTime(int steps,int difficulty){
 return (145u+unsigned(steps-1)*30u-unsigned(difficulty)*5u)*1000u;
}
inline bool rescueSiteClear(float roadGap,float truckGap,float hazardGap,float height){
 return roadGap<=23.f&&truckGap>=5.f&&hazardGap>=6.f&&std::abs(height)<=3.f;
}
constexpr int rescueHealth=30000;
inline bool accessibleFireBase(float ground,float street){return std::abs(ground-street)<=2.5f;}
inline float wallRetryOffset(unsigned attempt){return attempt==2?.18f:attempt==3?-.1f:0.f;}
inline bool wallHeight(float aboveGround){return aboveGround>=1.2f&&aboveGround<=3.f;}
inline bool facadeHit(float normalZ,float fromSite,float offset){
 return std::abs(normalZ)<.35f&&fromSite<=18.f&&offset>=5.5f;
}
enum class FireState {Lighting,Active,Cooling,Out,Retry,Uncredited};
struct FireCheck {
 bool observed=false,seen=false,firing=false,cooling=false,qualified=false;
 unsigned since=0,lastShot=0;
 FireState update(bool burning,bool shot,unsigned t,unsigned age,bool civilian){
    if(burning){
       if(!observed){observed=true;since=t;}
       if(t-since>=(civilian?50u:300u))seen=true;
       if(shot){lastShot=t;firing=true;}
       cooling=qualified=false;
       return seen?FireState::Active:FireState::Lighting;
    }
    // A stream already hitting a newly lit target can put it out before
    // the normal confirmation period. Never retry after observed spray.
    if(observed&&firing&&t-lastShot<=1200u&&t-since>=50u)seen=true;
    observed=false;
    if(!seen){
       if(age<1500u)return FireState::Lighting;
       return firing?FireState::Uncredited:FireState::Retry;
    }
    if(!cooling){
       cooling=true;since=t;
       qualified=shot||(firing&&t-lastShot<=1200u);
    }
    if(t-since<(civilian?120u:600u))return FireState::Cooling;
    return qualified?FireState::Out:FireState::Uncredited;
 }
};

struct Driving {
 int strikes=0;
 struct Sample {float x,y,speed;unsigned time;};
 std::array<Sample,32> history{};
 unsigned cursor=0,count=0;
 bool hadHit=false,impact=false,pending=false;
 float body=-1;
 unsigned speeding=0,lastHit=0,pendingAt=0,signalAt=0;
 enum Contact {None,Unknown,Front,Other} signal=None;
 float mph(Job j)const{return j==Bus?67.5f:j==Medic?112.5f:90.f;}
 void resetSamples(){
    int retained=strikes;*this={};strikes=retained;
 }
 bool check(Job j,float speed,unsigned t,float x,float y,bool contact=false,float nx=0,float ny=0,float nz=0,float health=-1){
    if(!transport(j))return false;
    int before=strikes;
    impact=false;
    Sample current{x,y,speed,t};
    auto previous=count?history[(cursor+31)%32]:current;
    if(t-previous.time>200){count=0;signal=None;pending=false;body=-1;}
    // Keep the approach speed even when the contact flag arrives after a full stop.
    Sample approach=current;
    for(unsigned i=0;i<count;i++){
       const auto& sample=history[(cursor+31-i)%32];
       if(t-sample.time>160)break;
       if(sample.speed>=approach.speed)approach=sample;
    }
    history[cursor]=current;cursor=(cursor+1)%32;
    if(count<32)++count;
    bool damage=health>=0&&body>=0&&body-health>.15f;
    body=health;
    float dx=previous.x-approach.x,dy=previous.y-approach.y;
    if(previous.time==approach.time){dx=x-approach.x;dy=y-approach.y;}
    float travel=std::hypot(dx,dy),normal=std::hypot(nx,ny);
    float loss=approach.speed-speed;
    bool moving=approach.speed>=2.2f&&travel>.02f;
    if(t-signalAt>150)signal=None;
    if(contact&&moving&&normal>.1f&&std::isfinite(normal)&&std::abs(nz)<.8f){
       signal=-(dx*nx+dy*ny)>.4f*travel*normal?Front:Other;
       signalAt=t;
    }else if(contact&&std::abs(nz)>=.8f&&signal!=Front){
       signal=Other;signalAt=t;
    }else if((contact||damage)&&signal==None){
       signal=Unknown;signalAt=t;
    }
    bool hit=moving&&((signal==Front&&(loss>=.75f||damage))||
       (signal==Unknown&&(loss>=2.f||(damage&&loss>=.75f))));
    // If contact is missing, require a speed drop well beyond hard braking.
    // Wait for a delayed side/rear/ground normal before assigning a strike.
    if(signal==Other||t-pendingAt>250)pending=false;
    if(!pending&&moving&&signal==None&&loss>=3.f&&loss>.032f*(t-approach.time)){
       pending=true;pendingAt=t;
    }
    if(pending&&t-pendingAt>=100){hit=true;pending=false;}
    if(hit&&(!hadHit||t-lastHit>1800)){
       ++strikes;impact=true;lastHit=t;hadHit=true;pending=false;
    }

    if(speed*2.23694f>mph(j)){
       if(!speeding)speeding=t;
       if(t-speeding>=5000){++strikes;speeding=t;}
    }else speeding=0;
    return before!=strikes;
 }
};
inline const char* direction(float x,float y){
 constexpr const char* dirs[]={"E","NE","N","NW","W","SW","S","SE"};
 return dirs[(int(std::round(std::atan2(y,x)*1.273239545))+8)%8];
}

inline bool graceExpired(unsigned since,unsigned current){return since&&current-since>=45000;}
inline int accomplices(int level){return level%3==1?0:level>=5?2:1;}

inline bool destinationMatches(bool routed,float dx,float dy){
 return routed&&std::hypot(dx,dy)<=30.f;
}



inline bool insidePickup(bool walking,int shop,int player){
 return walking&&shop>0&&player==shop;
}
inline bool missingInterior(unsigned since,unsigned t){
 return since&&t-since>=6000;
}
inline int scooterSeconds(unsigned since,unsigned t){
 return since?std::max(0,45-int((t-since)/1000)):45;
}

template<size_t N> struct ShuffleBag {
 std::array<size_t,N> order{};
 size_t index=N;
 size_t next(std::mt19937& random){
    if(index==N){
       auto last=order.back();
       for(size_t i=0;i<N;i++)order[i]=i;
       std::shuffle(order.begin(),order.end(),random);
       if(N>1&&order.front()==last)std::swap(order[0],order[1]);
       index=0;
    }
    return order[index++];
 }
};
struct HandoffCheck {
 unsigned since=0,failed=0;
 bool watching=false,missing=false;
 bool ready(unsigned t,bool stopped,float distance,bool visible){
    if(!visible||!stopped||distance>6){watching=false;return false;}
    if(!watching){since=t;watching=true;}
    return t-since>=900;
 }
 bool retry(unsigned t,bool broken){
    if(!broken){missing=false;return false;}
    if(!missing){failed=t;missing=true;}
    return t-failed>=2200;
 }
};
inline bool validBusStop(bool snapped,bool interior,float offset,float trip,bool pickup){
 return snapped&&!interior&&offset<=160.f&&inCallRange(trip)&&trip>=(pickup?50.f:150.f);
}
inline bool trackPassenger(Job job){return job!=Bus;}


constexpr int maxRiders=9;
inline bool canBoard(int seat,bool driverPresent,bool stopped,bool freeSeat,float distance,unsigned elapsed){
 return seat>=0&&driverPresent&&stopped&&freeSeat&&(distance<=3.5f||(elapsed>=8000&&distance<=22.f));
}
struct BusSeats {
 int ids[maxRiders]{};
 template<class Free> int scan(int capacity,Free available){
    int count=0;
    for(int i=0;i<std::min(capacity,64)&&count<maxRiders;i++){
       if(available(i))ids[count++]=i;
    }
    return count;
 }
};
enum class PassengerOrder {Wait,Exit,Fight};
struct PassengerResponse {
 bool issued=false,inside=false;
 unsigned last=0;
 PassengerOrder update(unsigned t,bool seated,bool fighting){
    if(issued&&inside==seated&&(t-last<3500||(!seated&&fighting)))return PassengerOrder::Wait;
    issued=true;inside=seated;last=t;
    return seated?PassengerOrder::Exit:PassengerOrder::Fight;
 }
};
inline int pursuitSize(int level,int roll){
 if(level<=1)return 1;
 int three=(std::clamp(level,3,10)-3)*2;
 int multiple=std::min(level,10)*4+5;
 return roll<three?3:roll<multiple?2:1;
}
// eDriveBehaviorFlags layout. No traffic stops or road-speed matching.
constexpr unsigned getawayStyle =
    4u | 8u | 16u | 32u |     // steer around traffic, people and objects
    256u | 512u |             // leave the road or pass in opposing lanes
    262144u | 524288u;        // shortcuts and lane changes
inline float escapeSpeed(int difficulty){return 30.f+std::min(difficulty,10);}
enum class EscapeOrder {Wait,Exit,Run};
struct DriverEscape {
 bool active=false,issued=false,inside=false;
 unsigned last=0;
 EscapeOrder update(unsigned t,bool seated,bool fleeing){
    if(!active)return EscapeOrder::Wait;
    if(issued&&inside==seated&&(t-last<3000||(!seated&&fleeing)))return EscapeOrder::Wait;
    issued=true;inside=seated;last=t;
    return seated?EscapeOrder::Exit:EscapeOrder::Run;
 }
};
inline bool disabledRide(bool alive,bool driveable,bool onRoof){
 return !alive||!driveable||onRoof;
}
// Keep a single driven path, including turns. Each follower advances only
// along consecutive samples; a later crossing must not shortcut a block.
constexpr unsigned convoyStyle=getawayStyle&~(256u|512u|262144u|524288u);
struct RouteSample {float x=0,y=0,z=0;};
inline float routeGap(RouteSample a,RouteSample b){
 return std::hypot(a.x-b.x,a.y-b.y,a.z-b.z);
}
struct ConvoyTrail {
 static constexpr int capacity=512;
 std::array<RouteSample,capacity> points{};
 int end=0;
 int first()const{return std::max(0,end-capacity);}
 RouteSample at(int i)const{return points[i%capacity];}
 void record(RouteSample p){
    if(!end||routeGap(p,at(end-1))>=6.f){points[end%capacity]=p;++end;}
 }
 int join(RouteSample p)const{
    int best=end-1;
    for(int i=end-2;i>=first();--i)
       if(routeGap(p,at(i))<routeGap(p,at(best)))best=i;
    return best;
 }
 int target(RouteSample p,int& cursor)const{
    cursor=std::clamp(cursor,first(),end-1);
    while(cursor+1<end){
       float gap=routeGap(p,at(cursor));
       if(gap>7.f&&!(gap<14.f&&routeGap(p,at(cursor+1))<gap))break;
       ++cursor;
    }
    if(routeGap(p,at(cursor))>14.f)return cursor;
    int aim=cursor;
    // Look ahead on straight sections but do not skip the next corner.
    while(aim+1<end&&aim-cursor<4){
       auto a=at(aim),b=at(aim+1),prev=aim>first()?at(aim-1):p;
       float dot=(a.x-prev.x)*(b.x-a.x)+(a.y-prev.y)*(b.y-a.y);
       if(dot<.91f*routeGap(prev,a)*routeGap(a,b))break;
       ++aim;
    }
    return aim;
 }
};
inline bool waitForConvoy(bool slowing,float gap){return gap>(slowing?13.f:20.f);}
inline float convoySpeed(float normal,float ahead,float behind,bool waiting){
 if(waiting)return behind>38.f?4.f:12.f;
 return ahead>20.f?normal+8.f:normal;
}
enum class PinAction {None,Run,Steal,Fight};
constexpr bool seekEscapeCar(PinAction action,bool fleeing,bool seated,bool committed,float gap){
 return !seated&&!committed&&gap>=150.f&&
        (action==PinAction::Run||(action==PinAction::None&&fleeing));
}
constexpr PinAction pinAction(int roll){
 return roll<34?PinAction::Run:roll<67?PinAction::Steal:PinAction::Fight;
}
constexpr PinAction approachAction(int roll){
 return roll<15?PinAction::Run:roll<30?PinAction::Steal:PinAction::Fight;
}
// Getaway crew 0 drives. Passenger seat indices begin at zero.
constexpr int getawaySeat(int crew){return crew-1;}
constexpr bool boardGetaway(int crew,bool leaderDriving,bool freeSeat,float gap,float speed){
 return crew>0&&leaderDriving&&freeSeat&&gap<=3.5f&&speed<1.f;
}
enum class EscapeSeat {ExitPinned,Drive,Wait};
constexpr EscapeSeat escapeSeat(bool original,bool driver,PinAction action){
 if(original)return EscapeSeat::ExitPinned;
 return driver&&(action==PinAction::Run||action==PinAction::Steal)?EscapeSeat::Drive:EscapeSeat::Wait;
}
struct PinWatch {
 bool tracking=false;
 unsigned since=0;
 bool update(unsigned t,float gap,float speed,float moved){
    if(gap>45.f||moved>=1.5f||speed>2.f){tracking=false;return false;}
    if(!tracking){tracking=true;since=t;}
    return t-since>=4000u;
 }
};
struct FootEscapeWatch {
 unsigned since=0;
 bool watching=false;
 bool stuck(unsigned t,bool escaping,float moved){
    if(!escaping||moved>=.8f){watching=false;return false;}
    if(!watching){since=t;watching=true;return false;}
    if(t-since<5000u)return false;
    watching=false;return true;
 }
};
struct EscapeWatch {
 unsigned since=0;
 bool slow=false;
 bool stalled(unsigned t,float speed){
    if(speed>=6.f){slow=false;return false;}
    if(!slow){slow=true;since=t;return false;}
    if(t-since<2500)return false;
    since=t;return true;
 }
};

inline unsigned policeBudget(unsigned elapsed,bool foot,unsigned previous=0){
 if(foot)return 60000u;
 if(previous==60000u)return std::min(60000u,elapsed+30000u);
 return previous?previous:30000u;
}
inline unsigned riotReturnBudget(){return policeBudget(0,false)+120000u;}
inline unsigned policeSeconds(unsigned elapsed,unsigned budget){
 return elapsed>=budget?0u:(budget-elapsed+999u)/1000u;
}
inline bool repairDue(Job job,int level,int done){return job==Police&&level>=5&&level%5==0&&done==0;}
// JOAAT crime IDs found in the local game scripts. No stat or profile keys.
struct DutyCrime {unsigned id;const char* name;};
constexpr DutyCrime dutyCrimes[]={
 {0x0BADC882u,"assault"},{0x29F4C455u,"battery"},{0x5098CC5Au,"unarmed assault"},
 {0x123B539Fu,"attempted murder"},{0xE28ECE7Eu,"murder"},{0x941C985Au,"threaten"},
 {0xFF0A3CC4u,"hit and run"}
};
template<class Apply>
inline void suppressDutyCrimes(Job job,bool enabled,Apply apply){
 if(job!=Police||!enabled)return;
 for(auto crime:dutyCrimes)apply(crime.id);
}
struct PoliceConduct {
 int strikes=0;
 bool strike(){return ++strikes>=3;}
};
struct FirearmHistory {
 bool seen=false;
 unsigned last=0;
 void record(unsigned t,bool gun){
    if(gun){seen=true;last=t;}
 }
 bool exempt(unsigned t,bool dead,bool carrying)const{
    return dead&&(carrying||(seen&&t-last<=3000u));
 }
};
struct CivilianHit {
 bool previous=false,recent=false,penalized=false;
 unsigned when=0;
 bool observe(unsigned t,bool damaged,bool newlyDown,bool knownSource,bool playerSource){
    if(damaged&&!previous){when=t;recent=true;}
    previous=damaged;
    if(!newlyDown||penalized)return false;
    bool responsible=knownSource?playerSource:(recent&&t-when<=1500);
    recent=false;
    return penalized=responsible;
 }
};
struct PedImpact {
 bool nearby=false,previous=false,damage=false,injury=false,touched=false;
 unsigned sampled=0,damageAt=0,injuryAt=0,touchAt=0;
 int health=0;
 bool observe(unsigned t,bool onFoot,float gap,float speed,bool vehicleDamage,int hp,bool contact){
    bool close=onFoot&&gap<=10.f;
    if(!close||!nearby||t-sampled>300){
       damage=injury=touched=false;
    }else{
       if(vehicleDamage&&!previous){damage=true;damageAt=t;}
       if(hp<health){injury=true;injuryAt=t;}
    }
    if(close&&contact&&speed>1.f){touched=true;touchAt=t;}
    nearby=close;sampled=t;previous=vehicleDamage;health=hp;
    return close&&touched&&t-touchAt<=200&&damage&&t-damageAt<=200&&injury&&t-injuryAt<=200;
 }
};
struct CivilianState {
 bool down;
 bool newlyDown(bool current){
    bool changed=current&&!down;
    down=current;
    return changed;
 }
};
struct Takeover {
 int candidate=0;
 unsigned began=0;
 bool moved=false;
 void begin(int roll,bool front,bool rear,unsigned t){
    candidate=roll<30?(front?1:rear?2:0):0;
    began=t;moved=false;
 }
 bool waiting(unsigned t)const{return candidate&&t-began<2500;}
};
enum class Incident {Pursuit,Shooting,Brawl,Robbery,Burglary,Mugging,AutoTheft,Bank,Hostage,Jewelry,DrugDeal,Riot,Prison};
constexpr bool holdRiotPost(Incident call,bool hunt){
 return call==Incident::Riot||(call==Incident::Prison&&!hunt);
}
constexpr bool untimedRiot(Job job,Incident call,bool hunt,bool assigned){
 return assigned&&job==Police&&call==Incident::Prison&&!hunt;
}
constexpr int maxSuspectGroups=24;
constexpr bool riotGroupReady(int armed){return armed>=4;}
inline bool prisonDefender(bool suspect,bool attacking,bool armed,float gap){
 return !suspect&&((attacking&&gap<=380.f)||(armed&&gap<=210.f));
}
inline constexpr const char* prisonerModel(unsigned first,unsigned attempt){
 return ((first+attempt)&1u)?"s_f_x_aa_prisoner_00":"s_m_x_aa_prisoner_00";
}
inline int prisonMinimum(bool hunt,float distance){
 return hunt?2:distance<=75.f?4:distance<=150.f?8:16;
}
inline int nextRiotSector(const int* available,int start){
 for(int i=0;i<3;++i)if(available[(start+i)%3]>0)return (start+i)%3;
 return -1;
}
inline bool returnRiotGuard(float distance,bool inside){return !inside||distance>9.f;}
inline bool hamletYardSpot(float x,float y,float z){
 // Observed walkable strip west of the court, and the original court area.
 bool west=x>=-2823.f&&x<=-2780.f&&std::abs(y+2857.f)<=11.f;
 return (west||std::hypot(x+2774.f,y+2857.f)<=23.f)&&y>=-2874.f&&std::abs(z-10.5f)<=1.8f;
}
inline bool prisonApproach(float building,float offset,float height){
 return building>=50.f&&building<=190.f&&offset<=38.f&&std::abs(height)<=8.f;
}
inline bool prisonFooting(float building,float road,float height,float center){
 return building>=40.f&&road<=8.f&&std::abs(height)<=1.25f&&center<=75.f;
}
enum class Facility {None,Leonida,Hamlet};
inline Facility prisonSite(float yard,float gate,float hamlet){
 bool state=inCallRange(yard)&&inCallRange(gate);
 if(inCallRange(hamlet)&&(!state||hamlet<std::min(yard,gate)))return Facility::Hamlet;
 return state?Facility::Leonida:Facility::None;
}
constexpr int prisonCount(bool manhunt,int level,int roll){
 return manhunt?2+roll%3:16+std::min(4,(level-1)/2)+roll%5;
}
enum class DealScene {Meetup,Driver,Solo};
inline DealScene dealScene(int roll){
 return roll<34?DealScene::Meetup:roll<67?DealScene::Driver:DealScene::Solo;
}
constexpr int meetupCars(int suspects){return suspects<2?0:suspects<5?2:3;}
inline int dealerCount(DealScene mode,int roll){
 return mode==DealScene::Meetup?2+roll%5:1;
}
inline bool dealerLeaves(float gap,bool hit){return hit||gap<=175.f;}
inline bool storeCall(Incident call){return call==Incident::Robbery||call==Incident::Jewelry;}
inline bool getawayReady(Incident call,int roll){return call==Incident::Burglary&&roll<35;}
constexpr float stationRadius=10.f;
// Complete pump props in the active ViceHook model catalog. Exclude loose hoses and handles.
constexpr unsigned long long pumpModels[]={
 0x7DB8C4D4A2163E56ull, // prop_am_marina_gaspump_01a
 0x6A61E4423A0A6A79ull, // prop_am_gaspump_01a
 0x71B4F0705E39AEE7ull, // prop_am_gaspump_247_01a
 0x9BE05F1D13C82519ull, // prop_am_gaspump_arrow_01a
 0xAE20043B2591D6B2ull, // prop_am_gaspump_globe_01a
 0x8333F4B84AE5634Eull, // prop_am_gaspump_ltd_01a
 0xF2556000A1AAB612ull, // prop_am_gaspump_ron_01a
 0x21CBA98B08AC645Full, // prop_am_gaspump_vintage_01a
 0xC3A5C99056006201ull, // prop_am_gaspump_vintage_02a
 0x7B264D1A2B57EC04ull, // prop_am_gaspump_xero_01a
};
constexpr bool fuelPump(unsigned long long id){
 for(auto key:pumpModels)if(id==key||id==static_cast<unsigned>(key))return true;
 return false;
}
inline float refuelGap(float mapped,float pump){
 return pump>=0.f&&std::isfinite(pump)?std::min(mapped,pump):mapped;
}
inline bool refuelAllowed(Job active,float speed,float stationGap){
 return active>=Police&&active<=Bus&&speed>=0&&speed<.5f&&stationGap>=0&&stationGap<=stationRadius;
}
inline float fuelFraction(float capacity,float level){
 if(!std::isfinite(capacity)||!std::isfinite(level)||capacity<=0||level<0||level>capacity*1.01f)return -1.f;
 return std::min(1.f,level/capacity);
}
inline bool tankFull(float capacity,float level){return capacity>0&&std::isfinite(capacity)&&level>=capacity*.995f&&level<=capacity*1.01f;}
inline float storefrontHeight(float listed,float street){
 return listed-street>3.f&&listed-street<16.f?street+.75f:listed;
}
constexpr unsigned fists=0x5595784Fu;
inline bool hostageClear(unsigned current,bool armed,bool inventoryGun){
 return (!current||current==fists)&&!armed&&!inventoryGun;
}
inline bool civilianWeaponAllowed(Incident call,unsigned weapon,bool melee){
 return !weapon||weapon==fists||(call==Incident::Brawl&&melee);
}
inline float callRadius(std::mt19937& rng){
 return std::uniform_real_distribution<float>(150.f,serviceRange)(rng);
}
inline Incident placementCall(Incident call,bool store){
 return call==Incident::Hostage&&store?Incident::Robbery:call;
}
inline bool bankDefenderRoom(int lobby,int entityRoom,int spatialRoom){
 return lobby>0&&(entityRoom==lobby||(!entityRoom&&spatialRoom==lobby));
}
inline bool interiorCall(Incident call){return call==Incident::Bank||storeCall(call);}
constexpr float theftDispatchDistance=450.f;
inline bool lotSpotAllowed(float fromLot,float fromOfficer,float separation){
 return fromLot<=85.f&&fromOfficer>=8.f&&separation>=9.f;
}
constexpr int dealershipThieves(int roll){return roll<50?1:2;}
inline bool dealershipRange(float gap){return gap>=275.f&&inCallRange(gap);}
constexpr float policeStageRange=200.f;
constexpr float pursuitStageRange=400.f;
constexpr float policePreloadRange=400.f;
constexpr int footLoadPass(float gap){
 return gap>policePreloadRange||gap<35.f?0:gap<=policeStageRange+25.f?2:1;
}
inline unsigned tripTime(float meters,int difficulty){
 return 55000u+unsigned(meters*80.f)-1000u*difficulty;
}
struct StoreRetry {
 unsigned last=0;
 int attempts=0,closeFailures=0;
 float nextRange=policeStageRange;
 bool ready(unsigned t,float gap)const{
    return gap<=nextRange&&(!attempts||t-last>=1200u);
 }
 bool failed(unsigned t,float gap){
    ++attempts;last=t;
    if(gap<=18.f)++closeFailures;
    nextRange=gap>500.f?500.f:gap>400.f?400.f:gap>300.f?300.f:gap>220.f?220.f:gap>120.f?120.f:gap>65.f?65.f:gap>35.f?35.f:gap>25.f?25.f:18.f;
    return closeFailures<4;
 }
};
inline bool retryTheft(StoreRetry& retry,unsigned t,float gap){
 bool again=retry.failed(t,gap);
 if(gap>300.f)retry.nextRange=300.f;
 else if(gap>190.f)retry.nextRange=190.f;
 return again;
}
inline bool stagePolice(Incident call,float distance,bool lobbyReady){
 if(call==Incident::Pursuit)return distance<=pursuitStageRange;

 if(storeCall(call))return distance<=35.f||(lobbyReady&&distance<=policeStageRange);
 if(call==Incident::Bank)return distance<=30.f||(lobbyReady&&distance<=policeStageRange);
 return distance<=policeStageRange;
}
inline bool clearTheftSeat(unsigned elapsed,bool victimDriving){
 return victimDriving&&elapsed>=600;
}
inline bool finishTheft(unsigned elapsed,bool empty,float distance){
 return empty&&elapsed>=1800&&distance<5.f;
}
enum class HeistScene {None,Hostages,Getaway,Shootout};
inline HeistScene chooseScene(Incident call,int roll){
 if(!interiorCall(call))return HeistScene::None;
 return roll<34?HeistScene::Hostages:roll<67?HeistScene::Getaway:HeistScene::Shootout;
}
inline bool rescueCall(Incident call,HeistScene scene=HeistScene::None){
 return call==Incident::Hostage||(interiorCall(call)&&scene==HeistScene::Hostages);
}
inline bool heistSiteAllowed(bool skip,bool knownBad,bool nearby,bool loaded){
 return !skip&&!knownBad&&(!nearby||loaded);
}
enum class Placement {Create,Move,Unavailable};
constexpr Placement outdoorPlacement(bool assigned,bool alive,bool player){
 if(player)return Placement::Unavailable;
 if(!assigned)return Placement::Create;
 return alive?Placement::Move:Placement::Unavailable;
}
constexpr int requiredOutdoorGroups(int minimum,int occupied){
 return occupied>minimum?occupied:minimum;
}
inline int spareHeistSpot(int reserved,int total,int& next,int moves){
 if(moves>=2||next<reserved||next>=total)return -1;
 return next++;
}
inline int heistCapacity(HeistScene scene,int floors){
 return scene==HeistScene::Getaway?floors:floors/2;
}
struct HeistArmor {
 int reserve=75,previous=0;
 int absorb(int hp,bool melee){
    int loss=previous-hp;
    previous=hp;
    if(hp<=20||loss<=0||melee||!reserve)return 0;
    int absorbed=std::min(reserve,(loss+1)/2);
    reserve-=absorbed;previous+=absorbed;
    return absorbed;
 }
};
enum class RescueEvent {None,Started,Warning,Expired};
enum class CaptorOrder {Wait,Face,Attack,Fire};
struct CaptorSequence {
 bool turning=false,attacking=false,observed=false;
 unsigned began=0,lastOrder=0;
 CaptorOrder update(unsigned t,bool available,bool shooting){
    if(!available)return CaptorOrder::Wait;
    if(!turning){turning=true;began=t;return CaptorOrder::Face;}
    if(!attacking){
       if(t-began<450)return CaptorOrder::Wait;
       attacking=true;lastOrder=t;return CaptorOrder::Attack;
    }
    if(shooting){observed=true;lastOrder=t;}
    if(t-lastOrder<1100)return CaptorOrder::Wait;
    lastOrder=t;return CaptorOrder::Fire;
 }
};
constexpr float rescueRange=35.f;
constexpr bool captorReady(bool reacted,bool freed,bool hit,float nearest){
 return !reacted&&!freed&&(hit||nearest<=rescueRange);
}
constexpr bool threatensHostage(PinAction action,bool freed,bool stopped){
 return action==PinAction::Fight&&!freed&&!stopped;
}
struct RescueClock {
 static constexpr unsigned duration=20000;
 bool active=false,warned=false,executing=false,lost=false;
 unsigned executionAt=0;
 bool timedOut(unsigned t)const{return executing&&t-executionAt>=6000u;}
 unsigned began=0;
 unsigned seconds(unsigned t)const{
    unsigned elapsed=t-began;
    return !active||elapsed>=duration?0:(duration-elapsed+999)/1000;
 }
 RescueEvent update(unsigned t,int held,float nearest){
    if(!held){active=executing=false;return RescueEvent::None;}
    if(executing)return RescueEvent::None;
    if(!active){
       if(nearest>rescueRange)return RescueEvent::None;
       active=true;began=t;warned=false;
       return RescueEvent::Started;
    }
    if(!seconds(t)){executing=true;executionAt=t;return RescueEvent::Expired;}
    if(!warned&&seconds(t)<=5){warned=true;return RescueEvent::Warning;}
    return RescueEvent::None;
 }
};
inline Incident incidentFor(int roll){
 return roll<36?Incident::Pursuit:roll<44?Incident::Bank:roll<52?Incident::Hostage:roll<60?Incident::AutoTheft:roll<70?Incident::Shooting:roll<78?Incident::Brawl:
        roll<86?Incident::Robbery:roll<93?Incident::Burglary:Incident::Mugging;
}
struct DispatchHistory {
 std::array<int,3> recent{-1,-1,-1};
 void remember(Incident call){recent={int(call),recent[0],recent[1]};}
 bool allowed(Incident call,bool store,bool home,bool bank,bool hostageSite,bool jewelry=false)const{
    if(std::find(recent.begin(),recent.end(),int(call))!=recent.end())return false;
    switch(call){
       case Incident::Jewelry:return jewelry;
       case Incident::Robbery:return store;
       case Incident::Burglary:return home;
       case Incident::Bank:return bank;
       case Incident::Hostage:return hostageSite;
       default:return true;
    }
 }
 Incident choose(bool store,bool home,bool bank,bool hostageSite,std::mt19937& rng,bool jewelry=false)const{
    // Seven street calls need no site, so three exclusions always leave options.
    std::array<Incident,124> choices{};
    int n=0;
    for(int i=0;i<int(choices.size());i++){
       auto call=i<100?incidentFor(i):i<108?Incident::Jewelry:i<116?Incident::DrugDeal:Incident::Riot;
       if(allowed(call,store,home,bank,hostageSite,jewelry))choices[n++]=call;
    }
    return choices[std::uniform_int_distribution<int>(0,n-1)(rng)];
 }
};
// ViceHook 0.16.0 weapon catalog. Vehicle crews retain their original kit on foot.
constexpr std::array<unsigned,10> compactWeapons={
 0x63701876u,0x362C337Eu,0x58A6DAA2u,0x5875B5DCu,0x9FCAD864u,
 0x63900E61u,0xA96D4140u,0x42A2194Au,0x241C85A2u,0x817F229Bu};
constexpr std::array<unsigned,4> explosiveWeapons={
 0xC24E18BFu,0x517AB3F0u,0x7115D13Au,0x1FEF3CBDu};
// ViceHook weapon groups 0 through 7. No launchers.
constexpr std::array<unsigned,52> vehicleGuns={
 0x63701876u,0x29EB8AE0u,0x362C337Eu,0x58A6DAA2u,0x5875B5DCu,0x7F0243FEu,0x9FCAD864u,0xA0F6D6A7u,
 0x63900E61u,0xB0942FB7u,0x796A1F2Au,0xA96D4140u,0x40C2BFB8u,
 0x78F78BADu,0x5EA6E528u,0x3B209582u,0x42A2194Au,0x9B877501u,0xEDDA1BF8u,0x241C85A2u,0x817F229Bu,
 0x73C0E6BDu,0xF238661Cu,0x2E40179Cu,0xA4C51AAEu,0x218CBD7Du,0x8A47693Cu,0x62315124u,0x6EE185ACu,
 0xDD26FA33u,0xE33BF980u,0x3A7F4DE1u,0xF6A49C8Cu,
 0xD20C3144u,0xA13BCF8Eu,0x298D4E30u,0x1CDD313Eu,0x01B42DD9u,0x5DD5E66Du,0xB371B958u,
 0xE685E32Fu,0xACBF3E81u,0xCF339C0Du,0x77080F3Eu,0x5694B416u,
 0xF6F083A9u,0x2F824957u,0x13A8DC79u,0x3DB03763u,0xC4E9D4EDu,0xD1882243u,0xF2FB85F4u};
inline unsigned passengerThrowable(int index,int roll){
 return index>0&&roll<20?explosiveWeapons[roll<10?0:1]:0;
}
struct ReturnFire {
 unsigned last=0;
 bool ordered=false,observed=false,backup=false;
 bool due(unsigned t,float gap,bool shooting,bool sight=false){
    if(shooting){last=t;observed=true;return false;}
    if(!sight&&gap>65.f){ordered=false;return false;}
    if(ordered&&t-last<(observed?2500u:1500u))return false;
    if(ordered&&!observed)backup=true;
    ordered=true;last=t;
    return true;
 }
};
enum class DriverOrder {Wait,Prepare,Shoot,DriveBy};
struct DriverFire {
 bool prepared=false,ordered=false,observed=false,alternate=false;
 unsigned last=0;
 DriverOrder update(unsigned t,float gap,bool shooting,bool reloading,bool active,bool ready,bool sight=false){
    if(shooting){prepared=ordered=observed=true;last=t;return DriverOrder::Wait;}
    if(reloading||(!sight&&gap>65.f))return DriverOrder::Wait;
    if(!prepared){prepared=true;last=t;return DriverOrder::Prepare;}
    if(!ordered){
       if(!(sight&&ready)&&t-last<(ready?250u:1000u))return DriverOrder::Wait;
    }else{
       if(t-last<(active?10000u:5000u))return DriverOrder::Wait;
       alternate=!alternate;
    }
    ordered=true;last=t;
    return alternate?DriverOrder::DriveBy:DriverOrder::Shoot;
 }
};
struct WeaponView {
 unsigned checkedAt=0;
 bool retried=false;
 bool retryMissing(bool shooting,bool missing){
    if(retried||!shooting||!missing)return false;
    retried=true;
    return true;
 }
};
struct SightFire {
 bool clear=false,pending=false;
 void observe(bool visible){
    if(!visible)pending=false;
    else if(!clear)pending=true;
    clear=visible;
 }
 bool trigger(bool shooting,bool loading,bool aiming){
    if(shooting)pending=false;
    if(!clear||!pending||loading||!aiming)return false;
    pending=false;return true;
 }
};
struct CrewKit {

 unsigned gun=0,throwable=0;
 bool trying=false;
 ReturnFire fire{};
 unsigned sidearm=0;
 DriverFire driverFire{};
 WeaponView view{};
 SightFire sight{};
 unsigned next(bool passenger,float gap){
    trying=passenger&&throwable&&gap>=12.f&&gap<=32.f;
    if(!trying)return gun;
    auto selected=throwable;throwable=0;return selected;
 }
};
inline unsigned suspectKit(Incident origin,int roll,unsigned pick){
 if(origin==Incident::Brawl)return 0; // Separate shuffled melee pool.
 if(interiorCall(origin)||rescueCall(origin)||origin==Incident::DrugDeal)return vehicleGuns[pick%vehicleGuns.size()];
 if(origin==Incident::Pursuit||origin==Incident::Prison)return vehicleGuns[pick%vehicleGuns.size()];
 {
    if(roll<7)return explosiveWeapons[pick%explosiveWeapons.size()];
    if(roll<52)return vehicleGuns[21+pick%(vehicleGuns.size()-21)];
 }
 return vehicleGuns[pick%21];
}
struct GunHistory {
 std::array<unsigned,8> recent{};
 unsigned cursor=0;
 void remember(unsigned gun){recent[cursor++%recent.size()]=gun;}
 unsigned choose(Incident origin,int roll,unsigned start)const{
    unsigned first=suspectKit(origin,roll,start);
    for(unsigned i=0;i<vehicleGuns.size();++i){
       unsigned gun=suspectKit(origin,roll,start+i);
       if(std::find(recent.begin(),recent.end(),gun)==recent.end())return gun;
    }
    return first;
 }
};
inline int footCount(Incident call,int level,int roll){
 if(call==Incident::Riot)return 6+std::min(2,(level-1)/3)+roll%3;
 if(call==Incident::Bank)return 2+int(roll<(level>=4?65:35));
 if(call==Incident::Hostage)return 1+int(roll<(level>=4?60:30));
 if(call==Incident::Mugging||call==Incident::AutoTheft)return 1;
 if(call==Incident::Brawl)return 2+int(level>=4&&roll<40);
 return level>=6&&roll<15?3:level>=2&&roll<45?2:1;
}

// Melee kit IDs from the local FightClub catalog for game build 1.0.2.1.
inline auto brawlPool(std::mt19937& random){
 std::array<unsigned,8> pool={0x29E48687u,0xA856495Au,0x4969611Cu,0x6B992EEEu,
                              0x3DEF9F33u,0xA17B7528u,0x8D6185FCu,0xBB98E9A9u};
 std::shuffle(pool.begin(),pool.end(),random);
 return pool;
}
inline bool releaseSceneEntity(float distance,bool visible){
 return distance>200.f&&!visible;
}
enum class ChaseRange {Normal,Warning,Escaped};
inline ChaseRange chaseRange(float distance,bool occupied){
 if(!occupied)return ChaseRange::Normal;
 if(distance>1000.f)return ChaseRange::Escaped;
 return distance>=650.f?ChaseRange::Warning:ChaseRange::Normal;
}
inline bool gunfightCall(Incident call){
 return call!=Incident::Brawl&&call!=Incident::Pursuit&&call!=Incident::AutoTheft;
}
inline bool engageOfficer(Incident call,float gap,bool hit,bool committed){
 return gunfightCall(call)&&(hit||committed||interiorCall(call)||rescueCall(call)||gap<=45.f);
}
inline bool escapeAlert(float gap,bool hit,bool bailed,bool scripted){
 return !scripted&&(hit||bailed||gap<=45.f);
}
struct TheftRoll {
 bool walking=false,decided=false;
 unsigned since=0;
};
inline bool reactOnFoot(Incident call,float gap,bool hit,bool bailed,bool scripted){
 if(call==Incident::Riot||!escapeAlert(gap,hit,bailed,scripted))return false;
 if(hit||bailed)return true;
 if(call==Incident::Brawl)return gap<=16.f;
 if(interiorCall(call)||rescueCall(call))return gap<=32.f;
 return true;
}

inline bool suspectStopped(bool dead,bool knockedOut){
 return dead||knockedOut;
}

inline bool activeKnockout(bool dead,bool confirmed,int taskStatus){
 // Only an executing knockout task qualifies early. No ragdoll or health inference.
 return !dead&&(confirmed||taskStatus==1);
}
enum class Outcome { Active, Lethal, Knockout, Incapacitated };
inline Outcome suspectOutcome(bool dead,bool ko,bool fatal,bool dying,bool writhing){
 if(dead)return Outcome::Lethal;
 if(ko)return Outcome::Knockout;
 if(fatal||dying)return Outcome::Lethal;
 return writhing?Outcome::Incapacitated:Outcome::Active;
}
struct MeleeFinish {
 int previous=-1;
 unsigned targeted=0,downAt=0,blowAt=0;
 bool engaged=false,finisher=false,down=false;
 bool update(unsigned t,int hp,bool target,bool damaged,bool prone,bool rising){
    if(target){targeted=t;engaged=true;}
    if(engaged&&t-targeted<=550&&damaged&&previous>hp&&hp>0&&hp<=20){
       finisher=true;blowAt=t;
    }
    previous=hp;
    if(hp<=0||hp>20||rising||t-blowAt>1800)finisher=false;
    if(!finisher||!prone){down=false;return false;}
    if(!down){down=true;downAt=t;}
    return t-downAt>=650;
 }
};
struct SuspectCredit {
 MeleeFinish melee{};
 bool hit=false;
 bool observe(bool damage,bool playerSource){
    hit|=damage;
    return hit||playerSource;
 }
};
inline bool pistolSupplyEnabled(Job job,int setting){
 return job==Police&&setting==1;
}
struct LevelAmmo {
 int level=0,attempts=0,before=-1;
 unsigned retry=0,type=0,pistol=0;
 bool complete=false;
 bool due(int current,unsigned t){
    if(level!=current){*this={};level=current;}
    return !complete&&attempts<6&&(!attempts||int(t-retry)>=0);
 }
 int target()const{return before+36;}
 int added(int current)const{return before<0?0:std::clamp(current-before,0,36);}
};

inline int takedownReward(bool dead,bool knockedOut,bool credited,int nonlethalBonus=250){
 return !dead&&knockedOut&&credited?nonlethalBonus:0;
}


// The entity's room may still be zero while the interior geometry is loaded.
// A conflicting nonzero ID always rejects the point.
inline bool interiorActorInside(Incident call,int lobby,int entityRoom,int positionRoom){
 return interiorCall(call)&&lobby>0&&positionRoom==lobby&&(entityRoom==0||entityRoom==lobby);
}
inline bool interiorActorReady(Incident call,int lobby,int entityRoom,int positionRoom,float gap,bool visible,bool human){
 return visible&&human&&gap<=1.5f&&interiorActorInside(call,lobby,entityRoom,positionRoom);
}
// Actor coordinates are at the body origin, roughly one metre above the feet.
inline bool standingOnFloor(float actorZ,float floorZ){
 return actorZ-floorZ>=.55f&&actorZ-floorZ<=1.30f;
}
inline bool exteriorPairFits(float gap,float elevation,float nearest){
 return gap>=1.6f&&gap<=9.f&&std::abs(elevation)<=.8f&&nearest>=1.6f;
}
inline float exteriorSearchRadius(int pass){
 return pass==0?18.f:pass==1?32.f:pass==2?48.f:65.f;
}
inline bool suspectSupport(float z,float reference,float normalZ,bool indoor){
 if(!std::isfinite(z)||!std::isfinite(reference)||!std::isfinite(normalZ))return false;
 float delta=z-reference;
 return normalZ>=(indoor?.85f:.75f)&&delta>=-1.55f&&delta<=(indoor?.65f:.8f);
}
inline bool suspectStreetLevel(float floor,float road,float gap){
 return std::isfinite(floor)&&std::isfinite(road)&&gap>=0&&gap<=85.f&&
        std::abs(floor-road)<=std::min(2.2f,1.25f+gap*.045f);
}
inline bool streetFloor(float z,float street,float normalZ){
 return std::isfinite(z)&&std::abs(z-street)<=1.5f&&normalZ>=.75f;
}
inline bool groundFootActor(Job job,Incident call){
 return job==Police&&call!=Incident::Pursuit&&!interiorCall(call);
}
inline bool sameLobbyFloor(float z,float reference){return std::abs(z-reference)<=.38f;}
inline bool bankPoint(int lobby,int room,float dz,float radius,float spacing){
 return lobby>0&&room==lobby&&dz>=-1.55f&&dz<=.65f&&radius<=8.f&&spacing>=1.35f;
}
inline bool visibleTag(float x,float y){
 return x>.005f&&x<.995f&&y>.015f&&y<.995f;
}

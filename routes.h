// Try several named sites before using an unnamed curb.
V levelOrigin,legOrigin,stops[3];
int stopCount=0;
bool pendingCurb=false;
bool distinctStop(V point,float minDistance){
 for(int i=0;i<stopCount;i++)if(distanceTo(point,stops[i])<minDistance)return false;
 return true;
}

bool shortTrip(){
 auto id=model(service);
 if(id==0xA4E829B7E368EF47ull||id==0x8EA8FC103C513F9Aull)return true;
 for(auto name:{"zoot","zooter","zooter2","zoomer","fane","fan_e","faggio","faggio2"}){
    auto k=modelKey(name);if(id==k||id==uint32_t(k))return true;
 }
 return false;
}
bool nearFoodPickup(V point){
 for(auto& place:places)if(place.food&&distanceTo(place.at,point)<25.f)return true;
 return false;
}
std::vector<const Place*> skippedShops;
unsigned missingShopSince=0;
bool foodPickup(V here,V& dest,const char*& label,bool scooter){
 auto& recent=recentSites[2];
 restaurant=nullptr;missingShopSince=0;
 float best=1e9f;
 for(auto& site:places){
    if(!site.food||std::find(skippedShops.begin(),skippedShops.end(),&site)!=skippedShops.end())continue;
    float d=distanceTo(here,site.at);
    if(!inCallRange(d))continue;
    int age=int(std::find(std::begin(recent),std::end(recent),&site)-std::begin(recent));
    float score=pickupScore(d,age,roll100(),scooter);
    if(score<best){best=score;restaurant=&site;}
 }
 if(!restaurant)return false;
 dest=restaurant->at;label=restaurant->name;
 remember(restaurant,true);
 levelOrigin=dest; // Keep each customer close to their own pickup.
 return true;
}
bool routeStop(V here,bool pickup,V& dest,const char*& label){
 pendingCurb=false;
 bool order=run.job==Courier;
 bool small=order&&shortTrip();
 auto& recent=recentSites[order];
 legOrigin=here;
 if(order&&pickup)return foodPickup(here,dest,label,small);
 float ideal=small&&roll100()<75?180.f:callRadius(pedRandom);
 std::vector<std::pair<float,const Place*>> choices;
 for(auto& site:places){
    float d=distanceTo(here,site.at);
    if(pickup&&!pickupAllowed(run.job,site.food))continue;
    if(pickup&&!order&&nearFoodPickup(site.at))continue;
    if(d<(pickup?30:130)||!inCallRange(d))continue;
    if(order&&!inCallRange(distanceTo(levelOrigin,site.at)))continue;
    if(!pickup&&!distinctStop(site.at,120))continue;
    auto found=std::find(std::begin(recent),std::end(recent),&site);
    if(found==recent)continue;
    float penalty=found!=std::end(recent)?900.f:0.f;
    if(!order&&site.store&&!site.bar)penalty+=180;
    if(!pickup&&site.bar)penalty-=120;
    choices.emplace_back(std::abs(d-ideal)+penalty+roll100()*3.f,&site);
 }
 std::stable_sort(choices.begin(),choices.end(),[](auto& a,auto& b){return a.first<b.first;});
 int tries=0;
 for(auto& entry:choices){
    auto site=entry.second;
    if(++tries>10)break;
    if(!busStop(here,*site,pickup,dest,heading,label))continue;
    if(pickup&&nearFoodPickup(dest))continue;
    if((order&&!inCallRange(distanceTo(levelOrigin,dest)))||!inCallRange(distanceTo(dest,here))||(!pickup&&!distinctStop(dest,100)))continue;
    remember(site);return true;
 }
 // Distant nodes may not be streamed until the driver reaches the venue.
 if(!choices.empty()){
    auto site=choices.front().second;
    if(distanceTo(here,site->at)>160){
       pendingCurb=true;dest=site->at;label=site->name;remember(site);return true;
    }
 }
 for(int i=0;i<8;i++){
    if(!road(here,i<4?ideal:ideal*.25f,dest,heading,false)||indoors(dest)||!inCallRange(distanceTo(here,dest)))continue;
    if(pickup&&!order&&nearFoodPickup(dest))continue;
    if(order&&!inCallRange(distanceTo(levelOrigin,dest)))continue;
    if(!pickup&&!distinctStop(dest,100))continue;
    label=pickup?"Curbside":order?"Deliver to customer":"Passenger drop-off";
    return true;
 }
 return false;
}
bool nextPassengerStop(){
 V here=pos(service),dest{};const char* label=nullptr;
 if(run.job==Medic){
    legOrigin=here;
    auto h=nearest(here.x,here.y);
    V at{h.x,h.y,h.z};dest=curb(at);label=h.name;pendingCurb=distanceTo(dest,at)<.1f;
    // Use a different receiving point on the same hospital grounds.
    if(!distinctStop(dest,35)){
       for(int i=0;i<12;i++){
          float a=i*.524f;V node{};
          if(MissionDirections::snap({at.x+60*cosf(a),at.y+60*sinf(a),at.z},node)&&
             distinctStop(node,40)&&distanceTo(node,at)<90&&!indoors(node)){dest=node;pendingCurb=false;break;}
       }
    }
 }else if(!routeStop(here,false,dest,label))return false;
 stops[stopCount++]=dest;
 phase=Delivery;started=now();limit=travelTime(distanceTo(here,dest));
 directions.reset();mark(dest,label);return true;
}

// Resolve deferred venue coordinates once local road data is streamed.
void resolveCurb(){
 if(!pendingCurb||distanceTo(pos(service),goal)>130)return;
 V node{};
 if(!MissionDirections::snap(goal,node)||indoors(node)||distanceTo(node,goal)>90){
    if(!road(goal,45,node,heading,false)||indoors(node))return;
 }
 if(phase==EnRoute&&transport(run.job)&&nearFoodPickup(node)){
    if(!road(goal,75,node,heading,false)||indoors(node)||nearFoodPickup(node))return;
 }
 if(!(run.job==Medic&&phase==Delivery)&&!inCallRange(distanceTo(legOrigin,node)))return;
 if(run.job==Courier&&!inCallRange(distanceTo(levelOrigin,node)))return;
 pendingCurb=false;
 if(phase==Delivery&&stopCount)stops[stopCount-1]=node;
 mark(node,instruction);
}

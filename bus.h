// Bus destinations are road nodes. Venue coordinates are search origins only.
bool indoors(V p){
 return nativeExists(0xA3B96F8F322C9361ull)&&INTERIOR::GET_INTERIOR_AT_COORDS(p)>0;
}
// Prefer a nearby streamed bus shelter over a generic curb.
bool shelterStop(V here,V nearPoint,bool pickup,V& stop,float& angle){
 constexpr uint64_t closest=0xB6C9BC961EBC05DDull;
 if(!nativeExists(closest))return false;
 static const uint64_t models[]={modelKey("prop_am_busstop_02a"),modelKey("prop_am_busstop_03a"),modelKey("prop_am_busstop_04a")};
 float best=85;
 for(auto id:models){
    Entity prop=vh::invoke<Entity>(closest,nearPoint,85.f,id,FALSE,FALSE,FALSE);
    if(!exists(prop)||model(prop)!=id)continue;
    V at=pos(prop);
    float d=distanceTo(at,nearPoint);
    if(!(d<best))continue;
    alignas(16) V node{};alignas(16) float h[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(at,Any(&node),Any(h),1,3.f,0))continue;
    if(distanceTo(node,at)>18||!validBusStop(true,indoors(node),d,distanceTo(node,here),pickup))continue;
    stop=node;angle=h[0];best=d;
 }
 return best<85;
}
bool busStop(V here,const Place& venue,bool pickup,V& result,float& angle,const char*& label){
 float best=1e9f;
 for(int i=0;i<25;i++){
    float a=i*.78539816f,r=i==0?0.f:40.f*(1+(i-1)/8);
    V q{venue.at.x+cosf(a)*r,venue.at.y+sinf(a)*r,venue.at.z};
    alignas(16) V node{};alignas(16) float h[4]{};
    if(!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(q,Any(&node),Any(h),1,3.f,0))continue;
    float offset=distanceTo(venue.at,node);
    if(offset>=best||!validBusStop(true,indoors(node),offset,distanceTo(here,node),pickup))continue;
    result=node;angle=h[0];best=offset;
    if(best<35)break;
 }
 if(best<1e9f)label=venue.name;
 else return false;
 if(run.job==Bus&&shelterStop(here,result,pickup,result,angle))logLine("VehicleMissions: shelter stop selected");
 char msg[180];sprintf_s(msg,"VehicleMissions: passenger %s %s road %.1f %.1f %.1f",pickup?"pickup":"drop-off",label,result.x,result.y,result.z);
 logLine(msg);
 return true;
}
V waitingArea(V node,float heading){
 float a=heading*.017453293f;
 for(float side:{5.f,-5.f,8.f,-8.f}){
    V q{node.x+side*cosf(a),node.y+side*sinf(a),node.z};
    alignas(16) V safe{};
    if(PATHFIND::GET_SAFE_COORD_FOR_PED(q,1,Any(&safe),0)&&distanceTo(node,safe)<12&&
       fabsf(safe.z-node.z)<2.5f&&!indoors(safe))return safe;
 }
 return {node.x+4*cosf(a),node.y+4*sinf(a),node.z};
}

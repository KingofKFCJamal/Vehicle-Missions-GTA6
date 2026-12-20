#pragma once
// Plan a complete group before creating peds. Each pair can face a different
// direction so corners, parked cars and short sidewalks do not block the call.
bool exteriorLayout(V* points,int& count,V& anchor){
 const int pass=outdoorRetry.attempts;
 const V center=exteriorOnly?branch:goal;
 const float radius=exteriorSearchRadius(pass);
 const bool single=incident==Incident::Burglary;
 int occupied=0;
 for(int j=0;j<count;++j)
    if(crews[j].group[0].valid()||crews[j].civilian.valid())occupied=j+1;
 const V officer=pos(owner);
 int pairs=0;
 auto clearPoint=[&](V& q){
    if(!streetSpawnFloor(q,{},true)||distanceTo(q,center)>radius+6.f||
       distanceTo(q,officer)<4.f)return false;
    if(nativeExists(0xC9BAE7E4AD0BA2FCull)&&exists(GET_CLOSEST_VEHICLE(q,2.f,0,70)))return false;
    for(int k=0;k<pairs*2;k++)if(distanceTo(points[k],q)<1.8f)return false;
    return true;
 };
 float h=heading;
 bool hasRoad=streetNode(center,anchor,h,false);
 if(hasRoad)heading=h;
 // Rotate the search on every retry, checking pedestrian nodes and the road
 // verge independently. A waypoint inside a building may lack a road node.
 for(int k=0;k<28&&pairs<count;k++){
    float angle=2.399963f*k+pass*.87f;
    float range=k?radius*(1+(k-1)/5)/6.f:0.f;
    V probe{center.x+range*cosf(angle),center.y+range*sinf(angle),center.z};
    alignas(16) V walk{},roadAt{};alignas(16) float dir[4]{};
    bool pedestrian=PATHFIND::GET_SAFE_COORD_FOR_PED(probe,1,Any(&walk),0)&&distanceTo(walk,probe)<16.f;
    bool roadHere=PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(probe,Any(&roadAt),Any(dir),1,3.f,0)&&
       distanceTo(roadAt,probe)<24.f&&!indoors(roadAt);
    if(!pedestrian&&!roadHere)continue;
    float a=roadHere?dir[0]*.017453293f:angle;
    for(float side:{0.f,5.f,-5.f,8.f,-8.f}){
       if(pairs>=count)break;
       if(side==0.f?!pedestrian:!roadHere)continue;
       V first=side==0.f?walk:V{roadAt.x+side*cosf(a),roadAt.y+side*sinf(a),roadAt.z};
       if(!clearPoint(first))continue;
       if(pairs&&(distanceTo(first,points[0])>18.f||fabsf(first.z-points[0].z)>2.f))continue;
       for(int i=0;i<12;i++){
          float facing=a+1.5707963f+i*2.399963f;
          float gap=incident==Incident::Shooting&&i<6?7.f:i<8?2.5f:1.9f;
          V second{first.x+gap*cosf(facing),first.y+gap*sinf(facing),first.z};
          if(!single){
             if(!clearPoint(second))continue;
             float nearest=100.f;
             for(int j=0;j<2*pairs;j++)nearest=std::min(nearest,distanceTo(second,points[j]));
             if(!exteriorPairFits(distanceTo(first,second),first.z-second.z,nearest))continue;
          }
          if(!pairs&&roadHere){anchor=roadAt;heading=dir[0];}
          points[2*pairs]=first;points[2*pairs+1]=single?first:second;
          ++pairs;break;
       }
    }
 }
 char info[150];sprintf_s(info,"VehicleMissions: %s exterior pass=%d radius=%.0f groups=%d/%d",callName(),pass+1,radius,pairs,count);
 logLine(info);
 if(pairs<count&&outdoorRetry.closeFailures>=2&&pairs>=requiredOutdoorGroups(incident==Incident::Bank||incident==Incident::Brawl?2:1,occupied))
    count=pairs;
 return pairs==count;
}

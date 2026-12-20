#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
// Adapted from VISE core/src/gps_route.cpp (MIT, see VISE-LICENSE.txt).
// Game 1.0.2.1 takes a pointer to a cell containing a script struct pointer.
namespace missionGps {
constexpr int slot=2;
template<class Busy> int freeSlot(Busy busy){
 for(int candidate=slot;candidate<=5;candidate++)if(!busy(candidate))return candidate;
 return busy(1)?-1:1;
}
constexpr uint32_t pink=0x0490DEB3;
constexpr uint64_t descriptor[3]={0,0,0x97EAD593B2EF6F44ull};
struct alignas(16) Target {
 uint64_t padding=0;
 const uint64_t* type=descriptor;
 float x=0,y=0,z=0,w=0;
 uint64_t entity[2]{};
};
static_assert(offsetof(Target,x)==16&&offsetof(Target,entity)==32);
struct alignas(16) Request {
 unsigned char bytes[64]{};
 Target target{};
 template<class Invoke> void submit(float x,float y,float z,Invoke call,uint64_t lo=0,uint64_t hi=0,int selected=slot){
    auto cell=reinterpret_cast<uintptr_t>(bytes);
    call(true,&cell);
    target.x=x;target.y=y;target.z=z;target.entity[0]=lo;target.entity[1]=hi;
    auto object=&target.type;
    std::memcpy(bytes+8,&selected,4);
    std::memcpy(bytes+28,&pink,4);
    std::memset(bytes+40,0,8);
    std::memcpy(bytes+48,&object,8);
    call(false,&cell);
 }
};
inline bool changed(bool sameHandle,bool following,float shift){
 return !sameHandle||(!following&&shift>22.f);
}
struct RouteHealth {
 unsigned missingSince=0;
 bool missing=false;
 bool retry(unsigned t,bool drawing,bool pending,bool driving,float range){
    if(drawing||!driving||range<=22.f){missing=false;return false;}
    if(!missing){missing=true;missingSince=t;}
    return t-missingSince>=(pending?8000u:1250u);
 }
};
inline bool shouldStart(bool owned,bool occupied,bool pending,bool onFoot,float distance){
 return !owned&&!occupied&&!pending&&!onFoot&&distance>22.f;
}
}

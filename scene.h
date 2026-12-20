#pragma once
#include <vector>
struct SceneEntity {
 Entity id;
 bool vehicle;
 uint64_t key;
};
std::vector<SceneEntity> scenes;
void retainSceneEntity(Entity e,bool vehicle=false,bool stopped=false){
 if(!exists(e)||(!vehicle&&IS_PED_A_PLAYER(e)))return;
 if(!vehicle&&live(e)){
    SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e,FALSE);
    SET_PED_KEEP_TASK(e,FALSE);
    if(!stopped&&!WAS_PED_KNOCKED_OUT(e))TASK::CLEAR_PED_TASKS(e,TRUE,FALSE);
 }
 for(auto& entry:scenes)if(entry.id==e)return;
 scenes.push_back({e,vehicle,model(e)});
}
void releaseDistantScenes(){
 static ULONGLONG next=0;
 if(scenes.empty()||GetTickCount64()<next)return;
 next=GetTickCount64()+2000;
 auto player=PLAYER::PLAYER_PED_ID();
 if(!live(player))return;
 auto here=pos(player);
 scenes.erase(std::remove_if(scenes.begin(),scenes.end(),[&](const SceneEntity& item){
    alignas(16) Entity ref=item.id;
    if(!exists(ref)||model(ref)!=item.key)return true;
    if(!releaseSceneEntity(distanceTo(here,pos(ref)),IS_ENTITY_ON_SCREEN(ref)!=FALSE))return false;
    if(item.vehicle){
       if(GET_VEHICLE_PED_IS_USING(player,0)==ref)return false;
       ENTITY::SET_VEHICLE_AS_NO_LONGER_NEEDED(Any(&ref));
    }else if(!IS_PED_A_PLAYER(ref)){
       ENTITY::SET_PED_AS_NO_LONGER_NEEDED(Any(&ref));
    }
    return true;
 }),scenes.end());
}


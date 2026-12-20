#pragma once
namespace suspectTags {
void draw(){
 if(serviceHudHidden())return;
 if(!nativeExists(0x3374F13934AF2850ull))return;
 for(int j=0;j<crewCount;j++)for(int i=0;i<3;i++){
    auto& crew=crews[j];Ped e=crew.group[i];
    if((searchingPrison()&&!crew.spotted)||crew.dead[i]||!live(e)||!IS_ENTITY_VISIBLE(e))continue;
    bool seated=IS_PED_IN_ANY_VEHICLE(e,0,0,0)!=FALSE;
    bool nearbyHeist=interiorCall(incident)&&distanceTo(pos(owner),pos(e))<=35.f;
    if(!seated&&!nearbyHeist&&(!IS_ENTITY_ON_SCREEN(e)||(nativeExists(0x7B9BA9DBEBFE7717ull)&&IS_ENTITY_OCCLUDED(e))))continue;
    V root=pos(e),point=root;
    point.z+=seated?1.f:1.2f;
    if(nativeExists(0xBF1794B1E83F8039ull)&&nativeExists(0x41A551CEC0BD72F7ull)&&GET_PED_BONE_INDEX(e,0x796E)>=0){
       V head=GET_PED_BONE_COORDS(e,0x796E,V{});
       if(distanceTo(head,root)<2.2f&&head.z>root.z+.15f){point=head;point.z+=.26f;}
    }
    alignas(16) float x[4]{},y[4]{};
    if(!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(point,Any(x),Any(y))||!visibleTag(x[0],y[0]))continue;
    float u=x[0],v=y[0];
    const float border[]={u-.007f,v-.019f,u+.007f,v-.019f,u,v};
    const float inner[]={u-.005f,v-.017f,u+.005f,v-.017f,u,v-.004f};
    drawPoly(border,3,0x250b10ff);
    drawPoly(inner,3,0xff343fff);
 }
}
}

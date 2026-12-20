#pragma once
#include "MenuVisibility.h"
bool serviceHudHidden(){
 static HudVisibility view;
 return !view.gameplay();
}
// Coordinates are fractions of the game window. Keep the right edge fixed.
namespace objectiveHud {
constexpr float right=.976f,top=.205f,width=.234f,x=right-width,pad=.011f;
constexpr float content=width-2*pad;
float panelBottom=top;
constexpr unsigned pink=0xff80aeff,white=0xfffaffff,muted=0xc2ccdcff;
void fit(const char* text,float left,float y,float size,float space,unsigned color){
 float w=getTextWidth(text,size);
 if(w>space)size*=space/w;
 drawText(text,left,y,size,color,0);
}
struct Lines {
 std::string first,second;
 void layout(const char* text,float size){
    first=text;
    if(getTextWidth(text,size)<=content)return;
    // Prefer a field boundary when wrapping route or suspect information.
    size_t cut=first.rfind(" | ");
    while(cut!=std::string::npos&&getTextWidth(first.substr(0,cut).c_str(),size)>content)
       cut=cut?first.rfind(" | ",cut-1):std::string::npos;
    if(cut!=std::string::npos){
       second=first.substr(cut+3);first.resize(cut);return;
    }
    cut=first.find(' ',first.size()/2);
    if(cut!=std::string::npos){second=first.substr(cut+1);first.resize(cut);}
 }
};
}
extern Run run;
extern const char* names[];
unsigned messageDuration=6000;
struct ServiceMessages {
 struct Entry {std::string text;unsigned at=0;};
 Entry rows[5]{};
 void post(const char* text,unsigned t){
    if(rows[0].text==text){rows[0].at=t;return;}
    for(int i=4;i>0;--i)rows[i]=rows[i-1];
    rows[0]={text,t};
 }
 void draw(unsigned t){
    if(rows[0].text.empty()||t-rows[0].at>=messageDuration||serviceHudHidden())return;
    using namespace objectiveHud;
    constexpr float bottom=.826f,step=.027f,head=.032f;
    constexpr unsigned blue=0x80cdffff;
    Lines lines[5];
    int count=0,total=0;
    for(const auto& entry:rows){
       if(entry.text.empty()||t-entry.at>=messageDuration)break;
       lines[count].layout(entry.text.c_str(),.016f);
       total+=lines[count].second.empty()?1:2;
       ++count;
    }
    const float height=head+.012f+step*total,y=bottom-height;
    drawRect(x+.002f,y+.004f,width,height,0x05050a65);
    drawRect(x-.0007f,y-.0012f,width+.0014f,height+.0024f,0xdacde167);
    drawRect(x,y,width,height,0x10121def);
    drawRect(x,y,width,head,0x222b40ff);
    drawRect(x,y,.0025f,height,blue);
    drawText(run.job==Police?"POLICE DISPATCH":"SERVICE DISPATCH",x+pad,y+.005f,.015f,blue,0);
    drawText(run.job==Off?"VEHICLE MISSIONS":run.job==Police?"VIGILANTE":names[run.job],right-pad,y+.006f,.013f,muted,2);
    float lineY=y+head+.006f;
    for(int i=0;i<count;++i){
       if(i)drawRect(x+pad,lineY-.004f,content,.001f,0x464859aa);
       for(const auto* line:{&lines[i].first,&lines[i].second}){
          if(line->empty())continue;
          fit(line->c_str(),x+pad,lineY,.016f,content,i?muted:white);
          lineY+=step;
       }
    }
 }
} serviceMessages;
void notifyPlayer(const char* msg){
 serviceMessages.post(msg,MISC::GET_GAME_TIMER());

 char log[384];sprintf_s(log,"VehicleMissions [ViceHook] %s",msg);logLine(log);
}
struct ServiceEndScene {
 std::string reason;
 unsigned started=0;
 bool cancelled=false;
 void show(const char* message,const char* service,unsigned time){
    cancelled=std::string(message)=="Service cancelled";
    reason=cancelled?service:message;started=time;
    std::string entry=(cancelled?"VehicleMissions [ViceHook] Service cancelled - ":"VehicleMissions [ViceHook] Service failed - ")+reason;
    logLine(entry.c_str());
 }
 bool draw(unsigned time){
    if(reason.empty())return false;
    unsigned age=time-started;
    if(age>=4500){reason.clear();return false;}
    if(serviceHudHidden())return true;
    float fade=std::min(1.f,std::min(age/220.f,(4500-age)/550.f));
    auto tint=[fade](unsigned rgba){return (rgba&0xffffff00u)|unsigned((rgba&255u)*fade);};
    float y=.46f+.013f*(1.f-fade);
    drawRect(0,0,1,1,tint(0x08051056));
    drawRect(0,y-.066f,1,.183f,tint(0x090710c8));
    auto center=[&](const char* text,float top,float size,unsigned color){
       float width=getTextWidth(text,size);
       if(width>.84f)size*=.84f/width;
       drawText(text,.5015f,top+.003f,size,tint(0x000000bf),1);
       drawText(text,.5f,top,size,tint(color),1);
    };
    center(cancelled?"SERVICE CANCELLED":"SERVICE FAILED",y-.050f,.084f,cancelled?objectiveHud::pink:0xff5266ff);
    drawRect(.457f,y+.051f,.086f,.0025f,tint(0xff80aeff));
    center(reason.c_str(),y+.066f,.027f,objectiveHud::white);
    return true;
 }
} serviceEndScene;
bool prisonRiotActive();
void missionPanel(const Run& job,const char* title,const char* detail,unsigned seconds,const char* route=""){
 if(serviceHudHidden())return;
 using namespace objectiveHud;
 char header[96],timer[32],progress[48];
 sprintf_s(header,"%s   /   LV %d",title,job.level);
 sprintf_s(timer,"%u:%02u",seconds/60,seconds%60);
 sprintf_s(progress,"%d / %d",job.done,job.quota());
 Lines objective,info;
 objective.layout(detail,.020f);
 info.layout(route,.016f);
 float routeY=top+.078f+(objective.second.empty()?0.f:.023f);
 float barY=routeY+.012f+(*route?.023f:0.f)+(info.second.empty()?0.f:.020f);
 float h=barY-top+.024f;
 panelBottom=top+h;
 const unsigned urgency=seconds<=10?0xff675eff:seconds<=30?0xffc76aff:white;
 drawRect(x+.002f,top+.004f,width,h,0x05050a65);
 drawRect(x-.0007f,top-.0012f,width+.0014f,h+.0024f,0xdacde167);
 drawRect(x,top,width,h,0x10121dec);
 drawRect(x,top,width,.042f,0x222235f5);
 drawRect(x,top,.0026f,.042f,pink);
 bool timed=!prisonRiotActive();
 fit(header,x+pad,top+.009f,.018f,timed?content-.059f:content,pink);
 if(timed){
 drawRect(right-pad-.050f,top+.005f,.050f,.032f,seconds<=10?0x511f2cff:0x101321ff);
 drawText(timer,right-pad-.025f,top+.008f,.020f,urgency,1);
 }
 fit(objective.first.c_str(),x+pad,top+.052f,.020f,content,white);
 if(!objective.second.empty())fit(objective.second.c_str(),x+pad,top+.075f,.020f,content,white);
 if(*route)fit(info.first.c_str(),x+pad,routeY,.016f,content,muted);
 if(!info.second.empty())fit(info.second.c_str(),x+pad,routeY+.020f,.016f,content,muted);
 float track=content-getTextWidth(progress,.015f)-.009f;
 drawRect(x+pad,barY+.001f,track,.0045f,0x464859ff);
 if(job.done>0)drawRect(x+pad,barY+.001f,track*job.done/job.quota(),.0045f,pink);
 drawText(progress,right-pad,barY-.006f,.015f,muted,2);
}
void pursuitTab(bool foot,unsigned seconds){
 if(serviceHudHidden())return;
 using namespace objectiveHud;
 const float w=width,h=.040f,left=right-w,y=panelBottom+.007f;
 unsigned accent=seconds<=5?0xff675eff:seconds<=10?0xffc76aff:pink;
 char label[48];sprintf_s(label,"%s Pursuit: %us",foot?"On Foot":"Vehicle",seconds);
 drawRect(left+.002f,y+.004f,w,h,0x05050a65);
 drawRect(left-.0007f,y-.0012f,w+.0014f,h+.0024f,0xdacde167);
 drawRect(left,y,w,h,0x10121def);
 drawRect(left,y,.0025f,h,accent);
 drawText(label,left+w*.5f,y+.009f,.018f,seconds<=10?accent:white,1);
 panelBottom=y+h;
}
void strikeTab(const char* label,int count){
 if(serviceHudHidden())return;
 using namespace objectiveHud;
 constexpr float w=width-.116f-.005f,h=.040f;
 float y=panelBottom+.007f;
 unsigned accent=count>=2?0xff675eff:count?0xffc76aff:0x75e1c4ff;
 drawRect(x+.002f,y+.004f,w,h,0x05050a65);
 drawRect(x-.0007f,y-.0012f,w+.0014f,h+.0024f,0xdacde167);
 drawRect(x,y,w,h,0x10121def);
 drawRect(x,y,.0025f,h,accent);
 fit(label,x+pad,y+.005f,.016f,w-2*pad-.031f,white);
 char value[16];sprintf_s(value,"%d/3",count);
 drawText(value,x+w-pad,y+.005f,.016f,accent,2);
 constexpr float step=(w-2*pad+.003f)/3;
 for(int i=0;i<3;++i)drawRect(x+pad+i*step,y+.029f,step-.003f,.004f,i<count?accent:0x485064ff);
}
void serviceTab(const char* title,bool active,bool locked){
 if(serviceHudHidden())return;
 using namespace objectiveHud;
 const float w=active?.116f:.178f,h=active?.040f:.071f;
 const float left=right-w,y=active?panelBottom+.007f:top;
 const unsigned accent=locked?0xffc76aff:pink;
 drawRect(left+.002f,y+.004f,w,h,0x05050a65);
 drawRect(left-.0007f,y-.0012f,w+.0014f,h+.0024f,0xdacde167);
 drawRect(left,y,w,h,0x10121def);
 drawRect(left,y,.0025f,h,accent);
 float mid=y+h*.5f;
 const float key=active?.018f:.026f;
 drawRect(left+.009f,mid-key*.8f+.002f,key,key*1.6f,0x05050aff);
 drawRect(left+.009f,mid-key*.8f,key,key*1.6f,locked?0x413629ff:accent);
 float font=active?.017f:.023f;
 drawText("M",left+.009f+key*.5f,mid-font*.57f,font,locked?accent:0x191324ff,1);
 float start=left+.017f+key;
 if(active){
    panelBottom=y+h;
    fit("End service",start,mid-.010f,.017f,right-pad-start,white);
 }else{
    fit(title,start,y+.010f,.021f,right-pad-start,white);
    fit(locked?"Clear heat to start":"Start service",start,y+.038f,.017f,right-pad-start,locked?accent:muted);
 }
}
void removeMapIcon(int& id){
 if(id)mapMarkerRemove(id);
 id=0;
}
void moveMapIcon(int& id,Vector3 point){
 if(id&&mapMarkerMove(id,point))return;
 removeMapIcon(id);
 id=mapMarkerAdd(point,VH_MARKER_OBJECTIVE);
}

void fuelTab(float fraction,const char* status,bool prompt){
 using namespace objectiveHud;
 constexpr float w=.178f,left=right-w,y=.838f,h=.060f,row=y+h+.005f;
 constexpr float inner=w-2*pad;
 unsigned accent=fraction<0?muted:fraction<=.10f?0xff675eff:fraction<=.20f?0xffc76aff:0x75e1c4ff;
 auto plate=[&](float at,float height,unsigned stripe){
    drawRect(left+.002f,at+.004f,w,height,0x05050a65);
    drawRect(left-.0007f,at-.0012f,w+.0014f,height+.0024f,0xdacde167);
    drawRect(left,at,w,height,0x10121def);
    drawRect(left,at,.0025f,height,stripe);
 };
 plate(y,h,accent);
 drawText("FUEL",left+pad,y+.008f,.016f,white,0);
 char value[16]="--";
 if(fraction>=0)sprintf_s(value,"%.0f%%",fraction*100);
 drawText(value,right-pad,y+.006f,.019f,accent,2);
 constexpr float step=(inner+.0015f)/10.f;
 for(int i=0;i<10;++i){
    float x0=left+pad+i*step;
    drawRect(x0,y+.039f,step-.0015f,.008f,0x464859ff);
    float fill=std::min(1.f,fraction*10-i);
    if(fill>0)drawRect(x0,y+.039f,(step-.0015f)*fill,.008f,accent);
 }
 plate(row,.040f,prompt?pink:accent);
 if(prompt){
    drawRect(left+pad,row+.006f,.018f,.028f,pink);
    drawText("R",left+pad+.009f,row+.006f,.017f,0x191324ff,1);
 }
 float offset=prompt?.025f:0.f;
 fit(status,left+pad+offset,row+.009f,.016f,inner-offset,white);
}

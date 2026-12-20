// Preserve the game's cap across calls and recover it after a ViceHook reload.
constexpr char restoreKey[]="VEHICLE_MISSIONS_PREVIOUS_CAP";
Ped owner;
int savedCap=-1;
bool restorePending=false;
// Experimental. ViceHook exposes a frame-scoped player call, not a target
// filter. Neither this call nor its counters can read Criminal Profile.
struct DutySuppression {
 bool enabled=false,counters=false,sampled=false;
 unsigned last=0;
 int previous[std::size(dutyCrimes)]{};
 void begin(Job job){
    *this={};
    if(job!=Police)return;
    if(!GetPrivateProfileIntA("Police","SuppressDutyCrimes",1,ini.c_str())){
       logLine("VehicleMissions: duty crime suppression disabled in INI");
       return;
    }
    enabled=nativeExists(0x2A828C7687AE881Bull);
    counters=enabled&&nativeExists(0x6E0B837F3F717FB3ull);
    logLine(!enabled?"VehicleMissions: duty crime suppression native unavailable":
       counters?"VehicleMissions: experimental duty suppression on, sampling law counters":
                "VehicleMissions: experimental duty suppression on, counters unavailable");
 }
 void tick(Ped p){
    if(!enabled||run.job!=Police||p!=owner)return;
    suppressDutyCrimes(run.job,enabled,[&](unsigned id){
       // SDK 0.16.0 leaves the three trailing integer options unnamed.
       PLAYER::SUPPRESS_CRIME_THIS_FRAME(p,id,0,0,0);
    });
    if(!counters)return;
    unsigned t=now();
    if(sampled&&t-last<1000u)return;
    last=t;
    for(size_t i=0;i<std::size(dutyCrimes);++i){
       auto crime=dutyCrimes[i];
       int value=LAW::NUM_CRIMES_SUPPRESSED(p,crime.id);
       if(value!=previous[i]){
          char msg[160];sprintf_s(msg,"VehicleMissions: duty suppression counter %s %d -> %d%s",
             crime.name,previous[i],value,sampled?"":" (initial sample)");
          logLine(msg);
       }
       previous[i]=value;
    }
    sampled=true;
 }
 void stop(){
    if(enabled)logLine("VehicleMissions: experimental duty suppression stopped");
    *this={};
 }
} dutySuppression;
// Request normal controls each gameplay frame. Do not terminate the
// safehouse script, change story flags or grant the player a weapon.
constexpr Hash pistols[]={0x5875B5DC,0x58A6DAA2,0x362C337E,0x63701876,0x7F0243FE,0x9FCAD864,0x29EB8AE0,0xA0F6D6A7};
struct BeachControls {
 unsigned lastDraw=0;
 Hash remembered=0;
 bool active=false;
 void transition(bool enabled){
    if(active==enabled)return;
    active=enabled;lastDraw=0;remembered=0;
    logLine(active?"VehicleMissions: beach duty weapon and sprint controls on":
                   "VehicleMissions: beach duty control requests stopped");
 }
 void tick(Ped p){
    if(run.job!=Police||p!=owner||!live(p)){transition(false);return;}
    auto here=pos(p);
    transition(beachDuty(run.job,here.x,here.y));
    if(!active||(nativeExists(0xB7CB1BED799F158Eull)&&!CAM::IS_GAMEPLAY_CAM_RENDERING()))return;
    constexpr Hash sprint=0x8FFC75D6u,draw=0x9469BE68u;
    constexpr Hash controls[]={
       sprint,draw,0xAC4BD4F1u,0xFD0F0C2Cu,0xCC1075A7u, // wheel, next, previous
       0xF84FA74Fu,0x07CE1E61u,0xE30CD707u,0xDE794E3Eu, // aim, attack, reload, cover
       0xB2F377E8u,0x215BD5F2u,0x72C288E6u,0xB5EEEFB7u,0x2277FAE9u,0xADEAF48Cu,
       0xD7CAFCEFu,0xF4330038u,0xEE2804D0u,0x27AD4433u // vehicle combat
    };
    static const bool canEnable=nativeExists(0xA29B3EAACAEDDFDAull);
    if(canEnable)for(auto control:controls)PAD::ENABLE_CONTROL_ACTION(0,control,TRUE);
    if(nativeExists(0x2A060376D68F6D60ull)&&nativeExists(0x26A8372BB81C7A4Full))
       PLAYER::DISABLE_PLAYER_FIRING(PLAYER::GET_PLAYER_INDEX(),FALSE);
    if(IS_PED_IN_ANY_VEHICLE(p,0,0,0))return;
    DWORD pid=0;
    GetWindowThreadProcessId(GetForegroundWindow(),&pid);
    if(pid!=GetCurrentProcessId())return;
    auto held=[](Hash id){
       return (nativeExists(0x6A8DA5B50C5DE432ull)&&PAD::IS_CONTROL_PRESSED(0,id))||
          (nativeExists(0x13ADF63AA47B2F63ull)&&PAD::GET_CONTROL_UNBOUND_NORMAL(0,id)>.5f);
    };
    bool shift=(GetAsyncKeyState(VK_SHIFT)&0x8000)!=0;
    bool aim=(GetAsyncKeyState(VK_RBUTTON)&0x8000)!=0;
    if(nativeExists(0x045C4FA1175DA798ull)){
       if(shift)PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,sprint,1.f);
       if(aim)PAD::SET_CONTROL_VALUE_NEXT_FRAME(0,0xF84FA74Fu,1.f);
    }
    if(shift||held(sprint)){
       if(nativeExists(0xBD882D146BFE0D2Dull))SET_PED_MAX_MOVE_BLEND_RATIO(p,3.f);
       if(nativeExists(0x8E96ED3AE167D537ull)&&GET_ENTITY_SPEED(p)>.3f)
          TASK::SET_PED_DESIRED_MOVE_BLEND_RATIO(p,3.f);
    }
    alignas(16) uint64_t selected[2]{};
    WEAPON::GET_CURRENT_PED_WEAPON(p,Any(selected),0,FALSE);
    Hash current=Hash(selected[0]);
    if(current&&current!=fists)remembered=current;
    if(!(aim||held(0xF84FA74Fu)||held(draw))||now()-lastDraw<500u)return;
    if(current&&current!=fists&&nativeExists(0x272EFAD142263DCAull)&&
       !WEAPON::_IS_PED_CURRENT_WEAPON_HOLSTERED(p))return;
    lastDraw=now();
    auto owned=[&](Hash gun){return gun&&WEAPON::HAS_PED_GOT_WEAPON(p,gun,0,FALSE);};
    if(!owned(remembered)){
       remembered=0;
       for(Hash gun:pistols)if(owned(gun)){remembered=gun;break;}
    }
    if(remembered){
       WEAPON::SET_CURRENT_PED_WEAPON(p,remembered,TRUE,0,FALSE,FALSE,0);
       if(nativeExists(0x0212658FF8DA5B33ull))WEAPON::SET_PED_CURRENT_WEAPON_VISIBLE(p,TRUE,FALSE,FALSE);
    }
 }
} beachControls;
void protect(Ped p){
 beachControls.tick(p);
 dutySuppression.tick(p);
 if(savedCap<=0)return;
 PLAYER::SET_MAX_WANTED_LEVEL(0);
 PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p,TRUE);
 PLAYER::SET_POLICE_IGNORE_PLAYER(p,TRUE);
}
void beginProtection(Ped p){
 owner=p;
 dutySuppression.begin(run.job);
 savedCap=PLAYER::GET_MAX_WANTED_LEVEL();
 if(savedCap>0){
    SetEnvironmentVariableA(restoreKey,std::to_string(savedCap).c_str());
 }
 protect(p);
}
void restoreLaw(Ped p){
 beachControls.transition(false);
 dutySuppression.stop();
 if(savedCap<=0)return;
 PLAYER::SET_MAX_WANTED_LEVEL(savedCap);
 if(exists(p)){
    PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p,FALSE);
    PLAYER::SET_POLICE_IGNORE_PLAYER(p,FALSE);
 }
 restorePending=!live(p);
 if(!restorePending){
    savedCap=-1;
    SetEnvironmentVariableA(restoreKey,nullptr);
 }
}
bool blocked(Ped p){
 int stars=PLAYER::GET_PLAYER_WANTED_LEVEL(p);
 int score=nativeExists(0xB7E09B7422A029FEull)?LAW::GET_WANTED_SCORE(p):0;
 bool witnesses=nativeExists(0xD7790B74961E7E88ull)&&LAW::ARE_WITNESSES_ACTIVE(p);
 return missionAction(false,true,stars,score,witnesses)!=Action::Start;
}

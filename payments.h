#include "wallet.h"
bool saveProgress(){
 auto tmp=file+".new";
 std::ofstream out(tmp);
 out<<"VM2 "<<progress.fares<<" "<<progress.cash<<" "<<progress.bank<<" "<<progress.locked<<"\n";
 out.close();
 return out&&MoveFileExA(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
int channel;
bool preparePayment(){
 progress.locked|=channel;
 if(saveProgress())return true;
 progress.locked&=~channel;
 return false;
}
void servicePayment(){
 if(run.job&&live(owner))protect(owner);
}
void collect(bool cash){
 int& due=cash?progress.cash:progress.bank;
 channel=cash?1:2;
 if(!due||!saveOK)return;
 if(progress.locked&channel){
    notifyPlayer("Payment unconfirmed - automatic retry paused");return;
 }
 int paid=0;
 auto result=(cash?wallet::cash:wallet::deposit)(due,preparePayment,servicePayment,paid);
 char msg[180];
 sprintf_s(msg,"VehicleMissions: %s due=%d paid=%d result=%d",cash?"cash":"BuckMe",due,paid,int(result));logLine(msg);
 if(progress.locked&channel){
    if(result==wallet::Result::Faulted||result==wallet::Result::Unconfirmed||!progress.settle(cash,paid)){
       notifyPlayer("Payment unconfirmed - automatic retry paused");return;
    }
    if(!saveProgress()){
       saveOK=false;notifyPlayer("Could not save payment status - payments paused");return;
    }
 }
 if(result==wallet::Result::AtLimit&&!cash)
    sprintf_s(msg,"BuckMe limit reached | $%d saved for later",due);
 else sprintf_s(msg,"%s +$%d | $%d pending",cash?"Cash":"BuckMe",paid,due);
 notifyPlayer(msg);
}

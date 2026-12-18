#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "Performer.h"

namespace Roof {
struct Career {
    enum Job {Checkout,Versus,Descent,Delivery,Commute,JobCount};
    static constexpr int fees[]={2500,4500,3500,5000,6500};
    int completed=0,paid=0;
    int ready()const{
        int total=0;
        for(int i=0;i<JobCount;i++)if((completed&~paid)&(1<<i))total+=fees[i];
        return total;
    }
    int collect(){
        if(unconscious())return 0;
        int total=ready();cash+=total;paid=completed;return total;
    }
    enum Place { Hospital, Dealer, Flats, Villa };
    static constexpr int prices[]={0,18000,2800,160000};
    static constexpr double blocks[]={14,50,86,122};
    static constexpr int critical=80;
    int64_t cash=0;
    int injury=0,lease=0,cast=0,takes=0;
    uint32_t salt=0;   // per-save seed for generated performers; 0 for old saves
    Claims::Performer performer()const{return Claims::Performer::make(cast,salt);}
    bool car=false,home=false,coma=false,forcedRestart=false;
    int cost()const{return int(std::lround(injury*60*performer().care));}
    bool unconscious()const{return coma||cash<cost();}
    bool grounded()const{return injury>=critical;}
    int price(Place p)const{return p==Hospital?cost():prices[p];}
    bool owned(Place p)const{
        return p==Hospital?injury==0:p==Dealer?car:p==Flats?lease>0||home:home;
    }
    bool buy(Place p){
        // Keep enough for existing injuries. Only a new stunt can bankrupt a player.
        if(owned(p)||cash<price(p)+(p==Hospital?0:cost()))return false;
        cash-=price(p);
        if(p==Hospital)injury=0;
        if(p==Dealer)car=true;
        if(p==Flats)lease=6;
        if(p==Villa){home=true;lease=0;}
        return true;
    }
    void settle(int payout,double speed,int contacts,int job=-1){
        if(unconscious()||grounded())return;
        auto who=performer();
        int damage=speed>0?std::clamp(int(std::round((std::round(speed*1.25)+std::min(contacts,48))*who.damageScale())),1,75):0;
        int recovery=int(std::lround((home?12:lease?6:0)*who.recovery));
        injury=std::clamp(injury+damage-recovery,0,100);
        if(lease)--lease;
        cash+=std::max(0,payout);
        ++takes;
        if(job>=0&&job<JobCount)completed|=1<<job;
    }
    static constexpr unsigned comaPercent=85;
    void roofFall(int award,unsigned roll){
        if(unconscious()||grounded())return;
        settle(award,0,0);
        coma=roll<comaPercent;
        injury=coma?100:std::min(100,injury+critical);
        forcedRestart=cash<cost();
    }
    void wake(){
        if(!unconscious())return;
        if(coma&&cash>=cost()){
            cash-=cost();injury=0;coma=false;return;
        }
        int next=cast+1;uint32_t seed=salt;
        *this=Career{};
        cast=next;salt=seed;
    }
};
struct District {
    double distance=14,x=0,travel=0,speed=0,heading=0;
    bool driving=false;
    int nearby()const{
        for(int i=0;i<4;i++)if(std::abs(distance-Career::blocks[i])<6)return i;
        return -1;
    }
    void step(double right,double forward,double seconds){
        double mag=std::hypot(right,forward);
        if(mag>1){right/=mag;forward/=mag;}
        double start=distance,old=x;
        if(driving){
            speed+=std::clamp(forward*16-speed,-14*seconds,9*seconds);
            x=std::clamp(x+right*seconds*std::min(5.,std::abs(speed)*.5),-3.6,3.6);
            distance+=speed*seconds;
            heading=-right*speed*.008;
        }else{
            // Leave clearance around the display cars and facade columns.
            x=std::clamp(x+right*seconds*4.,-9.5,9.5);
            distance+=forward*seconds*4.;
            if(mag>.01)heading=std::atan2(-right,forward);
        }
        distance=std::clamp(distance,0.,150.);
        if(!driving&&x>6.7&&std::abs(distance-50)<5.8){
            if(old<=6.7)x=6.7;
            else distance=start<50?44.2:55.8;
        }
        if(distance==0||distance==150)speed=0;
        travel+=std::hypot(distance-start,x-old);
    }
};
}

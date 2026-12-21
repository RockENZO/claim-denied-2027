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
    static constexpr int prices[]={0,18000,2800,220000};
    static constexpr double blocks[]={14,50,86,122};
    static constexpr int critical=80;
    int64_t cash=0;
    int injury=0,lease=0,cast=0,takes=0,rescues=0;
    uint32_t salt=0;   // per-save seed for generated performers; 0 for old saves
    Claims::Performer performer()const{return Claims::Performer::make(cast,salt);}
    double hype=0;
    // What the last settlement actually credited, for the receipt.
    struct Receipt{int fee=0,paid=0,pain=0,stipend=0,total=0,take=-1;double multiplier=1;bool clean=false;} last;
    bool car=false,home=false,coma=false,forcedRestart=false,rescueOk=true;
    // Treatment rises faster than injury, so stacking takes without care costs more.
    static int treatment(int points){return points*20+points*points*3/10;}
    // Popularity turns into a fee multiplier and a standing sponsor stipend.
    static double multiplier(double fans){return 1+.8*std::log2(1+fans/150);}
    // The audience pays for visible pain. A clean take (under 15 points) has no
    // footage worth selling: half the fee, and the fans drift off faster.
    static constexpr int painFee=30,boredBelow=15;
    static constexpr double boredDecay=.7,decay=.9,cleanCut=.5;
    static int stipend(double fans){
        return fans>=1400?6000:fans>=700?2500:fans>=350?1000:fans>=150?300:0;
    }
    int64_t assets()const{return (car?prices[Dealer]:0)+(home?prices[Villa]:0);}
    int64_t worth()const{return cash+assets();}
    // A resuscitation can sell the car and villa at 70% of their price.
    int64_t funds()const{return cash+assets()*7/10;}
    int rescue()const{
        int64_t bill=std::max<int64_t>(15000,worth()*12/100);
        return int(bill*std::min(3.,std::pow(1.5,rescues)));
    }
    // Generated hires carry a care multiplier on ordinary treatment.
    int cost()const{return coma?rescue():int(std::lround(treatment(injury)*performer().care));}
    bool bankrupt()const{return coma?!rescueOk||funds()<cost():cash<cost();}
    bool unconscious()const{return coma||cash<cost();}
    bool grounded()const{return injury>=critical;}
    // A nap is an extra benefit, independent of automatic recovery at settlement.
    bool rested=false;
    int residence()const{return home?Villa:lease>0?Flats:-1;}
    int restPoints()const{
        if(rested||residence()<0||grounded()||unconscious())return 0;
        return std::min(injury,int(std::lround((home?6:3)*performer().recovery)));
    }
    int rest(){
        int healed=restPoints();
        if(healed){injury-=healed;rested=true;}
        return healed;
    }
    int price(Place p)const{return p==Hospital?cost():prices[p];}
    bool owned(Place p)const{
        return p==Hospital?injury==0:p==Dealer?car:p==Flats?lease>0||home:home;
    }
    bool buy(Place p){
        // Keep enough for existing injuries. Only a new stunt can bankrupt a player.
        if(coma||owned(p)||cash<price(p)+(p==Hospital?0:cost()))return false;
        cash-=price(p);
        if(p==Hospital)injury=0;
        if(p==Dealer)car=true;
        if(p==Flats)lease=6;
        if(p==Villa){home=true;lease=0;}
        return true;
    }
    static int damage(double speed,int contacts,double scale=1){
        if(speed<=0&&contacts<=0)return 0;
        return std::clamp(int(std::round((std::max(0.,speed)*1.4+3*std::sqrt(std::max(0,contacts)))*scale)),1,75);
    }
    int settle(int payout,double speed,int contacts,int job=-1){
        if(unconscious()||grounded())return 0;
        auto who=performer();
        int hurt=damage(speed,contacts,who.damageScale());
        int recovery=int(std::lround((home?12:lease?6:0)*who.recovery));
        injury=std::clamp(injury+hurt-recovery,0,100);
        if(lease)--lease;
        double m=multiplier(hype);
        bool clean=hurt<boredBelow;
        int fee=int(std::round(std::max(0,payout)*m*(clean?cleanCut:1))),pain=int(std::round(hurt*painFee*m)),bonus=stipend(hype);
        int earned=fee+pain+bonus;
        cash+=earned;
        last={std::max(0,payout),fee,pain,bonus,earned,takes,m,clean};
        hype=hype*(hurt<boredBelow?boredDecay:decay)+std::pow(hurt,1.5)/3.5+(job>=0?10:0)+std::min(4.,worth()/250000.);
        ++takes;rested=false;
        if(job>=0&&job<JobCount)completed|=1<<job;
        return earned;
    }
    static constexpr unsigned comaPercent=85,rescuePercent=85;
    // Both rolls happen at the fall so a reload or replay cannot change the outcome.
    void roofFall(int award,unsigned roll,unsigned rescueRoll=0){
        if(unconscious()||grounded())return;
        settle(award,0,0);
        hype+=150;
        coma=roll<comaPercent;
        rescueOk=rescueRoll<rescuePercent;
        injury=coma?100:std::min(100,injury+critical);
        forcedRestart=bankrupt();
    }
    void wake(){
        if(!unconscious())return;
        if(coma&&!bankrupt()){
            int bill=cost();
            if(cash<bill&&car){car=false;cash+=prices[Dealer]*7/10;}
            if(cash<bill&&home){home=false;lease=0;cash+=prices[Villa]*7/10;}
            cash-=bill;injury=0;coma=false;++rescues;return;
        }
        int next=cast+1;uint32_t seed=salt;
        double legacy=hype*.15;
        *this=Career{};
        cast=next;salt=seed;hype=legacy;
    }
};
struct District {
    double distance=14,x=0,travel=0,speed=0,heading=0;
    bool driving=false;
    // The street position stays parked outside. Indoor coordinates use the same controls.
    bool indoors=false,villaRoom=false,lightOn=false,seated=false;
    double seat=0,seatTime=0;
    double roomX=0,roomZ=1.3,strideBlend=0;
    bool atBed()const{return indoors&&(villaRoom?roomX>1.78&&roomZ> -1.26&&roomZ<1.12:roomX<-.48&&roomZ<.36);}
    bool atLight()const{return indoors&&(villaRoom?roomX<-.75&&roomZ>.7:roomX>1.45&&roomZ<1.13);}
    void enter(bool villa=false){
        seated=lightOn=false;seat=seatTime=0;
        villaRoom=villa;
        indoors=true;driving=false;speed=heading=strideBlend=0;roomX=0;roomZ=1.3;
    }
    int nearby()const{
        for(int i=0;i<4;i++)if(std::abs(distance-Career::blocks[i])<6)return i;
        return -1;
    }
    void step(double right,double forward,double seconds){
        double mag=std::hypot(right,forward);
        if(mag>1){right/=mag;forward/=mag;}
        if(indoors){
            if(seat>0||seated){
                seat=std::clamp(seat+(seated?1:-1)*seconds/.54,0.,1.);
                seatTime=seat>0?seatTime+seconds:0;
                strideBlend=0;return;
            }
            double a=roomX,b=roomZ;
            // Keep the passage behind the lounge clear, including diagonal steps.
            roomX=std::clamp(a+right*seconds*2.45,villaRoom?(b>.67?-.96:-1.53):-1.18,villaRoom?2.27:2.12);
            roomZ=std::clamp(b-forward*seconds*2.45,villaRoom?-2.63:-1.55,
                             villaRoom&&roomX<-.96?.67:1.82);
            if(mag>.01)heading=std::atan2(-right,forward);
            double moved=std::hypot(roomX-a,roomZ-b);
            strideBlend=std::clamp(strideBlend+(moved>1e-6?1:-1)*seconds*8,0.,1.);
            travel+=moved;return;
        }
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

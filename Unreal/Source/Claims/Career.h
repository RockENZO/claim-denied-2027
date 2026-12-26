#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "Performer.h"
#include "Rest.h"
#include "Schedule.h"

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
    struct Receipt{int fee=0,paid=0,pain=0,stipend=0,total=0,take=-1,call=0;double multiplier=1;bool clean=false;} last;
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
        return int(std::min(2e9,bill*std::min(3.,std::pow(1.5,rescues))));   // stays an int for any fortune
    }
    // Generated hires carry a care multiplier on ordinary treatment.
    int cost()const{return coma?rescue():int(std::lround(treatment(injury)*performer().care));}
    bool bankrupt()const{return coma?!rescueOk||funds()<cost():cash<cost();}
    bool unconscious()const{return coma||cash<cost();}
    bool grounded()const{return injury>=critical;}
    // A nap is an extra benefit, independent of automatic recovery at settlement.
    bool rested=false;
    // One booking at a time. Time only moves with a take, a sleep, treatment or a coma.
    // The lease and the nap count takes, not days, so sleeping costs neither.
    Schedule plan;
    void elapse(int hours,Schedule::Why why){plan.pass(hours,why,salt,multiplier(hype));}
    void sleep(){elapse(plan.left(),Schedule::Slept);}
    int careHours()const{return 2+injury/25;}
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
        if(p==Hospital){elapse(careHours(),Schedule::Care);injury=0;}
        if(p==Dealer)car=true;
        if(p==Flats)lease=6;
        if(p==Villa){home=true;lease=0;}
        return true;
    }
    static int damage(double speed,int contacts,double scale=1){
        if(speed<=0&&contacts<=0)return 0;
        return std::clamp(int(std::round((std::max(0.,speed)*1.4+3*std::sqrt(std::max(0,contacts)))*scale)),1,75);
    }
    int settle(int payout,double speed,int contacts,int job=-1,int event=-1){
        if(unconscious()||grounded())return 0;
        auto who=performer();
        int hurt=damage(speed,contacts,who.damageScale());
        int recovery=int(std::lround((home?12:lease?6:0)*who.recovery));
        injury=std::clamp(injury+hurt-recovery,0,100);
        if(lease)--lease;
        double m=multiplier(hype);
        bool clean=hurt<boredBelow;
        int fee=int(std::round(std::max(0,payout)*m*(clean?cleanCut:1))),pain=int(std::round(hurt*painFee*m)),bonus=stipend(hype);
        int call=plan.attend(event,salt,m);
        int earned=fee+pain+bonus+call;
        cash+=earned;
        last={std::max(0,payout),fee,pain,bonus,earned,takes,call,m,clean};
        hype=hype*(hurt<boredBelow?boredDecay:decay)+std::pow(hurt,1.5)/3.5+(job>=0?10:0)+std::min(4.,worth()/250000.);
        ++takes;rested=false;elapse(Schedule::takeHours,Schedule::Worked);
        if(job>=0&&job<JobCount)completed|=1<<job;
        return earned;
    }
    static constexpr unsigned comaPercent=85,rescuePercent=85;
    // Both rolls happen at the fall so a reload or replay cannot change the outcome.
    void roofFall(int award,unsigned roll,unsigned rescueRoll=0,int event=-1){
        if(unconscious()||grounded())return;
        settle(award,0,0,-1,event);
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
            cash-=bill;injury=0;coma=false;++rescues;elapse(Schedule::comaHours,Schedule::Care);return;
        }
        int next=cast+1;uint32_t seed=salt;
        double legacy=hype*.15;auto diary=plan;
        *this=Career{};
        cast=next;salt=seed;hype=legacy;plan=diary;plan.rehire(salt,multiplier(hype));
    }
};
struct District {
    double distance=14,x=0,travel=0,speed=0,heading=0;
    bool driving=false;
    // The street position stays parked outside. Indoor coordinates use the same controls.
    bool indoors=false,villaRoom=false,lightOn=false,seated=false;
    double seat=0,seatTime=0;
    static constexpr double chairSeconds=2.4;
    double approach()const{return std::min(1.,seat/.7);}
    double lower()const{return std::max(0.,(seat-.7)/.3);}
    // Eight alternating steps along the open side of the pouf. Same path on the way out.
    V chairPath(double t)const{
        double u=Game::ease(t);
        double x=roomX+(-1.626-roomX)*u+.29*sin(M_PI*u),z=roomZ+(2.666-roomZ)*u;
        return {x,ground(villaRoom,x,z,.25)-.0015*u,z};   // the seat was fitted with the soles that much proud
    }
    double chairYaw(double t)const{return heading+std::remainder(-2.93-heading,2*M_PI)*Game::ease(t);}
    // Where this foot was last put down, where it goes next, and how far along it is.
    double chairStep(int leg,double &from,double &to)const{
        double u=8*approach();int step=2*int(std::floor((u-leg)/2))+leg;
        if(step<0||step>=8){from=to=step>=8;return 0;}
        // Each shoe lands half a step ahead of the hips, so it has not been left behind when its turn comes again.
        from=step<2?0:(step-.5)/8;to=step>=6?1.:(step+1.5)/8;
        return Game::ease(u-step);
    }
    double chairToe(int leg)const{
        double a,b,f=chairStep(leg,a,b);return chairYaw(a)+(chairYaw(b)-chairYaw(a))*f;
    }
    V chairFoot(int leg,double k)const{
        auto at=[&](double t){
            // Starts from the standing stance, so nothing shuffles before the first step.
            double yaw=chairYaw(t),x=(leg?1:-1)*(t<=0?.13:.115)*k;
            return chairPath(t)+V{x*cos(yaw),Rest::ankle*k,-x*sin(yaw)};
        };
        double a,b,f=chairStep(leg,a,b);
        return at(a)*(1-f)+at(b)*f+V{0,.078*sin(M_PI*f),0};
    }
    double roomX=0,roomZ=1.3,strideBlend=0;
    double idle=0;                                    // seconds spent standing about
    // Walking pace indoors. The run between lots covers four metres a second.
    static constexpr double pace=1.9;
    // The villa's glass has one open bay. Outside, a daybed and the planting close the two ends.
    static constexpr double doorLeft=-1.92,doorRight=-.01,rail=-6.76,railY=1.076,railR=.022;   // round handrail
    double lean=0,leanTime=0;                          // hands on the terrace railing
    bool outside()const{return indoors&&villaRoom&&roomZ<-3.6;}
    bool atRail()const{return outside()&&roomZ<=rail+.35&&std::abs(std::remainder(heading,2*M_PI))<.6;}
    // Rugs lie on the bare floor at zero; the terrace is a little lower. Drawn from the same numbers the shoes stand on.
    struct Mat {double x0,x1,z0,z1,top;};
    static constexpr double bedRug=.0385,deck=-.01;
    static constexpr Mat hall{-1.04,1.24,-1.70,1.98,.016},lounge{-5.635,-.985,-2.42,3.30,.0255},alcove{2.485,5.675,-1.72,1.90,bedRug};
    // soft: how far outside an edge the climb onto it begins, metres. All of the rug itself is at full height.
    static double ground(bool villa,double x,double z,double soft=.04){
        auto rise=[&](double inside){return Game::ease((inside+soft)/soft);};
        auto on=[&](const Mat &m){return m.top*rise(std::min({x-m.x0,m.x1-x,z-m.z0,m.z1-z}));};
        if(!villa)return on(hall);
        double sill=Game::ease((-3.40-z)/.30);
        return std::max(on(lounge),on(alcove))*(1-sill)+deck*sill;
    }
    // Under the hips, so the body rises over the edge of a rug during the step and not all at once.
    double floorY()const{return ground(villaRoom,roomX,roomZ,.25);}
    void roamVilla(double a,double b,double right,double forward,double seconds){
        constexpr double inner=-3.22,outer=-3.92,left=doorLeft+.30,open=doorRight-.30;
        bool within=b>=inner,without=b<=outer;
        double x=a+right*seconds*pace,z=b-forward*seconds*pace;
        x=within?std::clamp(x,b>.67?-.96:-1.53,b>=1.5?4.5:2.27):without?std::clamp(x,-3.02,.92):std::clamp(x,left,open);
        bool door=x>=left&&x<=open;
        double low=within?x>2.27?1.5:door?rail+.34:inner:rail+.34;
        double high=without&&!door?outer:x<-.96&&b<=.67?.67:1.82;
        z=std::clamp(z,low,high);
        // Coming in, the lounge is a touch narrower than the opening.
        if(z>inner)x=std::max(x,-1.53);
        roomX=x;roomZ=z;
    }
    // Things the actor walks over to and does with their own hands and back.
    enum Errand {Idle,Bed,Stove} errand=Idle;
    static constexpr double lieTime=3.1,riseTime=2.7,boilTime=7,burnTime=16,wakeAfter=1.7;
    double build=1;                         // stature, decides where along the bed to sit
    bool resting=false;double nap=0,asleep=0;   // nap: 0 standing at the bed, 1 lying down
    double reach=0;bool turned=false;       // hand on the stove knob
    bool burner=false,burnt=false;double heat=0,boil=0,clock=0;
    // Lying position in the room: the floor below the edge of the bed, level with the hips.
    double bedX()const{return villaRoom?5.20-.81*build:-1.65;}
    double bedZ()const{return villaRoom?1.22:-2.34+.81*build;}
    double bedDepth()const{return villaRoom?.62:.45;}
    double bedFacing()const{return villaRoom?M_PI:-M_PI_2;}
    static constexpr double stoveX=2.14,stoveZ=-.79;
    bool busy()const{return errand!=Idle||heat>0||burner;}
    bool simmering()const{return heat>=1&&burner;}
    bool lieDown(double stature){
        if(!atBed()||errand!=Idle||seat>0||seated)return false;
        build=stature;errand=Bed;resting=true;nap=asleep=0;return true;
    }
    void getUp(){if(errand==Bed&&resting){if(nap<=0)errand=Idle;resting=false;asleep=0;}}
    bool useStove(){
        if(villaRoom||!atLight()||errand!=Idle)return false;
        errand=Stove;reach=0;turned=false;return true;
    }
    // Turn through the shorter side at a rate a person can manage, instead of snapping to the stick.
    void aim(double want,double seconds){heading+=std::clamp(std::remainder(want-heading,2*M_PI),-12*seconds,12*seconds);}
    // Walk at an indoor pace, then face the given way. True on arrival.
    bool approach(double x,double z,double facing,double seconds){
        // Round the foot of the villa bed instead of crossing it.
        double gx=x,gz=z;
        if(villaRoom&&x>2.3&&roomZ<1.5){gx=std::min(roomX,2.2);gz=1.62;}
        double dx=gx-roomX,dz=gz-roomZ,far=std::hypot(dx,dz),stride=2.*seconds;
        auto face=[&](double want,double rate){
            double d=std::remainder(want-heading,2*M_PI);
            heading+=std::clamp(d,-rate*seconds,rate*seconds);return std::abs(d)<=rate*seconds;
        };
        if(far>1e-9){
            double go=std::min(far,stride);
            roomX+=dx/far*go;roomZ+=dz/far*go;travel+=go;
            strideBlend=std::min(1.,strideBlend+seconds*8);
            if(far>.06)face(std::atan2(-dx,-dz),11);
            return false;
        }
        strideBlend=std::max(0.,strideBlend-seconds*8);
        return face(facing,7)&&strideBlend==0;
    }
    void cook(double seconds){
        clock+=seconds;
        heat=std::clamp(heat+(burner?seconds/boilTime:-seconds/9),0.,1.);
        if(simmering())boil+=seconds;
        if(boil>burnTime){burner=false;burnt=true;boil=0;}
        if(!burner&&heat<=0){boil=0;burnt=false;}
    }
    void attend(double mag,double seconds){
        if(errand==Stove){
            if(turned){
                reach=std::max(0.,reach-seconds/.42);
                if(reach<=0)errand=Idle;
            }else if(reach>0||approach(stoveX,stoveZ,-M_PI_2,seconds)){
                reach=std::min(1.,reach+seconds/.48);
                if(reach>=1){turned=true;burner=!burner;boil=0;if(burner)burnt=false;}
            }
            return;
        }
        if(!resting){
            nap=std::max(0.,nap-seconds/riseTime);
            if(nap<=0)errand=Idle;
        }else if(nap>=1){
            asleep+=seconds;
            if(asleep>wakeAfter&&mag>.5)getUp();
        }else{
            double c=Rest::standing;
            if(nap>0||approach(bedX()+(villaRoom?0:c),bedZ()+(villaRoom?c:0),bedFacing(),seconds))
                nap=std::min(1.,nap+seconds/lieTime);
        }
    }
    bool atBed()const{return indoors&&(villaRoom?roomZ>-3.&&roomX>1.78&&(roomX>2.3||(roomZ> -1.26&&roomZ<1.12)):roomX<-.48&&roomZ<.36);}
    bool atLight()const{return indoors&&(villaRoom?roomX<-.75&&roomZ>.7:roomX>1.45&&roomZ<1.13);}
    void enter(bool villa=false){
        seated=lightOn=false;seat=seatTime=lean=leanTime=0;
        errand=Idle;resting=burner=burnt=turned=false;nap=asleep=reach=heat=boil=0;
        villaRoom=villa;
        indoors=true;driving=false;speed=heading=strideBlend=0;roomX=0;roomZ=1.3;
    }
    // Lamp posts on the kerb, one every 18 m, on alternating sides. Solid on foot.
    static constexpr double lampFirst=5,lampGap=18,lampX=5.95;
    static constexpr int lamps=9;
    static double lampSide(int i){return i%2?-1:1;}
    int lamp()const{return std::clamp(int(std::lround((distance-lampFirst)/lampGap)),0,lamps-1);}
    int nearby()const{
        for(int i=0;i<4;i++)if(std::abs(distance-Career::blocks[i])<6)return i;
        return -1;
    }
    void step(double right,double forward,double seconds){
        double mag=std::hypot(right,forward);
        if(mag>1){right/=mag;forward/=mag;}
        if(indoors){
            if(!villaRoom)cook(seconds);
            if(errand!=Idle){attend(mag,seconds);return;}
            if(seat>0||seated){
                if(seat<=0&&strideBlend>0){               // finish the stride first
                    double rest=std::min(seconds,strideBlend/8);strideBlend=rest<seconds?0:strideBlend-rest*8;seconds-=rest;
                    if(strideBlend<1e-9)strideBlend=0;
                    if(seconds<=0)return;
                }
                seat=std::clamp(seat+(seated?1:-1)*seconds/chairSeconds,0.,1.);
                seatTime=seat>0?seatTime+seconds:0;
                strideBlend=0;return;
            }
            double a=roomX,b=roomZ;
            if(villaRoom)roamVilla(a,b,right,forward,seconds);
            else{
                roomX=std::clamp(a+right*seconds*pace,-1.65+Rest::standing,2.14);
                roomZ=std::clamp(b-forward*seconds*pace,-1.62,1.82);
            }
            if(mag>.01)aim(std::atan2(-right,forward),seconds);
            double moved=std::hypot(roomX-a,roomZ-b);
            strideBlend=std::clamp(strideBlend+(moved>1e-6?1:-1)*seconds*8,0.,1.);
            lean=std::clamp(lean+(atRail()&&moved<=1e-6&&strideBlend==0?seconds/.8:-seconds/.45),0.,1.);
            leanTime=lean>0?leanTime+seconds:0;
            idle=strideBlend==0?idle+seconds:0;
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
            if(mag>.01)aim(std::atan2(-right,forward),seconds);
        }
        distance=std::clamp(distance,0.,150.);
        if(!driving){
            double px=lampSide(lamp())*lampX,pz=lampFirst+lampGap*lamp(),far=std::hypot(x-px,distance-pz);
            constexpr double clear=.36;
            if(far<clear){
                if(far<1e-6){x=px-clear;}
                else{x=px+(x-px)*clear/far;distance=pz+(distance-pz)*clear/far;}
            }
        }
        if(!driving&&x>6.7&&std::abs(distance-50)<5.8){
            if(old<=6.7)x=6.7;
            else distance=start<50?44.2:55.8;
        }
        if(distance==0||distance==150)speed=0;
        double moved=std::hypot(distance-start,x-old);travel+=moved;
        strideBlend=driving?0:std::clamp(strideBlend+(moved>1e-6?1:-1)*seconds*6,0.,1.);
        idle=!driving&&strideBlend==0?idle+seconds:0;
    }
};
}

#include "../Unreal/Source/Claims/Career.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <utility>
using namespace Roof;

static void rules(){
    {
        Career guest;guest.cash=400000;guest.injury=45;
        assert(!guest.rest()&&guest.buy(Career::Flats));
        auto cash=guest.cash;
        int restored=guest.rest();assert(restored>0&&guest.injury==45-restored);
        assert(!guest.rest()&&guest.cash==cash&&guest.lease==6&&!guest.takes);
        assert(guest.buy(Career::Villa)&&guest.residence()==Career::Villa&&!guest.lease&&!guest.rest());
        guest.settle(500,10,2);assert(guest.rest()>restored);
        guest.settle(500,10,2);guest.injury=Career::critical;assert(!guest.rest()&&guest.grounded());
        guest.injury=1;assert(guest.rest()==1&&guest.injury==0);
        guest.roofFall(0,0,99);assert(!guest.rest());guest.wake();
        assert(!guest.rested&&guest.residence()<0&&!guest.cash&&!guest.home&&!guest.lease);
        Career renter;renter.cash=20000;assert(renter.buy(Career::Flats));
        for(int i=0;i<6;i++)renter.settle(100,0,0);
        renter.injury=30;assert(!renter.rest()&&renter.residence()<0);
        District d;d.distance=86;d.enter();d.step(-1,1,10);
        assert(d.atBed()&&d.distance==86&&d.roomX>=-1.34&&d.roomZ>=-1.62);
        d.enter(true);d.step(0,1,3);d.step(1,0,3);
        assert(d.roomZ<-2.4&&d.roomX>2.2&&!d.atBed());
        d.step(0,-1,1.1);assert(d.atBed()&&!d.atLight());
        d.step(-1,0,3);d.step(0,-1,3);assert(d.roomZ<=.67);
        d.enter(true);d.step(-1,0,1);assert(d.atLight()&&!d.atBed());
        d.seated=true;double x=d.roomX;assert(d.strideBlend==1);d.step(0,0,.125);assert(!d.seat&&!d.strideBlend);   // the stride ends first
        d.step(1,1,District::chairSeconds*.5);assert(d.seat>.49&&d.seat<.51&&d.roomX==x);
        d.step(1,1,District::chairSeconds);assert(d.seat==1&&d.roomX==x);
        d.seated=false;d.step(1,1,District::chairSeconds);assert(!d.seat&&d.roomX==x);
        d.enter();d.step(0,1,3);assert(d.roomZ>=-1.62);
        // Lamp posts are solid on foot, from any side, and never hold anybody.
        for(int i=0;i<District::lamps;i++)for(int from=0;from<16;from++){
            double a=from*M_PI/8+.1,px=District::lampSide(i)*District::lampX,pz=District::lampFirst+District::lampGap*i;
            District w;w.x=px+1.2*std::cos(a);w.distance=pz+1.2*std::sin(a);
            if(w.distance<0||w.distance>150)continue;
            for(int k=0;k<240;k++){w.step(-std::cos(a),-std::sin(a),1/120.);assert(std::hypot(w.x-px,w.distance-pz)>.35||w.distance==0||w.distance==150);}
            for(int k=0;k<60;k++)w.step(-std::sin(a),std::cos(a),1/120.);
            assert(std::hypot(w.x-px,w.distance-pz)>.6||w.distance<=0||w.distance>=150);
        }
        // Turning takes the short way round at a human rate, and a stop on the street ends the stride.
        for(bool inside:{true,false}){
            District w;w.distance=62;if(inside)w.enter(true);w.heading=M_PI;double was=w.heading,most=0;int spent=0;
            for(int i=0;i<120;i++){w.step(0,1,1/120.);most=std::max(most,std::abs(w.heading-was));if(std::cos(w.heading)<.999)spent=i+1;was=w.heading;}
            assert(most<=.1+1e-9&&spent>20&&spent<40&&w.strideBlend>0);
            for(int i=0;i<60;i++)w.step(0,0,1/120.);
            assert(w.strideBlend==0&&w.idle>0);
        }
    }
    // Treatment curve, popularity, resuscitation pricing and the failed-rescue branch.
    assert(Career::treatment(10)==230&&Career::treatment(40)==1280&&Career::treatment(100)==5000);
    assert(Career::damage(0,0)==0&&Career::damage(0,11)==10&&Career::damage(9,40)==32);
    assert(Career::multiplier(0)==1&&std::abs(Career::multiplier(150)-1.8)<1e-9);
    assert(!Career::stipend(149)&&Career::stipend(150)==300&&Career::stipend(1400)==6000);
    Career r;r.cash=1000000;r.roofFall(0,0,0);
    assert(r.coma&&r.cost()==120000&&!r.forcedRestart);
    r.wake();assert(r.cash==880000&&r.rescues==1&&!r.coma);
    r.roofFall(0,0,0);assert(r.cash>=880000&&r.cost()==int(r.worth()*12/100*1.5));
    r.wake();r.rescues=5;r.roofFall(0,0,0);assert(r.cost()==int(r.worth()*12/100*3));
    // A fortune past the int range still gets a positive bill, and one it can pay.
    Career tycoon;tycoon.cash=900000000000LL;tycoon.rescues=6;tycoon.roofFall(0,0,0);
    assert(tycoon.coma&&tycoon.cost()==2000000000&&!tycoon.bankrupt());tycoon.wake();assert(tycoon.cash>890000000000LL&&!tycoon.injury);
    Career sell;sell.car=true;sell.home=true;sell.cash=20000;sell.roofFall(0,0,0);
    int64_t bill=sell.cost();assert(bill==std::max<int64_t>(15000,sell.worth()*12/100)&&!sell.forcedRestart);
    sell.wake();assert(!sell.car&&sell.home&&sell.cash==20000+18000*7/10-bill);
    Career unlucky;unlucky.cash=900000;unlucky.hype=400;unlucky.roofFall(0,0,99);
    double fans=unlucky.hype;
    assert(unlucky.coma&&!unlucky.rescueOk&&unlucky.forcedRestart);
    unlucky.wake();assert(unlucky.cast==1&&!unlucky.cash&&std::abs(unlucky.hype-fans*.15)<1e-9);
    Career fan;fan.hype=400;int fee=fan.settle(1000,0,0);
    assert(fee==int(std::round(1000*Career::multiplier(400)*Career::cleanCut))+1000&&fan.last.total==fee&&fan.last.stipend==1000);
    assert(std::abs(fan.hype-(400*Career::boredDecay+std::min(4.,fan.worth()/250000.)))<1e-9);
    Career hurt;hurt.hype=400;hurt.settle(0,12,0);
    assert(hurt.last.pain==int(std::round(17*Career::painFee*Career::multiplier(400)))&&hurt.hype>400*Career::decay);
}
struct Take{int pay;double speed;int contacts;};
// Representative results from the event simulations, sorted from light to heavy injuries.
static const Take events[5][7]={
    {{85,4.3,0},{105,5.3,0},{117,5.9,0},{128,6.4,0},{1417,5.9,5},{185,9.3,0},{1473,8.7,5}},
    {{673,8.5,8},{2302,7.7,38},{2438,8,39},{3467,6.5,46},{2954,8.4,42},{2898,9.2,42},{2777,12.2,40}},
    {{1160,5.5,4},{1217,5.9,4},{2020,7.1,3},{1798,8.5,4},{3001,10,3},{295,12.5,3},{2285,16.1,3}},
    {{2960,0,11},{2960,0,11},{2960,0,11},{142,15.8,0},{98,16.6,0},{98,17.9,0},{714,23.6,0}},
    {{70,19.5,0},{280,21.1,0},{840,21.8,0},{3190,22.2,0},{140,22.5,0},{3120,23.2,0},{210,23.2,0}}};
struct Style{int low,high,heal;unsigned fall;};
struct Outcome{double villa=0,retired=0,care=0,earned=0;};
static Outcome career(Style s){
    Outcome o;
    for(unsigned seed=1;seed<=60;seed++){
        uint32_t state=seed*2654435761u;
        auto next=[&](unsigned n){state=state*1664525u+1013904223u;return (state>>8)%n;};
        Career c;int villa=0;int64_t care=0,earned=0;
        for(int take=0;take<800;take++){
            if(c.unconscious()){if(!c.coma)++o.retired;else if(c.bankrupt())++o.retired;else care+=c.cost();c.wake();}
            int mode=next(5);auto t=events[mode][s.low+next(s.high-s.low+1)];
            if(mode==4&&next(1000)<s.fall){c.roofFall(t.pay,next(100),next(100));continue;}
            int64_t before=c.cash;earned+=c.settle(t.pay,t.speed,t.contacts);(void)before;
            if(c.injury>=s.heal&&c.cash>=c.cost()){care+=c.cost();c.buy(Career::Hospital);}
            if(!villa&&c.worth()>=Career::prices[Career::Villa])villa=take+1;
        }
        o.villa+=villa?villa:800;o.care+=care;o.earned+=earned;
    }
    o.villa/=60*20.;o.retired/=60;
    return o;
}
static void careers(){
    Outcome safe=career({0,2,12,5}),balanced=career({0,6,45,35}),reckless=career({2,6,70,80});
    for(auto [name,o]:{std::pair{"safe",safe},{"balanced",balanced},{"reckless",reckless}})
        printf("40h %-8s villa money %.1fh, retired %.2f, care %.0f%% of earnings\n",name,o.villa,o.retired,100*o.care/o.earned);
    // Pace: every style can afford the villa inside eight hours of 20 takes,
    // and playing it safe is clearly slower than taking some hits.
    assert(safe.villa<8&&balanced.villa<8&&reckless.villa<8);
    assert(safe.villa>balanced.villa*1.35&&reckless.villa<=balanced.villa);
    // Risk: more falls mean more recasts and a larger share of income going to care.
    assert(reckless.retired>balanced.retired&&balanced.retired>safe.retired);
    double light=safe.care/safe.earned,mid=balanced.care/balanced.earned,heavy=reckless.care/reckless.earned;
    assert(light<mid&&mid<heavy&&light>.1&&heavy<.75);
}
int main(){
    int comas=0;
    for(unsigned roll=0;roll<100;roll++){
        Career x;x.cash=15000;x.car=true;x.roofFall(0,roll);comas+=x.coma;
        assert(x.grounded()&&x.injury>=80&&x.hype>=150);
        if(x.coma){assert(x.cost()==15000);x.wake();assert(!x.cash&&!x.injury&&x.car&&x.cast==0&&x.rescues==1);}
        else {assert(!x.unconscious()&&x.cost()==Career::treatment(80)&&x.buy(Career::Hospital)&&x.cash==15000-3520);}
        Career y;y.cash=100;y.car=true;y.roofFall(0,roll);y.wake();y.wake();
        assert(!y.cash&&!y.car&&y.cast==1);
    }
    assert(comas==85);
    Career c;
    assert(!c.buy(Career::Dealer)&&!c.buy(Career::Hospital));
    assert(c.settle(17500,10,4)==17500+20*Career::painFee&&c.injury==20&&c.last.pain==600);
    assert(c.cost()==520&&c.cash==18100&&!c.buy(Career::Dealer));
    assert(c.buy(Career::Hospital)&&c.cash==17580&&c.injury==0);
    c.settle(10000,0,0);assert(c.cash>17580+5000&&!c.last.pain);
    assert(c.buy(Career::Dealer)&&!c.buy(Career::Dealer));
    assert(c.buy(Career::Flats)&&!c.buy(Career::Flats));
    for(int i=0;i<6;i++)c.settle(80000,2,1);
    assert(!c.lease&&!c.injury&&c.buy(Career::Villa)&&!c.buy(Career::Flats));
    c.settle(10000,5,2);assert(!c.injury);
    c.settle(10000,24,48);c.settle(10000,24,48);
    assert(c.grounded());auto prior=c.cash;c.settle(90000,0,0);assert(c.cash==prior);
    assert(c.buy(Career::Hospital)&&!c.grounded());
    c.cash=0;c.hype=0;c.injury=70;c.settle(0,15,5);assert(c.unconscious());
    c.wake();c.wake();assert(c.cast==1&&!c.car&&!c.home&&c.cash==0&&!c.injury&&!c.takes);
    Career jobs;
    for(int i=0;i<Career::JobCount;i++){
        jobs.settle(0,0,0,i);jobs.settle(0,0,0,i);
        assert(jobs.ready()==Career::fees[i]);
        int amount=jobs.collect();assert(amount==Career::fees[i]&&jobs.collect()==0);
    }
    assert(jobs.cash==22000&&jobs.hype>0);
    jobs.cash=0;jobs.hype=0;jobs.injury=70;jobs.settle(0,10,1);jobs.wake();
    assert(!jobs.completed&&!jobs.paid&&!jobs.ready());
    District d;assert(d.nearby()==0);
    for(int i=0;i<1080;i++)d.step(0,1,1./120);
    assert(d.nearby()==1);
    d.driving=true;for(int i=0;i<1800;i++)d.step(1,1,1./120);
    assert(d.x<=3.6&&d.distance==150);
    rules();
    careers();
    puts("Career: reserve, treatment, housing, blackout, ownership and district checks passed");
}

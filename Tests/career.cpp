#include "../Unreal/Source/Claims/Career.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
int main(){
    int comas=0;
    for(unsigned roll=0;roll<100;roll++){
        Career x;x.cash=6000;x.car=true;x.roofFall(0,roll);comas+=x.coma;
        assert(x.grounded()&&x.injury>=80);
        if(x.coma){x.wake();assert(!x.cash&&!x.injury&&x.car&&x.cast==0);}
        else {assert(!x.unconscious()&&x.buy(Career::Hospital)&&x.cash==1200);}
        Career y;y.cash=100;y.home=true;y.roofFall(0,roll);y.wake();y.wake();
        assert(!y.cash&&!y.home&&y.cast==1);
    }
    assert(comas==85);
    Career c;
    assert(!c.buy(Career::Dealer)&&!c.buy(Career::Hospital));
    c.settle(18500,10,4);
    assert(c.cost()==1020&&!c.buy(Career::Dealer));
    assert(c.buy(Career::Hospital)&&c.cash==17480&&c.injury==0);
    c.settle(10000,0,0);
    assert(c.buy(Career::Dealer)&&!c.buy(Career::Dealer));
    assert(c.buy(Career::Flats)&&!c.buy(Career::Flats));
    for(int i=0;i<6;i++)c.settle(30000,4,1);
    assert(!c.lease&&!c.injury&&c.buy(Career::Villa)&&!c.buy(Career::Flats));
    c.settle(10000,8,2);assert(!c.injury);
    c.settle(10000,14,48);c.settle(10000,14,48);
    assert(c.grounded());auto prior=c.cash;c.settle(90000,0,0);assert(c.cash==prior);
    assert(c.buy(Career::Hospital)&&!c.grounded());
    c.cash=0;c.settle(10,15,5);assert(c.unconscious());
    c.wake();c.wake();assert(c.cast==1&&!c.car&&!c.home&&c.cash==0&&!c.injury&&!c.takes);
    Career jobs;
    for(int i=0;i<Career::JobCount;i++){
        jobs.settle(0,0,0,i);jobs.settle(0,0,0,i);
        assert(jobs.ready()==Career::fees[i]);
        int amount=jobs.collect();assert(amount==Career::fees[i]&&jobs.collect()==0);
    }
    assert(jobs.cash==22000);
    jobs.cash=0;jobs.settle(0,10,1);jobs.wake();
    assert(!jobs.completed&&!jobs.paid&&!jobs.ready());
    District d;assert(d.nearby()==0);
    for(int i=0;i<1080;i++)d.step(0,1,1./120);
    assert(d.nearby()==1);
    d.driving=true;for(int i=0;i<1800;i++)d.step(1,1,1./120);
    assert(d.x<=3.6&&d.distance==150);
    puts("Career: reserve, treatment, housing, blackout, ownership and district checks passed");
}

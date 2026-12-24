#include "../Unreal/Source/Claims/Career.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <tuple>
using namespace Roof;

static Career hired(uint32_t salt,int64_t cash=0){
    Career c;c.salt=salt;c.cash=cash;c.plan.book(salt,1,true);return c;
}
static void clocks(){
    Schedule s;
    assert(s.day()==1&&s.hour()==9&&!s.night()&&s.left()==10);
    s.clock=11;assert(s.hour()==18&&!s.night()&&s.left()==1);
    s.clock=12;assert(s.hour()==19&&s.night()&&s.day()==1&&s.left()==12);
    s.clock=20;assert(s.hour()==3&&s.night()&&s.day()==1);   // small hours still belong to the night before
    s.clock=24;assert(s.hour()==7&&!s.night()&&s.day()==2);
    // Light changes in small steps all the way round.
    for(int h=0;h<24;h++){
        double a=Schedule::darkness(h),b=Schedule::darkness((h+1)%24);
        assert(a>=0&&a<=1&&std::abs(a-b)<=.4);
        if(h>=9&&h<=16)assert(a==0);
        if(h>=20||h<4)assert(a==1);
    }
}
static void bookings(){
    std::set<int> seen;int soon=0,later=0;
    for(uint32_t salt=1;salt<=400;salt++){
        Schedule s;s.book(salt,1,true);
        assert(s.calling()&&s.fee==Schedule::dayRate&&!s.moved&&s.booked==1);
        Schedule twin;twin.book(salt,1,true);assert(twin.event==s.event);
        for(int i=0;i<30;i++){
            int was=s.event;s.book(salt,1+i*.13);seen.insert(s.event);
            assert(s.event!=was&&s.event>=0&&s.event<Schedule::events);
            int ahead=s.slot-s.shift();assert(ahead==1||ahead==2);(ahead==1?soon:later)++;
            assert(s.fee%10==0&&s.fee>=(s.slot%2?900:600)&&!s.calling());
        }
        // Wrong event, right shift; right event, wrong shift; then the real thing, once.
        assert(!s.attend(s.event,salt,1));
        s.clock=s.slot*Schedule::shiftHours+11;
        assert(!s.attend((s.event+1)%Schedule::events,salt,1));
        int what=s.event,due=s.due();assert(due==s.fee&&s.attend(what,salt,1)==due&&!s.attend(what,salt,1)&&s.slot>s.shift());
    }
    assert(seen.size()==Schedule::events&&soon>5000&&later>5000);
}
static void missed(){
    for(uint32_t salt=1;salt<=300;salt++){
        Schedule s;s.book(salt,2.3,true);int what=s.event,full=s.fee;
        s.pass(9,Schedule::Worked,salt,1);assert(s.miss.event<0&&s.calling()&&!s.moved);   // 18:00, still time
        s.pass(3,Schedule::Worked,salt,1);
        assert(s.miss.event==what&&s.miss.why==Schedule::Worked&&!s.miss.dropped);
        assert(s.event==what&&s.moved==1&&s.slot>s.shift()&&s.due()==full*3/4/10*10&&s.fee==full);
        s.pass(1,Schedule::Worked,salt,1);assert(s.miss.event<0);          // reported once
        s.pass((s.slot-s.shift()+1)*12,Schedule::Slept,salt,1);
        assert(s.moved==2&&s.due()==full/2/10*10&&s.miss.why==Schedule::Slept&&s.event==what);
        // Late is still paid, at the lower fee.
        auto late=s;late.clock=late.slot*12;assert(late.attend(what,salt,1)==full/2/10*10&&!late.moved);
        s.pass(400,Schedule::Care,salt,1);                                  // the third time somebody else gets it
        assert(s.miss.dropped&&s.miss.event==what&&s.event!=what&&!s.moved&&s.slot>s.shift()&&s.booked==2);
    }
    Schedule none;none.pass(500,Schedule::Slept,1,1);assert(none.event<0&&none.miss.event<0);
    Schedule end;end.book(5,1e12);assert(end.fee==Schedule::topFee);
    end.pass(2000000000,Schedule::Slept,5,1);assert(end.clock==Schedule::latest&&end.due()>=0);
    end.pass(2000000000,Schedule::Slept,5,1);assert(end.clock==Schedule::latest);
}
static void living(){
    // Sleep as often as you like: one nap heals, none of them touches the lease or the bank.
    for(bool villa:{false,true}){
        Career c=hired(721,300000);c.injury=60;
        assert(c.buy(villa?Career::Villa:Career::Flats));auto cash=c.cash;int lease=c.lease,clock=c.plan.clock;
        int healed=c.rest();assert(healed>0);c.sleep();assert(c.plan.hour()==19&&c.plan.clock==clock+10);
        for(int i=0;i<12;i++){
            assert(!c.rest());c.sleep();
            assert(c.injury==60-healed&&c.cash==cash&&c.lease==lease&&!c.takes&&c.plan.hour()==(i%2?19:7));
        }
        assert(c.rested&&c.plan.day()==7);
        // The next take gives the nap back and uses one take of the lease, however many days went by.
        c.settle(500,2,0);assert(!c.rested&&c.lease==std::max(0,lease-1)&&c.rest()>0);
    }
    // Six takes and the flat is gone, with or without sleep in between.
    for(bool sleeps:{false,true}){
        Career c=hired(9,50000);assert(c.buy(Career::Flats));
        for(int i=0;i<6;i++){assert(c.residence()==Career::Flats);if(sleeps)c.sleep();c.settle(100,0,0);}
        assert(c.residence()<0);
    }
    // Sleeping through the call costs it. The bed never does so quietly.
    Career late=hired(3,20000);int what=late.plan.event;late.sleep();
    assert(late.plan.miss.event==what&&late.plan.miss.why==Schedule::Slept&&late.plan.moved==1&&late.cash==20000);
}
static void takes(){
    Career c=hired(77,1000);int what=c.plan.event,due=c.plan.due(),clock=c.plan.clock;
    int earned=c.settle(1000,10,4,-1,what);
    assert(c.last.call==due&&earned==1000+c.last.pain+due&&c.cash==1000+earned&&c.last.total==earned&&c.plan.clock==clock+3);
    assert(c.last.paid+c.last.pain+c.last.stipend+c.last.call==c.last.total);
    c.settle(1000,10,4,-1,what);assert(!c.last.call);
    Career other=hired(77,1000);other.settle(1000,10,4,-1,(what+1)%7);assert(!other.last.call&&other.plan.event==what&&!other.plan.moved);
    // Older callers that name no event earn exactly what they did.
    Career plain;plain.cash=1000;plain.settle(1000,10,4);assert(plain.cash==1000+1000+plain.last.pain&&!plain.last.call);
    // An unfit performer works nothing, earns nothing and spends no time.
    Career hurt=hired(77,90000);hurt.injury=90;clock=hurt.plan.clock;
    assert(!hurt.settle(1000,10,4,-1,hurt.plan.event)&&hurt.plan.clock==clock&&hurt.plan.calling());
    // Treatment takes longer the worse it is, and can cost the booking.
    Career light=hired(77,90000);light.injury=10;assert(light.buy(Career::Hospital)&&light.plan.clock==4&&!light.injury);
    assert(hurt.buy(Career::Hospital)&&hurt.plan.clock==2+5);
    hurt.injury=90;hurt.plan.clock=10;assert(hurt.buy(Career::Hospital)&&hurt.plan.miss.why==Schedule::Care&&hurt.plan.moved==1);
    // Refused treatment does not move the clock.
    Career poor=hired(77,5);poor.injury=10;assert(!poor.buy(Career::Hospital)&&poor.plan.clock==2);
}
static void falls(){
    int comas=0;
    for(unsigned roll=0;roll<100;roll++){
        Career c=hired(roll+1,400000);c.plan.event=4;int due=c.plan.due(),clock=c.plan.clock;
        c.roofFall(1000,roll,0,4);comas+=c.coma;
        assert(c.last.call==due&&c.plan.clock==clock+3&&c.grounded());   // the call was answered, at some length
        auto plan=c.plan;c.wake();
        if(roll<85){assert(c.plan.clock==plan.clock+48&&!c.injury&&c.rescues==1&&c.plan.miss.why==Schedule::Care&&c.plan.miss.event==plan.event);}
        else assert(c.plan.clock==plan.clock);
    }
    assert(comas==85);
    // The next hire starts in the morning with a fresh call. The calendar is the production's and carries on.
    Career lost=hired(12,900000);lost.plan.clock=20;lost.plan.moved=2;lost.roofFall(0,0,99);assert(lost.forcedRestart);
    int booked=lost.plan.booked;lost.wake();
    assert(lost.cast==1&&!lost.cash&&lost.plan.hour()==9&&lost.plan.day()==2&&lost.plan.calling()&&!lost.plan.moved&&lost.plan.booked==booked+1&&lost.plan.miss.event<0);
}
// A player who only chases calls against one who ignores them, on the same takes.
static void money(){
    double extra[2]{},base=0;int calls=0,shots=0;
    for(uint32_t seed=1;seed<=200;seed++)for(bool keen:{false,true}){
        Career c=hired(seed);uint32_t n=seed;
        for(int i=0;i<60;i++){
            n=n*1664525u+1013904223u;int event=keen&&c.plan.calling()?c.plan.event:int(n>>8)%7;
            c.injury=0;c.settle(1500,10,4,-1,event);c.injury=0;shots++;
            extra[keen]+=c.last.call;if(keen){base+=c.last.total-c.last.call;calls+=c.last.call>0;}
        }
    }
    printf("Call fees add %.1f%% for a player who answers every call, %.1f%% for one who ignores them, %.2f calls a take\n",100*extra[1]/base,100*extra[0]/base,calls/(shots/2.));
    assert(extra[1]/base>.02&&extra[1]/base<.15&&extra[0]<extra[1]*.6);
}
int main(){
    clocks();bookings();missed();living();takes();falls();money();
    puts("Schedule: clock, bookings, postponements, sleep, lease, treatment, coma and recast passed");
}

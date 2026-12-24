#pragma once
#include <algorithm>
#include <cstdint>

namespace Roof {
// The production clock and the one booking on the call sheet.
// Whole hours since 07:00 on day 1. A shift is twelve of them: even ones are day, odd ones night.
// Nothing here blocks an event. Turning up for the booked one during its shift pays an extra fee, once.
struct Schedule {
    static constexpr int events=7,opens=7,shiftHours=12,takeHours=3,comaHours=48,morning=2;
    static constexpr int dayRate=600,nightRate=900,chances=3,latest=1000000000,topFee=100000;
    enum Why {Worked,Slept,Care};
    int clock=morning;
    int event=-1,slot=0,fee=0,moved=0,booked=0;
    // What the last stretch of time cost, until the next one.
    struct Miss {int event=-1;Why why=Worked;bool dropped=false;} miss;

    int shift()const{return clock/shiftHours;}
    bool night()const{return shift()%2;}
    int day()const{return shift()/2+1;}             // a night belongs to the day it started on
    int hour()const{return (opens+clock)%24;}
    int left()const{return shiftHours-clock%shiftHours;}
    static int closes(int slot){return slot%2?opens:opens+shiftHours;}
    // 0 in daylight, 1 in the dark, in steps through dusk and dawn.
    static double darkness(int hour){
        constexpr double evening[]={0,0,.18,.5,.82,1},dawn[]={1,.94,.72,.34,.1,0};
        return hour>=15&&hour<=20?evening[hour-15]:hour>=4&&hour<=9?dawn[hour-4]:hour>9&&hour<15?0:1;
    }
    bool calling()const{return event>=0&&slot==shift();}
    bool wants(int what)const{return calling()&&event==what;}
    // Every postponement costs a quarter of what was agreed.
    int due()const{return fee*(chances+1-moved)/(chances+1)/10*10;}
    static uint32_t mix(uint32_t seed,uint32_t n){
        uint32_t x=seed^(n*2654435761u+0x9e3779b9u);
        x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^x>>16;
    }
    // Same save, same bookings. `soon` puts it in the shift already running.
    void book(uint32_t seed,double rate,bool soon=false){
        uint32_t roll=mix(seed,uint32_t(booked));
        int next=int(roll%uint32_t(event<0?events:events-1));
        if(event>=0&&next>=event)++next;            // never the same event twice running
        event=next;moved=0;booked=booked>=latest?0:booked+1;
        slot=shift()+(soon?0:1+int(roll>>12&1));
        fee=int(std::min(double(topFee),(slot%2?nightRate:dayRate)*std::max(1.,rate)))/10*10;
    }
    // Turning up is enough. Returns the call fee and books the next one.
    int attend(int what,uint32_t seed,double rate){
        if(!wants(what))return 0;
        int pay=due();book(seed,rate);return pay;
    }
    void pass(int hours,Why why,uint32_t seed,double rate){
        miss={};clock=int(std::min<int64_t>(latest,int64_t(clock)+std::max(0,hours)));
        if(event<0||slot>=shift())return;
        miss={event,why,false};
        if(++moved>=chances){miss.dropped=true;book(seed,rate);return;}
        slot=shift()+1+int(mix(seed^0x5bd1u,uint32_t(booked*chances+moved))&1);
    }
    // A new hire starts at nine the next morning, with a call already waiting.
    void rehire(uint32_t seed,double rate){
        clock=std::min(latest,(shift()/2+1)*2*shiftHours+morning);
        miss={};event=-1;book(seed,rate,true);
    }
};
}

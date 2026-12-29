#pragma once
#include "People.h"
#include "Career.h"
namespace Roof {
// Whoever else is on the street between the lots. A day crowd and a night crowd, never both.
// They keep to the pavement, stop for somebody in their way and jump clear of anybody running at them.
// Nobody here can be knocked over, so nothing on this street costs money by accident.
struct Passers {
    enum Carry:uint8_t {Nothing,Phone,Torch};
    // x is across the street, from and to are metres along it. Equal ends: stands there, facing yaw.
    struct Beat {bool night;double x,from,to,pace,yaw;Carry carry;};
    static constexpr int crowd=8;
    static constexpr double kerb=6.42,wall=9.3,floor=.06,reach=.52,slack=1.1;
    static constexpr Beat beats[crowd]={
        {false,-7.6,24,52,1.25,0,Nothing},{false,7.9,58,84,1.05,0,Phone},{false,-8.5,90,120,1.35,0,Nothing},{false,-8.9,16.6,16.6,0,1.9,Phone},
        // On their break outside the ward. Counting what is left on the forecourt. Late home. The last shift.
        {true,-8.9,17.2,17.2,0,1.9,Phone},{true,7.3,31,43,.80,0,Torch},{true,-7.7,34,66,1.45,0,Nothing},{true,7.9,62,96,1.15,0,Phone}};
    struct Person:People::Walker {double yaw=0,walk=0,held=0;};
    std::array<Person,crowd> people{};
    double time=0;
    V last{};bool known=false;
    static V facing(double yaw){return {std::sin(yaw),0,-std::cos(yaw)};}
    static bool stands(const Beat &b){return b.from==b.to;}
    Passers(){
        for(int i=0;i<crowd;i++){
            auto &b=beats[i];auto &w=people[i];
            // Spread over their beats, half of them on the way back.
            double u=i*.37-std::floor(i*.37);w.sense=i%2?-1:1;
            w.p={b.x,floor,-(b.from+(b.to-b.from)*u)};w.yaw=stands(b)?b.yaw:w.sense>0?0:M_PI;w.phase=i*1.3;
            People::balance(w,People::Magenta,facing(w.yaw),false);
        }
    }
    void step(District &d,bool night){
        time+=dt;
        V man={d.x,floor,-d.distance},pace=known?(man-last)*(1/dt):V{};if(pace.len()>30)pace={};
        last=man;known=true;
        for(int i=0;i<crowd;i++)if(beats[i].night==night)walk(i,man,pace,d.driving);
        if(d.driving)return;
        // Shoulder to shoulder is as close as it gets.
        for(int i=0;i<crowd;i++)if(beats[i].night==night){
            auto &w=people[i];V gap={man.x-w.p.x,0,man.z-w.p.z};double far=gap.len();if(far>=reach)continue;
            V to=w.p+(far>1e-6?gap*(1/far):V{w.p.x>0?-1.:1.,0,0})*reach;
            d.x=std::clamp(to.x,-9.5,9.5);d.distance=std::clamp(-to.z,0.,150.);man={d.x,floor,-d.distance};last=man;
        }
    }
    void walk(int i,V man,V pace,bool driving){
        auto &b=beats[i];auto &w=people[i];const V before=w.p;const double side=b.x>0?1:-1;
        V gap={man.x-w.p.x,0,man.z-w.p.z};const double far=std::max(1e-6,gap.len()),fast=pace.len();
        const double closing=-dot(pace,gap)/far;
        const bool rush=driving?fast>7&&std::abs(gap.z)<6&&std::abs(gap.x)<4.7&&closing>0:far<2.3&&closing>1.6;
        w.noticed=rush?w.noticed+dt:std::max(0.,w.noticed-2*dt);
        const bool danger=rush&&(w.state==Person::Dodge||w.noticed>.10);
        double want=w.yaw,go=0,stroll=stands(b)?.8:b.pace;bool moving=false;
        if(danger&&w.state==Person::Stroll){
            w.state=Person::Dodge;
            if(driving)w.escape={side,0,0};
            else{
                // Out of the runner's line, on whichever side there is pavement left.
                V line=unit(pace),across={-line.z,0,line.x};if(dot(across,gap)>0)across=across*-1;
                double x=w.p.x+across.x*.9;if(std::abs(x)<kerb||std::abs(x)>wall)across=across*-1;
                w.escape=across;
            }
        }
        if(w.state==Person::Dodge){
            w.p=w.p+People::evade(w,danger?People::legs(People::Magenta):0.);
            double x=side*std::clamp(side*w.p.x,kerb,wall);if(x!=w.p.x){w.p.x=x;w.drift.x=0;}
            // Nor into the cars on the forecourt.
            double z=-std::clamp(-w.p.z,b.from-slack,b.to+slack);if(z!=w.p.z){w.p.z=z;w.drift.z=0;}
            if(!danger&&w.drift.len()<.05&&w.alarm<.05)w.state=Person::Stroll;
        }
        w.alarm+=((danger?1.:0.)-w.alarm)*std::min(1.,dt*(danger?10:2.2));
        const bool met=!driving&&far<4.2;
        if(w.state==Person::Dodge||w.alarm>.1)want=std::atan2(gap.x,-gap.z);
        else if(V home=V{b.x-w.p.x,0,-b.from-w.p.z};stands(b)&&(met||home.len()<.12))want=met?std::atan2(gap.x,-gap.z):b.yaw;
        else{
            moving=true;
            const double along=-w.p.z;
            if(along>b.to)w.sense=-1;if(along<b.from)w.sense=1;
            V way=stands(b)?V{b.x-w.p.x,0,-b.from-w.p.z}:V{std::clamp((b.x-w.p.x)*.8,-.5,.5),0,-w.sense};way=unit(way);
            const bool blocked=!driving&&far<1.15&&dot(gap,way)>.35*far;
            // Nobody waits for ever.
            w.held=blocked?w.held+dt:0;if(w.held>2.6){w.sense=-w.sense;w.held=0;}
            want=blocked?std::atan2(gap.x,-gap.z):std::atan2(way.x,-way.z);
            const double off=std::abs(std::remainder(want-w.yaw,2*M_PI));
            if(!blocked)go=Game::ease((1.1-off)/.7);
            w.walk+=std::clamp(go-w.walk,-4*dt,4*dt);
            w.p=w.p+way*(stroll*w.walk*dt);
        }
        if(!moving)w.walk=std::max(0.,w.walk-4*dt);
        w.yaw+=std::clamp(std::remainder(want-w.yaw,2*M_PI),-3.4*dt,3.4*dt);
        w.phase+=dt*(w.walk>.05?stroll*6.2*w.walk:w.alarm>.3?4:1.6);
        People::balance(w,People::Magenta,facing(w.yaw),w.walk>.35,People::shuffle(People::Magenta));
        w.v=(w.p-before)*(1/dt);w.v.y=0;
    }
};
}

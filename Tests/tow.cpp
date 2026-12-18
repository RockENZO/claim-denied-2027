#include "../Unreal/Source/Claims/Tow.h"
#include <cstdio>
#include <cassert>
using namespace Roof;
int main(){
    // Round trips on the straights, both arcs and the edge of the grass.
    for(double d=0;d<=180;d+=.125){
        Route r(d);
        assert(std::abs(dot(r.forward,r.right))<1e-9);
        assert(std::abs((Route(d+.01).p-r.p).len()-.01)<1e-7);
        for(double side:{-9.,0.,9.})
            assert(std::abs(Route::project(r.p+r.right*side)-d)<1e-7);
    }
    for(double speed:{5.,12.}){
        Tow t;t.jump();t.station=Route::rampEnd-.02;t.time=t.station/11.5;
        t.board=Route(t.station).p+V{0,0,1.65};t.board.y=Route::height(t.board);
        t.velocity={speed,speed*Route::rampSlope,0};t.step(0);
        assert(t.launched&&std::abs(t.velocity.y-(speed*Route::rampSlope-gravity*dt))<1e-7);
    }
    Tow side;side.jump();side.station=81;side.time=81/11.5;
    side.board=Route(81).p+V{0,0,.599};side.velocity={11,0,2};side.step(0);
    assert(side.phase==Tow::Spill);
    enum Strategy {Center,NoJump,LetGo,HardRight,HardLeft,NoSteer,Cut,Ramp,Last};
    for(int route=0;route<Last;route++){
        Tow t;t.jump();bool pulled=false,grass=false,eastbound=false;
        for(int i=0;i<3200&&t.phase!=Tow::Done;i++){
            if(route==Center||route==NoSteer||route==Cut||route==Ramp)
                for(double d:hurdles)if(!(route==Ramp&&d==hurdles[1])&&d-t.distance()<=5.2&&d>t.distance())t.jump();
            if(route==LetGo&&i==140)t.spill(true);
            double steer=route==HardRight?1:route==HardLeft?-1:0;
            if(route==Center||route==Cut||route==Ramp){
                double curve=sin(2*Route(t.station).angle)*(t.station<78?.50:-.50);
                if(route==Ramp&&t.station>60&&t.station<87)curve+=.51;
                steer=std::clamp(curve-.37*t.lateral(),-1.,1.);
                if(route==Cut&&t.station>30&&t.station<60)steer=1;
            }
            double last=t.cameraAngle;
            t.step(steer);
            assert(std::abs(t.cameraAngle-last)<=1.851*dt);
            assert(std::isfinite(t.board.len())&&t.tension>=0&&t.tension<=38);
            if(t.phase==Tow::Ride){
                assert((t.man.body[8]-t.deckPoint({-.09,.26,-.29})).len()<1e-8);
                assert((t.man.body[10]-t.deckPoint({.09,.26,.30})).len()<1e-8);
                grass|=Route::roadOffset(t.board)>7.5&&t.board.y<.13;
                eastbound|=t.velocity.x>10&&t.station>65&&t.station<105;
            }
            pulled|=t.tension>0;
        }
        printf("%d %.1fm %.2fs %d cleared %d pts\n",route,t.distance(),t.time,t.cleared,t.score());
        assert(t.phase==Tow::Done&&pulled&&t.won()==(route==Center||route==Cut||route==Ramp));
        if(t.won()){
            assert(t.cleared==3&&eastbound&&t.board.x>70&&t.board.z< -116);
            assert(t.launched==(route==Ramp));
            assert(grass==(route==Cut));
        }
        if(route==LetGo)assert(t.released);
        if(route==NoSteer)assert(t.distance()>70&&t.distance()<85);
        if(route==HardRight||route==HardLeft)assert(t.distance()>19&&t.distance()<21);
    }
    // Balance: the kicker lands at about 5.7 m/s. A steady performer sticks it, a shaky one spills.
    for(double balance:{.1,.9}){
        Tow t;t.balance=balance;t.jump();
        for(int i=0;i<3200&&t.phase!=Tow::Done;i++){
            for(double d:hurdles)if(d!=hurdles[1]&&d-t.distance()<=5.2&&d>t.distance())t.jump();
            double curve=sin(2*Route(t.station).angle)*(t.station<78?.50:-.50);
            if(t.station>60&&t.station<87)curve+=.51;
            t.step(std::clamp(curve-.37*t.lateral(),-1.,1.));
        }
        assert(t.launched&&t.won()==(balance>.5));
        printf("balance %.1f: landing limit %.2f m/s, %s\n",balance,t.landingLimit(),t.won()?"stuck the ramp":"spilled on the ramp");
    }
    // Rope, skid and landing: the load builds instead of snapping, a late turn throws the rider wide.
    auto drive=[](Tow &t){
        for(double d:hurdles)if(d-t.distance()<=5.2&&d>t.distance())t.jump();
        return std::clamp(sin(2*Route(t.station).angle)*(t.station<78?.50:-.50)-.37*t.lateral(),-1.,1.);
    };
    double swing[2]{},skid[2]{};
    for(int late=0;late<2;late++){
        Tow t;t.jump();double last=0,rate=0,top=0,squat=0,limp=0;
        for(int i=0;i<3200&&t.phase!=Tow::Done;i++){
            double steer=drive(t);
            if(late&&t.station>40&&t.station<62)steer=-.15;
            t.step(steer);
            rate=std::max(rate,std::abs(t.tension-last)/dt);last=t.tension;
            if(t.station<30)top=std::max(top,t.velocity.len());
            if(t.station>3&&t.tension==0)limp+=dt;
            squat=std::max(squat,t.compression);
            if(t.station>40&&t.station<66){swing[late]=std::max(swing[late],-t.lateral());skid[late]=std::max(skid[late],t.slide);}
            assert(std::abs(t.carve)<=.521);
        }
        assert(t.won()&&rate<500&&top<13.5&&squat>.1);
        if(!late)assert(limp==0);
        printf("%s turn: swing %.2f m, skid %.2f, rope rate %.0f, pull-away %.1f m/s, landing squat %.0f mm\n",
            late?"late":"clean",swing[late],skid[late],rate,top,squat*1000);
    }
    assert(swing[1]>swing[0]+2&&skid[1]>.9&&skid[0]<.3);
    // Letting go at speed: the body slides to rest under clothing friction instead of sticking.
    for(int at:{140,300,500,700}){
        Tow t;t.jump();V start;double pace=0,worst=0,last=0;
        for(int i=0;i<3200&&t.phase!=Tow::Done;i++){
            if(i==at){t.spill(true);start=t.man.body[0];pace=t.velocity.len();}
            t.step(t.phase==Tow::Ride?drive(t):0);
            if(i>at&&(i-at)%30==0){
                V v;for(int k=0;k<11;k++)v=v+(t.man.body[k]-t.man.prev[k])*(1/dt/11);
                v.y=0;if(i-at>30)worst=std::max(worst,(last-v.len())/.25);last=v.len();
            }
        }
        double slid=(t.man.body[0]-start).len();
        printf("released at %.1f m/s: slid %.1f m, hardest quarter second %.1f m/s2, rest %.2f m/s\n",pace,slid,worst,last);
        assert(slid>10&&slid<22&&worst<16&&last<1.5);
    }
    // Cars: momentum goes both ways, bodywork dents, nobody ends up inside a car and drivers stop.
    auto buried=[](const Tow &t){
        double worst=0;
        for(int j=0;j<trafficCount;j++)for(int i=0;i<11;i++){
            V f=Tow::heading(j),side={-f.z,0,f.x},d=t.man.body[i]-t.vehicle(j);const Shape &q=shape(traffic[j].model);
            worst=std::max(worst,std::min({q.half-std::abs(dot(d,f)),q.wide-std::abs(dot(d,side)),q.waist+t.cars[j].heave-d.y}));
        }
        return worst;
    };
    struct Crash {double lane,from;int car;};
    for(auto c:{Crash{-3,0,0},Crash{-3,60,2},Crash{-3,120,4},Crash{3,0,1},Crash{3,60,3},Crash{3,120,5},Crash{5.8,60,16},Crash{5.8,120,17}}){
        Tow t;t.jump();double before=0,drop=0,deepest=0,tilt=0,given=0;int since=0;V f=Tow::heading(c.car);
        auto pace=[&]{V v;for(int k=0;k<11;k++)v=v+(t.man.body[k]-t.man.prev[k])*(1/dt/11);return dot(v,f);};
        for(int i=0;i<3200&&t.phase!=Tow::Done;i++){
            auto &car=t.cars[c.car];
            if(!t.strikes){before=car.v;given=pace();}
            t.step(std::clamp(sin(2*Route(t.station).angle)*(t.station<78?.50:-.50)-.37*(t.lateral()-(t.station>c.from?c.lane:0)),-1.,1.));
            for(double d:hurdles)if(d-t.distance()<=5.2&&d>t.distance())t.jump();
            if(t.strikes&&since++<12){drop=before-car.v-(before>0?8.2*dt*since:0);if(since==12)given=pace()-given;}
            tilt=std::max({tilt,std::abs(car.roll),std::abs(car.pitch)});
            deepest=std::max(deepest,buried(t));
            assert(std::isfinite(car.v+car.roll+car.pitch+car.heave)&&car.v>=0&&car.v<12);
        }
        auto &car=t.cars[c.car];
        printf("into car %d at lane %+.1f: felt %.1f m/s, car %.0f -> %.2f m/s slower, rocked %.1f deg, %d dents, deepest %.0f mm inside; momentum %.0f to the body, %.0f from the car\n",
            c.car,c.lane,t.man.impact,before,drop,tilt*57.3,car.dents,deepest*1000,given*80,drop*car.mass);
        if(before>0)assert(std::abs(given*80-drop*car.mass)<.1*given*80);
        assert(t.strikes>=1&&car.dents>0&&t.man.impact>8&&deepest<.02&&car.v<.01&&tilt>.003);
        if(before>0)assert(drop>.2&&drop<1.9);
    }
    // Somebody lying in the lane: the driver honks and brakes. Riding down the middle leaves every car alone.
    Tow lying;lying.phase=Tow::Spill;lying.velocity={};
    for(int i=0;i<11;i++){lying.man.body[i]={-3+pose[i].x,.2+.02*i,-12+pose[i].y*.8};lying.man.prev[i]=lying.man.body[i];}
    lying.board=lying.deck={3,.0,-12};
    for(int i=0;i<700&&lying.phase!=Tow::Done;i++)lying.step(0);
    double gap=(lying.vehicle(0)-lying.man.body[0]).len();
    printf("body in the lane: honked at %.1f s, car at %.2f m/s, %.1f m away\n",lying.cars[0].horn,lying.cars[0].v,gap);
    Tow calm;calm.jump();for(int i=0;i<3200&&calm.phase!=Tow::Done;i++)calm.step(drive(calm));
    for(int j=0;j<trafficCount;j++)assert(calm.lost[j]==0&&calm.cars[j].v==traffic[j].speed&&!calm.cars[j].dents);
}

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
}

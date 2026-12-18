#include "../Unreal/Source/Claims/Bumper.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
int main(){
    Bumper a;a.step(1,1);assert(!a.time);
    a.phase=Bumper::Driving;a.boost();a.boost();assert(a.cars[0].v.z==-9.8);
    a.cars[0].p=Bumper::prop(0);a.step(0,0);a.step(0,0);assert(a.smashed()==1);
    a.bail();for(int i=0;i<240;i++)a.step(0,0);
    assert(a.phase==Bumper::Done&&a.bailed&&!a.won()&&a.rider.impact>0);
    Bumper b;b.phase=Bumper::Driving;
    b.cars[0].p={0,0,0};b.cars[1].p={0,0,-2};b.cars[0].v={0,0,-10};
    b.step(0,0);assert(b.cars[1].v.z< -7&&b.peak>9);
    for(int i=1;i<4;i++)b.cars[i].p={20.*i,0,0};
    b.step(0,0);assert(b.won());
    Bumper c;c.phase=Bumper::Driving;c.time=90-dt;c.step(0,0);
    assert(c.phase==Bumper::Exit&&!c.won());
    int wins=0;
    // Target the nearest car and steer towards the centre on the rim.
    for(int k=0;k<32;k++){
        Bumper r;r.phase=Bumper::Driving;
        for(int j=0;j<11100&&r.phase!=Bumper::Done;j++){
            auto &player=r.cars[0];V seek{};double best=100;
            for(int m=1;m<4;m++)if(!r.cars[m].drop){
                auto &car=r.cars[m];V d=car.p+car.v*(k%8*.07)-player.p;
                if(d.len()<best){best=d.len();seek=d;}
            }
            V f=player.nose(),right={-f.z,0,f.x};
            if(std::max(std::abs(player.p.x),std::abs(player.p.z))>10.+(k/8))seek=player.p*(-1);
            double angle=std::atan2(dot(seek,right),dot(seek,f));
            if(std::abs(angle)<.25&&seek.len()<6.5)r.boost();
            r.step(std::clamp(angle*2.,-1.,1.),std::abs(angle)<.6?1.:.12);
            for(auto &car:r.cars)assert(std::isfinite(car.p.len()));
        }
        assert(r.phase==Bumper::Done);wins+=r.won();
    }
    assert(wins>0&&wins<32);
    printf("Bumper: 32 runs, %d wins, collision, props, timeout, boost and bail passed\n",wins);
}

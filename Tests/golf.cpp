#include "../Unreal/Source/Claims/Golf.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
static Golf start(V p={0,0,48}){
    Golf g;g.phase=Golf::Drive;g.pos=p;g.pos.y=Golf::height(p);g.seat();return g;
}
int main(){
    Golf countdown;countdown.phase=Golf::Count;
    for(int i=0;i<359;i++)countdown.step(1,1);
    assert(countdown.phase==Golf::Count&&!countdown.time&&countdown.pos.z==48);
    auto straight=start();
    for(int i=0;i<850;i++)straight.step(0,1);
    assert(straight.props()==1&&straight.longest>.3&&straight.score()>=1100);
    auto slow=start({-10,0,29}),grass=start({0,0,32}),water=start({0,0,-4});
    for(auto g:{&slow,&grass,&water}){
        g->vel={0,0,-6};
        for(int i=0;i<50;i++)g->step(0,0);
    }
    assert(water.wet>.12&&water.score()==450&&water.vel.len()<grass.vel.len());
    assert(slow.vel.len()<grass.vel.len());
    auto reverse=start();for(int i=0;i<180;i++)reverse.step(0,-1);
    assert(reverse.pos.z>49&&reverse.vel.z<=6.1);
    auto obstacle=start({-11,0,42});obstacle.vel.z=-11;
    for(int i=0;i<19;i++)obstacle.step(0,0);
    assert(obstacle.vel.z>0&&obstacle.peak>8);
    auto flag=start(Golf::holes[0]);for(int i=0;i<10800;i++)flag.step(0,0);
    assert(flag.phase==Golf::Done&&flag.score()==550&&flag.time==90);
    double worst=0,deep=0;
    for(double stature:{.90,1.,1.11})for(int tick:{0,240,530,660})for(double steer:{-.26,0.,.26}){
        auto g=start();g.man.stature=stature;g.seat();
        for(int i=0;i<tick;i++)g.step(steer,1);
        V hip=g.man.body[0];auto copy=g;g.bail();copy.bail();
        assert((g.man.body[0]-hip).len()==0);
        assert(dot((g.man.body[0]-g.man.prev[0])*(1/dt)-g.vel,g.right())< -2);
        int fee=g.score();
        for(int i=0;i<460;i++){
            g.step(0,0);copy.step(0,0);
            assert(g.score()==fee);
            V head=g.man.body[2]-g.pos;
            if(g.age<.35&&std::abs(dot(head,g.world({1,0,0})-g.pos))<.89&&std::abs(dot(head,g.world({0,0,1})-g.pos))<1.26)
                assert(dot(head,g.world({0,1,0})-g.pos)+.183*stature<=1.94701);
            for(auto p:g.man.body){
                assert(std::isfinite(p.len()));deep=std::max(deep,Golf::height(p)-p.y);
            }
            for(auto b:bones)worst=std::max(worst,std::abs((g.man.body[b.a]-g.man.body[b.b]).len()/(stature*(pose[b.a]-pose[b.b]).len())-1.));
        }
        assert(g.phase==Golf::Done&&g.man.impact>0);
        assert((g.man.body[0]-copy.man.body[0]).len()==0);
    }
    printf("Golf: 36 exits, max limb error %.3f, penetration %.3f, air %.2f s, coast sand/grass/water %.2f %.2f %.2f m/s, frame %zu bytes\n",worst,deep,straight.longest,slow.vel.len(),grass.vel.len(),water.vel.len(),sizeof(Golf));
    assert(deep<.02&&worst<.35);
}

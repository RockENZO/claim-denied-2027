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
        int fee=g.score(),s0=g.staff(),m0=g.members();
        for(int i=0;i<460;i++){
            g.step(0,0);copy.step(0,0);
            assert(g.score()==fee+300*g.staff()-120*g.members()-300*s0+120*m0||g.score()==0);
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

    // GOLF-02. The straight run meets the braced groundskeeper first: down, thrown forward, back on their feet and home.
    {
        auto g=start();double flew=0,upAt=-1,homeAt=-1,hitAt=-1;V home=g.people[0].home;
        for(int i=0;i<10800&&g.phase==Golf::Drive;i++){
            g.step(0,i<900?1:-1);
            auto &w=g.people[0];if(hitAt<0&&g.staffHit&1)hitAt=g.clock;
            if(w.state==Golf::Person::Down)flew=std::max(flew,home.z-w.body[0].z);
            if(g.staffHit&1&&upAt<0&&w.state==Golf::Person::Stroll)upAt=g.clock;
            if(upAt>0&&homeAt<0&&std::hypot(w.p.x-home.x,w.p.z-home.z)<.2)homeAt=g.clock;
        }
        assert(g.staff()>=1&&flew>2&&upAt>0&&homeAt>upAt);
        double rest=0;
        int lying=0,ahead=0;
        for(auto &c:g.chips[0]){
            double floor=std::max(Golf::height(c.p),-.03);
            if(c.rest>.6&&std::abs(c.p.y-floor-1.09*.08)<.02)lying++;
            if(c.p.z<Golf::signs[0].z)ahead++;
            rest=std::max(rest,std::abs(c.p.y-floor));
        }
        assert(lying>=5&&ahead>=5);
        printf("Groundskeeper carried/thrown %.1f m, on his feet %.1f s after the hit, home %.1f s after; %d/6 sign pieces flat, %d past the post\n",flew,upAt-hitAt,homeAt-hitAt,lying,ahead);
    }
    // Dodgers: how often each speed catches the one who jumps aside.
    {
        int caught[4]{};double speeds[4]={4,7,10,13};
        for(int k=0;k<4;k++)for(int lane=-2;lane<=2;lane++){
            auto g=start({Golf::posts[1].x+lane*.35,0,Golf::posts[1].z+16});g.vel={0,0,-speeds[k]};
            for(int i=0;i<480;i++)g.step(0,1);
            caught[k]+=g.staffHit>>1&1;
        }
        printf("Dodging keeper caught at 4/7/10/13 m/s: %d %d %d %d of 5\n",caught[0],caught[1],caught[2],caught[3]);
        int all=caught[0]+caught[1]+caught[2]+caught[3];assert(all>2&&all<18);
    }
    // Side impacts trip the cart toward the tree; a hard one puts it on its side and throws the driver.
    {
        double tips[5];int over=0;
        for(int k=0;k<5;k++){
            auto g=start({Golf::trees[2].x-1.6,0,Golf::trees[2].z});g.yaw=0;g.vel={2.+k,0,0};g.seat();
            double most=0;for(int i=0;i<360;i++){g.step(0,0);most=std::max(most,std::abs(g.roll));}
            tips[k]=most;over+=g.phase!=Golf::Drive;
            if(k==4)assert(g.phase!=Golf::Drive&&g.ejected&&g.tippedAt>0);
            if(k==0)assert(most<.2);
        }
        printf("Side into a tree at 2..6 m/s, peak roll %.2f %.2f %.2f %.2f %.2f rad, %d thrown\n",tips[0],tips[1],tips[2],tips[3],tips[4],over);
        // Full lock at full throttle on the opening fairway: up on two wheels at times, but no rollover from steering alone.
        auto g=start();double most=0;
        for(int i=0;i<1200;i++){g.step(1,1);most=std::max(most,std::abs(g.roll));}
        printf("Ten seconds of full lock: peak roll %.2f rad, %s\n",most,g.phase==Golf::Drive?"still driving":"over");
    }
    // Thrown into a tree trunk: no part ends up inside it.
    {
        double inside=0;
        auto g=start({Golf::trees[0].x+2.2,0,Golf::trees[0].z+.4});g.yaw=0;g.vel={-6,0,0};g.seat();g.bail();
        for(int i=0;i<460;i++){
            g.step(0,0);
            for(auto p:g.man.body){V d=p-Golf::trees[0];d.y=0;if(p.y<Golf::height(Golf::trees[0])+3)inside=std::max(inside,.3+.08-d.len());}
        }
        assert(inside<.03);printf("Trunk: deepest %.3f m\n",std::max(0.,inside));
    }
    // The creek: the cart throws water, so does a body landing in it.
    {
        auto g=start({0,0,2});g.vel={0,0,-7};for(int i=0;i<60;i++)g.step(0,0);
        int carts=g.splashCount;g.bail();for(int i=0;i<460;i++)g.step(0,0);
        assert(carts>0&&g.splashCount>carts);printf("Creek splashes: cart %d, with the body %d\n",carts,g.splashCount);
    }
    // Statue: the shell bursts along the cart's way and the pieces come to rest on the ground.
    {
        auto g=start({Golf::statues[0].x,0,Golf::statues[0].z+9});
        for(int i=0;i<900;i++)g.step(0,i<240?1:-1);
        int settled=0;for(auto &c:g.shells[0])settled+=c.rest>.6;
        assert(g.statuesBroken()==1&&settled>=6);printf("Statue: %d/8 shell pieces at rest\n",settled);
    }
    // Replay from inputs and four-second copies matches the live take to the bit.
    {
        Golf live;live.phase=Golf::Drive;GolfTape tape;
        for(int i=0;i<2400;i++){
            if(i==1500)tape.bail(live);
            tape.step(live,.4*sin(i*.01),live.phase==Golf::Drive?1.:0.);
        }
        tape.rewind();while(tape.advance()){}
        auto &r=tape.shown;
        assert(r.pos.x==live.pos.x&&r.pos.z==live.pos.z&&r.score()==live.score()&&r.clock==live.clock);
        for(int k=0;k<11;k++)assert((r.man.body[k]-live.man.body[k]).len()==0);
        for(int k=0;k<Golf::crowd;k++)for(int j=0;j<11;j++)assert((r.people[k].body[j]-live.people[k].body[j]).len()==0);
        printf("Tape: %zu beats, %zu copies, %zu KB instead of %zu MB\n",tape.beats.size(),tape.marks.size(),(tape.marks.size()*sizeof(Golf)+tape.beats.size()*sizeof(GolfTape::Beat))/1024,tape.beats.size()*sizeof(Golf)>>20);
    }
    {
        Golf live;live.phase=Golf::Count;GolfTape tape;
        for(int i=0;i<11200&&live.phase!=Golf::Done;i++)
            tape.step(live,sin(i*.004),.67);
        assert(live.ticks==10800&&live.phase==Golf::Done&&!live.ejected);
        tape.rewind();while(tape.advance()){}
        assert(tape.shown.phase==Golf::Done&&tape.shown.ticks==10800&&tape.shown.score()==live.score());
        assert((tape.shown.pos-live.pos).len()==0&&tape.shown.cam==live.cam);
        size_t bytes=sizeof(tape)+sizeof(Golf)*tape.marks.capacity()+sizeof(GolfTape::Beat)*tape.beats.capacity();
        printf("Full tape: %zu beats, %zu checkpoints, %zu KiB allocated, %.1f m\n",tape.size(),tape.marks.size(),bytes/1024,live.travel);
        assert(bytes<4*1024*1024&&live.travel>250&&live.wet>1&&live.longest>.3);
    }
    printf("Golf: 36 exits, max limb error %.3f, penetration %.3f, air %.2f s, coast sand/grass/water %.2f %.2f %.2f m/s, frame %zu bytes\n",worst,deep,straight.longest,slow.vel.len(),grass.vel.len(),water.vel.len(),sizeof(Golf));
    assert(deep<.02&&worst<.35);
}

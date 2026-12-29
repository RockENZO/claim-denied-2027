#include "../Unreal/Source/Claims/Bumper.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
int main(){
    Bumper a;a.step(1,1);assert(!a.time);
    a.phase=Bumper::Driving;a.boost();a.boost();assert(a.cars[0].v.z==-9.8);
    a.cars[0].p=Bumper::prop(0);a.step(0,0);a.step(0,0);assert(a.smashed()==1);
    a.bail();for(int i=0;i<900&&a.phase!=Bumper::Done;i++)a.step(0,0);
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
    // The bill follows the body: nobody is called safe and then goes over the edge, or the reverse.
    int takes=0,over=0;double longest=0;
    for(double x=6;x<15;x+=.25)for(double v=0;v<=12;v+=1){
        Bumper r;r.phase=Bumper::Driving;
        for(int i=1;i<4;i++)r.cars[i].p={-8,0,-6.+i*5};
        r.cars[0].p={x,0,0};r.cars[0].yaw=1.5707963;r.cars[0].v={v,0,0};r.bail();
        while(r.phase!=Bumper::Done)r.step(0,0);
        Game after=r.rider;for(int i=0;i<900;i++)after.freeFall(Bumper::edge);
        assert(r.fell()==(after.body[0].y<-.5)&&!r.won()&&r.ending<8);
        takes++;over+=r.fell();longest=std::max(longest,r.ending);
    }
    assert(over>0&&over<takes);
    // Bailing out: nobody is swapped for a standing body. Joints leave the seat at a human rate and at full bone length.
    {
        Bumper r;r.phase=Bumper::Driving;for(int i=0;i<60;i++)r.step(0,1);
        auto sat=Bumper::seated(1);V hip=r.cars[0].p+r.cars[0].turned(sat[0]);r.bail();
        assert((r.rider.body[0]-hip).len()<1e-9&&r.aboard());
        auto a=r.rider.body,b=a;double jerk=0,bone=0;int seat=0;
        for(int i=0;i<60;i++){
            r.step(0,0);seat+=r.aboard();
            for(int k=0;k<11;k++){if(i>1)jerk=std::max(jerk,(r.rider.body[k]-b[k]*2+a[k]).len());}
            if(r.aboard())for(auto j:bones)if(j.a!=0||j.b<7)bone=std::max(bone,std::abs((r.rider.body[j.a]-r.rider.body[j.b]).len()-(pose[j.a]-pose[j.b]).len()));
            a=b;b=r.rider.body;
        }
        printf("Climb out: %d ticks in the seat, sharpest joint %.1f cm a tick, bones within %.1f mm\n",seat+1,jerk*100,bone*1000);
        assert(seat==37&&jerk<.10&&bone<.002);
        // A car that drops off the roof mid-climb takes nobody along for free: the body is let go at once.
        Bumper q;q.phase=Bumper::Driving;q.cars[0].p={14.9,0,0};q.cars[0].yaw=1.5707963;q.cars[0].v={14,0,0};q.bail();
        bool late=false;for(int i=0;i<30;i++){q.step(0,0);late|=q.cars[0].drop>0&&q.aboard();}
        assert(q.cars[0].drop>0&&!late);
    }
    // Nobody is snatched about: hung over the parapet a body used to be pulled back up through the deck in one tick, and
    // leaning on a car could hoist a chest on to its roof. Only blows may change a joint's speed, and never by this much.
    {
        double worst=0;int bails=0,down=0,sunk=0;
        for(double size:{.899,.96,1.,1.04,1.107})for(int at=200;at<=900;at+=20)for(int way=-1;way<=1;way++){
            Bumper r;r.rider.stature=size;r.phase=Bumper::Driving;std::array<V,11> a{},b{};int seen=0;
            for(int i=0;i<at+720&&r.phase!=Bumper::Done;i++){
                if(i==at)r.bail();
                r.step(.4*way*std::sin(i*.013),1);if(!r.bailed)continue;
                for(int k=0;k<11;k++){
                    V p=r.rider.body[k];if(seen>1)worst=std::max(worst,(p-b[k]*2+a[k]).len());
                    sunk+=p.y<-.02&&Bumper::edge-Bumper::reach(p)>.02;
                }
                a=b;b=r.rider.body;seen++;
            }
            bails+=r.bailed;down+=r.bailed&&r.fell();
        }
        printf("Bail-outs: %d, %d over the side, sharpest joint %.1f cm a tick, %d joints inside the building\n",bails,down,worst*100,sunk);
        assert(bails>200&&worst<.25&&!sunk);
    }
    // On the rim a car tips before it falls, and prompt reverse can still save it.
    int tipped=0,saved=0;double drift=0;
    for(double speed=8;speed<=20;speed+=1)for(int reverse=20;reverse<=160;reverse+=4){
        Bumper r;r.phase=Bumper::Driving;
        r.cars[0].p={9.5,0,1.8};r.cars[0].yaw=1.5707963;r.cars[0].v={speed,0,0};
        r.cars[1].p={13.4,0,1.8};r.cars[2].p={-9,0,-9};r.cars[3].p={-9,0,9};
        bool rocked=false;V before=r.cars[0].p;
        for(int i=0;i<400&&r.phase==Bumper::Driving;i++){
            r.step(0,i<reverse?1:-1);
            rocked|=r.cars[0].teeter();
            assert(r.cars[0].sway.len()<=.3401);
            drift=std::max(drift,(r.cars[0].p-before).len());before=r.cars[0].p;
        }
        tipped+=rocked;saved+=rocked&&!r.cars[0].drop;
    }
    assert(tipped>0&&saved>0&&saved<tipped&&drift<.3);
    // After the cut the other cars roll on instead of freezing, and cannot change the result.
    Bumper cut;cut.phase=Bumper::Driving;cut.time=90-dt;cut.cars[2].v={4,0,0};
    cut.step(0,0);double from=cut.cars[2].p.x;int left=cut.rivals();
    while(cut.phase!=Bumper::Done)cut.step(0,0);
    assert(cut.cars[2].p.x>from+.3&&cut.rivals()==left&&!cut.won()&&!cut.fell());
    // Rivals knock vents loose, which only pays once the player hits them.
    Bumper vents;vents.phase=Bumper::Driving;vents.cars[1].p=Bumper::prop(8);
    vents.step(0,0);assert(vents.vent[8].hit&&!vents.smashed());
    printf("Rim: %d of %d bail-outs fall, longest wait %.1f s; %d tips, %d saved\n",over,takes,longest,tipped,saved);
}

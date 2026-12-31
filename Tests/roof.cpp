#include "../Unreal/Source/Claims/Stunt.h"
#include <cassert>
#include <cstdio>
using namespace Roof;

int main(){
    V skid=groundImpact({4,-2,0},{0,1,0},.25,.5);
    assert(skid.x==2.75&&skid.y==.5);
    assert(groundImpact({.01,-.1,0},{0,1,0},.4,.5).len()==0);
    assert(groundImpact({1,2,0},{0,1,0},.4,.5).y==2);
    V n=unit({-.25,1,0}),v={2,-4,.2};
    auto bounced=groundImpact(v,n,.3,.2);
    assert(dot(n,bounced)>0&&bounced.len()<v.len());
    Crate center{},left{},right{};
    center.kick({0,0,.5},{0,0,-2});
    left.kick({-.4,0,.5},{0,0,-2});
    right.kick({.4,0,.5},{0,0,-2});
    assert(center.omega==0 && left.omega<0 && left.omega==-right.omega);
    left.rotateBox(true);right.rotateBox(false);
    assert(left.spin==-right.spin && -left.omega<right.omega);
    Game folded;
    folded.body[8]=folded.body[0];folded.prev=folded.body;
    folded.jointLimits();
    assert((folded.body[8]-folded.body[0]).len()>0);
    for(int i=0;i<11;i++)assert((folded.body[i]-folded.prev[i]).len()<1e-9);
    int wins=0, runs=0, plants=0, maxHits=0;
    double slip=0, peak=0;
    for(int launch=0;launch<=600;launch+=4)for(int steer=-1;steer<=1;steer++){
        Game g;g.phase=Game::Drive;
        int counted=0;
        for(int i=0;i<2200&&g.phase!=Game::Result;i++){
            if(i==launch){
                auto poseBefore=g.body;
                g.eject(true);
                for(int j=0;j<11;j++)assert((g.body[j]-poseBefore[j]).len()==0);
            }
            V left=g.body[8],right=g.body[10];
            bool anchored[]={g.feet[0].planted,g.feet[1].planted};
            bool moving=g.vel.len()>=2;
            g.step(i<60?steer:0,false);
            if(g.phase==Game::Drive&&moving&&g.vel.len()>=2){
                for(int k=0;k<2;k++)if(anchored[k]&&g.feet[k].planted){
                    plants++;
                    slip=std::max(slip,(g.body[8+k*2]-(k?right:left)).len());
                }
            }
            for(auto b:bones){
                auto l=(g.body[b.a]-g.body[b.b]).len();
                assert(std::isfinite(l)&&l<1);
            }
            int hit=0;
            for(auto &c:g.crates){hit+=c.hit;assert(std::isfinite(c.p.len()));}
            assert(hit==g.hits&&hit>=counted);
            counted=hit;
            peak=std::max(peak,g.impact);
        }
        assert(g.phase==Game::Result);
        if(launch==600)assert(!g.manual&&g.rebounded&&!g.won());
        if(launch==516&&steer==0)assert(g.won()&&g.rebounded);
        if(g.won())wins++;
        maxHits=std::max(maxHits,g.hits);
        runs++;
    }
    assert(plants>5000&&slip<1e-6&&wins>0&&peak<30);
    {
        // Start crouch: lower hips, chest over the handle, rear foot back; gone after the first steps.
        Game s;s.crouch();
        assert(s.lean>.79&&s.body[0].y<.87&&s.body[10].z-s.body[8].z>.35&&s.gripGap()<=0);
        s.phase=Game::Drive;
        double armError=0;
        for(int i=0;i<60;i++){
            s.step(0,false);
            for(int k:{0,1})armError=std::max({armError,
                std::abs((s.body[3+2*k]-s.body[1]).len()-(pose[3+2*k]-pose[1]).len()),
                std::abs((s.body[4+2*k]-s.body[3+2*k]).len()-(pose[4+2*k]-pose[3+2*k]).len())});
        }
        assert(s.crouchAmount==0&&s.lean>.59&&s.lean<.7);
        // Hard brake from top speed: heels forward, torso back, hands keep the bar.
        for(int i=0;i<300;i++)s.step(0,false);
        double top=s.vel.len(),from=s.cart.z,minLean=1;
        int stopTicks=0;
        for(;s.vel.len()>.01&&stopTicks<400;stopTicks++){
            s.step(0,true);
            minLean=std::min(minLean,s.lean);
            for(int k:{0,1})armError=std::max({armError,
                std::abs((s.body[3+2*k]-s.body[1]).len()-(pose[3+2*k]-pose[1]).len()),
                std::abs((s.body[4+2*k]-s.body[3+2*k]).len()-(pose[4+2*k]-pose[3+2*k]).len())});
            assert(s.gripGap()<=1e-9);
            if(s.skid>.9){
                // Low hang behind the cart with the spine at full length.
                assert(s.body[0].y<.68);
                assert(std::abs((s.body[1]-s.body[0]).len()-(pose[1]-pose[0]).len())<.03);
            }
            if(s.skid>.6)assert(s.body[8].z<s.body[0].z&&s.body[10].z<s.body[0].z);
        }
        assert(top>6.4&&minLean<.4&&armError<1e-6&&!s.braking);
        double stopDistance=from-s.cart.z;
        // Bail straight out of a skid: no launch from bone correction.
        s.step(0,true);s.eject(true);
        for(int i=0;i<1400&&s.phase!=Game::Result;i++){
            s.step(0,false);
            for(auto b:bones)assert((s.body[b.a]-s.body[b.b]).len()<1);
        }
        assert(s.phase==Game::Result&&s.impact<12);
        printf("brake: %.2f m/s to 0 in %.2f s over %.2f m, lean %.2f rad, arm bone error %.1e m, bail from rest peak %.2f m/s\n",
               top,stopTicks*dt,stopDistance,minLean,armError,s.impact);
    }
    // Scooter push: left foot fixed to the rack, right foot kicks, for every height.
    for(double size:{1.60/1.78,1.,1.97/1.78}){
        Game k;k.stature=size;k.crouch();k.phase=Game::Drive;
        int kicks=0,ground=0,ticks=0;double rack=0,held=0,step=0,arm=0;
        for(int i=0;i<470;i++){
            V foot=k.body[10],old=k.cart;bool down=k.feet[1].planted;
            k.step(0,false);
            rack=std::max(rack,(k.body[8]-k.rackFoot()).len());
            assert(!k.feet[0].planted);
            if(down&&k.feet[1].planted)held=std::max(held,(k.body[10]-foot).len());
            step=std::max(step,(k.body[10]-foot-(k.cart-old)).len());
            arm=std::max(arm,k.gripGap());
            assert(k.body[10].y>.145*size-1e-9);
            kicks+=!down&&k.feet[1].planted;ground+=k.feet[1].planted;ticks++;
        }
        printf("push %.0f cm: %d kicks, foot down %.0f%%, rack foot drift %.1e m, planted slip %.1e m, kick foot step %.3f m, hand gap %.3f\n",
               size*178,kicks,100.*ground/ticks,rack,held,step,arm);
        assert(rack<1e-9&&held<1e-9&&kicks>=5&&step<.1&&arm<=1e-9);
    }
    // Skidding on foot: the left sole braces on the cart's rear upright, the right heel stays on the roof, arms hold.
    for(double size:{1.60/1.78,1.,1.97/1.78}){
        Game k;k.stature=size;k.crouch();k.phase=Game::Drive;double gap=-9,low=9,step=0,leg=0;
        for(int i=0;i<395;i++){
            auto was=k.body[8]-k.cart;k.step(0,i>=300);
            if(i>=300)step=std::max(step,(k.body[8]-k.cart-was).len());
            gap=std::max(gap,k.gripGap());low=std::min(low,k.body[10].y);
            for(int j=0;j<2;j++)leg=std::max(leg,(k.body[8+2*j]-(k.body[0]+V{(j?.1:-.1)*size,-.09*size,0})).len()/(.79*size));
        }
        V sole=k.body[8]-k.cart;
        printf("skid %.0f cm: braced ankle %.3f %.3f %.3f, dragged ankle %.3f m up, foot step %.3f m, hand gap %.3f, leg reach %.3f\n",size*178,sole.x,sole.y,sole.z,k.body[10].y,step,gap,leg);
        assert(k.skid>.95&&k.brace()>1&&std::abs(sole.x+.265)<.02&&sole.y>.37&&sole.y<.46&&sole.z>.60&&k.body[10].y<.145*size);
        // As in the original: sat down behind the cart, back straight or past it, neck level with the bar, dragged leg out in front.
        V hip=k.body[0]-k.cart,neck=k.body[1]-k.cart;
        assert(hip.y<.6*size+.03&&neck.z>hip.z&&neck.z>1.0&&std::abs(neck.y-pose[4].y)<.22&&hip.z-(k.body[10].z-k.cart.z)>.5*size);
        assert(step<.05&&gap<=1e-9&&leg<1.09);
        // Leaning back past upright, and the dragged leg close to straight whatever the height.
        V thigh=k.body[0]+V{.1*size,-.09*size,0};double knee=2*std::asin(std::min(1.,(k.body[10]-thigh).len()/(.79*size)))*180/3.14159265;
        printf("          neck %.2f m behind the hips, dragged knee %.0f degrees\n",neck.z-hip.z,knee);
        assert(neck.z-hip.z>.05*size&&knee>132);
    }
    // Braking on foot: settles once held at a standstill, pays for the gap, and lets go again if released.
    {
        int parked=0,barred=0,top=0;
        for(int brake=300;brake<=520;brake+=2){
            Game p;p.crouch();p.phase=Game::Drive;
            for(int i=0;i<1500&&p.phase!=Game::Result;i++)p.step(0,i>=brake);
            assert(p.phase==Game::Result);
            if(!p.stopped){barred++;continue;}
            parked++;top=std::max(top,p.score());
            assert(p.time<12&&!p.hits&&p.impact==0&&p.score()==p.parkPay()&&p.score()<=Game::parkFee);
            assert(p.body[0].y>.88&&p.body[8].y<.2&&p.body[10].y<.2&&p.gripGap()<=1e-6);
        }
        assert(parked&&barred);
        Game p;p.crouch();p.phase=Game::Drive;
        for(int i=0;i<460;i++){
            bool down=i>=300&&i<440;p.step(0,down);
            assert(p.parkingCue()==down);
        }
        assert(p.phase==Game::Drive&&!p.stopped&&p.rest==0&&p.vel.len()>.5);
        printf("brake on foot: %d parked, %d hit the bar, best $%d\n",parked,barred,top);
    }
    Game g;g.phase=Game::Drive;
    for(int i=0;i<2200;i++)g.step(0,true);
    assert(g.phase==Game::Result&&!g.won());
    printf("%d runs passed, %d wins, max %d boxes, peak %.2f m/s\n",runs+1,wins,maxHits,peak);
    printf("%d full-speed planted ankle checks, max displacement %.6f m\n",plants,slip);
}

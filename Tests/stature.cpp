#include "../Unreal/Source/Claims/Canyon.h"
#include "../Unreal/Source/Claims/Tow.h"
#include "../Unreal/Source/Claims/Bumper.h"
#include "../Unreal/Source/Claims/Performer.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
static double stretch(const Game &g){
    double worst=0;
    for(auto b:bones)worst=std::max(worst,std::abs((g.body[b.a]-g.body[b.b]).len()/(g.stature*(pose[b.a]-pose[b.b]).len())-1));
    return worst;
}
int main(){
    for(double size:{1.60/1.78,1.,1.97/1.78}){
        // Cart: the grip holds and the legs reach through start, run and skid.
        double gap=-9,leg=0,slip=0,limb=0;int wins=0,hits=0;
        for(int brake=0;brake<2;brake++){
            Game g;g.stature=size;g.crouch();g.phase=Game::Drive;
            for(int i=0;i<450&&g.phase==Game::Drive;i++){
                V old[]={g.body[8],g.body[10]};bool down[]={g.feet[0].planted,g.feet[1].planted};
                g.step(0,brake&&i>300);
                gap=std::max(gap,g.gripGap());
                for(int k=0;k<2;k++){
                    double sign=k?1:-1;
                    V thigh=g.body[0]+V{sign*.1*size,-.09*size,0};
                    leg=std::max(leg,(g.body[8+2*k]-thigh).len()/(.79*size));
                    if(down[k]&&g.feet[k].planted&&g.vel.len()>=2&&!g.skid&&!g.crouchAmount)slip=std::max(slip,(g.body[8+2*k]-old[k]).len());
                }
            }
        }
        for(int launch=300;launch<=540;launch+=4){
            Game g;g.stature=size;g.crouch();g.phase=Game::Drive;
            for(int i=0;i<2200&&g.phase!=Game::Result;i++){
                if(i==launch)g.eject(true);
                g.step(0,false);
                for(auto p:g.body)assert(std::isfinite(p.len()));
            }
            assert(g.phase==Game::Result);limb=std::max(limb,stretch(g));wins+=g.won();hits=std::max(hits,g.hits);
        }
        // Downhill and sling, per balance.
        int finish[3]={},rings[3]={};double drift[3]={};
        for(int b=0;b<3;b++){
            double balance=b*.4+.1;
            for(int i=-8;i<=8;i++){
                Canyon h(false,size);h.balance=balance;
                for(int k:{8,10})assert(std::abs(h.man.body[k].y-Canyon::ground(h.man.body[k].x,h.man.body[k].z)-.15*size)<1e-8);
                h.press();
                for(int f=0;f<3600;f++){h.step(std::sin(i*h.time),0);for(auto p:h.man.body)assert(std::isfinite(p.len())&&std::abs(p.x)<=7.4);}
                assert(h.state==Canyon::Done&&h.peak<50);finish[b]+=h.win();
            }
            for(int angle:{30,38,47})for(int ticks=40;ticks<=100;ticks+=10){
                Canyon h(true,size);h.balance=balance;h.angle=angle;h.press();
                for(int t=0;t<ticks;t++)h.step(0,0);
                assert(std::abs(h.man.body[0].z-h.power*Canyon::draw)<1e-8);
                h.launch();while(h.state==Canyon::Flying)h.step(0,0);
                assert(h.flown==1&&h.hits>0);rings[b]+=h.addresses()>0;
            }
            Canyon air(true,size);air.balance=balance;air.press();for(int t=0;t<80;t++)air.step(0,0);
            air.launch();for(int f=0;f<90;f++)air.step(1,0);drift[b]=air.man.body[0].x;
        }
        assert(drift[0]<drift[1]&&drift[1]<drift[2]);
        // Tow: soles stay on the deck, the course is rideable, a spill settles intact.
        Tow t;t.man.stature=size;t.balance=.9;t.poseRider();t.jump();
        for(int i=0;i<3200&&t.phase!=Tow::Done;i++){
            for(double d:hurdles)if(d-t.distance()<=5.2&&d>t.distance())t.jump();
            double curve=sin(2*Route(t.station).angle)*(t.station<78?.50:-.50);
            t.step(std::clamp(curve-.37*t.lateral(),-1.,1.));
            if(t.phase==Tow::Ride)assert((t.man.body[8]-t.deckPoint({-.09*size,.115+.145*size,-.29*size})).len()<1e-8);
        }
        assert(t.won());
        Tow s;s.man.stature=size;s.poseRider();s.jump();for(int i=0;i<1200&&s.phase!=Tow::Done;i++){if(i==200)s.spill(true);s.step(0);}
        assert(s.phase==Tow::Done);double tow=stretch(s.man);
        Bumper c;c.rider.stature=size;c.phase=Bumper::Driving;c.bail();for(int i=0;i<240;i++)c.step(0,0);
        assert(c.phase==Bumper::Done&&c.rider.impact>0);double bail=stretch(c.rider);
        printf("%.0f cm: grip gap %.3f leg reach %.3f foot slip %.4f, cart %d/61 wins max %d boxes, limb error cart %.3f tow %.3f bail %.3f, downhill finishes %d/%d/%d, slings reaching an address %d/%d/%d, air drift %.2f/%.2f/%.2f m (balance .1/.5/.9)\n",
            size*178,gap,leg,slip,wins,hits,limb,tow,bail,finish[0],finish[1],finish[2],rings[0],rings[1],rings[2],drift[0],drift[1],drift[2]);
        assert(gap<1e-9&&leg<1.09&&slip<1e-6&&limb<.15&&tow<.15&&bail<.15&&wins>0);
    }
    // Steady performers finish more downhill runs under the same lane-holding player.
    int done[2]={};
    for(double size:{1.60/1.78,1.,1.97/1.78})for(int b=0;b<2;b++)for(int k=0;k<60;k++){
        Canyon h(false,size);h.balance=b?.9:.1;h.press();
        double gain=.4+.1*(k%6),want=-4+.8*(k/6);
        for(int f=0;f<3600&&h.state!=Canyon::Done;f++){
            double lane=want;
            for(int g=0;g<3;g++)if(h.distance<Canyon::splits[g]&&h.distance>Canyon::splits[g]-14)lane=Canyon::lane(g);
            h.step(std::clamp((lane-h.man.body[0].x)*gain,-1.,1.),0);
        }
        done[b]+=h.win();
    }
    printf("Steered downhill: %d/180 finishes at balance .1, %d/180 at .9\n",done[0],done[1]);
    assert(done[1]>done[0]);
}

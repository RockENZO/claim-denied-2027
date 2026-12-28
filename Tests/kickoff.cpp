#include "../Unreal/Source/Claims/Kickoff.h"
#include <cstdio>
#include <cassert>
using namespace Roof;
// The top of the slope: a squat on the slab, a boot in the stomach, and head first into the gravel.
int main(){
    auto err=[](const std::array<V,11> &q,double size){double e=0;for(auto j:bones)e=std::max(e,std::abs((q[j.a]-q[j.b]).len()/(size*(pose[j.a]-pose[j.b]).len())-1));return e;};
    double thin=9;for(double x=-1.2;x<=1.2;x+=.1)for(double z=-.2;z<=2.6;z+=.1)thin=std::min(thin,Canyon::slab-Canyon::ground(x,z));
    printf("Slab: at least %.2f m above the slope where they sit, %.2f m of air in front of it\n",thin,Canyon::slab-Canyon::ground(0,-1));
    assert(thin>.1&&Canyon::slab-Canyon::ground(0,-1)>.9);
    for(double size:{160/178.,1.,197/178.}){
        // Waiting on the lip: soles on the rock, nothing under it, no jumps from one tick to the next.
        Canyon h(false,size);double limb=0,low=9,jerk=0,crew=0;
        auto crewman=[&]{
            Kickoff k(h);for(auto &q:k.rest.body)low=std::min(low,q.y);
            assert(Canyon::inside(k.rest.body[0].x,k.rest.body[0].z)>.4);return k.rest.body;
        };
        auto was=crewman();
        for(int i=0;i<900;i++){
            auto before=h.man.body;h.step(0,0);limb=std::max(limb,err(h.man.body,size));
            for(int k:{8,10})assert(std::abs(h.man.body[k].y-Canyon::slab-.15*size)<1e-9&&Canyon::inside(h.man.body[k].x,h.man.body[k].z)>0);
            for(int k=0;k<11;k++)jerk=std::max(jerk,(h.man.body[k]-before[k]).len()/dt);
            auto now=crewman();for(int k=0;k<11;k++)crew=std::max(crew,(now[k]-was[k]).len()/dt);was=now;
        }
        assert(h.state==Canyon::Ready&&h.time==0&&h.clock==0&&limb<1e-6&&jerk<5&&low>0&&crew<3);
        // The boot. Nothing moves him before it lands and it stays on him until he is off.
        h.press();Canyon twin=h;double gap=0,pushed=-1;V hip=h.man.body[0];
        for(int i=0;i<400&&!h.hits;i++){
            h.step(0,0);twin.step(0,0);assert((h.man.body[2]-twin.man.body[2]).len()==0);
            auto now=crewman();for(int k=0;k<11;k++)crew=std::max(crew,(now[k]-was[k]).len()/dt);was=now;
            if(pushed<0&&(h.man.body[0]-hip).z<-.005)pushed=h.time;
            if(h.time>=Canyon::punt&&h.time<Canyon::freed-dt){
                V sole=now[10]+V{0,Canyon::slab+.02,-Kickoff::sole};gap=std::max(gap,(sole-Canyon::belly(h.man.body,size)).len());
            }
            if(h.time<Canyon::freed)limb=std::max(limb,err(h.man.body,size));
            for(auto q:h.man.body)assert(q.y>Canyon::floor(q.x,q.z)-.02);
        }
        printf("%.0f cm: shoved at %.2f s, sole within %.1f cm of his stomach, first hit part %d at %.2f s and %.1f m/s, limb error %.4f, crew limbs at most %.1f m/s, lowest %.3f\n",
            size*178,pushed,gap*100,h.hitPart,h.time,h.hitSpeed,limb,crew,low);
        assert(pushed>=Canyon::punt&&pushed<Canyon::freed&&gap<.005&&h.hitPart==2&&h.time>1.5&&h.time<2.2&&limb<.01&&crew<14);
    }
    // Leaning on the stick in the air does not save his face either.
    for(double size:{160/178.,1.,197/178.})for(double lean:{-1.,-.5,.5,1.}){Canyon h(false,size);h.press();while(!h.hits)h.step(lean,0);assert(h.hitPart==2);}
    // The camera turns with the roll, never further than it is allowed and never in a jerk.
    double widest=0,fastest=0;int marked=0,skins=0;int behind=0,loose=0;
    for(int i=-8;i<=8;i++){
        Canyon h;h.press();double was=0;
        for(int f=0;f<10800&&h.state!=Canyon::Done;f++){h.step(std::sin(i*h.time),0);widest=std::max(widest,std::abs(h.swing));fastest=std::max(fastest,std::abs(h.swing-was)/dt);was=h.swing;
            // Arms folded up behind the back: he used to finish the slope that way whenever they had been thrown over his head.
            if(!h.hits)continue;auto &q=h.man.body;V axis=unit(q[1]-q[0]),side=unit(h.man.side-axis*dot(h.man.side,axis));
            V back={side.y*axis.z-side.z*axis.y,side.z*axis.x-side.x*axis.z,side.x*axis.y-side.y*axis.x};bool tied=false;
            for(int k:{4,6}){V v=q[k]-q[1];tied|=std::abs(dot(v,side))<.17&&dot(v,axis)<.1&&dot(v,back)>.1;}
            loose++;behind+=tied;
        }
        marked+=h.grazed>0;skins+=h.grazed;
    }
    printf("Camera: at most %.0f degrees off, %.0f degrees a second; road rash on %d of 17 routes, %d lines\n",widest*57.3,fastest*57.3,marked,skins);
    printf("Arms: a hand behind the back for %.1f%% of the way down\n",100.*behind/loose);assert(behind<loose*.06);
    // No arm stays trapped: a blow can fold one back there, but he pulls it out within about a second, whatever his height.
    for(double size:{160/178.,1.,197/178.}){
        long back=0,ticks=0;int longest=0;
        for(int i=-12;i<=12;i++){
            Canyon h(false,size);h.press();int run=0;
            while(h.state!=Canyon::Done){
                h.step(i/12.,0);if(!h.hits)continue;auto &q=h.man.body;V axis=unit(q[1]-q[0]),side=unit(h.man.side-axis*dot(h.man.side,axis));
                V to={side.y*axis.z-side.z*axis.y,side.z*axis.x-side.x*axis.z,side.x*axis.y-side.y*axis.x};bool tied=false;
                for(int k:{4,6}){V v=q[k]-q[1];tied|=std::abs(dot(v,side))<.17&&dot(v,axis)<.1&&dot(v,to)>.1;}
                ticks++;back+=tied;run=tied?run+1:0;longest=std::max(longest,run);
            }
        }
        printf("Arms, %.0f cm: behind the back %.1f%% of 25 routes, never longer than %.1f s\n",size*178,100.*back/ticks,longest/120.);
        assert(back<ticks*.05&&longest<1.3*120);
    }
    assert(widest>.15&&widest<=.95&&fastest<.76&&marked>8);
}

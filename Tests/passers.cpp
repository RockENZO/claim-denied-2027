#undef NDEBUG
#include "../Unreal/Source/Claims/Passers.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
int main(){
    double sway=0,calm=0,nearest=9,lampGap=9;int dodges=0,turned=0;double walked[Passers::crowd]={};
    auto run=[&](bool night,double seconds,auto drive){
        District d;Passers s;d.distance=14;
        for(int i=0;i<seconds/dt;i++){
            auto was=s.people;drive(d,s,i*dt);double before=d.distance;s.step(d,night);
            assert(d.distance>=0&&d.distance<=150&&std::abs(d.x)<=9.5&&std::abs(d.distance-before)<.2);
            for(int k=0;k<Passers::crowd;k++){
                auto &w=s.people[k];auto &b=Passers::beats[k];
                if(b.night!=night){assert((w.p-was[k].p).len()==0);continue;}
                assert(w.state==Passers::Person::Stroll||w.state==Passers::Person::Dodge);
                double across=std::abs(w.p.x);assert(across>=Passers::kerb-1e-9&&across<=Passers::wall+1e-9&&w.p.x*b.x>0);
                walked[k]+=(w.p-was[k].p).len();turned+=w.sense!=was[k].sense;
                dodges+=w.state==Passers::Person::Dodge&&was[k].state!=w.state;
                for(int j=0;j<11;j++){double step=((w.body[j]-w.p)-(was[k].body[j]-was[k].p)).len();sway=std::max(sway,step);if(w.alarm<.001&&was[k].alarm<.001)calm=std::max(calm,step);}
                for(int j=0;j<District::lamps;j++)lampGap=std::min(lampGap,std::hypot(w.p.x-District::lampSide(j)*District::lampX,w.p.z+District::lampFirst+District::lampGap*j));
                // The cars on the forecourt.
                assert(!(w.p.x>6.7&&std::abs(-w.p.z-50)<5.8));
                if(!d.driving)nearest=std::min(nearest,std::hypot(d.x-w.p.x,-d.distance-w.p.z));
            }
        }
    };
    for(bool night:{false,true}){
        run(night,240,[](District &d,Passers&,double){d.step(0,0,dt);});                      // left alone
        run(night,60,[](District &d,Passers&,double t){d.driving=true;d.x=std::sin(t)*3.5;d.step(std::cos(t),std::fmod(t,20)<10?1:-1,dt);});
        // Straight at each of them, over and over.
        for(int who=0;who<Passers::crowd;who++)if(Passers::beats[who].night==night)
            run(night,40,[&](District &d,Passers &s,double t){
                auto &w=s.people[who];if(std::fmod(t,5)<dt){d.x=w.p.x*.55;d.distance=std::clamp(-w.p.z-5.,0.,150.);s.known=false;}
                V go=unit(V{w.p.x-d.x,0,w.p.z+d.distance});d.step(go.x,-go.z,dt);});
    }
    printf("passers: closest %.2f m, lamp post %.2f m, %d dodges, %d turns, worst joint step %.1f mm a tick, %.1f undisturbed\n",nearest,lampGap,dodges,turned,sway*1000,calm*1000);
    for(int k=0;k<Passers::crowd;k++)assert(Passers::stands(Passers::beats[k])||walked[k]>100);
    assert(nearest>Passers::reach-.08&&lampGap>.40&&dodges>=12&&turned>=20&&sway<.08&&calm<.035);
    // Same input, same street.
    auto twice=[]{District d;Passers s;for(int i=0;i<4000;i++){d.step(std::sin(i*.01),1,dt);s.step(d,true);}V sum;for(auto &w:s.people)sum=sum+w.body[4]+w.body[8];return sum;};
    V a=twice(),b=twice();assert((a-b).len()==0);
}

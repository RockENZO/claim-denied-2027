#undef NDEBUG
// Everybody on foot who can jump out of the way, in all four places: do the legs stay apart while they do it?
#include "../Unreal/Source/Claims/Tow.h"
#include "../Unreal/Source/Claims/Golf.h"
#include "../Unreal/Source/Claims/Yard.h"
#include "../Unreal/Source/Claims/Passers.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
struct Tally {
    int takes=0,ticks=0,crossed=0,shins=0;double part=9,shin=9,slip=0,snap=0;
    std::array<V,11> a{},b{};int seen=0;
    void watch(const People::Walker &w,const People::Walker &was){
        // Judged only while the scare holds them; strolling has its own recorded gait.
        if(w.state!=People::Walker::Dodge||w.alarm<.34||was.alarm<.34){seen=0;return;}
        ticks++;V f=w.body[10]-w.body[8];const double apart=dot(f,w.side);
        part=std::min(part,apart);crossed+=apart<0;
        const double gap=People::nearest(w.body[7],w.body[8],w.body[9],w.body[10]).gap;
        shin=std::min(shin,gap);shins+=gap<.10;
        for(int k=0;k<2;k++)if(w.progress>=1||w.foot!=k){V s=w.body[8+2*k]-was.body[8+2*k];slip=std::max(slip,std::hypot(s.x,s.z));}
        // Change of speed from one tick to the next, so an honest quick step does not count.
        if(seen>=2)for(int k:{7,8,9,10})snap=std::max(snap,(w.body[k]-b[k]*2+a[k]).len());
        a=b;b=w.body;seen++;
    }
    void tell(const char *name){
        printf("%-9s %4d takes, %6d ticks | ankles %+.3f m apart at worst, crossed on %5d | shins %.3f m, touching on %5d | planted slip %.4f m, sharpest leg move %.4f m a tick\n",name,takes,ticks,part,crossed,shin,shins,slip,snap);
    }
};
int main(){
    Tally kerb[2],golf[2],yard,passers;
    for(int i=0;i<Kerb::crowd;i++)for(double pace:{5.,8.,12.})for(double off:{-1.1,-.6,-.2,.2,.6,1.1})for(double skew:{-.25,0.,.25}){
        static Kerb k;k=Kerb();auto &t=kerb[Kerb::beats[i].role==Kerb::Cane];t.takes++;t.seen=0;
        Route r(k.people[i].s);V v=unit(r.forward+r.right*skew)*pace,at=k.people[i].p+r.right*off-v*2;
        for(int n=0;n<480;n++){auto was=k.people[i];at=at+v*dt;k.stroll(i,true,at,v);t.watch(k.people[i],was);}
    }
    for(int i=0;i<Golf::crowd;i++)for(double pace:{5.,8.,11.})for(double off:{-1.1,-.5,.5,1.1})for(double way:{0.,1.3,2.6,3.9,5.2}){
        static Golf g;g=Golf();g.phase=Golf::Drive;auto &t=golf[Golf::posts[i].role==People::Cane];t.takes++;t.seen=0;
        V f={std::sin(way),0,std::cos(way)},v=f*pace,at=g.people[i].p+V{f.z,0,-f.x}*off-v*2;g.vel=v;
        for(int n=0;n<480;n++){auto was=g.people[i];at=at+v*dt;g.pos=at;g.stroll(i);t.watch(g.people[i],was);}
    }
    for(int i=0;i<Yard::crowd;i++)for(double pace:{4.,8.,12.})for(double off:{-1.1,-.5,.5,1.1})for(double way:{-.6,-.3,0.,.3,.6}){
        static Yard y;y=Yard();yard.takes++;yard.seen=0;
        V f={std::sin(way),0,-std::cos(way)},v=f*pace,at=y.people[i].p+V{f.z,0,-f.x}*off;
        for(int n=0;n<480;n++){auto was=y.people[i];Yard::Threat t{at,v,std::max(0.,1.2-n*dt)};if(n*dt>2)t.at=at+V{40,0,0};y.stroll(i,&t);yard.watch(y.people[i],was);}
    }
    for(bool night:{false,true})for(int i=0;i<Passers::crowd;i++)if(Passers::beats[i].night==night)for(double pace:{3.,5.,9.})for(double off:{-1.1,-.4,.4,1.1})for(double way:{0.,1.57,3.14}){
        static Passers s;s=Passers();passers.takes++;passers.seen=0;const bool driving=pace>8;
        V f=driving?V{0,0,way>1?1.:-1.}:V{std::sin(way),0,-std::cos(way)},v=f*pace,at=s.people[i].p+V{f.z,0,-f.x}*off-v*.9;
        if(driving)at.x=std::copysign(4.4,s.people[i].p.x);
        for(int n=0;n<480;n++){auto was=s.people[i];at=at+v*dt;s.walk(i,at,v,driving);passers.watch(s.people[i],was);}
    }
    kerb[0].tell("street");kerb[1].tell("canes");golf[0].tell("golf");golf[1].tell("golf cane");yard.tell("yard");passers.tell("district");
    // Shins thinner than 10 cm between centres would be drawn through each other.
    for(auto *t:{&kerb[0],&golf[0],&yard,&passers})assert(t->ticks>10000&&!t->crossed&&!t->shins&&t->part>.02&&t->slip<.035&&t->snap<.10);
    for(auto *t:{&kerb[1],&golf[1]})assert(t->ticks>1000&&t->crossed*1000<t->ticks&&t->shin>.07&&t->slip<.002&&t->snap<.04);
}

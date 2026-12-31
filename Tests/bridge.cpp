// The plank bridge, the boulders and the black ship of the golf course (GOLF-11).
#include "../Unreal/Source/Claims/Golf.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
// A drive with nobody about and nothing left to run into but the ground and what is under test.
static Golf start(V p){
    Golf g;g.phase=Golf::Drive;g.pos=p;g.pos.y=Golf::ground(p);
    for(auto &w:g.people)w.p=w.home={60,Golf::height({60,0,60}),60};
    g.broken=511;g.smashed=((1u<<Golf::setCount)-1)<<3;g.seat();return g;
}
static void head(Golf &g,V d,double pace){g.yaw=g.cam=std::atan2(d.x,-d.z);g.vel=d*pace;g.seat();}
static void crossings(){
    int crossed=0,runs=0;double off=0,flight=0,step=0;
    for(double pace:{4.,8.,12.})for(int way:{-1,1})for(double lane:{-.5,0.,.5}){
        V from=Golf::bridgeWorld({lane,0,way*7.5}),to=Golf::bridgeWorld({lane,0,-way*7.5}),d=unit(to-from);auto g=start(from);head(g,d,pace);
        bool over=false;double was=g.pos.y;runs++;
        for(int i=0;i<900&&g.phase==Golf::Drive&&dot(g.pos-from,d)<15;i++){
            g.step(0,.35);step=std::max(step,std::abs(g.pos.y-was));was=g.pos.y;flight=std::max(flight,g.air);
            if(Golf::spans(g.pos)){over=true;off=std::max(off,std::abs(g.pos.y-Golf::bridgeTop));assert(g.wet==0);}
        }
        crossed+=over&&dot(g.pos-from,d)>=15;
    }
    printf("Bridge: %d of %d crossings, cart at most %.3f m off the planks, %.3f m a tick up or down, longest hop %.2f s\n",crossed,runs,off,step,flight);
    assert(crossed==runs&&off<.06&&step<.06&&flight<.24);
}
static void overTheSide(){
    int wet=0,falls=0;double leant=0,step=0;
    for(double pace:{1.5,4.,8.})for(int side:{-1,1})for(double at:{-2.,0.,2.}){
        V d=unit(Golf::bridgeWorld({double(side),0,0})-Golf::bridgeWorld({}));auto g=start(Golf::bridgeWorld({0,0,at}));
        head(g,d,pace);double yaw=g.yaw-side*.5;head(g,{std::sin(yaw),0,-std::cos(yaw)},pace);
        falls++;double inside=0;V was=g.pos;
        for(int i=0;i<480;i++){
            g.step(0,i<160?.4:0);V q=Golf::bridgeLocal(g.pos);step=std::max(step,(g.pos-was).len()-g.vel.len()*dt);was=g.pos;leant=std::max(leant,std::abs(g.bank));
            if(i>300&&g.pos.y<Golf::bridgeTop-.3&&std::abs(q.z)<Golf::bridgeLong)inside=std::max(inside,Golf::bridgeWide+.75-std::abs(q.x));
        }
        wet+=g.wet>0;assert(inside<.02&&!(Golf::spans(g.pos)&&g.pos.y<Golf::bridgeTop-.3));
    }
    printf("Off the side: %d of %d in the water, leant %.2f rad, eased aside at most %.3f m a tick\n",wet,falls,leant,step);
    assert(wet>=falls-4&&step<.05);
    double held=1e9;int stopped=0,rams=0;
    for(double pace:{1.,3.,6.,10.})for(int side:{-1,1})for(double at:{-1.5,0.,1.5}){
        V d=unit(Golf::bridgeWorld({-double(side),0,0})-Golf::bridgeWorld({}));auto g=start(Golf::bridgeWorld({side*6.,0,at}));head(g,d,pace);
        rams++;double x=9;for(int i=0;i<300;i++){g.step(0,.6);V q=Golf::bridgeLocal(g.pos);if(std::abs(q.z)<Golf::bridgeLong)x=std::min(x,q.x*side);}
        held=std::min(held,x);stopped+=x>Golf::bridgeWide;
    }
    printf("From the creek: %d of %d carts stopped, middle never closer than %.2f m\n",stopped,rams,held);
    assert(stopped==rams&&held>Golf::bridgeWide+.7);
}
// How deep a joint's middle gets into any of them.
static void thrown(){
    double deep=0;int touched=0,throws=0,rest=0;
    std::vector<V> aims={Golf::bridge};for(auto &k:Golf::rocks)aims.push_back({k.x,0,k.z});aims.push_back(Golf::ship);const int ship=int(aims.size())-1;
    for(int a=0;a<=ship;a++)for(int k=0;k<24;k++){
        double turn=k*M_PI/6;V at=aims[a],from=at+V{std::cos(turn),0,std::sin(turn)}*5.5;
        if(a==ship)from={at.x-7+k*.6,0,at.z+6.5};else if(a>2)from={at.x+6,0,at.z-3+k*.25};
        auto g=start({0,0,55});g.bail();V aim=at-from;if(a==ship)aim.x=0;aim.y=0;V v=unit(aim)*(k<12?7:13)+V{0,k%2?3.:1.,0};
        V hip=g.man.body[0],to={from.x,(a==ship?Golf::shipBase()+1:std::max(-.2,Golf::height(from)))+1.1+(a&&k%3==0?2.:0),from.z};
        for(int i=0;i<11;i++){g.man.body[i]=g.man.body[i]-hip+to;g.man.prev[i]=g.man.body[i]-v*dt;}
        g.pos={-60,Golf::height({-60,0,60}),60};g.vel={};bool hit=false;throws++;
        while(g.phase!=Golf::Done){
            g.step(0,0);
            for(V p:g.man.body){
                V q=Golf::bridgeLocal(p);
                if(Golf::spans(p)){hit=true;deep=std::max(deep,std::min(Golf::bridgeTop-p.y,Golf::bridgeWide-std::abs(q.x)));}
                for(auto &r:Golf::rocks){V d=p-Golf::rockBase(r);double in=std::sqrt(d.x*d.x/(r.hx*r.hx)+d.y*d.y/(r.hy*r.hy)+d.z*d.z/(r.hz*r.hz));hit|=in<1.2;if(in<1)deep=std::max(deep,(1-in)*std::min({r.hx,r.hy,r.hz}));}
                double u=(p.x-Golf::ship.x)/Golf::shipLong;
                if(std::abs(u)<1){double w=Golf::shipBeam*Golf::hull(u)-std::abs(p.z-Golf::ship.z),h=Golf::shipBase()+Golf::rail(u)-p.y;hit|=w>-.3&&h>-.3;deep=std::max(deep,std::min(w,h));}
            }
        }
        touched+=hit;V p=g.man.body[0];rest+=Golf::spans(p)&&p.y>Golf::bridgeTop;
    }
    printf("Thrown at the bridge, boulders and ship: %d of %d touched, %d came to rest on the planks, joints at most %.3f m inside\n",touched,throws,rest,deep);
    assert(touched>throws/2&&deep<.02);
}
static void boulders(){
    double near=9;for(int k=0;k<2;k++)for(int i=0;i<16;i++){
        auto &r=Golf::rocks[k];double turn=i*M_PI/8;V d{std::cos(turn),0,std::sin(turn)};auto g=start(V{r.x,0,r.z}-d*6);head(g,d,9);
        for(int j=0;j<240;j++){g.step(0,1);if(g.phase!=Golf::Drive)break;V away=g.pos-V{r.x,0,r.z};away.y=0;double l=away.len();near=std::min(near,l-Golf::girth(r,unit(away)));}
    }
    printf("Boulders: cart's middle never within %.2f m of the stone\n",near);assert(near>.7);
}
// Staff left on the wrong side of the bridge find their way home round it or over it.
static void walkers(){
    int home=0,sent=0;double climb=0;
    for(double z:{-3.,-1.,1.,3.})for(int side:{-1,1}){
        auto g=start({0,0,60});auto &w=g.people[1];w.p=Golf::bridgeWorld({side*4.,0,z});w.home=Golf::bridgeWorld({-side*5.,0,z*.5});sent++;double was=Golf::ground(w.p);
        for(int i=0;i<5000;i++){g.step(0,0);climb=std::max(climb,std::abs(w.p.y-was));was=w.p.y;}
        V d=w.p-w.home;d.y=0;home+=d.len()<.3;
    }
    printf("Round the bridge: %d of %d home, steepest step %.2f m\n",home,sent,climb);assert(home==sent&&climb<.3);
}
int main(){
    crossings();overTheSide();thrown();boulders();walkers();
    for(auto &k:Golf::rocks){for(V t:Golf::trees)assert(std::hypot(t.x-k.x,t.z-k.z)>k.hx+1);for(V t:Golf::holes)assert(std::hypot(t.x-k.x,t.z-k.z)>k.hx+6);}
    // The cutting only ever takes turf away, and leaves the ramp alone.
    for(double z=1;z<14;z+=.5)for(double x=-3;x<=3;x+=.5)assert(Golf::cutting({x,0,z},2)>1.9);
    for(double u=-1.6;u<=1.6;u+=.2)for(int s:{-1,1}){double gap=Golf::bridgeTop-Golf::height(Golf::bridgeWorld({u,0,s*(Golf::bridgeLong+.02)}));assert(gap>-.05&&gap<.12);}
}

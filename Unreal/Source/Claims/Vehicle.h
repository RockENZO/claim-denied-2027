#pragma once
#include "Stunt.h"
#include <algorithm>
#include <array>
namespace Roof {
// What a blow does to a car: momentum, rocking on the springs, dents, and a driver who stops to look.
struct Chassis {
    struct Dent {V at;double deep=0;};        // forward, up, right of the car's centre on the ground
    double v=0,mass=1250,roll=0,rollRate=0,pitch=0,pitchRate=0,heave=0,heaveRate=0,shock=0,wait=0,horn=-9;
    int dents=0;bool struck=false;
    std::array<Dent,5> dent{};
    // A rigid body on the ground: centre p, heading yaw (forward is -z at 0, +x at a quarter turn),
    // forward speed v, sideways speed slip and yaw rate w. spread: squared radius of gyration about the centre.
    V p{};double yaw=0,w=0,slip=0,spread=1;
    V forward()const{return {std::sin(yaw),0,-std::cos(yaw)};}
    V right()const{return {std::cos(yaw),0,std::sin(yaw)};}
    V velocity()const{return forward()*v+right()*slip;}
    // Velocity of the bodywork at r from the centre.
    V motion(V r)const{return velocity()+V{-w*r.z,0,w*r.x};}
    double inertia()const{return mass*spread;}
    // Impulse J (kg m/s) at r from the centre: momentum and spin.
    void impulse(V r,V J){
        V f=forward(),s=right();
        v+=dot(J,f)/mass;slip+=dot(J,s)/mass;w+=(r.x*J.z-r.z*J.x)/inertia();
    }
    // Coast for h seconds. Turning keeps the world velocity, so a spun car slides until its tyres catch it.
    void move(double h){
        V vel=velocity();p=p+vel*h;
        if(w!=0){yaw+=w*h;v=dot(vel,forward());slip=dot(vel,right());}
    }
    // Tyres: sideways sliding and spin die out against the road; a driver steers back to the lane.
    // laneYaw and offset (metres to the right of the lane) only matter when steering.
    void tyres(double grip,bool steering,double laneYaw,double offset){
        double drop=std::min(std::abs(slip),grip*dt);slip-=std::copysign(drop,slip);
        double want=0;
        if(steering&&v>1){
            double error=std::remainder(yaw-laneYaw,6.283185307179586);
            if(std::abs(error)>1e-6||std::abs(offset)>1e-3||w!=0)want=std::clamp(-(error+std::atan(offset*.22))*1.4,-.45,.45)*std::min(1.,v/4);
        }
        // Rolling tyres turn the car only as fast as it moves; locked or sliding ones scrub the spin away.
        double turn=steering&&v>1?2.4:3.2;
        w+=std::clamp(want-w,-turn*dt,turn*dt);
        if(std::abs(w)<1e-9&&want==0)w=0;
    }
    // push: velocity the car gains, in its own axes. blow: velocity change of the body part, m/s.
    // Momentum is the caller's job (impulse); this rocks the springs and dents the panels.
    void take(V at,V push,double blow,bool soft){
        rollRate+=push.z*1.5;pitchRate-=push.x*.55;heaveRate+=push.y*1.3;
        if(blow>1.5){shock=std::max(shock,blow);if(!soft)struck=true;}
        if(blow>5&&!soft)bend(at,std::min(.22,blow*.012));
    }
    void bend(V at,double deep){
        for(int k=0;k<dents;k++)if((dent[k].at-at).len()<.5){dent[k].deep=std::max(dent[k].deep,deep);return;}
        if(dents<int(dent.size()))dent[dents++]={at,deep};
    }
    void settle(){
        rollRate+=(-95*roll-5.5*rollRate)*dt;roll=std::clamp(roll+rollRate*dt,-.16,.16);
        pitchRate+=(-110*pitch-7*pitchRate)*dt;pitch=std::clamp(pitch+pitchRate*dt,-.09,.09);
        heaveRate+=(-150*heave-9*heaveRate)*dt;heave=std::clamp(heave+heaveRate*dt,-.16,.12);
    }
};
// The fleet. Half width without mirrors, height of the body below the glass, roof height, half length.
enum Model {Pickup,SedanA,SedanB,Wagon,Hatch,Taxi,Van,ModelCount};
struct Shape {double wide,waist,roof,half,mass,cabin,cabinAt;};
inline const Shape& shape(int model){
    static constexpr Shape table[]={{.88,1.00,1.74,2.47,1750,.78,.29},{.93,.96,1.54,2.40,1600,1.20,-.21},{.83,.86,1.36,2.22,1250,1.02,-.12},
        {.85,.90,1.42,2.32,1400,1.52,-.62},{.80,.92,1.38,1.95,950,1.05,-.32},{.84,.95,1.48,2.27,1350,1.02,-.16},{.94,1.15,2.08,2.42,1900,1.75,-.50}};
    return table[model];
}
inline double spread(const Shape &s){return (4*s.half*s.half+4*s.wide*s.wide)/12;}
// Two footprints on flat ground: centre, forward, half length and half width.
struct Footprint {V c,f;double half,wide;};
inline V cornerOf(const Footprint &a,int k){V s={-a.f.z,0,a.f.x};return a.c+a.f*(k&1?a.half:-a.half)+s*(k&2?a.wide:-a.wide);}
// Separating axes. n points from a to b; point is where they touch.
inline bool overlap(const Footprint &a,const Footprint &b,V &n,double &depth,V &point){
    V sa={-a.f.z,0,a.f.x},sb={-b.f.z,0,b.f.x},d=b.c-a.c;d.y=0;
    const V axes[]={a.f,sa,b.f,sb};depth=1e9;int best=0;
    for(int k=0;k<4;k++){
        V l=axes[k];
        double ra=a.half*std::abs(dot(a.f,l))+a.wide*std::abs(dot(sa,l)),rb=b.half*std::abs(dot(b.f,l))+b.wide*std::abs(dot(sb,l));
        double o=ra+rb-std::abs(dot(d,l));if(o<=0)return false;
        if(o<depth){depth=o;best=k;n=dot(d,l)<0?l*-1.:l;}
    }
    // The deepest corner of the other box, averaged over a flat edge.
    const Footprint &other=best<2?b:a;double sign=best<2?1:-1,low=1e9;
    for(int k=0;k<4;k++)low=std::min(low,sign*dot(cornerOf(other,k),n));
    V sum{};int count=0;
    for(int k=0;k<4;k++){V q=cornerOf(other,k);if(sign*dot(q,n)<low+.06){sum=sum+q;count++;}}
    point=sum*(1./count);point.y=0;
    return true;
}
// Car against car (or a fixed block when b is null). Returns the closing speed along the normal, m/s.
inline double crash(Chassis &a,const Footprint &fa,Chassis *b,const Footprint &fb,V &n,V &point){
    double depth;if(!overlap(fa,fb,n,depth,point))return 0;
    double ia=1/a.mass,ib=b?1/b->mass:0,ja=1/a.inertia(),jb=b?1/b->inertia():0;
    // Push apart in proportion to how easily each one moves, then work at one shared point.
    double share=ia/(ia+ib);
    a.p=a.p-n*(depth*share);if(b)b->p=b->p+n*(depth*(1-share));
    V ra=point-a.p,rb=b?point-b->p:V{};ra.y=rb.y=0;
    V rel=(b?b->motion(rb):V{})-a.motion(ra);double closing=-dot(rel,n);
    if(closing<=0)return 0;
    auto cross=[](V r,V q){return r.x*q.z-r.z*q.x;};
    double ca=cross(ra,n),cb=cross(rb,n);
    double j=(1+.18)*closing/(ia+ib+ca*ca*ja+cb*cb*jb);
    a.impulse(ra,n*-j);if(b)b->impulse(rb,n*j);
    // Scraping: sheet metal on sheet metal, a third of the normal blow at most.
    rel=(b?b->motion(rb):V{})-a.motion(ra);V t=rel-n*dot(rel,n);double slide=t.len();
    if(slide>1e-6){
        t=t*(1/slide);double ta=cross(ra,t),tb=cross(rb,t);
        double k=std::min(.35*j,slide/(ia+ib+ta*ta*ja+tb*tb*jb));
        a.impulse(ra,t*k);if(b)b->impulse(rb,t*-k);
    }
    return closing;
}
}

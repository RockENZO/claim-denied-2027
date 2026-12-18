#pragma once
#include "Stunt.h"
namespace Roof {
struct Boulder {double x,d,r;};
constexpr Boulder rocks[]={
    {-3,8,1.4},{2,13,1.3},{-.5,19,.82},{5,24,2},{-5,27,1.9},
    {1,34,1.6},{-3,39,1.2},{4,44,1.4},{-5,53,2},{2,57,1.2},
    {-1,63,.9},{5,72,2},{-4,77,1.55},{.6,83,1.3},{-6,92,1.9},
    {4,98,1.6},{-2,104,1.15},{2,112,1.2},{-5,117,1.7}
};
struct Canyon {
    enum State{Ready,Charging,Flying,Done} state=Ready;
    bool sling=false;
    static constexpr double finish=124;
    double time=0, power=0, angle=38, distance=0, last=-9, abrasion=0, peak=0;
    int zone=-1, streak=0, best=0, base=0, bonus=0, style=0, hits=0, targets=0;
    double stamp[6]={-9,-9,-9,-9,-9,-9};
    Game man;
    double balance=.5;   // performer trait: steady people steer their tumble better
    double control()const{return .75+.5*balance;}
    static constexpr double splits[]={22,60,101};
    static constexpr int parcelCount=15;
    int gateMask=0,gates=0, parcels=0, lastExtra=0;
    double extraAt=-10;
    static constexpr int gateFee=300,parcelFee=300,ringFee=600,comboFee=80,abrasionFee=4;
    int extra()const{return (sling?parcels*parcelFee:gates*gateFee);}
    std::array<Crate,parcelCount> freight{};
    static V drop(int index){
        int row=index/5;
        double x=(index%5-2)*1.18+(row==0?0:row==1?2.5:-2.5);
        double z=-26.-row*7.;
        return {x,ground(x,z,true)+.5,z};
    }
    static double lane(int i){return i==1?3.4:-3.4;}
    // Keep the precise joints in replay snapshots, separate from six scoring zones.
    int hitPart=-1, previousPart=-1, peakPart=-1;
    V hitLocation{},hitVelocity{};
    double hitSpeed=0;
    // Pinned against the uphill face of a boulder: how long, and which way round it.
    double pinned=0,around=0;V anchor{};
    double slip()const{return std::clamp((pinned-.7)/.8,0.,1.);}
    // The player picks the side. Without input, or where the valley wall closes the gap, take the open one.
    double wayRound(double steer)const{
        V hip=man.body[0];const Boulder *rock=nullptr;double near=1.2*man.stature;
        for(auto &b:rocks){
            double ahead=b.d+hip.z,gap=(hip-center(b)).len()-b.r;
            if(ahead>-.3*b.r&&gap<near){near=gap;rock=&b;}
        }
        if(!rock)return std::abs(steer)>.3?std::copysign(1.,steer):0;
        for(double side:{-1.,1.})if(6.4-(side*rock->x+rock->r)<.5)return -side;
        if(std::abs(steer)>.3)return std::copysign(1.,steer);
        return hip.x>=rock->x?1:-1;
    }
    static double ground(double x,double z,bool flat=false){
        if(flat)return -.012*std::min(81.,x*x)+.11*std::sin(z*.24);
        double d=-z;
        double edge=std::max(0.,std::abs(x)-6.);
        // A raised sandstone spine splits the slope into two playable channels.
        double ridge=0;
        for(double at:splits)if(std::abs(d-at)<8&&std::abs(x)<2.7){
            double u=(d-at)/8,v=x/2.7;
            ridge=1.45*std::pow((1-u*u)*(1-v*v),2);
        }
        return ridge-.57*d+.5*std::sin(d*.45+x*.18)+.19*std::sin(d*1.15-x*.34)
            +.28*std::cos(x*.85+d*.18)+.12*edge*edge;
    }
    static V center(Boulder b){return {b.x,ground(b.x,-b.d)+.08,-b.d};}
    static V ring(int i){return {i==0?-1.:i==1?1.3:0.,i==0?4.7:i==1?6.:3.8,-7.-i*7.};}
    // Standing start: feet under the hips, everything scaled to the performer's height.
    V start(int i)const{return (pose[i]-V{0,0,1.26})*man.stature+V{0,.32,0};}
    explicit Canyon(bool launch=false,double stature=1):sling(launch){
        man.stature=stature;
        for(int i=0;i<11;i++)man.body[i]=start(i);
        if(!sling)for(int i:{8,10}){
            V &ankle=man.body[i];
            double dy=ground(ankle.x,ankle.z)+.15*stature-ankle.y;
            ankle.y+=dy;
            man.body[i-1].y+=dy*.5;
        }
        if(sling)for(int i=0;i<parcelCount;i++)freight[i].p=drop(i);
        man.phase=Game::Fall;
    }
    int score()const{return base+bonus+style+extra()+int(abrasion*abrasionFee);}
    int rings()const{return (targets&1)+((targets>>1)&1)+((targets>>2)&1);}
    bool win()const{return sling?rings()>=2:distance>=finish;}
    void press(){if(state==Ready){if(sling)state=Charging;else launch();}}
    void launch(){
        if(state!=(sling?Charging:Ready))return;
        state=Flying;
        double a=angle*.01745329252, s=8+power*11;
        for(int i=0;i<11;i++){
            V velocity=sling?V{0,s*std::sin(a),-s*std::cos(a)}:V{0,1.65,-4.8};
            velocity.z-=(pose[i].y-.9)*(sling?.65:3.7);
            man.prev[i]=man.body[i]-velocity*dt;
        }
        time=0;
    }
    void award(int part,double speed){
        int id=part<=2?part:part<=4?3:part<=6?4:5;
        if(speed<1.38||time-last<.14||time-stamp[id]<.51)return;
        streak=time-last<1.7?streak+1:1;
        previousPart=streak>1?hitPart:-1;
        hitPart=part;
        if(speed>peak)peakPart=part;
        hitLocation=man.body[part];
        hitSpeed=speed;hitVelocity=(hitLocation-man.prev[part])*(1./dt);
        last=stamp[id]=time;zone=id;
        best=std::max(best,streak);hits++;
        base+=int(speed*speed*1.5)+10;
        if(streak%5==0)bonus+=comboFee;
        peak=std::max(peak,speed);
    }
    void delivery(){
        for(auto &box:freight){
            if(!box.hit){
                if(std::abs(box.p.z-man.body[0].z)>2.6)continue;
                for(int j=0;j<11;j++){
                    V &p=man.body[j],v=(p-man.prev[j])*(1/dt);
                    V d=p-box.p;
                    auto gap=[](double x){return x-std::clamp(x,-.5,.5);};
                    V normal={gap(d.x),gap(d.y),gap(d.z)};
                    double radius=man.stature*(j==2?.22:j<2?.18:.105);
                    if(normal.len()>radius)continue;
                    normal=unit(normal);
                    double closing=-dot(v,normal);
                    if(closing<.65)continue;
                    // Lightweight breakaway parcels. Transfer the impulse once.
                    V impulse=normal*(closing*.82);
                    box.hit=true;box.kick(p,impulse*(-1));
                    man.prev[j]=p-(v+impulse*.22)*dt;
                    parcels++;extraAt=time;lastExtra=parcelFee;
                    break;
                }
            }
            if(!box.hit)continue;
            box.v.y-=gravity*dt;box.p=box.p+box.v*dt;
            double floor=ground(box.p.x,box.p.z,true)+.5;
            if(box.p.y<floor){
                box.p.y=floor;
                auto n=unit({std::abs(box.p.x)<9?.024*box.p.x:0.,1,-.0264*std::cos(.24*box.p.z)});
                box.v=groundImpact(box.v,n,.24,.52);
            }
            box.rotateBox(box.p.y<=floor);
        }
    }
    void step(double steer,double pitch){
        if(state==Done)return;
        if(state==Charging||state==Ready){
            if(sling)angle=std::clamp(angle+pitch*dt*42.,18.,65.);
            if(state==Charging){
                time+=dt;power=.5-.5*std::cos(time*3.);
                // Pull the sling and hips back together while leaving the release angle controllable.
                for(int i=0;i<11;i++){
                    double bend=i>=7?.06:.18;
                    man.body[i]=start(i)+V{0,-bend*power,power*1.15};
                }
            }
            return;
        }
        time+=dt;
        auto &p=man.body,&old=man.prev;
        double before=-p[0].z;
        if(!sling){
            // Judge by ground covered: contact solving leaves a resting body with a nonzero step.
            if((p[0]-anchor).len()>.45){anchor=p[0];pinned*=.6;}
            else pinned=std::min(2.,pinned+dt);
            if(pinned<=.7||std::abs(steer)>.3)around=wayRound(steer);
        }
        double loose=sling?0:slip();
        for(int i=0;i<11;i++){
            V v=(p[i]-old[i])*(sling?.9998:.9984);
            old[i]=p[i];
            // Bias the shoulders more than the feet so tilt also rolls the body.
            double lateral=steer*control()*(sling?5.5:6.)*(i==2?1.9:i>=7?.6:1);
            lateral+=around*loose*7.;
            if(std::abs(p[i].x)>5.6)lateral-=std::copysign(14.*(std::abs(p[i].x)-5.6),p[i].x);
            p[i]=p[i]+v+V{lateral,-gravity,0}*(dt*dt);
        }
        double speed=0,slide=0;
        int part=0;
        for(int pass=0;pass<6;pass++){
            for(auto j:bones)man.constrain(j,1);
            for(auto j:braces)man.constrain(j,.21);
            man.jointLimits();
            if(pass==0)man.torsoContacts();
            man.limbContacts();
            for(int i=0;i<11;i++){
                V &q=p[i];
                double r=man.stature*(i==2?.22:i<2?.18:.105);
                auto contact=[&](V n,double depth,double bounce){
                    if(depth<=0)return;
                    V v=q-old[i];
                    double inward=std::max(0.,-dot(v,n));
                    if(inward/dt>speed){part=i;speed=inward/dt;}
                    V tangent=v+n*inward;
                    slide=std::max(slide,tangent.len());
                    q=q+n*depth;
                    old[i]=q-(tangent*(1-(1-.85*loose)*std::min(.17,inward*.21/(1e-6+tangent.len())))+n*(bounce*inward));
                };
                double edge=7.35-r;
                if(std::abs(q.x)>edge)contact({q.x>0?-1.:1.,0,0},std::abs(q.x)-edge,.5);
                double h=ground(q.x,q.z,sling);
                if(q.y<h+r*1.8){
                    V n=unit({(h-ground(q.x+.02,q.z,sling))*50,1,(h-ground(q.x,q.z+.02,sling))*50});
                    contact(n,r-(q.y-h)*n.y,.34);
                }
                if(!sling)for(auto b:rocks){
                    if(std::abs(q.z+b.d)>b.r+r)continue;
                    V d=q-center(b);contact(unit(d),r+b.r-d.len(),.55);
                }
            }
        }
        man.trackRoll();
        abrasion+=slide;
        award(part,speed);
        distance=std::max(distance,-p[0].z);
        if(time-last>1.7)streak=0;
        if(sling){
            for(int i=0;i<3;i++){
                V c=ring(i),d=p[0]-c;
                if(before< -c.z&&-p[0].z>=-c.z&&d.x*d.x+d.y*d.y<1.85*1.85){
                    targets|=1<<i;style+=ringFee;
                }
            }
            delivery();
            if(time>=5.5)state=Done;
        }else{
            for(int i=0;i<3;i++)if(distance>=splits[i]&&before<splits[i]&&-p[0].z>=splits[i]&&
                !(gateMask&(1<<i))&&std::abs(p[0].x-lane(i))<2.1){
                gateMask|=1<<i;gates++;extraAt=time;lastExtra=gateFee;
            }
            if(distance>=finish){style=200+int((30-time)*20);state=Done;}
            if(time>=30.-1e-8)state=Done;
        }
    }
};
}

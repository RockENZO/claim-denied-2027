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
    // Sling stroke: the pouch pushes the hips from the draw to the release point, so speed builds over about 0.2 s.
    double stroke=0,throwTime=0,flightPitch=0;
    V muzzle{},exitSpeed{};
    bool cradled()const{return sling&&state==Flying&&stroke<1;}
    double footing()const{return ground(0,0,true)+.13*man.stature;}
    // Middle joint of a two-bone limb, bent toward a hint. The end is pulled in if it is out of reach.
    V hinge(V root,V &end,double upper,double lower,V hint)const{
        upper*=man.stature;lower*=man.stature;
        V d=end-root;double reach=d.len(),most=(upper+lower)*.995;
        if(reach>most){d=d*(most/reach);end=root+d;reach=most;}
        V along=unit(d);double a=(upper*upper-lower*lower+reach*reach)/(2*reach);
        V bend=unit(hint-along*dot(hint,along));
        return root+along*a+bend*std::sqrt(std::max(0.,upper*upper-a*a));
    }
    static double limb(int a,int b){return (pose[a]-pose[b]).len();}
    // Leaning back into the drawn pouch, hands on its ends, heels braced on the lawn.
    std::array<V,11> seat(double pull)const{
        double size=man.stature;std::array<V,11> q;
        double lean=-.10+.52*pull;
        V hip={0,footing()+(.76-.17*pull)*size,pull*1.15};
        V up={0,std::cos(lean),std::sin(lean)};
        q[0]=hip;q[1]=hip+up*(limb(0,1)*size);
        double nod=lean-.30-.25*pull;
        q[2]=q[1]+V{0,std::cos(nod),std::sin(nod)}*(limb(1,2)*size);
        for(int k=0;k<2;k++){
            double sign=k?1:-1;
            V hand=hip+V{sign*.36,.10,.02}*size;
            q[3+2*k]=hinge(q[1],hand,limb(1,3),limb(3,4),{sign*1.,-.1,.25});q[4+2*k]=hand;
            V foot={sign*.15*size,footing(),pull*.62+(k?-.10:.06)*size};
            q[7+2*k]=hinge(hip,foot,limb(0,7+2*k),limb(7+2*k,8+2*k),{sign*.25,.1,-1});q[8+2*k]=foot;
        }
        return q;
    }
    // Thrown off the pouch: chest first, arms reaching, legs trailing. `pitch` is the trunk's lean from upright.
    std::array<V,11> thrown(V hip,double pitch)const{
        double size=man.stature;std::array<V,11> q;
        V up={0,std::cos(pitch),-std::sin(pitch)},front={0,-std::sin(pitch),-std::cos(pitch)};
        auto at=[&](double x,double u,double f){return (V{x,0,0}+up*u+front*f)*size;};
        q[0]=hip;q[1]=hip+up*(limb(0,1)*size);
        q[2]=q[1]+unit(at(0,1,.12))*(limb(1,2)*size);
        for(int k=0;k<2;k++){
            double sign=k?1:-1;
            V hand=q[1]+at(sign*.46,k?.26:.12,k?.30:.36);
            q[3+2*k]=hinge(q[1],hand,limb(1,3),limb(3,4),V{sign,0,0}-front*.3);q[4+2*k]=hand;
            V foot=hip+at(sign*.17,k?-.80:-.70,k?-.12:-.26);
            q[7+2*k]=hinge(hip,foot,limb(0,7+2*k),limb(7+2*k,8+2*k),front+V{sign*.2,0,0});q[8+2*k]=foot;
        }
        return q;
    }
    struct Hold{int a,b;double length;};
    std::array<Hold,16> tone{};
    void brace(){
        static constexpr int pairs[16][2]={{0,2},{3,5},{7,9},{1,7},{1,9},{1,8},{1,10},{0,8},{0,10},{8,10},{1,4},{1,6},{0,4},{0,6},{2,8},{2,10}};
        auto shape=thrown({},.55);
        for(int i=0;i<16;i++)tone[i]={pairs[i][0],pairs[i][1],(shape[pairs[i][0]]-shape[pairs[i][1]]).len()};
    }
    void settle(){
        // The pouch holds the hips. The rest of the body follows on fixed-length bones.
        V hip=man.body[0];
        for(int k=0;k<12;k++)for(auto j:bones){
            man.constrain(j,1);
            V off=hip-man.body[0];
            if(j.a==0){man.body[0]=hip;man.body[j.b]=man.body[j.b]+off;}
        }
    }
    explicit Canyon(bool launch=false,double stature=1):sling(launch){
        man.stature=stature;
        for(int i=0;i<11;i++)man.body[i]=start(i);
        if(sling){man.body=seat(0);man.side={1,0,0};}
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
        if(sling){
            double a=angle*.01745329252, s=8+power*11;
            // Leave the pouch on the arc that this draw and angle have always given.
            V v={0,s*std::sin(a),-s*std::cos(a)},from=start(0)+V{0,-.18*power,power*1.15};
            double t=std::min((1.15*power+1.15)/(s*std::cos(a)),(1.35+power)/s);
            muzzle=from+v*t-V{0,.5*gravity*t*t,0};
            exitSpeed=v-V{0,gravity*t,0};
            throwTime=2*t;stroke=0;
            double air=(exitSpeed.y+std::sqrt(exitSpeed.y*exitSpeed.y+2*gravity*std::max(.1,muzzle.y-.3)))/gravity;
            // Enough forward rotation to come down face first rather than feet first.
            flightPitch=std::clamp((1.50-.55)/air,.35,1.6);
            man.prev=man.body;time=0;brace();
            return;
        }
        for(int i=0;i<11;i++){
            V velocity={0,1.65,-4.8};
            velocity.z-=(pose[i].y-.9)*3.7;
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
            // A loose parcel stays solid: the body shoves it along instead of sinking in.
            for(int j=0;j<11;j++){
                V &p=man.body[j],d=p-box.p;
                double radius=man.stature*(j==2?.17:j<2?.16:.08);
                auto near=[](double x){return x-std::clamp(x,-.5,.5);};
                V out={near(d.x),near(d.y),near(d.z)},n;double depth;
                if(out.len()>1e-6){depth=radius-out.len();n=unit(out);}
                else{
                    double gx=.5-std::abs(d.x),gy=.5-std::abs(d.y),gz=.5-std::abs(d.z),least=std::min({gx,gy,gz});
                    n=least==gx?V{std::copysign(1.,d.x),0,0}:least==gy?V{0,std::copysign(1.,d.y),0}:V{0,0,std::copysign(1.,d.z)};
                    depth=least+radius;
                }
                if(depth<=0)continue;
                // About 9 kg of carton against the body. Shift both samples so separation adds no speed.
                V shift=n*(std::min(depth,.06)*.25);
                p=p+shift;man.prev[j]=man.prev[j]+shift;
                box.p=box.p-n*(std::min(depth,.06)*.75);
                V v=(p-man.prev[j])*(1/dt);
                double closing=dot(box.v-v,n);
                if(closing<=0)continue;
                box.kick(p,n*(-closing*.55));
                man.prev[j]=man.prev[j]-n*(closing*.18*dt);
            }
            box.v.y-=gravity*dt;box.p=box.p+box.v*dt;
            double floor=ground(box.p.x,box.p.z,true)+.5;
            if(box.p.y<floor){
                box.p.y=floor;
                auto n=unit({std::abs(box.p.x)<9?.024*box.p.x:0.,1,-.0264*std::cos(.24*box.p.z)});
                box.v=groundImpact(box.v,n,.24,.52);
            }
            box.rotateBox(box.p.y<=floor);
        }
        // Struck parcels plough into the ones beside and behind them.
        for(int i=0;i<parcelCount;i++)for(int j=i+1;j<parcelCount;j++){
            Crate &a=freight[i],&b=freight[j];
            if(!a.hit&&!b.hit)continue;
            V d=b.p-a.p;double gap[]={1-std::abs(d.x),1-std::abs(d.y),1-std::abs(d.z)};
            if(gap[0]<=0||gap[1]<=0||gap[2]<=0)continue;
            V n=gap[0]<gap[1]&&gap[0]<gap[2]?V{std::copysign(1.,d.x),0,0}:
                gap[1]<gap[2]?V{0,std::copysign(1.,d.y),0}:V{0,0,std::copysign(1.,d.z)};
            double depth=std::min({gap[0],gap[1],gap[2]}),closing=dot(a.v-b.v,n);
            for(Crate *rest:{&a,&b})if(!rest->hit&&closing>1.2){
                rest->hit=true;parcels++;extraAt=time;lastExtra=parcelFee;
            }
            double wa=a.hit?1:0,wb=b.hit?1:0;
            a.p=a.p-n*(depth*wa/(wa+wb));b.p=b.p+n*(depth*wb/(wa+wb));
            if(closing<=0)continue;
            V push=n*(closing*1.2/(wa+wb)),at=(a.p+b.p)*.5;
            if(a.hit)a.kick(at,push*(-1));
            if(b.hit)b.kick(at,push);
        }
    }
    void step(double steer,double pitch){
        if(state==Done)return;
        if(state==Charging||state==Ready){
            if(sling)angle=std::clamp(angle+pitch*dt*42.,18.,65.);
            if(state==Charging){
                time+=dt;power=.5-.5*std::cos(time*3.);
                man.body=seat(power);
            }
            return;
        }
        time+=dt;
        auto &p=man.body,&old=man.prev;
        double before=-p[0].z;
        if(cradled()){
            stroke=std::min(1.,time/throwTime);
            auto from=seat(power),to=thrown(muzzle,.55);
            V hip=from[0]+(muzzle-from[0])*(stroke*stroke);
            // Hips lead, chest follows, head and limbs whip through last.
            auto ease=[&](double lag){double u=std::clamp((stroke-lag)/(1-lag),0.,1.);return u*u*(3-2*u);};
            old=p;
            for(int i=0;i<11;i++){
                double w=ease(i<2?0.:i==2?.10:i<7?.22:.12);
                p[i]=hip+(from[i]-from[0])*(1-w)+(to[i]-muzzle)*w;
            }
            p[0]=hip;settle();
            if(stroke>=1){
                V centre;for(auto q:p)centre=centre+q*(1/11.);
                for(int i=0;i<11;i++){
                    V arm=p[i]-centre;
                    old[i]=p[i]-(exitSpeed+V{0,flightPitch*arm.z,-flightPitch*arm.y})*dt;
                }
            }
            man.trackRoll();
            return;
        }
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
            if(sling&&!hits){
                // In the air muscles hold the stretched shape. The first impact breaks it.
                for(auto &t:tone){
                    V d=p[t.b]-p[t.a];
                    V fix=d*((1-t.length/std::max(.0001,d.len()))*.5*.12);
                    p[t.a]=p[t.a]+fix;p[t.b]=p[t.b]-fix;
                }
            }else for(auto j:braces)man.constrain(j,.21);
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
                    old[i]=q-(tangent*(1-(1-.85*loose)*std::min(sling?.4:.17,inward*(sling?.55:.21)/(1e-6+tangent.len())))+n*(bounce*inward));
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

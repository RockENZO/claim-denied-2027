#pragma once
#include "Kerb.h"
#include <bitset>

namespace Roof {
struct Tow {
    enum Phase {Ready,Ride,Spill,Done} phase=Ready;
    static constexpr double finish=940;
    static constexpr double slack=7.4;
    Game man;
    V board{},deck{},velocity{},hitch{0,.78,-8};
    double time=0,fall=0,tension=0,damage=0;
    int cleared=0,nearMiss=0;
    std::bitset<trafficCount> passed;
    bool released=false;
    double station=0,cameraAngle=0,compression=0,springSpeed=0,bank=0;
    bool launched=false;
    // carve: body lean in radians toward the wheels' side force. slide: 0 gripping, 1 skidding.
    double carve=0,slide=0;
    static constexpr double grip=9.5;
    double landing=0;   // hardest touchdown so far, m/s
    double balance=.5;  // performer trait: poor balance cannot stick hard landings
    double landingLimit()const{return 6.4+4*(balance-.5);}
    double towStation()const{return 8+11.5*time;}
    double lateral()const{Route r(station);return dot(board-r.p,r.right);}
    double sideways()const{return dot(velocity,Route(station).right);}
    Tow(){
        for(int i=0;i<trafficCount;i++){
            auto &c=cars[i];auto car=traffic[i];Route lane(car.start);const Shape &s=shape(car.model);
            c.v=car.speed;c.mass=s.mass;c.spread=spread(s);
            V f=laneHeading(i);c.yaw=std::atan2(f.x,-f.z);
            c.p=lane.p+lane.right*car.x+lane.forward*car.lead+V{0,std::abs(car.x)>5?.12:0,0};
        }
        poseRider();
    }
    double distance()const{return std::clamp(station,0.,finish);}
    bool won()const{return phase==Done&&distance()>=finish&&fall==0;}
    static constexpr double mileFee=1.5;
    static constexpr int jumpFee=70,closeFee=100,finishFee=700;
    static constexpr int jumpGoal=10;   // of the thirteen barriers, for the sponsor
    // Standing objectives from the original's row of icons: yards slid on the body, one car, bins, mailboxes.
    static constexpr int binFee=40,mailFee=25,slideFee=12,carFee=150,bystanderFee=120,sweepFee=500;
    static constexpr int slideGoal=12,binGoal=5,mailGoal=30;
    static constexpr double clockLimit=90;
    Kerb kerb;
    double slid=0,jolt=0;               // metres on the body after touchdown; recent knocks to the rider, m/s
    int yards()const{return int(slid*1.0936);}
    bool goal(int k)const{
        return k==1?yards()>=slideGoal:k==2?strikes>0:k==3?kerb.bins()>=binGoal:k==4?kerb.mail()>=mailGoal:
            goal(1)+goal(2)+goal(3)+goal(4)>=3;
    }
    int extras()const{return kerb.bins()*binFee+kerb.mail()*mailFee+yards()*slideFee+(strikes>0)*carFee+goal(0)*sweepFee;}
    int claims()const{return kerb.bystanders()*bystanderFee;}
    // Nerve and footing decide how hard a knock the rider can ride out.
    double joltLimit()const{return 5.2+2.4*(balance-.5);}
    int mileage()const{return int(distance()*mileFee);}
    int score()const{return std::max(0,mileage()+cleared*jumpFee+nearMiss*closeFee+(won()?finishFee:0)+extras()-claims());}
    double road(int i)const{return std::max(0.,time-traffic[i].wake);}   // seconds since this car set off
    // Every car is a rigid body. Undisturbed, it keeps to its lane exactly as scheduled.
    V vehicle(int i)const{return cars[i].p;}
    V heading(int i)const{return cars[i].forward();}
    // Moving cars come toward the skater, parked ones face along the route.
    static V laneHeading(int i){return Route(traffic[i].start).forward*(traffic[i].speed?-1.:1.);}
    // Metres to the right of the lane a car was scheduled in.
    double laneOffset(int i)const{
        Route lane(traffic[i].start);V f=laneHeading(i),from=lane.p+lane.right*traffic[i].x;
        return dot(cars[i].p-from,V{-f.z,0,f.x});
    }
    Footprint footprint(int i)const{const Shape &s=shape(traffic[i].model);return {cars[i].p,cars[i].forward(),s.half,s.wide};}
    int wrecks=0;double crunch=0;       // car-on-car knocks this take, and the latest closing speed
    std::array<Chassis,trafficCount> cars{};
    std::array<double,trafficCount> lost{},noticed{};
    std::array<V,trafficCount> spot{},nose{};  // this step's position and heading
    double mass=80./11;                 // of one body point
    int startInjury=0; // replay snapshot, before the end-of-take payout
    int strikes=0,lastCar=-1;double lastStrike=-9;
    void driveTraffic(){
        for(int i=0;i<trafficCount;i++){
            auto &c=cars[i];spot[i]=c.p;nose[i]=c.forward();
            if(time<traffic[i].wake)continue;
            c.move(traffic[i].wake>0?std::min(dt,time-traffic[i].wake):dt);
            V at=spot[i]=c.p,f=nose[i]=c.forward(),side={-f.z,0,f.x};const Shape &s=shape(traffic[i].model);
            bool seen=false;
            auto look=[&](V p){V d=p-at;double ahead=dot(d,f)-s.half;seen|=ahead>-.2&&ahead<24&&std::abs(dot(d,side))<s.wide+.45&&p.y<s.roof;};
            for(auto &w:kerb.people)if(w.state==Kerb::Walker::Down||w.state==Kerb::Walker::Rise||std::abs(w.x)<5.2){look(w.body[0]);look(w.body[2]);}
            bool fallen=seen;
            if(phase==Ride)look(board+V{0,.6,0});else for(int k:{0,1,2,8,10})look(man.body[k]);
            noticed[i]=seen&&c.v>0?noticed[i]+dt:0;
            // Everybody leans on the horn. Brakes only for somebody lying in the lane.
            if(noticed[i]>.3&&c.horn<time-1.6&&c.v>2)c.horn=time;
            if(c.struck){c.struck=false;c.wait=3.2;}
            c.wait=std::max(0.,c.wait-dt);
            double cruise=traffic[i].speed,want=(phase==Spill||fallen)&&noticed[i]>.5?-8.2:c.wait>0||cruise==0?-6.5:(cruise-c.v)*1.2;
            // Keep a stopping distance behind whatever car is in the way.
            if(cruise>0&&c.v>.1)for(int j=0;j<trafficCount;j++){
                if(j==i||time<traffic[j].wake)continue;
                V d=cars[j].p-at;if(d.x*d.x+d.z*d.z>900)continue;
                double gap=dot(d,f)-s.half-shape(traffic[j].model).half,stop=c.v*c.v/13+1.5;
                if(std::abs(dot(d,side))<s.wide+shape(traffic[j].model).wide+.3&&gap>-.5&&gap<stop)want=std::min(want,-8.2*std::clamp(1.4-gap/stop,.3,1.));
            }
            // Brakes work in either direction; only the driver's foot moves it forward.
            if(want<0)c.v=c.v>0?std::max(0.,c.v+want*dt):std::min(0.,c.v-want*dt);
            else if(c.v!=cruise)c.v+=std::min(want,2.2)*dt;
            lost[i]+=(cruise==0?c.v:cruise-c.v)*dt;
            // Tyres let a struck car skid sideways and spin a little before they hold. Drivers steer back.
            V lf=laneHeading(i);
            c.tyres(7,cruise>0&&c.wait<=0,std::atan2(lf.x,-lf.z),laneOffset(i));
            c.settle();
        }
        // Rigid bodies: car against car, and against the concrete planters.
        for(int i=0;i<trafficCount;i++){
            if(time<traffic[i].wake)continue;
            Footprint a=footprint(i);
            for(int j=i+1;j<trafficCount;j++){
                if(time<traffic[j].wake)continue;
                const Shape &q=shape(traffic[j].model);V d=cars[j].p-cars[i].p;
                double reach=a.half+q.half+.1;if(d.x*d.x+d.z*d.z>reach*reach)continue;
                V n,point;double closing=crash(cars[i],a,&cars[j],footprint(j),n,point);
                if(closing>0)dent(i,point,n*-closing,closing),dent(j,point,n*closing,closing);
                a=footprint(i);
            }
            for(double d:planters)for(double side:{-1.,1.}){
                V c=planterCenter(d,side);if(std::abs(c.x-a.c.x)>a.half+2.2||std::abs(c.z-a.c.z)>a.half+2.2)continue;
                V n,point;double closing=crash(cars[i],a,nullptr,{c,{0,0,-1},2,2},n,point);
                if(closing>0)dent(i,point,n*-closing,closing);
                a=footprint(i);
            }
            spot[i]=cars[i].p;nose[i]=cars[i].forward();
        }
    }
    // A knock between cars: rock the springs, crumple the panel and let the driver stop to look.
    void dent(int i,V point,V push,double closing){
        auto &c=cars[i];V f=c.forward(),side=c.right(),d=point-c.p;d.y=shape(traffic[i].model).waist*.7;
        c.take({dot(d,f),d.y,dot(d,side)},{dot(push,f)*.25,0,dot(push,side)*.25},closing*1.6,false);
        if(closing>.8){wrecks++;crunch=closing;}
    }
    void strikeTraffic(Game &m,int point,double weight,bool performer){
        for(int j=0;j<trafficCount;j++){
            V at=spot[j];const Shape &s=shape(traffic[j].model);
            if((m.body[point]-at).len()>s.half+1.6)continue;
            V f=nose[j],side={-f.z,0,f.x};auto &c=cars[j];
            for(int part=0;part<2;part++){
                double low=part?s.waist:0,high=part?s.roof:s.waist,along=part?s.cabin:s.half,wide=part?s.wide*.86:s.wide;
                V was=m.body[point]-m.prev[point],r=m.body[point]-at;r.y=0;
                solidTurned(m,point,at+f*(part?s.cabinAt:0)+V{0,(low+high)*.5+c.heave,0},{wide,(high-low)*.5,along},f,c.motion(r));
                V dv=(m.body[point]-m.prev[point]-was)*(1/dt);double blow=dv.len();
                if(blow<1e-6)continue;
                // Equal and opposite: the car takes the momentum where the body met it, and turns with it.
                V push=dv*(-weight/c.mass),d=m.body[point]-at;
                c.impulse({d.x,0,d.z},dv*(-weight));
                c.take({dot(d,f),d.y,dot(d,side)},{dot(push,f),push.y,dot(push,side)},blow,false);
                if(performer&&blow>2.5){if(lastCar!=j||time-lastStrike>.5)strikes++;lastCar=j;lastStrike=time;}
            }
        }
    }
    // A box turned to face f: solve one body point in the box's own axes.
    static void solidTurned(Game &m,int i,V centre,V half,V f,V surface){
        V s={-f.z,0,f.x};
        auto in=[&](V q){V d=q-centre;return centre+V{dot(d,s),d.y,-dot(d,f)};};
        auto out=[&](V q){V d=q-centre;return centre+s*d.x+V{0,d.y,0}-f*d.z;};
        m.body[i]=in(m.body[i]);m.prev[i]=in(m.prev[i]);
        m.solid(i,centre,half,0,{dot(surface,s),surface.y,-dot(surface,f)});
        m.body[i]=out(m.body[i]);m.prev[i]=out(m.prev[i]);
    }
    // A body part against bins and mailboxes: both sides get their share of the momentum.
    void strikeProps(Game &m,int point,double weight,bool performer){
        for(int j=0;j<Kerb::count;j++){
            auto &o=kerb.props[j];V away=m.body[point]-o.p;
            if(std::abs(away.x)>1.2||std::abs(away.z)>1.2)continue;
            int kind=Kerb::sites[j].kind;V h=Kerb::corner(o,kind);
            bool across=std::abs(std::sin(o.spin))>.7;if(across)std::swap(h.x,h.z);
            double pain=m.impact;int worst=m.worst;V was=m.body[point]-m.prev[point];
            m.solid(point,o.p,h,0,o.v);
            V dv=(m.body[point]-m.prev[point]-was)*(1/dt);double blow=dv.len();
            if(blow<1e-6)continue;
            double share=Kerb::mass(kind)/(Kerb::mass(kind)+weight);
            m.prev[point]=m.body[point]-was-dv*(share*dt);
            if(m.impact>pain){m.impact=std::max(pain,blow/1.12*share);if(m.impact==pain)m.worst=worst;}
            V push=dv*(-share*weight/Kerb::mass(kind));
            if(blow>.4||o.loose)kerb.knock(j,push,away.y,performer);
        }
    }
    // Bodies against bodies, equal masses.
    void collide(Game &a,double massA,std::array<V,11> &body,std::array<V,11> &prev,double massB,double &pain){
        for(int i=0;i<11;i++)for(int k=0;k<11;k++){
            V d=a.body[i]-body[k];double reach=.22,l=d.len();if(l>=reach||l<1e-6)continue;
            V n=d*(1/l);double share=massB/(massA+massB),closing=-dot((a.body[i]-a.prev[i])-(body[k]-prev[k]),n);
            V va=a.body[i]-a.prev[i],vb=body[k]-prev[k];
            if(closing>0){va=va+n*(closing*1.1*share);vb=vb-n*(closing*1.1*(1-share));
                double felt=closing/dt;if(felt*share>a.impact){a.impact=felt*share;a.worst=i;}pain=std::max(pain,felt*(1-share));}
            a.body[i]=a.body[i]+n*((reach-l)*share);body[k]=body[k]-n*((reach-l)*(1-share));
            a.prev[i]=a.body[i]-va;prev[k]=body[k]-vb;
        }
    }
    void tumblePerson(Kerb::Walker &w){
        if(w.still>.7)return;
        static thread_local Game m;
        m.body=w.body;m.prev=w.prev;m.side=w.side;m.impact=w.impact;m.stature=1;
        for(int i=0;i<11;i++){V p=m.body[i],v=(p-m.prev[i])*.998;m.prev[i]=p;m.body[i]=p+v+V{0,-gravity*dt*dt,0};}
        for(int k=0;k<6;k++){
            for(auto j:bones)m.constrain(j,1);
            for(auto j:braces)m.constrain(j,.21);
            m.jointLimits();m.torsoContacts();
            for(int i=0;i<11;i++){
                V q=m.body[i];m.solid(i,{q.x,Route::height(q)-.5,q.z},{12,.5,5},0,{});
                strikeTraffic(m,i,70./11,false);strikeProps(m,i,70./11,false);
                for(double d:planters)for(double side:{-1.,1.})m.solid(i,planterCenter(d,side),{2,.52,2},0,{});
            }
        }
        bool touch[11]{};int contacts=0;
        for(int i=0;i<11;i++)contacts+=touch[i]=m.body[i].y-Route::height(m.body[i])<.2;
        double pace=0;
        for(int i=0;i<11;i++){
            V v=m.body[i]-m.prev[i];pace=std::max(pace,v.len()/dt);
            if(!touch[i])continue;
            v.y=0;double speed=v.len(),loss=.75*gravity*dt*dt*11./contacts;
            if(speed>1e-9)m.prev[i]=m.prev[i]+v*(std::min(speed,loss)/speed);
        }
        m.trackRoll();
        w.body=m.body;w.prev=m.prev;w.side=m.side;w.impact=m.impact;w.p={m.body[0].x,Route::height(m.body[0]),m.body[0].z};
        w.still=pace<.35?w.still+dt:0;
    }
    // The rider is a lid with a person on it: wide at the bottom, narrower above.
    void bump(V n,double closing,double other,double bounce,double body,V &given){
        double pull=(1+bounce)*closing/(1/body+1/other);
        velocity=velocity+n*(pull/body);jolt+=pull/body;given=n*(-pull/other);
    }
    void rideThrough(){
        double body=mass*11;V flat{velocity.x,0,velocity.z};
        for(int j=0;j<Kerb::count;j++){
            auto &o=kerb.props[j];V d=board-o.p;d.y=0;if(d.len()>1.3||o.grace>0)continue;
            int kind=Kerb::sites[j].kind;V h=Kerb::corner(o,kind);
            double top=o.p.y+h.y,low=o.loose||kind==Kerb::Bin?o.p.y-h.y:Route::height(o.p);
            if(board.y>top||board.y+1.55<low)continue;
            // Standing mailboxes meet the lid at the post and the rider at the box.
            if(!o.loose&&kind!=Kerb::Bin)h={.2,h.y,.1};
            double c=std::cos(o.spin),n=std::sin(o.spin);V q={d.x*c-d.z*n,0,d.x*n+d.z*c};
            V gap={q.x-std::clamp(q.x,-h.x,h.x),0,q.z-std::clamp(q.z,-h.z,h.z)};
            double reach=.46,l=gap.len();if(l>=reach)continue;
            V local=l>1e-6?gap*(1/l):unit(q+V{0,0,1e-6}),normal={local.x*c+local.z*n,0,-local.x*n+local.z*c};
            double closing=-dot(flat-V{o.v.x,0,o.v.z},normal);if(closing<=0)continue;
            // The lid takes a bin's wheels away, so it goes over backwards. A mailbox leaves its post.
            double arm=kind==Kerb::Bin&&!o.loose?board.y+.15-o.p.y:.05,moved=Kerb::carried(kind,arm);
            V given;bump(normal,closing,moved,.15,body,given);
            given=given*(moved/Kerb::mass(kind));
            V across=Route(station).right;double off=dot(d,across);
            given=given-across*(std::copysign(.16*closing,off))+V{0,(kind==Kerb::Bin?.20:.26)*closing,0};
            kerb.knock(j,given,arm,true);o.grace=.4;
        }
        for(int j=0;j<Kerb::crowd;j++){
            auto &w=kerb.people[j];V d=w.p-board;d.y=0;if(d.len()>2.2||board.y>1.5)continue;
            if(w.state!=Kerb::Walker::Down&&d.len()<.62&&dot(flat-w.v,d)>0)kerb.topple(j,true);
            if(w.state!=Kerb::Walker::Down)continue;
            bool met=false;
            for(int i=0;i<11;i++){
                V &p=w.body[i],&old=w.prev[i];V away=p-board;double height=away.y;away.y=0;
                double reach=height<.4?.50:.36,l=away.len();
                if(height<0||height>1.65||l>=reach)continue;
                V n=l>1e-6?away*(1/l):unit(flat);V v=(p-old)*(1/dt);
                double closing=dot(velocity-v,n);
                p=p+n*(reach-l);met=true;
                if(closing>0){V given;bump(n*-1,closing,70./11,.1,body,given);v=v+given+V{0,.04*closing,0};w.impact=std::max(w.impact,closing*.92);w.still=0;}
                old=p-v*dt;
            }
            if(met){
                static thread_local Game m;m.body=w.body;m.prev=w.prev;m.stature=1;
                for(int k=0;k<8;k++){for(auto q:bones)m.constrain(q,1);for(auto q:braces)m.constrain(q,.21);}
                w.body=m.body;w.prev=m.prev;
            }
        }
    }
    // Room for somebody to stand: not inside a car, a planter or a prop, and not right beside the performer.
    bool room(V at)const{
        for(int j=0;j<trafficCount;j++){
            const Shape &s=shape(traffic[j].model);V d=at-cars[j].p,f=cars[j].forward();
            if(std::abs(dot(d,f))<s.half+.45&&std::abs(dot(d,cars[j].right()))<s.wide+.45)return false;
        }
        for(double d:planters)for(double side:{-1.,1.}){V c=planterCenter(d,side);if(std::abs(at.x-c.x)<2.4&&std::abs(at.z-c.z)<2.4)return false;}
        for(auto &o:kerb.props){V d=o.p-at;if(std::abs(d.x)<.55&&std::abs(d.z)<.55)return false;}
        V near=phase==Spill||phase==Done?man.body[0]:board;near.y=at.y;
        return (near-at).len()>1.6&&std::abs(Route::project(at)-towStation())>3;
    }
    // Lain still long enough, with room to stand: they start getting up, as in the yard.
    void stir(int i){
        auto &w=kerb.people[i];double &rest=kerb.rest[i];
        rest=w.still>.7?rest+dt:0;if(rest<.6+std::min(1.6,w.impact*.08))return;
        rest=0;V hip=w.body[0];
        if(hip.y-Route::height(hip)>.5)return;   // across a bonnet or a planter: they stay put
        V spine=unit(w.body[1]-hip),chest={spine.y*w.side.z-spine.z*w.side.y,spine.z*w.side.x-spine.x*w.side.z,spine.x*w.side.y-spine.y*w.side.x};
        bool prone=chest.y<0;V along={spine.x,0,spine.z},front={chest.x,0,chest.z};
        V face=along.len()>.35?along*(prone?1.:-1.):front.len()>.1?front:V{0,0,1};face=unit(face);
        for(double turn:{0.,.5,-.5,1.,-1.,1.5,-1.5,2.2,-2.2}){
            double c=std::cos(turn),n=std::sin(turn);V way={face.x*c-face.z*n,0,face.x*n+face.z*c},base=V{hip.x,0,hip.z}+way*.42;
            base.y=Route::height(base);if(!room(base))continue;
            kerb.up[i]={w.body,w.side,base,way,0,1+.5*std::min(1.,w.impact/14),prone};w.state=Kerb::Walker::Rise;return;
        }
    }
    void rise(int i){
        auto &w=kerb.people[i];
        if(People::recover(w,kerb.up[i],Kerb::beats[i].role,[](double x,double z){return Route::height({x,0,z});}))return;
        // Back on the pavement grid where they stand, then off home. Whoever was hit by the performer says so first.
        w.s=Route::project(w.p);Route r(w.s);w.x=dot(w.p-r.p,r.right);w.sense=1;
        if(w.struck)kerb.grudge[i]=Kerb::fume;
        kerb.place(i);
    }
    void stepKerb(){
        for(int i=0;i<Kerb::crowd;i++){
            auto &w=kerb.people[i];
            if(w.state==Kerb::Walker::Down){tumblePerson(w);stir(i);}
            else if(w.state==Kerb::Walker::Rise)rise(i);
            else{
                kerb.stroll(i,phase==Ride,board,velocity);
                double &g=kerb.grudge[i];
                if(g>0){g=std::max(0.,g-dt);People::complain(w,std::min({1.,g/.35,(Kerb::fume-g)/.35})*std::max(0.,1-3*w.alarm),time,Kerb::beats[i].role==Kerb::Cane);}
                // Anybody upright in the road can be run down by a car.
                if(std::abs(w.x)<5.2)for(int j=0;j<trafficCount;j++){
                    V d=w.p-spot[j],f=nose[j];const Shape &s=shape(traffic[j].model);
                    if(cars[j].velocity().len()>.8&&std::abs(dot(d,f))<s.half+.2&&std::abs(dot(d,cars[j].right()))<s.wide+.2){
                        w.v=cars[j].velocity()*.85+V{0,1.2,0};kerb.grudge[i]=0;kerb.topple(i,false);break;
                    }
                }
            }
            if(Kerb::beats[i].role==Kerb::Cane)kerb.sticks[i].step(w,kerb.up[i],Route::height);
        }
        for(int i=0;i<Kerb::count;i++){
            auto &o=kerb.props[i];if(!o.loose)continue;
            kerb.roll(i);
            for(int j=0;j<trafficCount;j++)if(time>=traffic[j].wake)propContact(i,j);
        }
    }
    // The bonnet and roof are separate supports, just as they are for the rider.
    // Resolve the lower volume first so an overlapping cabin can still push back.
    void propContact(int i,int j){
        auto &o=kerb.props[i];auto &c=cars[j];auto &s=shape(traffic[j].model);
        int kind=Kerb::sites[i].kind;
        V delta=o.p-c.p;
        if(std::abs(delta.x)>4||std::abs(delta.z)>4)return;
        V f=c.forward(),side=c.right(),up={0,1,0};
        double front=Kerb::extent(o,kind,f),across=Kerb::extent(o,kind,side),high=Kerb::extent(o,kind,up);
        double m=Kerb::mass(kind),deck=c.p.y+c.heave;
        for(int cabin:{0,1}){
            double z=dot(delta,f)-(cabin?s.cabinAt:0),x=dot(delta,side);
            double a=(cabin?s.cabin:s.half)+front-std::abs(z);
            double b=(cabin?.86:1.)*s.wide+across-std::abs(x);
            double top=deck+(cabin?s.roof:s.waist),depth=top+high-o.p.y;
            if(a<=0||b<=0||depth<0||o.p.y+high<deck+(cabin?s.waist:0))continue;
            o.tumbling=true;o.still=0;
            V arm=delta;arm.y=0;
            // Near a roof edge the shallowest overlap can be misleading:
            // use the face entered last during this step if we crossed one.
            V relative=c.motion(arm)-o.v;
            double faceSpeed=dot(relative,f)*std::copysign(1.,z);
            double sideSpeed=dot(relative,side)*std::copysign(1.,x);
            double topSpeed=c.heaveRate-o.v.y;
            auto entry=[](double gap,double speed){return speed>0&&gap<=speed*dt?gap/speed:2*dt;};
            double az=entry(a,faceSpeed),ax=entry(b,sideSpeed),ay=entry(depth,topSpeed);
            bool swept=std::min({ax,ay,az})<=dt;
            if(swept?ay<=std::min(az,ax):depth<=std::min(a,b)){
                o.p.y+=depth;
                double down=std::max(0.,c.heaveRate-o.v.y);
                double dv=(down>1?1.26:1)*down/(1+m/c.mass);
                o.v.y+=dv;c.heaveRate-=dv*m/c.mass;
                V slip=c.motion(arm)-o.v;slip.y=0;
                V drag=slip*std::min(.95,.45*dv/std::max(.001,slip.len()));
                o.v=o.v+drag;c.impulse(arm,drag*(-m));
                Kerb::settleProp(o,down);o.omega*=.96;
            }else{
                bool end=swept?az<ax:a<b;
                V n=end?f*std::copysign(1.,z):side*std::copysign(1.,x);
                o.p=o.p+n*(end?a:b);
                double closing=dot(c.motion(arm)-o.v,n);
                if(closing>0){
                    double lever=arm.x*n.z-arm.z*n.x;
                    double impulse=1.24*closing/(1/m+1/c.mass+lever*lever/c.inertia());
                    c.impulse(arm,n*(-impulse));o.v=o.v+n*(impulse/m);
                    // The lip catches below the centre. A glancing blow rolls
                    // the prop about its existing hinge, never around a new axis.
                    double lip=std::clamp(o.p.y-top+.08,0.,high);
                    double lift=std::min(3.8,impulse/m*.24*lip/high);
                    o.v.y+=lift;c.heaveRate-=lift*m/c.mass;
                    double angle=o.spin+o.toward;
                    double torque=dot(n,V{sin(angle),0,cos(angle)})*lip;
                    o.tipRate=std::clamp(o.tipRate-impulse*torque/(m*Kerb::gyration(kind)),-14.,14.);
                }
            }
            delta=o.p-c.p;
        }
    }
    double deckPitch()const{return Route::ramp(board)>0&&board.y<=Route::height(board)+.002?std::atan(Route::rampSlope):velocity.y*.042;}
    double deckYaw()const{return -sideways()*.052-carve*.75+fall*1.5;}
    // Drawing only: the lid digs in one edge through a turn.
    double deckRoll()const{return phase<=Ride?carve*.4:0;}
    // Dished top of the lid at a distance from its middle.
    static double lidTop(double r){
        constexpr double at[][2]={{0,.1},{.16,.1},{.30,.102},{.38,.118},{.445,.15},{.47,.158}};
        for(int i=1;i<6;i++)if(r<=at[i][0])return at[i-1][1]+(at[i][1]-at[i-1][1])*(r-at[i-1][0])/(at[i][0]-at[i-1][0]);
        return .158;
    }
    V deckPoint(V local)const{
        double angle=deckYaw();
        V turned={local.x*std::cos(angle)+local.z*std::sin(angle),local.y,local.z*std::cos(angle)-local.x*std::sin(angle)};
        return board+Route(station).world(Game::rotate(turned,deckPitch()));
    }
    void poseRider(){
        man.phase=Game::Fall;man.side=Route(station).right;
        constexpr V riding[]={{0,.92,.05},{0,1.27,-.13},{0,1.53,-.23},
            {-.23,1.12,-.34},{-.205,1.07,-.60},{.23,1.12,-.34},{.205,1.07,-.60},
            {-.18,.58,-.28},{-.09,.26,-.29},{.18,.58,.05},{.09,.26,.30}};
        // Scale the stance about the deck surface so the soles stay on the board.
        constexpr double top=.115;
        double size=man.stature;
        for(int i=0;i<11;i++){
            V seat={riding[i].x*size,top+(riding[i].y-top)*size,riding[i].z*size};
            man.body[i]=seat;
            if(i==8||i==10)continue;
            double tuck=std::clamp(board.y-Route::height(board),0.,1.);
            // Landings fold the knees and bring the chest forward over them.
            double squat=tuck*.19*size+compression*size+std::abs(carve)*.16*size;
            V &q=man.body[i];
            q.y-=squat;
            if(i>0&&i<7)q.z-=squat*(q.y-man.body[0].y)*.55;
            // Sit back against the rope, then roll the whole body over the board's edge.
            q.z+=(q.y-top)*std::clamp(tension*.012,0.,.2);
            double c=std::cos(carve),n=std::sin(carve),h=q.y-top;
            q={q.x*c+h*n,top+h*c-q.x*n,q.z};
        }
        // Turn the shoulders and arms part of the way toward the tow hitch.
        Route here(station);
        V hip=man.body[0],pull=hitch-board;
        double aim=std::clamp(std::atan2(dot(pull,here.right)-hip.x,std::max(1.,dot(pull,here.forward)))*.8,-.6,.6);
        double c=std::cos(aim),n=std::sin(aim);
        for(int i=1;i<7;i++){
            V q=man.body[i]-hip;
            man.body[i]=hip+V{q.x*c-q.z*n,q.y,q.z*c+q.x*n};
        }
        man.side=here.world({std::cos(aim*.5),-std::sin(carve),std::sin(aim*.5)});
        for(int i=0;i<11;i++){
            if(i==8||i==10)man.body[i]=deckPoint(man.body[i]);
            else if(i<7)man.body[i]=board+here.world(man.body[i]);
        }
        // Knees bend between the hip joint and the sole, forward and slightly outward.
        for(int k=0;k<2;k++){
            double sign=k?1:-1;
            V thigh=man.body[0]+here.world({sign*.1*size,-.09*size,0}),ankle=man.body[8+2*k],leg=ankle-thigh;
            V along=unit(leg),toward=here.world({sign*.35,0,-1});
            V bend=unit(toward-along*dot(toward,along));
            double reach=std::sqrt(std::max(.0004,.395*.395*size*size-dot(leg,leg)*.25));
            man.body[7+2*k]=(thigh+ankle)*.5+bend*reach;
        }
    }
    void jump(){
        if(phase==Ready)phase=Ride;
        else if(phase==Ride&&board.y<=Route::height(board)+.001)velocity.y=4.65;
    }
    void spill(bool manual){
        if(phase!=Ride)return;
        phase=Spill;released=manual;
        for(int i=0;i<11;i++)man.prev[i]=man.body[i]-(velocity+Route(station).world({.9,manual?2.:.9,-1.5*pose[i].y}))*dt;
    }
    void step(double steer){
        if(phase==Ready||phase==Done)return;
        time+=dt;
        Route tractor(towStation()),r(station);
        hitch=tractor.p+V{0,.78,0};
        driveTraffic();stepKerb();
        if(phase==Spill){
            fall+=dt;
            velocity.y-=gravity*dt;
            // The loose board keeps momentum in flight. Rolling loss starts at touchdown.
            bool rolling=deck.y<=Route::height(deck)+.002&&velocity.y<=0;
            double drag=rolling?.988:.9998;
            velocity.x*=drag;velocity.z*=drag;
            deck=deck+velocity*dt;
            if(deck.y<Route::height(deck)){deck.y=Route::height(deck);V normal=Route::rampNormal(deck);
                velocity=groundImpact(velocity,normal,.30,.12);}
            for(int i=0;i<11;i++){
                V p=man.body[i],v=(p-man.prev[i])*.998;
                man.prev[i]=p;man.body[i]=p+v+V{0,-gravity*dt*dt,0};
            }
            for(int k=0;k<6;k++){
                for(auto j:bones)man.constrain(j,1);
                for(auto j:braces)man.constrain(j,.21);
                man.jointLimits();man.torsoContacts();
                for(int i=0;i<11;i++){
                    auto q0=man.body[i];man.solid(i,{q0.x,Route::height(q0)-.5,q0.z},{12,.5,5},0,{});
                    for(double d:hurdles)if(towStation()>d-.5)man.solid(i,Route(d).p+V{0,.26,0},std::abs(Route(d).forward.x)>.5?V{.19,.26,1.8}:V{1.8,.26,.19},0,{});
                    strikeTraffic(man,i,mass,true);strikeProps(man,i,mass,true);
                    for(double d:planters)for(double side:{-1.,1.})
                        man.solid(i,planterCenter(d,side),{2,.52,2},0,{});
                }
            }
            // Clothing on asphalt: sliding friction carries the whole body's weight through whatever touches.
            bool touch[11]{};int contacts=0;
            for(int i=0;i<11;i++)contacts+=touch[i]=man.body[i].y-Route::height(man.body[i])<.20*man.stature;
            for(int i=0;i<11;i++)if(touch[i]){
                V v=man.body[i]-man.prev[i];v.y=0;
                double speed=v.len(),loss=.7*gravity*dt*dt*11./contacts;
                if(speed>1e-9)man.prev[i]=man.prev[i]+v*(std::min(speed,loss)/speed);
            }
            // Passers-by in the way of a sliding performer go over too.
            for(int j=0;j<Kerb::crowd;j++){
                auto &w=kerb.people[j];V d=w.body[0]-man.body[0];if(d.len()>2.6)continue;
                if(w.state!=Kerb::Walker::Down)for(int i=0;i<11;i++)for(int k:{0,1,2,7,8,9,10})
                    if((man.body[i]-w.body[k]).len()<.24)kerb.topple(j,true);
                if(w.state==Kerb::Walker::Down){w.still=0;collide(man,mass,w.body,w.prev,70./11,w.impact);}
            }
            if(contacts>=2){V v=man.body[0]-man.prev[0];slid+=std::hypot(v.x,v.z);}
            man.trackRoll();
            damage=std::max(damage,man.impact);
            if(fall>=2.3)phase=Done;
            return;
        }
        V rope=hitch-(board+r.world({0,1.07,-.6}));
        V dir=unit(rope);
        double stretch=rope.len()-slack;
        double damp=dot(tractor.forward*11.5-velocity,dir);
        // A springy rope near critical damping: it takes up the load instead of catapulting the board.
        double load=stretch>0?std::clamp(5.*stretch+9.*damp,0.,26.):0;
        tension+=(load-tension)*std::min(1.,dt*(load>tension?14:30));
        if(stretch<=0)tension=0;
        // Apply towing in world space. The wheels oppose side slip more than rolling.
        double offset=Route::roadOffset(board);
        double rolling=offset>7.5?.83:offset>5?.25:.16;
        // The wheels hold up to their grip, then skid sideways and scrub speed.
        bool airborne=board.y>Route::height(board)+.002;
        double wanted=steer*27.-sideways()*3.9,hold=airborne?.45*grip:steer*sideways()>0?27:grip+std::abs(steer)*13;
        double edge=std::clamp(wanted,-hold,hold);
        double skidding=airborne?0:std::clamp(std::abs(sideways())/3.2-.18,0.,1.);
        slide+=(skidding-slide)*std::min(1.,dt*9);
        carve+=(std::clamp(std::atan(edge/gravity)*.8,-.52,.52)*(airborne?.4:1)-carve)*std::min(1.,dt*6);
        rolling+=slide*.22;
        V force=dir*tension+r.right*edge-r.forward*(dot(velocity,r.forward)*rolling);
        velocity.x+=force.x*dt;
        velocity.z+=force.z*dt;
        velocity.y-=gravity*dt;
        double prior=station;
        double previousRamp=Route::ramp(board);
        bool supported=board.y<=previousRamp+.002&&previousRamp>0;
        bank+=(std::clamp(-steer*.09+(tractor.angle-r.angle)*.21,-.19,.19)-bank)*dt*6;
        board=board+velocity*dt;
        station=Route::project(board);
        // A tight cut can rotate the local tangent faster than a chase camera should pan.
        double desired=Route(station+2.6).angle;
        cameraAngle+=std::clamp((desired-cameraAngle)*dt*10,-1.85*dt,1.85*dt);
        double ground=Route::height(board);
        double ramp=Route::ramp(board);
        // Vertical take-off speed comes from the incline and speed along the ramp.
        if(supported&&ramp==0&&previousRamp>Route::rampSlope*(Route::rampRun-.5))launched=true;
        if(ramp>0&&board.y<ramp-.12){spill(false);return;}
        if(supported&&ramp>0){
            velocity=velocity-r.forward*(gravity*Route::rampSlope/(1+Route::rampSlope*Route::rampSlope)*dt);
        }
        if(board.y<=ground+.00001){
            if(velocity.y< -1.5)springSpeed=std::min(4.4,-velocity.y*.72);
            double touchdown=-velocity.y;
            landing=std::max(landing,touchdown);
            board.y=ground;
            velocity.y=ramp>0?dot(velocity,r.forward)*Route::rampSlope:0;
            if(touchdown>landingLimit()){deck=board;poseRider();spill(false);return;}
        }
        springSpeed+=(-105*compression-13.5*springSpeed)*dt;
        compression=std::clamp(compression+springSpeed*dt,0.,.27);
        jolt*=1-dt*4;
        rideThrough();
        damage=std::max(damage,jolt);
        deck=board;poseRider();
        if(jolt>joltLimit()){spill(false);return;}
        if(Route::roadOffset(board)>10.7||std::abs(lateral())>10.5||towStation()-station>17){spill(false);return;}
        for(double d:planters)if(std::abs(station-d)<2.3&&std::abs(std::abs(lateral())-7.7)<2.25&&board.y<1.16){
            spill(false);return;
        }
        for(double d:hurdles){
            if(std::abs(station-d)<.46&&std::abs(lateral())<1.98&&board.y<.5){spill(false);return;}
            if(prior<d&&station>=d&&std::abs(lateral())<1.98)cleared++;
        }
        for(int i=0;i<trafficCount;i++){
            // In the route's sense: the margin for the hands faces the oncoming rider.
            V ahead=heading(i)*(traffic[i].speed?-1.:1.),across={-ahead.z,0,ahead.x};
            V sep=board-vehicle(i);
            V delta={dot(sep,across),0,-dot(sep,ahead)};
            const Shape &s=shape(traffic[i].model);
            // Outstretched hands get there first.
            if(delta.z>-s.half-.27&&delta.z<s.half+.74&&std::abs(delta.x)<s.wide+.32){spill(false);return;}
            if(delta.z< -s.half-.27&&delta.z> -s.half-.95&&!passed[i]){
                passed[i]=true;if(std::abs(traffic[i].x)<5&&std::abs(delta.x)<s.wide+.95)nearMiss++;
            }
        }
        if(station>=finish)phase=Done;
    }
};
}

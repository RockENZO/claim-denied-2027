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
    Tow(){for(int i=0;i<trafficCount;i++){cars[i].v=traffic[i].speed;cars[i].mass=shape(traffic[i].model).mass;}poseRider();}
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
    double shove[trafficCount]{},shift[trafficCount]{};   // sideways speed and travel of a struck car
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
    V vehicle(int i)const{
        auto car=traffic[i];
        Route lane(car.start);
        return lane.p+lane.right*(car.x+shift[i])-lane.forward*(road(i)*car.speed-car.lead-lost[i])+V{0,std::abs(car.x)>5?.12:0,0};
    }
    // Moving cars come toward the skater, parked ones face along the route.
    static V heading(int i){return Route(traffic[i].start).forward*(traffic[i].speed?-1.:1.);}
    std::array<Chassis,trafficCount> cars{};
    std::array<double,trafficCount> lost{},noticed{};
    std::array<V,trafficCount> spot{},nose{};  // this step's position and heading
    double mass=80./11;                 // of one body point
    int startInjury=0; // replay snapshot, before the end-of-take payout
    int strikes=0,lastCar=-1;double lastStrike=-9;
    void driveTraffic(){
        for(int i=0;i<trafficCount;i++){
            auto &c=cars[i];V at=spot[i]=vehicle(i),f=nose[i]=heading(i),side={-f.z,0,f.x};const Shape &s=shape(traffic[i].model);
            if(time<traffic[i].wake)continue;
            bool seen=false;
            auto look=[&](V p){V d=p-at;double ahead=dot(d,f)-s.half;seen|=ahead>-.2&&ahead<24&&std::abs(dot(d,side))<s.wide+.45&&p.y<s.roof;};
            for(auto &w:kerb.people)if(w.state==Kerb::Walker::Down){look(w.body[0]);look(w.body[2]);}
            bool fallen=seen;
            if(phase==Ride)look(board+V{0,.6,0});else for(int k:{0,1,2,8,10})look(man.body[k]);
            noticed[i]=seen&&c.v>0?noticed[i]+dt:0;
            // Everybody leans on the horn. Brakes only for somebody lying in the lane.
            if(noticed[i]>.3&&c.horn<time-1.6&&c.v>2)c.horn=time;
            if(c.struck){c.struck=false;c.wait=3.2;}
            c.wait=std::max(0.,c.wait-dt);
            double cruise=traffic[i].speed,want=(phase==Spill||fallen)&&noticed[i]>.5?-8.2:c.wait>0||cruise==0?-6.5:(cruise-c.v)*1.2;
            if(c.v!=cruise||want<0)c.v=std::max(0.,c.v+std::min(want,2.2)*dt);
            lost[i]+=(cruise==0?c.v:cruise-c.v)*dt;
            // Tyres let a struck car skid sideways a little before they hold.
            shift[i]+=shove[i]*dt;shove[i]-=std::copysign(std::min(std::abs(shove[i]),7*dt),shove[i]);
            c.settle();
        }
    }
    void strikeTraffic(Game &m,int point,double weight,bool performer){
        for(int j=0;j<trafficCount;j++){
            V at=spot[j];const Shape &s=shape(traffic[j].model);
            if((m.body[point]-at).len()>s.half+1.6)continue;
            V f=nose[j],side={-f.z,0,f.x};auto &c=cars[j];V pace=f*c.v;bool across=std::abs(f.x)>.5;
            for(int part=0;part<2;part++){
                double low=part?s.waist:0,high=part?s.roof:s.waist,along=part?s.cabin:s.half,wide=part?s.wide*.86:s.wide;
                V was=m.body[point]-m.prev[point];
                m.solid(point,at+f*(part?s.cabinAt:0)+V{0,(low+high)*.5+c.heave,0},across?V{along,(high-low)*.5,wide}:V{wide,(high-low)*.5,along},0,pace);
                V dv=(m.body[point]-m.prev[point]-was)*(1/dt);double blow=dv.len();
                if(blow<1e-6)continue;
                // Equal and opposite, in the car's own axes.
                V push=dv*(-weight/c.mass),d=m.body[point]-at;
                c.take({dot(d,f),d.y,dot(d,side)},{dot(push,f),push.y,dot(push,side)},blow,false);
                shove[j]+=dot(push,Route(traffic[j].start).right);
                if(performer&&blow>2.5){if(lastCar!=j||time-lastStrike>.5)strikes++;lastCar=j;lastStrike=time;}
            }
        }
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
    void stepKerb(){
        for(int i=0;i<Kerb::crowd;i++){
            auto &w=kerb.people[i];
            if(w.state==Kerb::Walker::Down)tumblePerson(w);else kerb.stroll(i,phase==Ride,board,velocity);
        }
        for(int i=0;i<Kerb::count;i++){
            auto &o=kerb.props[i];if(!o.loose)continue;
            kerb.roll(i);
            // A can rolling in the road gets batted on by the next car.
            for(int j=0;j<trafficCount;j++){
                V f=nose[j],side={-f.z,0,f.x},d=o.p-spot[j];const Shape &s=shape(traffic[j].model);
                double along=dot(d,f),over=dot(d,side),a=s.half+.3-std::abs(along),b=s.wide+.3-std::abs(over);
                if(a<=0||b<=0||o.p.y>s.waist+.3)continue;
                V n=a<b?f*std::copysign(1.,along):side*std::copysign(1.,over);
                o.p=o.p+n*std::min(a,b);double closing=dot(f*cars[j].v-o.v,n);
                if(closing>0){kerb.knock(i,n*(closing*1.3)+V{0,closing*.12,0},-.2,false);cars[j].v=std::max(0.,cars[j].v-closing*1.3*Kerb::mass(Kerb::sites[i].kind)/cars[j].mass*std::abs(dot(n,f)));}
            }
        }
    }
    double deckPitch()const{return Route::ramp(board)>0&&board.y<=Route::height(board)+.002?std::atan(Route::rampSlope):velocity.y*.042;}
    double deckYaw()const{return -sideways()*.052-carve*.75+fall*1.5;}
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
            Route axis(traffic[i].start);
            V sep=board-vehicle(i);
            V delta={dot(sep,axis.right),0,-dot(sep,axis.forward)};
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

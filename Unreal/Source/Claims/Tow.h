#pragma once
#include "TowRoute.h"

namespace Roof {
struct Tow {
    enum Phase {Ready,Ride,Spill,Done} phase=Ready;
    static constexpr double finish=180;
    static constexpr double slack=7.4;
    Game man;
    V board{},deck{},velocity{},hitch{0,.78,-8};
    double time=0,fall=0,tension=0,damage=0;
    int cleared=0,nearMiss=0,passed=0;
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
    Tow(){poseRider();}
    double distance()const{return std::clamp(station,0.,finish);}
    bool won()const{return phase==Done&&distance()>=finish&&fall==0;}
    static constexpr int mileFee=5,jumpFee=320,closeFee=200,finishFee=1100;
    int mileage()const{return int(distance()*mileFee);}
    int score()const{return mileage()+cleared*jumpFee+nearMiss*closeFee+(won()?finishFee:0);}
    V vehicle(int i)const{
        auto car=traffic[i];
        Route lane(car.start);
        return lane.p+lane.right*car.x-lane.forward*(time*car.speed);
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
        if(phase==Spill){
            fall+=dt;
            velocity.y-=gravity*dt;
            // The loose board keeps momentum in flight. Rolling loss starts at touchdown.
            bool rolling=deck.y<=Route::height(deck)+.002&&velocity.y<=0;
            double drag=rolling?.988:.9998;
            velocity.x*=drag;velocity.z*=drag;
            deck=deck+velocity*dt;
            if(deck.y<Route::height(deck)){deck.y=Route::height(deck);V normal=Route::ramp(deck)>0?unit({-Route::rampSlope,1,0}):V{0,1,0};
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
                    for(double d:hurdles)if(towStation()>d-.5)man.solid(i,Route(d).p+V{0,.26,0},d==hurdles[1]?V{.19,.26,1.8}:V{1.8,.26,.19},0,{});
                    for(int j=0;j<trafficCount;j++)man.solid(i,vehicle(j)+V{0,.72,0},Route(traffic[j].start).angle>1?V{2.05,.72,1}:V{1,.72,2.05},0,Route(traffic[j].start).forward*(-traffic[j].speed));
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
            man.trackRoll();
            damage=man.impact;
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
        if(supported&&station>=Route::rampEnd)launched=true;
        if(ramp>0&&board.y<ramp-.12){spill(false);return;}
        if(supported&&ramp>0){
            velocity.x-=gravity*Route::rampSlope/(1+Route::rampSlope*Route::rampSlope)*dt;
        }
        if(board.y<=ground+.00001){
            if(velocity.y< -1.5)springSpeed=std::min(4.4,-velocity.y*.72);
            double touchdown=-velocity.y;
            landing=std::max(landing,touchdown);
            board.y=ground;
            velocity.y=ramp>0?velocity.x*Route::rampSlope:0;
            if(touchdown>landingLimit()){deck=board;poseRider();spill(false);return;}
        }
        springSpeed+=(-105*compression-13.5*springSpeed)*dt;
        compression=std::clamp(compression+springSpeed*dt,0.,.27);
        deck=board;poseRider();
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
            if(std::abs(delta.z)<2.32&&std::abs(delta.x)<1.22){spill(false);return;}
            if(delta.z< -2.32&&delta.z> -3&&!(passed&(1<<i))){
                passed|=1<<i;if(std::abs(delta.x)<1.85)nearMiss++;
            }
        }
        if(station>=finish)phase=Done;
    }
};
}

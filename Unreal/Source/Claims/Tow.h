#pragma once
#include "Stunt.h"

namespace Roof {
struct Traffic { double x,start,speed; };
constexpr Traffic traffic[]={{-3,34,4},{3,59,0},{-2.7,95,5},{3,108,0},{-3,166,6},{3,159,0},{-3,210,3}};
constexpr double hurdles[]={36,85,140};
struct Tow {
    enum Phase {Ready,Ride,Spill,Done} phase=Ready;
    static constexpr double finish=180;
    static constexpr double slack=7.4;
    Game man;
    V board{},deck{},velocity{},hitch{0,.78,-8};
    double time=0,fall=0,tension=0,damage=0;
    int cleared=0,nearMiss=0,passed=0;
    bool released=false;
    Tow(){poseRider();}
    double distance()const{return std::clamp(-board.z,0.,finish);}
    bool won()const{return phase==Done&&distance()>=finish&&fall==0;}
    int score()const{return int(distance()*10)+cleared*600+nearMiss*400+(won()?2000:0);}
    V vehicle(int i)const{return {traffic[i].x,0,-traffic[i].start+time*traffic[i].speed};}
    double deckPitch()const{return velocity.y*.042;}
    double deckYaw()const{return -velocity.x*.052+fall*1.5;}
    V deckPoint(V local)const{
        double angle=deckYaw();
        V turned={local.x*std::cos(angle)+local.z*std::sin(angle),local.y,local.z*std::cos(angle)-local.x*std::sin(angle)};
        return board+Game::rotate(turned,deckPitch());
    }
    void poseRider(){
        man.phase=Game::Fall;
        constexpr V riding[]={{0,.92,.05},{0,1.27,-.13},{0,1.53,-.23},
            {-.23,1.12,-.34},{-.10,1.07,-.60},{.23,1.12,-.34},{.10,1.07,-.60},
            {-.18,.58,-.28},{-.09,.26,-.29},{.18,.58,.05},{.09,.26,.30}};
        for(int i=0;i<11;i++){
            man.body[i]=board+riding[i];
            man.body[i].x+=riding[i].y*velocity.x*.038;
            double tuck=std::min(1.,board.y);
            if(i<7)man.body[i].y-=tuck*.19;
            if(i==7||i==9){man.body[i].z-=tuck*.133;man.body[i].y-=tuck*.068;}
            if(i==8||i==10)man.body[i]=deckPoint(riding[i]);
        }
    }
    void jump(){
        if(phase==Ready)phase=Ride;
        else if(phase==Ride&&board.y<=0)velocity.y=4.65;
    }
    void spill(bool manual){
        if(phase!=Ride)return;
        phase=Spill;released=manual;
        for(int i=0;i<11;i++)man.prev[i]=man.body[i]-(velocity+V{.9,manual?2.:.9,-1.5*pose[i].y})*dt;
    }
    void step(double steer){
        if(phase==Ready||phase==Done)return;
        time+=dt;
        hitch={.66*std::sin(.68*time),.78,-8-11.5*time};
        if(phase==Spill){
            fall+=dt;
            velocity.y-=gravity*dt;
            velocity.x*=.988;velocity.z*=.988;
            deck=deck+velocity*dt;
            if(deck.y<0){deck.y=0;velocity.y*=-.3;}
            for(int i=0;i<11;i++){
                V p=man.body[i],v=(p-man.prev[i])*.998;
                man.prev[i]=p;man.body[i]=p+v+V{0,-gravity*dt*dt,0};
            }
            for(int k=0;k<6;k++){
                for(auto j:bones)man.constrain(j,1);
                for(auto j:braces)man.constrain(j,.21);
                for(int i=0;i<11;i++){
                    man.solid(i,{0,-.5,man.body[i].z},{12,.5,5},0,{});
                    for(double d:hurdles)man.solid(i,{0,.26,-d},{1.8,.26,.19},0,{});
                    for(int j=0;j<7;j++)man.solid(i,vehicle(j)+V{0,.72,0},{1,.72,2.05},0,{0,0,traffic[j].speed});
                    V q=man.body[i];
                    if(q.y<.20)man.prev[i]=q-(q-man.prev[i])*.88;
                }
            }
            damage=man.impact;
            if(fall>=2.3)phase=Done;
            return;
        }
        V rope=hitch-(board+V{0,1.07,-.6});
        V dir=unit(rope);
        double stretch=rope.len()-slack;
        double damp=dot(V{.4488*std::cos(.68*time),0,-11.5}-velocity,dir);
        tension=stretch>0?std::clamp(19.*stretch+6.*damp,0.,38.):0;
        velocity.x+=(dir.x*tension+steer*20.-velocity.x*3.9)*dt;
        velocity.z+=(dir.z*tension-velocity.z*.16)*dt;
        velocity.y-=gravity*dt;
        V prior=board;
        board=board+velocity*dt;
        if(board.y<0){board.y=0;velocity.y=0;}
        deck=board;poseRider();
        if(std::abs(board.x)>4.6){spill(false);return;}
        for(double d:hurdles){
            if(std::abs(board.z+d)<.46&&std::abs(board.x)<1.98&&board.y<.5){spill(false);return;}
            if(-prior.z<d&&-board.z>=d&&std::abs(board.x)<1.98)cleared++;
        }
        for(int i=0;i<7;i++){
            V delta=board-vehicle(i);
            if(std::abs(delta.z)<2.32&&std::abs(delta.x)<1.22){spill(false);return;}
            if(delta.z< -2.32&&!(passed&(1<<i))){
                passed|=1<<i;if(std::abs(delta.x)<1.85)nearMiss++;
            }
        }
        if(-board.z>=finish)phase=Done;
    }
};
}

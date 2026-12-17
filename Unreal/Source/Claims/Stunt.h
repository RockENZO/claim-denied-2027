#pragma once
#include <algorithm>
#include <cmath>
#include <array>

namespace Roof {
struct V {
    double x=0,y=0,z=0;
    V operator+(V q) const {return {x+q.x,y+q.y,z+q.z};}
    V operator-(V q) const {return {x-q.x,y-q.y,z-q.z};}
    V operator*(double s) const {return {x*s,y*s,z*s};}
    double len() const {return std::sqrt(x*x+y*y+z*z);}
};
struct Joint {int a,b;};
constexpr Joint bones[]={{0,1},{1,2},{1,3},{3,4},{1,5},{5,6},{0,7},{7,8},{0,9},{9,10}};
constexpr Joint braces[]={{0,2},{3,5},{7,9},{1,7},{1,9},{0,3},{0,5}};
constexpr V pose[]={{0,.96,1.26},{0,1.29,1.03},{0,1.54,.93},{-.36,1.1,.9},{-.29,1.055,.64},{.36,1.1,.9},{.29,1.055,.64},{-.14,.5,1.18},{-.16,.15,1.39},{.14,.5,1.18},{.16,.15,1.13}};
constexpr double dt=1./120;
struct Crate { V p,v; bool hit=false; double spin=0; };
struct Game {
    enum Phase { Ready, Drive, Fall, Result } phase=Ready;
    V cart{}, vel{};
    std::array<V,11> body{},prev{};
    std::array<Crate,30> crates{};
    double time=0,fall=0,rest=0,impact=0;
    int hits=0, worst=0;
    bool manual=false;
    bool won()const{return manual&&hits>=5;}
    Game(){
        seat();
        for(int i=0;i<30;i++){
            int j=i%15;
            crates[i].p={double(j%5-2)*1.07+(i<15?0:2.5),.51+1.02*(j/5),i<15?-31.:-40.};
        }
    }
    void seat(){for(int i=0;i<11;i++) body[i]=cart+pose[i];}
    void eject(bool voluntary){
        if(phase!=Drive) return;
        phase=Fall; manual=voluntary;
        for(int i=0;i<11;i++)
            prev[i]=body[i]-(vel+V{(i%2?.4:-.4),voluntary?6.7:3.9,-1.8-pose[i].y*2.4})*dt;
    }
    int score()const{return hits*500+int(impact*45)+(manual&&hits?750:0);}
    void constrain(Joint j,double strength){
        V d=body[j.b]-body[j.a];
        V adjust=d*((1-(pose[j.b]-pose[j.a]).len()/std::max(.0001,d.len()))*.5*strength);
        body[j.a]=body[j.a]+adjust; body[j.b]=body[j.b]-adjust;
    }
    void step(double axis,bool brake){
        if(phase==Ready||phase==Result)return;
        time+=dt;
        if(phase==Drive){
            vel.x+=(axis*24-vel.x*3.8)*dt;
            vel.z=std::clamp(vel.z+(brake?16.:-9.)*dt,-21.,0.);
        }
        cart=cart+vel*dt;
        if(std::abs(cart.x)>7.4){cart.x=std::copysign(7.4,cart.x);vel.x*=-.5;}
        if(phase==Drive){
            seat();
            if(cart.z<=-25 || time>12) eject(false);
        }
        if(phase!=Fall)return;
        fall+=dt;
        // Wheels keep rolling after the rider leaves. Only the stop bar reverses them.
        vel=vel*.998;
        if(cart.z< -25.1){cart.z=-25.1;vel.z=std::abs(vel.z)*.18;}
        if(vel.z>0)vel=vel*.975;
        for(int i=0;i<11;i++){
            V p=body[i],v=(p-prev[i])*.999;
            prev[i]=p;
            body[i]=p+v+V{0,-13*dt*dt,0};
            for(auto& c:crates){
                if(c.hit)continue;
                V d=body[i]-c.p;
                if(std::abs(d.x)<.68&&std::abs(d.y)<.68&&std::abs(d.z)<.68){
                    c.hit=true; hits++;
                    c.v=v*(.52/dt)+V{-d.x*6,3.+hits%4,0};
                    prev[i]=body[i]-v*.54;
                    if(v.len()/dt>impact){impact=v.len()/dt;worst=i;}
                }
            }
        }
        for(int k=0;k<7;k++){
            for(auto j:bones)constrain(j,1);
            for(auto j:braces)constrain(j,.22);
            for(int i=0;i<11;i++){
                auto& p=body[i];
                double floor=i==2?.21:.115;
                if(p.y<floor){
                    V v=p-prev[i];
                    if(-v.y/dt>impact){impact=-v.y/dt;worst=i;}
                    p.y=floor;
                    prev[i]=p-V{v.x*.88,std::abs(v.y)*.23,v.z*.88};
                }
                p.x=std::clamp(p.x,-7.8,7.8);
                p.z=std::max(-63.,p.z);
            }
        }
        for(auto& c:crates){
            c.v.y-=13*dt; c.p=c.p+c.v*dt;
            if(c.hit)c.spin+=dt*std::min(7.,c.v.len()*.62);
            if(c.p.y<.51){c.p.y=.51;c.v={c.v.x*.9,std::abs(c.v.y)*.34,c.v.z*.9};}
        }
        // Resolve stacked box contacts bottom-up, including the boxes above a gap.
        for(int pass=0;pass<3;pass++)for(size_t a=0;a<crates.size();a++)
            for(size_t b=a+1;b<crates.size();b++){
                auto &u=crates[a], &w=crates[b];
                V d=w.p-u.p;
                double x=std::abs(d.x),y=std::abs(d.y),z=std::abs(d.z);
                if(x>=1||y>=1||z>=1)continue;
                if(y>=x&&y>=z){
                    auto &lo=d.y>=0?u:w, &hi=d.y>=0?w:u;
                    hi.p.y=lo.p.y+1;
                    if(hi.v.y<lo.v.y)hi.v.y=lo.v.y;
                }else{
                    bool alongX=x>z;
                    double &p=alongX?u.p.x:u.p.z, &q=alongX?w.p.x:w.p.z;
                    double &v=alongX?u.v.x:u.v.z, &r=alongX?w.v.x:w.v.z;
                    double dir=q>=p?1:-1;
                    double offset=(dir-(q-p))*.5;
                    p-=offset;q+=offset;
                    if((v-r)*dir>0){double impulse=(v-r)*.58;v-=impulse;r+=impulse;}
                }
            }
        rest=(body[0]-prev[0]).len()<.005?rest+dt:0;
        if(rest>1.15||fall>5)phase=Result;
    }
};
}

#pragma once
#include "Stunt.h"
namespace Roof {
// Square arena with an open drop. All impulses use metres and seconds.
struct Bumper {
    static constexpr double edge=15;
    struct Car {
        V p,v;
        double yaw=0,spin=0,cooldown=0,drop=0;
        V nose()const{return {std::sin(yaw),0,-std::cos(yaw)};}
    };
    enum Phase {Ready,Driving,Exit,Done} phase=Ready;
    Car cars[4]={{{0,0,10},{},0},{{-9,0,0},{},1.57},{{0,0,-10},{},3.14},{{9,0,0},{},-1.57}};
    unsigned broken=0;
    double time=0,ending=0,peak=0,last=-1,camYaw=0;
    bool bailed=false;
    Game rider;
    static V prop(int i){
        double d=(i%6-2.5)*3.9;
        switch(i/6){
            case 0:return {d,0,13.35};
            case 1:return {d,0,-13.35};
            case 2:return {13.35,0,d};
            default:return {-13.35,0,d};
        }
    }
    int rivals()const{return !cars[1].drop+!cars[2].drop+!cars[3].drop;}
    bool fell()const{return bailed?rider.body[0].y<-.5:cars[0].drop>0;}
    bool won()const{return !bailed&&!cars[0].drop&&rivals()==0;}
    int smashed()const{int n=0;for(unsigned b=broken;b;b>>=1)n+=b&1;return n;}
    static constexpr int rivalFee=350,ventFee=70,survivorFee=1800;
    int score()const{return (3-rivals())*rivalFee+smashed()*ventFee+(won()?survivorFee:0);}
    void boost(){
        auto &c=cars[0];
        if(phase==Driving&&c.cooldown<=0){c.v=c.v+c.nose()*9.8;c.cooldown=2.8;}
    }
    void bail(){
        if(phase!=Driving)return;
        bailed=true;phase=Exit;rider.phase=Game::Fall;
        auto &c=cars[0];V f=c.nose(),side={-f.z,0,f.x};
        rider.side=side;
        for(int i=0;i<11;i++){
            V q=(pose[i]-pose[0])*rider.stature;
            rider.body[i]=c.p+side*q.x-f*q.z+V{0,1.1+q.y,0};
            rider.prev[i]=rider.body[i]-(c.v+f*(3+q.y*2)+V{0,4,0})*dt;
        }
    }
    void step(double steer,double gas){
        if(phase==Ready||phase==Done)return;
        if(phase==Exit){
            ending+=dt;
            if(bailed)rider.freeFall(edge);
            if(ending>=1.6){phase=Done;return;}
        }else time+=dt;
        for(int i=0;i<4;i++){
            auto &c=cars[i];
            if(c.drop){c.drop+=dt;c.v.y-=gravity*dt;c.p=c.p+c.v*dt;continue;}
            if(phase==Exit)continue;
            V f=c.nose(),side={-f.z,0,f.x};
            double drive=gas,turn=steer;
            if(i){
                int target=(i+1)%4;
                if(cars[target].drop||std::fmod(time+i*1.9,7.)<3.)target=0;
                V seek=cars[target].p+cars[target].v*.24-c.p;
                V aim=unit(seek);
                if(std::max(std::abs(c.p.x),std::abs(c.p.z))>13.8)aim=unit(aim-unit(c.p)*1.12);
                turn=std::clamp(std::atan2(dot(aim,side),dot(aim,f))*1.6,-1.,1.);
                drive=dot(f,aim)>.5?.83:.12;
                if(c.cooldown<=0&&seek.len()<5&&dot(f,aim)>.97){c.v=c.v+f*3;c.cooldown=4;}
            }
            c.cooldown=std::max(0.,c.cooldown-dt);
            c.yaw+=(turn*2.55+c.spin)*dt;c.spin*=.967;
            c.v=c.v+(f*(drive*(i?12.:14.))-side*(dot(c.v,side)*3.6)-c.v*(i?1.04:1.56))*dt;
            c.p=c.p+c.v*dt;
            for(int k=0;k<24;k++)if(!(broken&(1u<<k))&&(c.p-prop(k)).len()<1.36){
                if(!i){broken|=1u<<k;last=time;c.v=c.v*.88;}
            }
        }
        if(phase!=Driving)return;
        for(int i=0;i<4;i++)for(int j=i+1;j<4;j++){
            auto &a=cars[i],&b=cars[j];
            if(a.drop||b.drop)continue;
            V d=b.p-a.p;double dist=d.len();
            if(dist>=2.22)continue;
            V n=dist>1e-7?unit(d):V{1,0,0};
            a.p=a.p-n*((2.22-dist)*.5);b.p=b.p+n*((2.22-dist)*.5);
            double closing=dot(a.v-b.v,n);
            if(closing<=0)continue;
            V kick=n*(closing*.87);
            a.v=a.v-kick;b.v=b.v+kick;
            double slip=dot(a.v-b.v,V{-n.z,0,n.x})*.14;
            a.spin+=slip;b.spin-=slip;
            if(!i&&closing>1){peak=std::max(peak,closing);last=time;}
        }
        for(auto &c:cars)if(!c.drop&&std::max(std::abs(c.p.x),std::abs(c.p.z))>edge)c.drop=dt;
        camYaw+=std::remainder(cars[0].yaw-camYaw,6.283185307)*dt*7.;
        if(cars[0].drop||!rivals()||time>=90.-1e-7)phase=Exit;
    }
};
}

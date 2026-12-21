#pragma once
#include "Stunt.h"
namespace Roof {
struct Golf {
    enum Phase {Ready,Count,Drive,Bail,Done} phase=Ready;
    static constexpr double edge=67;
    static constexpr V stamps[]={{-12,0,5},{12,0,-21},{-40,0,24},{44,0,-28}};
    static constexpr V trees[]={{-11,0,40},{-17,0,37},{14,0,33},{18,0,31},{-24,0,12},{-29,0,14},{23,0,11},{27,0,14},{-14,0,-22},{-8,0,-26},{21,0,-14},{32,0,-22},{-33,0,-43},{33,0,-46},{-44,0,32},{-47,0,29},{-12,0,-54},{11,0,-52}};
    static constexpr V signs[]={{0,0,16},{-18,0,19},{16,0,5},{-31,0,-16},{24,0,-35},{0,0,-49},{-41,0,35},{46,0,37},{36,0,-9}};
    static constexpr V holes[]={{9,0,25},{-17,0,-13},{32,0,21},{-38,0,-36},{6,0,-37}};
    static constexpr V bunkers[]={{-10,0,29},{14,0,14},{-27,0,-25},{33,0,34},{10,0,-32},{-42,0,11}};
    static double creek(double x){return -4+4*sin(.12*x);}
    static double smooth(double x){x=std::clamp(x,0.,1.);return x*x*(3-2*x);}
    static double sand(V p){
        double d=2;
        for(auto b:bunkers){double x=(p.x-b.x)/7,z=(p.z-b.z)/4;d=std::min(d,x*x+z*z+.12*sin(p.x));}
        return 1-smooth((d-.8)/.5);
    }
    static double ramp(V p){
        double z=p.z-4;
        return (1-smooth((std::abs(p.x)-3)/1.8))*smooth((9-z)/7)*smooth((z+2)/4)*2.55;
    }
    static double height(V p){
        double x=p.x,z=p.z;
        double h=1.35+.68*sin(x*.17+z*.06)+.61*cos(z*.2)+.47*sin(x*.21-z*.13);
        double bank=smooth((std::abs(z-creek(x))-2.8)/5.2);
        double rim=std::max(0.,std::max(std::abs(x),std::abs(z))-60);
        return -.37+bank*(h+.37-.39*sand(p))+ramp(p)+.032*rim*rim;
    }
    static V normal(V p){
        V x={.1,0,0},z={0,0,.1};
        return unit({height(p-x)-height(p+x),.2,height(p-z)-height(p+z)});
    }
    V pos={0,0,48},vel{};
    double yaw=0,steer=0,spin=0,bank=0,pitch=0,turn=0,cam=0,clock=0,time=0,air=0,longest=0,wet=0,travel=0,age=0,peak=0,hit=-9;
    unsigned broken=0,flags=0;
    double struck[9]{};
    int ticks=0;
    Game man;
    Golf(){pos.y=height(pos);seat();}
    V forward()const{return {sin(yaw),0,-cos(yaw)};}
    V right()const{return {cos(yaw),0,sin(yaw)};}
    V world(V q)const{
        double x=q.x*cos(bank)-q.y*sin(bank),y=q.y*cos(bank)+q.x*sin(bank);
        return pos+right()*x+V{0,y*cos(pitch)-q.z*sin(pitch),0}-forward()*(q.z*cos(pitch)+y*sin(pitch));
    }
    void seat(){
        std::array<V,11> points={V{0,.92,.1},V{0,1.26,.05},V{0,1.52,0}};
        for(int s=0;s<2;s++){
            double k=s?1:-1;
            points[3+2*s]={.26*k,1.14,-.16};points[4+2*s]={.18*k,1.16,-.45};
            points[7+2*s]={.16*k,.86,-.36};points[8+2*s]={.17*k,.44,-.59};
        }
        man.phase=Game::Fall;man.side=right()*cos(bank)+V{0,sin(bank),0};
        for(int i=0;i<11;i++){
            V q=points[i];if(i!=4&&i!=6&&i!=8&&i!=10)q=points[0]+(q-points[0])*man.stature;
            q.x-=.29;man.body[i]=world(q);
        }
    }
    void bail(){
        if(phase!=Drive)return;
        phase=Bail;age=0;longest=std::max(longest,air);
        for(int i=0;i<11;i++){
            V q=man.body[i]-pos;
            V v=vel+V{-q.z,0,q.x}*turn-right()*(3.8+q.y*.85)+forward()*(q.y*.9)+V{0,2.65+.35*q.x,0};
            man.prev[i]=man.body[i]-v*dt;
        }
    }
    void tumble(){
        age+=dt;man.fall=age;
        for(int i=0;i<11;i++){
            V p=man.body[i];
            man.body[i]=p+(p-man.prev[i])*(p.y<0?.92:.999)+V{0,-gravity*dt*dt,0};
            man.prev[i]=p;
        }
        // Use the moving canopy's own plane so the edge also follows body roll.
        V roofUp=world({0,1,0})-pos,roofSide=world({1,0,0})-pos,roofBack=world({0,0,1})-pos;
        for(int pass=0;pass<7;pass++){
            for(auto j:bones)man.constrain(j,1);
            for(auto j:braces)man.constrain(j,.22);
            man.jointLimits();man.torsoContacts();
            for(int i=0;i<11;i++){
                V &p=man.body[i];double r=man.stature*(i==2?.183:i<2?.15:.09);
                double floor=height(p)+r;
                if(p.y<floor){
                    V v=(p-man.prev[i])*(1/dt),n=normal(p);
                    double speed=-dot(n,v);
                    if(speed>man.impact){man.impact=speed;man.worst=i;}
                    p.y=floor;man.prev[i]=p-groundImpact(v,n,.18,.46)*dt;
                }
                V local=p-pos;
                double headroom=1.947-dot(local,roofUp);
                if(age<.35&&headroom<r&&std::abs(dot(local,roofSide))<.89&&std::abs(dot(local,roofBack))<1.26){
                    V v=(p-man.prev[i])*(1/dt);
                    p=p-roofUp*(r-headroom);
                    man.prev[i]=p-(v-roofUp*std::max(0.,dot(v-vel,roofUp)))*dt;
                }
                // The unoccupied cart can still catch a tumbling performer.
                if(age>.24&&p.y>pos.y&&p.y<pos.y+.78){
                    V d=p-pos;double x=dot(d,right()),z=dot(d,forward());
                    if(std::abs(x)<.73+r&&std::abs(z)<1.24+r){
                        V n=right()*(x<0?-1:1);
                        V v=(p-man.prev[i])*(1/dt);
                        p=p+n*(.73+r-std::abs(x));
                        man.prev[i]=p-(v+n*std::max(0.,dot(vel-v,n)))*dt;
                    }
                }
            }
        }
        man.trackRoll();
        if(age>=3.6)phase=Done;
    }
    int props()const{return __builtin_popcount(broken);}
    int pins()const{return __builtin_popcount(flags);}
    int stunts()const{return (longest>.24?750:0)+(wet>.12?450:0);}
    int score()const{return props()*350+pins()*550+stunts();}
    void step(double steerInput,double gas){
        if(phase==Ready||phase==Done)return;
        clock+=dt;
        if(phase==Count){if(clock>=3)phase=Drive;return;}
        bool driving=phase==Drive;
        if(driving)time=++ticks*dt;
        else gas=steerInput=0;
        steer+=(steerInput-steer)*(1-exp(-dt*8));
        V f=forward(),s=right(),n=normal(pos);
        double speed=dot(vel,f),lateral=dot(vel,s),sandiness=sand(pos);
        bool ground=pos.y<=height(pos)+.035&&vel.y<.6+dot(vel-V{0,vel.y,0},n)*(-1/n.y);
        bool water=pos.y<0;
        if(driving&&water)wet+=dt;
        double grip=water?3.5:8-3*sandiness;
        if(ground){
            double drive=gas*speed<0?12.:gas<0?4.:7.7;
            double resistance=(water?1.45:.09+sandiness*.59)+.021*std::abs(speed);
            double pull=gas*drive-speed*resistance+gravity*dot(n,f);
            double next=speed+pull*dt;
            if(!gas||speed*gas<0)next-=std::clamp(next,-dt*1.4,dt*1.4);
            double sideForce=std::clamp(-lateral*10.,-grip,grip)+gravity*dot(n,s);
            vel=vel+f*(std::max(-6.,next)-speed)+s*(sideForce*dt);
            double rate=steer*speed*.32/(1+.016*speed*speed);
            turn+=(rate-turn)*(1-exp(-dt*7));
            bank+=(-atan2(dot(n,s),n.y)+.014*turn*speed-bank)*(1-exp(-dt*8));
            pitch+=(-atan2(dot(n,f),n.y)+.009*pull-pitch)*(1-exp(-dt*9));
        }else{air+=dt;pitch-=.34*dt;}
        bank=std::clamp(bank,-.52,.52);pitch=std::clamp(pitch,-.68,.68);
        yaw+=turn*dt;cam+=(yaw-cam)*(1-exp(-dt*5));
        spin+=speed*dt/.275;
        vel.y-=gravity*dt;pos=pos+vel*dt;
        double floor=height(pos);
        if(pos.y<=floor){
            n=normal(pos);double landing=std::max(0.,-dot(vel,n));
            if(driving&&air>.08){longest=std::max(longest,air);if(landing>peak)peak=landing;if(landing>3)hit=clock;}
            air=0;pos.y=floor;
            double limit=vel.len();
            vel.y=-(vel.x*n.x+vel.z*n.z)/n.y;
            if(vel.len()>limit&&limit>0)vel=unit(vel)*limit;
        }
        if(!ground&&pos.y-floor<.035&&vel.y<=0)air=0;
        if(driving)longest=std::max(air,longest);
        if(driving)travel+=std::hypot(vel.x,vel.z)*dt;
        for(double *axis:{&pos.x,&pos.z})if(std::abs(*axis)>edge){
            auto &v=axis==&pos.x?vel.x:vel.z;
            *axis=std::copysign(edge,*axis);v*=-.34;hit=clock;
        }
        auto obstacle=[&](V tree,double radius){
            V d=pos-tree;d.y=0;double gap=d.len();
            if(gap>=radius)return;
            V away=gap>.0001?unit(d):f*-1;
            pos=pos+away*(radius-gap);
            double speed=-dot(vel,away);
            if(speed>0){
                vel=vel+away*(1.27*speed);
                if(driving){peak=std::max(peak,speed);hit=clock;}
            }
        };
        for(auto tree:trees)obstacle(tree,1.23);
        for(auto stamp:stamps)obstacle(stamp,3.46);
        if(driving){
            auto targets=[&](const auto &list,unsigned &bits,double radius){
                int i=0;for(V at:list){
                    unsigned bit=1u<<i++;
                    if(!(bits&bit)&&std::hypot(at.x-pos.x,at.z-pos.z)<radius&&pos.y<height(at)+2.3){
                        if(&bits==&broken)struck[i-1]=clock;
                        bits|=bit;vel=vel*.84;hit=clock;
                    }
                }
            };
            targets(signs,broken,1.54);targets(holes,flags,1.06);
            seat();
            if(ticks>=10800)phase=Done;
        }else tumble();
    }
};
}

#pragma once
#include <algorithm>
// The selected event changes immediately. Only its presentation interpolates.
struct MenuMotion {
    static constexpr int count=6;
    double from[count]{}, elapsed=.26, reveal=1;

    bool enabled=false;
    static double ease(double t){
        t=std::clamp(t,0.,1.);
        return t*t*(3-2*t);
    }
    double envelope(double age,double duration,double attack,double release)const{
        if(age<0||age>=duration)return 0;
        return enabled?ease(age/attack)*ease((duration-age)/release):1;
    }
    double weight(int i,int selected)const{
        double t=ease(elapsed/.26);
        return from[i]*(1-t)+(i==selected?t:0);
    }
    void turn(int current){
        if(!enabled)return;
        for(int i=0;i<count;i++)from[i]=weight(i,current);
        elapsed=0;
    }
    void cross(bool enteringMenu){
        if(!enabled)reveal=enteringMenu?1:0;
    }
    bool advance(double seconds,bool inMenu){
        double target=inMenu?1:0;
        if(elapsed>=.26&&reveal==target)return false;
        elapsed=std::min(.26,elapsed+seconds);
        reveal=std::clamp(reveal+(inMenu?1:-1)*seconds/.30,0.,1.);
        return true;
    }
};
static MenuMotion motion;

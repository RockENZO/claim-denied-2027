#pragma once
#include "Vehicle.h"
#include <cstdint>
namespace Roof {
// Passers-by shared by the street and the yard: how they stand, take fright and get knocked over.
struct People {
    enum Role:uint8_t {Sweeper,Cane,Magenta,Cap};
    struct Walker {
        enum State:uint8_t {Stroll,Dodge,Down} state=Stroll;
        double s=0,x=0,sense=1,phase=0,alarm=0,noticed=0,still=0,impact=0;
        bool struck=false;          // by the performer, not by a car
        V p,v,side{1,0,0};
        std::array<V,11> body{},prev{};
    };
    static double reaction(Role r){return r==Cane?.62:.28;}
    static double legs(Role r){return r==Cane?.75:2.5;}
    // Facing local -z, like every other pose in the game.
    static void stance(Role role,double phase,double alarm,bool walking,V *out){
        double swing=walking?1:0,c=std::cos(phase),n=std::sin(phase);
        out[0]={0,.95-.05*alarm,0};out[1]={0,1.35-.06*alarm,-.02+.05*alarm};out[2]={0,1.61-.06*alarm,-.03+.06*alarm};
        if(role==Cane){out[1].z-=.09;out[2].z-=.15;out[2].y-=.03;}
        for(int k=0;k<2;k++){
            double sign=k?1:-1,step=k?c:-c,lift=std::max(0.,(k?-n:n))*swing;
            double reach=role==Cane?.13:.25;
            V ankle={sign*(.12+.1*alarm),.15+.09*lift*(1-alarm),-step*reach*swing*(1-alarm)+sign*.12*alarm};
            out[8+2*k]=ankle;
            V hip=out[0]+V{sign*.1,-.09,0},leg=ankle-hip;V along=unit(leg),bend=unit(V{0,0,-1}-along*dot(V{0,0,-1},along));
            out[7+2*k]=(hip+ankle)*.5+bend*std::sqrt(std::max(.0004,.395*.395-dot(leg,leg)*.25));
            V elbow={sign*.27,1.06,.02+step*.10*swing},wrist={sign*.26,.83,-.10+step*.2*swing};
            if(role==Sweeper){
                // Both hands on the handle, brushing across the pavement.
                double brush=.16*std::sin(phase);
                elbow={sign*.27,1.06,-.14};wrist={brush*(k?1:.6)+.04*sign,k?.92:1.14,-.33};
            }else if(role==Cane&&k){elbow={.25,1.07,-.08};wrist={.26,.86,-.26+.05*step*swing};}
            // Startled: arms out, weight low.
            double flail=.07*std::sin(phase*3+k*2);
            V wideElbow={sign*.40,1.20+flail,-.06},wideWrist={sign*.60,1.38+2*flail,-.16};
            elbow=elbow*(1-alarm)+wideElbow*alarm;wrist=wrist*(1-alarm)+wideWrist*alarm;
            // Keep the solver's limb lengths, so nothing snaps when the body is let go.
            out[3+2*k]=out[1]+unit(elbow-out[1])*(pose[3]-pose[1]).len();
            out[4+2*k]=out[3+2*k]+unit(wrist-out[3+2*k])*(pose[4]-pose[3]).len();
        }
    }
    struct Bone {int a,b;double r;};
    static constexpr Bone limbs[]={{0,1,.15},{1,2,.12},{7,8,.06},{9,10,.06},{0,7,.08},{0,9,.08},{3,4,.045},{5,6,.045},{1,3,.05},{1,5,.05}};
    struct Near {double s,t,gap;V n;};
    // Closest points of two bones.
    static Near nearest(V a0,V a1,V b0,V b1){
        V u=a1-a0,v=b1-b0,w=a0-b0;
        double a=std::max(1e-9,dot(u,u)),b=dot(u,v),c=std::max(1e-9,dot(v,v)),d=dot(u,w),e=dot(v,w),det=a*c-b*b;
        double s=det>1e-9?std::clamp((b*e-c*d)/det,0.,1.):.5,t=(b*s+e)/c;
        if(t<0){t=0;s=std::clamp(-d/a,0.,1.);}else if(t>1){t=1;s=std::clamp((b-d)/a,0.,1.);}
        V gap=w+u*s-v*t;double l=gap.len();return {s,t,l,l>1e-6?gap*(1/l):V{0,1,0}};
    }
    static bool meets(const Game &a,const Walker &w){
        for(auto &m:limbs)for(auto &n:limbs)
            if(nearest(a.body[m.a],a.body[m.b],w.body[n.a],w.body[n.b]).gap<m.r*a.stature+n.r)return true;
        return false;
    }
    struct Blow {int part=-1;double speed=0;};
    // Bone against bone. Momentum one body loses is exactly what the other one gains.
    // massA and massB are one joint's share of each body. Returns the worst blow to the first.
    static Blow tangle(Game &a,double massA,Walker &w,double massB){
        Blow worst;
        for(auto &m:limbs)for(auto &n:limbs){
            V &p0=a.body[m.a],&p1=a.body[m.b],&q0=w.body[n.a],&q1=w.body[n.b];
            Near c=nearest(p0,p1,q0,q1);double reach=m.r*a.stature+n.r;if(c.gap>=reach)continue;
            double f[4]={1-c.s,c.s,1-c.t,c.t};
            double soft=(f[0]*f[0]+f[1]*f[1])/massA+(f[2]*f[2]+f[3]*f[3])/massB;
            V pace=(p0-a.prev[m.a])*f[0]+(p1-a.prev[m.b])*f[1]-(q0-w.prev[n.a])*f[2]-(q1-w.prev[n.b])*f[3];
            double closing=std::max(0.,-dot(pace,c.n)),kick=closing*1.1/soft,push=std::min(.06,reach-c.gap)/soft;
            auto give=[&](V &now,V &old,double share){V move=c.n*(push*share);now=now+move;old=old+move-c.n*(kick*share);};
            give(p0,a.prev[m.a],f[0]/massA);give(p1,a.prev[m.b],f[1]/massA);
            give(q0,w.prev[n.a],-f[2]/massB);give(q1,w.prev[n.b],-f[3]/massB);
            double felt=kick/dt/massA*std::max(f[0],f[1]),pain=kick/dt/massB*std::max(f[2],f[3]);
            if(felt>worst.speed)worst={f[0]>f[1]?m.a:m.b,felt};
            w.impact=std::max(w.impact,pain);w.still=0;
        }
        return worst;
    }
};
}

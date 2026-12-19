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
        // Fixed-step balance state travels with the replay, including a half-finished step.
        V escape,drift,lean,leanRate,launch,landing;
        double progress=1,gait=0;
        int foot=0;
        bool posed=false;
    };
    static double reaction(Role r){return r==Cane?.62:.28;}
    static double legs(Role r){return r==Cane?.75:2.5;}
    // Facing local -z, like every other pose in the game.
    static void stance(Role role,double phase,double alarm,double swing,double urgency,V *out){
        double c=std::cos(phase),n=std::sin(phase);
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
            // One hand shields the face, the other reaches out for balance.
            double flail=.04*std::sin(phase*2+k*2);
            V wideElbow={sign*.36,1.19+flail,-.12};
            V wideWrist=k?V{.24,1.52+flail,-.31}:V{-.63,1.29+flail,-.20};
            double reachOut=alarm*(.56+.44*urgency);
            if(role==Cane&&k)reachOut*=.35;
            elbow=elbow*(1-reachOut)+wideElbow*reachOut;wrist=wrist*(1-reachOut)+wideWrist*reachOut;
            // Keep the solver's limb lengths, so nothing snaps when the body is let go.
            out[3+2*k]=out[1]+unit(elbow-out[1])*(pose[3]-pose[1]).len();
            out[4+2*k]=out[3+2*k]+unit(wrist-out[3+2*k])*(pose[4]-pose[3]).len();
        }
    }
    // Commit to a direction, then brake even if the threat disappears in one tick.
    static V evade(Walker &w,double speed){
        V delta=w.escape*speed-w.drift;
        w.drift=w.drift+delta*std::min(1.,(speed>0?19.:15.)*dt/std::max(1e-8,delta.len()));
        return w.drift*dt;
    }
    static void balance(Walker &w,Role role,V face,bool walking){
        V right={-face.z,0,face.x},up={0,1,0};
        if(w.posed){
            double angle=std::atan2(w.side.x*right.z-w.side.z*right.x,dot(w.side,right));
            double turn=std::clamp(angle,-6*dt,6*dt);
            right=w.side*std::cos(turn)+V{-w.side.z,0,w.side.x}*std::sin(turn);
            face={right.z,0,-right.x};
        }else w.gait=walking?1:0;
        w.gait+=((walking?1.:0.)-w.gait)*dt*12;
        w.side=right;
        V local[11];stance(role,w.phase,w.alarm,w.gait,std::min(1.,w.drift.len()/legs(role)),local);
        w.prev=w.body;
        for(int k=0;k<11;k++)w.body[k]=w.p+right*local[k].x+up*local[k].y-face*local[k].z;
        if(!w.posed){w.prev=w.body;w.posed=true;return;}
        // A damped torso follows the push-off and overshoots as the feet brake.
        V target=w.drift*.049+face*(.075*w.alarm);
        w.leanRate=w.leanRate+((target-w.lean)*155-w.leanRate*16)*dt;
        w.lean=w.lean+w.leanRate*dt;
        if(w.state!=Walker::Dodge&&w.alarm<.001)return;
        V feet[2]={w.prev[8],w.prev[10]};
        if(w.progress>=1&&w.state==Walker::Dodge&&w.alarm>.08){
            double worst=.105;
            for(int k=0;k<2;k++){
                V goal=w.p+right*(k?.17:-.17)+w.drift*.135+up*.15;
                double gap=(goal-feet[k]).len();
                if(gap>worst){worst=gap;w.foot=k;w.launch=feet[k];w.landing=goal+w.drift*.043;w.progress=0;}
            }
        }
        if(w.progress<1){
            double t=w.progress=std::min(1.,w.progress+dt/(role==Cane?.235:.148));
            feet[w.foot]=w.launch+(w.landing-w.launch)*(t*t*(3-2*t))+up*(.105*std::sin(M_PI*t));
        }
        // The support shoe may still be above the ground when startled mid-stride.
        int planted=1-w.foot;
        feet[planted].y=std::max(w.p.y+.15,feet[planted].y-1.8*dt);
        double brace=std::min(1.,w.alarm*3);
        w.body[0]=w.body[0]-up*(.067*w.alarm+.035*std::sin(M_PI*w.progress)*brace);
        w.body[1]=w.body[1]+w.lean-up*(.09*w.alarm);
        w.body[2]=w.body[2]+w.lean*1.4-up*(.12*w.alarm);
        for(int k=0;k<2;k++){
            int ankle=8+k*2;
            V foot=w.body[ankle]*(1-brace)+feet[k]*brace;
            V hip=w.body[0]+right*(k?.1:-.1)-up*.09;
            V leg=foot-hip;
            if(leg.len()>.785){leg=unit(leg)*.785;foot=hip+leg;}
            V along=unit(leg),bend=unit(face-along*dot(face,along));
            w.body[ankle]=foot;
            w.body[ankle-1]=(foot+hip)*.5+bend*std::sqrt(std::max(.0004,.395*.395-dot(leg,leg)*.25));
            for(int j=3+2*k;j<=4+2*k;j++){
                int parent=j%2?1:j-1;
                V goal=w.body[j]+w.lean-up*(.09*w.alarm);
                V follow=w.prev[j]+(goal-w.prev[j])*(1-brace+brace*dt*(j%2?24:16));
                w.body[j]=w.body[parent]+unit(follow-w.body[parent])*(pose[j]-pose[parent]).len();
            }
        }
    }
    static void release(Walker &w,bool performer){
        w.state=Walker::Down;w.struck=performer;w.still=0;
        // Keep the actual velocity at each joint. Limit outliers from pose corrections.
        for(int k=0;k<11;k++){
            V relative=w.body[k]-w.prev[k]-w.v*dt;
            if(relative.len()>6*dt)w.prev[k]=w.body[k]-w.v*dt-unit(relative)*(6*dt);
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

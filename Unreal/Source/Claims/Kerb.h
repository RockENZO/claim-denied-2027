#pragma once
#include "TowRoute.h"
#include <cstdint>
namespace Roof {
// What stands along the kerb in the 2007 street: wheelie bins, two kinds of mailbox and people on foot.
struct Kerb {
    enum Kind:uint8_t {Bin,Tin,Wood};
    struct Site {double s,x;Kind kind;};
    // Bins wait at the kerb edge, mailboxes where the pavement meets the grass.
    static constexpr Site sites[]={
        {14,5.75,Bin},{39,5.75,Bin},{64.5,5.8,Bin},{65.4,5.9,Bin},{70,6.1,Bin},{86,5.8,Bin},{86.9,5.75,Bin},{105.5,5.9,Bin},{141,5.8,Bin},{141.9,5.9,Bin},{157,5.9,Bin},
        {10.5,-5.8,Bin},{37.5,-5.8,Bin},{38.4,-5.9,Bin},{80,-5.9,Bin},{80.9,-5.8,Bin},{106,-5.8,Bin},{145,-5.8,Bin},{145.9,-5.9,Bin},
        {10,7.8,Tin},{17.5,7.8,Wood},{27,7.8,Tin},{41,7.8,Wood},{65.5,7.8,Tin},{73.5,7.8,Wood},{80,7.8,Tin},{87,7.8,Wood},{104,7.8,Tin},{139,7.8,Wood},{146,7.8,Tin},{155,7.8,Wood},{168,7.8,Tin},
        {12,-7.8,Wood},{17.5,-7.8,Tin},{36,-7.8,Wood},{41,-7.8,Tin},{76,-7.8,Wood},{83.5,-7.8,Tin},{93,-7.8,Wood},{107,-7.8,Tin},{144,-7.8,Wood},{156,-7.8,Tin},{169,-7.8,Wood}};
    static constexpr int count=sizeof(sites)/sizeof(sites[0]);
    static V half(int kind){return kind==Bin?V{.29,.54,.35}:V{.25,.14,.13};}
    static double mass(int kind){return kind==Bin?14:kind==Tin?4.5:6;}
    static constexpr double post=1.07;   // height of a mailbox's middle
    struct Prop {
        V p,v;double tip=0,tipRate=0,toward=0,spin=0,omega=0,still=0,grace=0;
        bool loose=false,hit=false;
    };
    std::array<Prop,count> props{};

    // People. Positions are station and offset until somebody knocks them over.
    enum Role:uint8_t {Sweeper,Cane,Magenta,Cap};
    struct Beat {double s,x,range,pace;Role role;};
    static constexpr Beat beats[]={{16,6.7,0,0,Sweeper},{41,-6.6,2,1.1,Magenta},{78,6.9,4,.55,Cane},{80,-6.8,3.5,1.2,Cap},
        {106,-6.9,2.5,.5,Cane},{143,6.8,2.2,1.1,Magenta},{157,-6.7,0,0,Sweeper},{167.5,6.6,1.2,1,Cap}};
    static constexpr int crowd=sizeof(beats)/sizeof(beats[0]);
    struct Walker {
        enum State:uint8_t {Stroll,Dodge,Down} state=Stroll;
        double s=0,x=0,sense=1,phase=0,alarm=0,noticed=0,still=0,impact=0;
        bool struck=false;          // by the performer, not by a car
        V p,v,side{1,0,0};
        std::array<V,11> body{},prev{};
    };
    std::array<Walker,crowd> people{};
    static double reaction(Role r){return r==Cane?.62:.28;}
    static double legs(Role r){return r==Cane?.75:2.5;}

    Kerb(){
        for(int i=0;i<count;i++){
            auto &o=props[i];Route r(sites[i].s);V at=r.p+r.right*sites[i].x;
            o.p=at+V{0,Route::height(at)+(sites[i].kind==Bin?half(Bin).y:post),0};
            o.spin=-r.angle;
        }
        for(int i=0;i<crowd;i++){auto &w=people[i];w.s=beats[i].s;w.x=beats[i].x;w.phase=i*1.7;place(i);}
    }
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
    void place(int i){
        auto &w=people[i];if(w.state==Walker::Down)return;
        Route r(w.s);V at=r.p+r.right*w.x;at.y=Route::height(at);w.p=at;
        // Walk along the pavement. Standing people and startled ones turn toward the road.
        bool walking=beats[i].range>0&&w.alarm<.5;
        V face=walking?r.forward*w.sense:r.right*(w.x>0?-1.:1.),right={-face.z,0,face.x};
        V local[11];stance(beats[i].role,w.phase,w.alarm,walking,local);
        for(int k=0;k<11;k++)w.body[k]=at+right*local[k].x+V{0,local[k].y,0}-face*local[k].z;
        w.side=right;
    }
    // board: where the performer is. They only react to somebody riding toward them.
    void stroll(int i,bool coming,V board,V velocity){
        auto &w=people[i];if(w.state==Walker::Down)return;
        auto &beat=beats[i];V before=w.p;
        V d=w.p-board;d.y=0;double pace=std::hypot(velocity.x,velocity.z);
        V dir=pace>.5?V{velocity.x/pace,0,velocity.z/pace}:V{};
        double ahead=dot(d,dir),lead=ahead/std::max(1.,pace);V wide=d-dir*ahead;
        bool danger=coming&&pace>2&&ahead>-.5&&lead<1.35&&wide.len()<1.5;
        w.noticed=danger?w.noticed+dt:std::max(0.,w.noticed-dt*.3);
        if(w.noticed>reaction(beat.role)&&danger){
            w.state=Walker::Dodge;
            // Away from the rider, which is usually toward the lawns.
            Route r(w.s);double away=dot(wide,r.right);if(std::abs(away)<.12)away=w.x;
            if(std::abs(away)<1.35)w.x=std::clamp(w.x+std::copysign(legs(beat.role)*dt,away),w.x>0?5.35:-9.6,w.x>0?9.6:-5.35);
        }
        bool alarmed=w.state==Walker::Dodge&&(danger||d.len()<9);
        w.alarm+=((alarmed?1.:0.)-w.alarm)*std::min(1.,dt*(alarmed?11:2.2));
        if(w.state==Walker::Dodge&&!alarmed&&w.alarm<.04)w.state=Walker::Stroll;
        if(w.state==Walker::Stroll&&beat.range>0){
            w.s+=w.sense*beat.pace*dt;
            if(std::abs(w.s-beat.s)>beat.range)w.sense=w.s>beat.s?-1:1;
            w.phase+=beat.pace*dt*(beat.role==Cane?11:6.2);
        }else w.phase+=dt*(w.alarm>.3?4:2.6);
        place(i);
        V moved=w.p-before;w.v=moved*(1/dt);
    }
    void topple(int i,bool performer){
        auto &w=people[i];if(w.state==Walker::Down)return;
        w.state=Walker::Down;w.struck=performer;w.still=0;
        for(int k=0;k<11;k++)w.prev[k]=w.body[k]-w.v*dt;
    }
    static V corner(const Prop &o,int kind){
        // Footprint in the prop's own axes, upright or lying along its fall line.
        V h=half(kind);double c=std::cos(o.tip),s=std::sin(o.tip),low=std::min(h.x,h.z);
        double along=h.y*s,a=std::abs(std::sin(o.toward)),b=std::abs(std::cos(o.toward));
        return {h.x*c+(low*s)+along*a-(low*s)*a,h.y*c+low*s,h.z*c+(low*s)+along*b-(low*s)*b};
    }
    // Squared radius of gyration about the middle. A blow off centre spins more than it throws.
    static double gyration(int kind){V h=half(kind);return (h.y*h.y+h.x*h.x)/3;}
    static double carried(int kind,double arm){double k=gyration(kind);return mass(kind)*k/(k+arm*arm);}
    // dv is the change at the middle, from a blow at height arm above it.
    void knock(int i,V dv,double arm,bool performer){
        auto &o=props[i];int kind=sites[i].kind;
        double flat=std::hypot(dv.x,dv.z);
        if(!o.loose){
            o.loose=true;
            double angle=std::atan2(dv.x,dv.z)-o.spin;
            o.toward=arm<0?angle+3.14159265358979:angle;
        }
        o.tipRate=std::clamp(o.tipRate+flat*std::abs(arm)/gyration(kind)*.5+flat*.2,-12.,12.);
        o.omega=std::clamp(o.omega+flat*.5*(i%2?1:-1),-7.,7.);
        o.v=o.v+dv;o.still=0;
        if(performer)o.hit=true;
    }
    void roll(int i){
        auto &o=props[i];o.grace=std::max(0.,o.grace-dt);if(!o.loose||o.still>.6)return;
        int kind=sites[i].kind;constexpr double flat=1.5707963267948966;
        o.v.y-=gravity*dt;o.p=o.p+o.v*dt;
        // Past the balance point its own weight takes it down.
        o.tipRate+=std::sin(o.tip-.42)*11*dt;o.tip+=o.tipRate*dt;
        if(o.tip>flat){o.tip=flat;o.tipRate*=-.22;}
        if(o.tip<0){o.tip=0;o.tipRate*=-.3;}
        double rest=Route::height(o.p)+corner(o,kind).y;
        if(o.p.y<=rest){
            o.p.y=rest;if(o.v.y<0)o.v.y=o.v.y<-1?-.28*o.v.y:0;
            double pace=std::hypot(o.v.x,o.v.z),keep=pace>1e-6?std::max(0.,1-6.2*dt/pace):0;
            o.v.x*=keep;o.v.z*=keep;o.omega*=.965;
            o.still=pace<.05&&std::abs(o.tipRate)<.1?o.still+dt:0;
        }
        o.spin+=o.omega*dt;
    }
    int bins()const{int n=0;for(int i=0;i<count;i++)n+=props[i].hit&&sites[i].kind==Bin;return n;}
    int mail()const{int n=0;for(int i=0;i<count;i++)n+=props[i].hit&&sites[i].kind!=Bin;return n;}
    int bystanders()const{int n=0;for(auto &w:people)n+=w.struck;return n;}
};
}

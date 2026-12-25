#pragma once
#include "TowRoute.h"
#include "People.h"
#include <cstdint>
namespace Roof {
// What stands along the kerb in the 2007 street: wheelie bins, two kinds of mailbox and people on foot.
struct Kerb:People {
    enum Kind:uint8_t {Bin,Tin,Wood};
    struct Site {double s,x;Kind kind;};
    // Bins wait at the kerb edge, mailboxes where the pavement meets the grass.
    static constexpr Site sites[]={
        {14,5.75,Bin},{39,5.75,Bin},{64.5,5.8,Bin},{65.4,5.9,Bin},{70,6.1,Bin},{86,5.8,Bin},{86.9,5.75,Bin},{105.5,5.9,Bin},{141,5.8,Bin},{141.9,5.9,Bin},{157,5.9,Bin},
        {10.5,-5.8,Bin},{37.5,-5.8,Bin},{38.4,-5.9,Bin},{80,-5.9,Bin},{80.9,-5.8,Bin},{106,-5.8,Bin},{145,-5.8,Bin},{145.9,-5.9,Bin},
        {10,7.8,Tin},{17.5,7.8,Wood},{27,7.8,Tin},{41,7.8,Wood},{65.5,7.8,Tin},{73.5,7.8,Wood},{80,7.8,Tin},{87,7.8,Wood},{104,7.8,Tin},{139,7.8,Wood},{146,7.8,Tin},{155,7.8,Wood},{168,7.8,Tin},
        {12,-7.8,Wood},{17.5,-7.8,Tin},{36,-7.8,Wood},{41,-7.8,Tin},{76,-7.8,Wood},{83.5,-7.8,Tin},{93,-7.8,Wood},{107,-7.8,Tin},{144,-7.8,Wood},{156,-7.8,Tin},{169,-7.8,Wood},
        {183.5,7.8,Tin},{194,7.8,Wood},{204,7.8,Tin},{214,7.8,Wood},{223,7.8,Tin},{232,7.8,Wood},{242.5,7.8,Tin},{252,7.8,Wood},{183.5,-7.8,Tin},{193.5,-7.8,Wood},
        {204,-7.8,Tin},{214.5,-7.8,Wood},{225.5,-7.8,Tin},{239,-7.8,Wood},{248.5,-7.8,Tin},{189.5,5.8,Bin},{210,5.8,Bin},{210.9,5.9,Bin},{244.5,5.8,Bin},{191,-5.8,Bin},
        {209.5,-5.8,Bin},{210.4,-5.9,Bin},{240.5,-5.8,Bin},{280.5,7.8,Wood},{289,7.8,Tin},{298,7.8,Wood},{309,7.8,Tin},{320,7.8,Wood},{329,7.8,Tin},{338,7.8,Wood},
        {280.5,-7.8,Tin},{289.5,-7.8,Wood},{298.5,-7.8,Tin},{309.5,-7.8,Wood},{320.5,-7.8,Tin},{331,-7.8,Wood},{341,-7.8,Tin},{282.5,5.8,Bin},{305,5.8,Bin},{305.9,5.9,Bin},
        {324,5.8,Bin},{324.9,5.9,Bin},{342.5,5.8,Bin},{343.4,5.9,Bin},{288,-5.8,Bin},{314,-5.8,Bin},{314.9,-5.9,Bin},{338,-5.8,Bin},{338.9,-5.9,Bin},{371,7.8,Wood},
        {381.5,7.8,Tin},{390,7.8,Wood},{398.5,7.8,Tin},{407.5,7.8,Wood},{417.5,7.8,Tin},{427,7.8,Wood},{436.5,7.8,Tin},{447,7.8,Wood},{455.5,7.8,Tin},{465,7.8,Wood},
        {476.5,7.8,Tin},{486.5,7.8,Wood},{369.5,-7.8,Tin},{378.5,-7.8,Wood},{389,-7.8,Tin},{399,-7.8,Wood},{410.5,-7.8,Tin},{420,-7.8,Wood},{430.5,-7.8,Tin},{441,-7.8,Wood},
        {451,-7.8,Tin},{459.5,-7.8,Wood},{473.5,-7.8,Tin},{482.5,-7.8,Wood},{373.5,5.8,Bin},{401,5.8,Bin},{401.9,5.9,Bin},{426,5.8,Bin},{445,5.8,Bin},{473.5,5.8,Bin},
        {474.4,5.9,Bin},{376,-5.8,Bin},{376.9,-5.9,Bin},{396.5,-5.8,Bin},{428,-5.8,Bin},{428.9,-5.9,Bin},{453,-5.8,Bin},{479,-5.8,Bin},{518,7.8,Tin},{528,7.8,Wood},
        {538,7.8,Tin},{547.5,7.8,Wood},{558,7.8,Tin},{567.5,7.8,Wood},{578.5,7.8,Tin},{516,-7.8,Wood},{526.5,-7.8,Tin},{537,-7.8,Wood},{546,-7.8,Tin},{554.5,-7.8,Wood},
        {564,-7.8,Tin},{574,-7.8,Wood},{522,5.8,Bin},{522.9,5.9,Bin},{544,5.8,Bin},{544.9,5.9,Bin},{564.5,5.8,Bin},{565.4,5.9,Bin},{525,-5.8,Bin},{543.5,-5.8,Bin},
        {566,-5.8,Bin},{609.5,7.8,Tin},{619.5,7.8,Wood},{629,7.8,Tin},{639.5,7.8,Wood},{649,7.8,Tin},{660,7.8,Wood},{671,7.8,Tin},{682,7.8,Wood},{692.5,7.8,Tin},
        {703,7.8,Wood},{718.5,7.8,Tin},{607,-7.8,Wood},{616.5,-7.8,Tin},{625.5,-7.8,Wood},{634.5,-7.8,Tin},{644.5,-7.8,Wood},{655.5,-7.8,Tin},{666,-7.8,Wood},{677,-7.8,Tin},
        {688.5,-7.8,Wood},{697.5,-7.8,Tin},{708,-7.8,Wood},{719.5,-7.8,Tin},{608,5.8,Bin},{632.5,5.8,Bin},{633.4,5.9,Bin},{653.5,5.8,Bin},{654.4,5.9,Bin},{674.5,5.8,Bin},
        {701.5,5.8,Bin},{618,-5.8,Bin},{640,-5.8,Bin},{640.9,-5.9,Bin},{664,-5.8,Bin},{664.9,-5.9,Bin},{684,-5.8,Bin},{710,-5.8,Bin},{751,7.8,Wood},{761.5,7.8,Tin},
        {771,7.8,Wood},{782,7.8,Tin},{792,7.8,Wood},{801,7.8,Tin},{812,7.8,Wood},{754.5,-7.8,Tin},{763,-7.8,Wood},{774.5,-7.8,Tin},{786,-7.8,Wood},{797,-7.8,Tin},
        {808,-7.8,Wood},{752.5,5.8,Bin},{773.5,5.8,Bin},{795,5.8,Bin},{795.9,5.9,Bin},{756,-5.8,Bin},{777.5,-5.8,Bin},{799,-5.8,Bin},{799.9,-5.9,Bin},{842,7.8,Tin},
        {853,7.8,Wood},{863,7.8,Tin},{874,7.8,Wood},{884,7.8,Tin},{895,7.8,Wood},{903.5,7.8,Tin},{913.5,7.8,Wood},{922.5,7.8,Tin},{845,-7.8,Wood},{856,-7.8,Tin},
        {867,-7.8,Wood},{876.5,-7.8,Tin},{885.5,-7.8,Wood},{897,-7.8,Tin},{908,-7.8,Wood},{918,-7.8,Tin},{927.5,-7.8,Wood},{851.5,5.8,Bin},{873,5.8,Bin},{896.5,5.8,Bin},
        {897.4,5.9,Bin},{916.5,5.8,Bin},{917.4,5.9,Bin},{852,-5.8,Bin},{878.5,-5.8,Bin},{910.5,-5.8,Bin},{929.5,-5.8,Bin}};
    static constexpr int count=sizeof(sites)/sizeof(sites[0]);
    static V half(int kind){return kind==Bin?V{.29,.54,.35}:V{.25,.14,.13};}
    static double mass(int kind){return kind==Bin?14:kind==Tin?4.5:6;}
    static constexpr double post=1.07;   // height of a mailbox's middle
    struct Prop {
        V p,v;double tip=0,tipRate=0,toward=0,spin=0,omega=0,still=0,grace=0;
        // Fixed to the ground, independent of the detached box's subsequent spin.
        float postYaw=0,postLean=0,postRate=0,postRest=0;
        bool loose=false,hit=false;
    };
    std::array<Prop,count> props{};

    // People. Positions are station and offset until somebody knocks them over.
    struct Beat {double s,x,range,pace;Role role;};
    static constexpr Beat beats[]={{16,6.7,0,0,Sweeper},{41,-6.6,2,1.1,Magenta},{78,6.9,4,.55,Cane},{80,-6.8,3.5,1.2,Cap},
        {106,-6.9,2.5,.5,Cane},{143,6.8,2.2,1.1,Magenta},{157,-6.7,0,0,Sweeper},{167.5,6.6,1.2,1,Cap},
        {240,6.7,1.2,1.2,Cap},{208,-6.6,0,0,Cap},{242,-6.7,0,0,Sweeper},{384.5,6.6,0,0,Magenta},{423.5,6.9,1.2,1.2,Cap},{466.5,6.5,0,0,Cap},
        {433,-6.6,0,0,Sweeper},{531.5,6.5,0,0,Magenta},{530,-6.7,1.2,0.5,Cane},{575.5,-6.5,0,0,Cap},{615,6.8,1.2,0.5,Cane},{699,6.8,1.2,1.2,Cap},
        {628,-6.6,0,0,Sweeper},{662,-6.7,1.2,0.5,Cane},{699,-6.9,0,0,Sweeper},{775,6.5,0,0,Magenta},{870,6.6,1.2,1.1,Magenta},{910,6.6,1.2,0.5,Cane},
        {859.5,-6.8,2,1.2,Cap},{895,-6.8,0,0,Magenta}};
    static constexpr int crowd=sizeof(beats)/sizeof(beats[0]);
    std::array<Walker,crowd> people{};
    // Getting back up (AIR-05's moves): the stand-up in progress, how long they have lain still, and a raised fist.
    std::array<Recovery,crowd> up{};
    std::array<double,crowd> rest{},grudge{};
    // She never lets go of the handle, not even on her back, as in the original. The ferrule is a
    // constrained point mass, so the shaft can swing clear during a fall.
    struct Stick {
        static constexpr double length=.80,rubber=.018;
        // The middle of the handle, in the fist: a hand's length past the wrist.
        static V handle(const Walker &w){return w.body[6]+unit(w.body[6]-w.body[5])*.09;}
        V tip{},velocity{};
        // Swing the ferrule up out of the ground without changing the length. True if it had to.
        static bool rest(V grip,V &next,V front){
            bool planted=false;
            for(int j=0;j<5;j++){
                double ground=Route::height(next)+rubber;
                if(next.y>=ground-1e-6)break;
                double dy=std::min(length,ground-grip.y);
                V across={next.x-grip.x,0,next.z-grip.z};
                if(across.len()<.0001)across=front;
                next=grip+unit(across)*std::sqrt(std::max(0.,length*length-dy*dy))+V{0,dy,0};
                planted=true;
            }
            return planted;
        }
        void step(const Walker &w,const Recovery &up,bool start=false){
            V grip=handle(w),front=unit({w.side.z,0,-w.side.x});
            if(front.len()<.5)front={0,0,-1};
            double control=w.state==Walker::Down?0:w.state==Walker::Rise?
                Game::ease((up.time/up.slow-2.25)/1.45):1;
            double lift=Game::ease(w.alarm);
            V aim=grip+front*(.12+.66*lift)-V{0,.80-.62*lift,0};   // startled, she points it at whatever is coming
            V next=start?aim:tip+velocity*dt;
            next.y-=gravity*dt*dt;
            // Critically damped return toward the walking posture.
            next=next+(aim-next)*(control*340*dt*dt);
            V d=next-grip;
            d=d.len()>.0001?unit(d):V{0,-1,0};
            next=grip+d*length;
            bool planted=rest(grip,next,front);
            V v=(next-tip)*(1/dt);
            velocity=start?V{}:v*(std::min(1.,12./std::max(.001,v.len()))*
                std::exp(-dt*(1.6+control*31+(planted?18:0))));
            tip=next;
        }
    };
    std::array<Stick,crowd> sticks{};
    // Two of the six keep a headscarf and a long skirt; the rest are dressed as in the original.
    static constexpr bool scarfed(int i){return i==4||i==18;}
    static constexpr double fume=2.4;
    // Somebody back on their feet away from their spot walks there first.
    bool astray(int i)const{auto &w=people[i];return std::abs(w.x-beats[i].x)>.05||std::abs(w.s-beats[i].s)>beats[i].range+.05;}

    Kerb(){
        for(int i=0;i<count;i++){
            auto &o=props[i];Route r(sites[i].s);V at=r.p+r.right*sites[i].x;
            o.p=at+V{0,Route::height(at)+(sites[i].kind==Bin?half(Bin).y:post),0};
            o.spin=-r.angle;
        }
        for(int i=0;i<crowd;i++){auto &w=people[i];w.s=beats[i].s;w.x=beats[i].x;w.phase=i*1.7;place(i);if(beats[i].role==Cane)sticks[i].step(w,up[i],true);}
    }
    void place(int i){
        auto &w=people[i];if(w.state==Walker::Down)return;
        Route r(w.s);V at=r.p+r.right*w.x;at.y=Route::height(at);w.p=at;
        // Walk along the pavement. Standing people and startled ones turn toward the road.
        bool home=w.state==Walker::Stroll&&grudge[i]<=0&&astray(i);
        bool walking=(beats[i].range>0||home)&&w.state==Walker::Stroll&&grudge[i]<=0;
        V face=r.forward*w.sense;
        if(home){double across=beats[i].x-w.x,ahead=std::clamp(beats[i].s-w.s,-beats[i].range,beats[i].range)+beats[i].s-w.s;
            face=std::abs(across)>.05?unit(r.right*across+r.forward*(ahead*.3)):r.forward*(ahead>0?1.:-1.);}
        balance(w,beats[i].role,walking?face:r.right*(w.x>0?-1.:1.),walking);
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
        Route r(w.s);
        if(w.noticed>reaction(beat.role)&&danger&&w.state==Walker::Stroll){
            double away=dot(wide,r.right);
            w.escape=r.right*std::copysign(1.,std::abs(away)<.12?w.x:away);
            w.state=Walker::Dodge;
        }
        if(w.state==Walker::Dodge){
            V shift=evade(w,danger&&dot(wide,w.escape)<1.18?legs(beat.role):0.);
            double x=w.x+dot(shift,r.right);
            w.x=std::clamp(x,w.x>0?5.35:-9.6,w.x>0?9.6:-5.35);
            if(x!=w.x)w.drift={};
        }
        bool alarmed=w.state==Walker::Dodge&&(danger||d.len()<9);
        w.alarm+=((alarmed?1.:0.)-w.alarm)*std::min(1.,dt*(alarmed?11:2.2));
        if(w.state==Walker::Dodge&&!alarmed&&w.alarm<.04)w.state=Walker::Stroll;
        if(w.state==Walker::Stroll&&grudge[i]<=0&&astray(i)){
            // Back across to where they were, at their own pace.
            double pace=beat.role==Cane?.55:1.1,across=beat.x-w.x;
            if(std::abs(across)>.05)w.x+=std::copysign(std::min(std::abs(across),pace*dt),across);
            else{double to=std::clamp(w.s,beat.s-beat.range,beat.s+beat.range);w.s+=std::copysign(std::min(std::abs(to-w.s),pace*dt),to-w.s);}
            w.phase+=pace*dt*(beat.role==Cane?11:6.2);
        }else if(w.state==Walker::Stroll&&beat.range>0){
            w.s+=w.sense*beat.pace*dt;
            if(std::abs(w.s-beat.s)>beat.range)w.sense=w.s>beat.s?-1:1;
            w.phase+=beat.pace*dt*(beat.role==Cane?11:6.2);
        }else w.phase+=dt*(w.alarm>.3?4:2.6);
        place(i);
        V moved=w.p-before;w.v=moved*(1/dt);
    }
    void topple(int i,bool performer){
        auto &w=people[i];if(w.state==Walker::Down)return;
        People::release(w,performer);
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
            if(kind!=Bin){
                // The mounting bracket and post absorb part of the initial blow.
                // Later car or body hits act on the free box, never on its old post.
                double impulse=mass(kind)*flat;
                o.postYaw=std::atan2(dv.x,dv.z)-o.spin;
                o.postRate=std::min(8.,impulse*.13);
                o.postRest=std::clamp((impulse-6)*.021,0.,1.31);
                dv=dv*(kind==Tin?.65:.59);
                flat=std::hypot(dv.x,dv.z);
            }
            double angle=std::atan2(dv.x,dv.z)-o.spin;
            o.toward=arm<0?angle+3.14159265358979:angle;
        }
        o.tipRate=std::clamp(o.tipRate+flat*std::abs(arm)/gyration(kind)*.5+flat*.2,-12.,12.);
        o.omega=std::clamp(o.omega+flat*.5*(i%2?1:-1),-7.,7.);
        o.v=o.v+dv;o.still=0;
        if(performer)o.hit=true;
    }
    void roll(int i){
        auto &o=props[i];o.grace=std::max(0.,o.grace-dt);if(!o.loose)return;
        if(o.postRate!=0||o.postLean!=o.postRest){
            o.postRate+=(90*(o.postRest-o.postLean)-13*o.postRate)*dt;
            o.postLean+=o.postRate*dt;
            if(std::abs(o.postRate)<.002&&std::abs(o.postLean-o.postRest)<.001){
                o.postRate=0;o.postLean=o.postRest;
            }
        }
        if(o.still>.6)return;
        int kind=sites[i].kind;constexpr double flat=1.5707963267948966;
        o.v.y-=gravity*dt;o.p=o.p+o.v*dt;
        // Past the balance point its own weight takes it down.
        o.tipRate+=std::sin(o.tip-.42)*11*dt;o.tip+=o.tipRate*dt;
        if(o.tip>flat){o.tip=flat;o.tipRate*=-.22;}
        if(o.tip<0){o.tip=0;o.tipRate*=-.3;}
        double rest=Route::height(o.p)+corner(o,kind).y;
        if(o.p.y<=rest){
            o.p.y=rest;
            double down=std::max(0.,-o.v.y);
            if(down>0)o.v.y=down>1?.28*down:0;
            // The first ground strike costs horizontal speed as well as height.
            double loss=6.2*dt;
            if(kind!=Bin&&down>1)loss+=(down+o.v.y)*(Route::roadOffset(o.p)>7.5?.39:.24);
            double pace=std::hypot(o.v.x,o.v.z),keep=pace>1e-6?std::max(0.,1-loss/pace):0;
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

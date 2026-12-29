#pragma once
#include "People.h"

namespace Roof {
// The crew member by the stop bar. Arms by his sides until a cart is on him, then both hands up at his chest, as in the
// original; if one swings across at him he gets out of its way. Fixed step and self-contained, so a take can record him.
struct Marshal {
    static constexpr double plane=-24.6,home=.22,limit=1.2;   // stands between the two lanes, with room to go towards Ed's
    static constexpr double reaction=.15,legs=1.8,flank=.34,cartHalf=.36,clear=1.05;
    People::Walker w;
    std::array<V,11> body{};V side{1,0,0};   // what is drawn: his balance plus where he looks and what his hands do
    double shock=0,look=0,crash=0,clock=0,moved=0;
    // What he shouts, once per fright: 0 a cart going past, 1 a cart at him, 2 somebody in the air. Counted, so a take can cue it.
    int cries=0,cry=0;double hoarse=9;
    bool roaming=false;V front{0,0,1};
    explicit Marshal(bool duel=false){
        roaming=duel;
        w.p=duel?V{home,0,plane}:V{8.75,-.24,plane};
        front=duel?V{0,0,1}:unit({-.62,0,.78});
        People::balance(w,People::Cap,front,false);show();
    }
    struct Threat {double gap=9,time=9,way=0;bool passing=false;};
    // How narrowly a cart, or whoever came off one, will miss him over the next second if nothing changes. A body thrown
    // sideways off the bar counts as much as a cart coming down the lane.
    Threat judge(const Game &g)const{
        Threat t;auto consider=[&](V p,V v,double half,double nose,double wall){
            for(int k=0;k<=8;k++){
                double time=k*.13,x=std::min(p.x+v.x*std::min(time,.7),wall),z=p.z+v.z*time;
                double gap=std::hypot(x-w.p.x,std::max(0.,std::abs(z-w.p.z)-nose))-half-flank;
                if(gap<t.gap){t.gap=gap;t.time=time;t.way=w.p.x>=x?1:-1;}
            }
            t.passing|=v.z<-2&&std::abs(p.x-w.p.x)<3.6&&p.z>w.p.z-.9&&(p.z-nose-w.p.z)<-v.z*.4;
        };
        const double lane=g.lane==0?7.4:g.lane+2.65;   // the kerb of his own lane stops the cart
        if(g.phase==Game::Drive||g.phase==Game::Fall)consider(g.cart,g.vel,cartHalf,.6,lane);
        if(g.phase==Game::Fall)consider(g.body[0],(g.body[0]-g.prev[0])*(1/dt),.40,.2,lane+.4);
        return t;
    }
    static bool crashed(const Game &g){return g.phase==Game::Fall||(g.phase==Game::Result&&!g.stopped);}
    void step(const Game &player,const Game *rival){
        clock+=dt;
        Threat t=judge(player);bool passing=t.passing,wreck=crashed(player);
        if(rival){Threat r=judge(*rival);passing|=r.passing;wreck|=crashed(*rival);if(r.gap<t.gap)t=r;}
        const bool danger=roaming&&t.gap<.9;
        w.noticed=danger?w.noticed+dt:std::max(0.,w.noticed-dt);
        const bool startled=danger&&w.noticed>reaction;
        if(startled&&w.state==People::Walker::Stroll&&(limit-w.p.x)*t.way>.12){w.state=People::Walker::Dodge;w.escape={t.way,0,0};moved=0;}
        if(w.state==People::Walker::Dodge){
            // Once he goes he takes a full step, even if the cart straightens up again.
            double left=w.escape.x>0?limit-w.p.x:w.p.x+limit;
            bool on=left>w.drift.len()*.09&&(moved<.34||(danger&&t.gap<clear));
            double was=w.p.x;w.p=w.p+People::evade(w,on?legs:0);moved+=std::abs(w.p.x-was);
            if(!on&&w.drift.len()<.02&&w.progress>=1)w.state=People::Walker::Stroll;
        }
        // After a scare he stays on his toes: knees bent, feet where they landed.
        const double wary=moved>0?.36:0,goal=startled||w.state==People::Walker::Dodge?1:wary;
        w.alarm+=(goal-w.alarm)*std::min(1.,dt*(goal>w.alarm?11:2.2));
        People::balance(w,People::Cap,front,false,.18,.12);
        crash=wreck?crash+dt:0;
        hoarse+=dt;
        const int word=startled?1:wreck&&crash<=dt*1.5&&roaming?2:passing?0:-1;
        if(word>=0&&hoarse>1.5&&(shock<.2||word)&&!(cries&&word==cry)){cry=word;cries++;hoarse=0;}
        const bool fright=passing||startled||w.state==People::Walker::Dodge;
        const double want=fright||(wreck&&crash<2.2)?1:wreck?.45:0;
        shock+=std::clamp(want-shock,-dt/1.1,dt/.2);
        // His eyes stay on the nearest cart still coming, or on whoever came off one.
        auto subject=[&](const Game &g){return crashed(g)?g.body[0]:g.cart;};
        V see=subject(player);if(rival){V other=subject(*rival);if((other-w.p).len()+.6<(see-w.p).len())see=other;}
        V d=see-w.p,right={-front.z,0,front.x};
        double angle=std::clamp(std::atan2(dot(d,right),dot(d,front)),-1.05,1.05);
        look+=std::clamp((angle-look)*dt*6,-3.2*dt,3.2*dt);
        show();
    }
    // Hands and gaze go on top of the balance, so neither can pop while his feet are busy.
    void show(){
        const V up={0,1,0},base=w.side;const double s=Game::ease(shock),yaw=look*.8;
        auto spin=[](V v,double a){double c=std::cos(a),n=std::sin(a);return V{v.x*c-v.z*n,v.y,v.x*n+v.z*c};};
        body=w.body;V hip=body[0];
        side=spin(base,yaw);V ahead={side.z,0,-side.x};
        for(int i:{1,2})body[i]=hip+spin(body[i]-hip,yaw)-ahead*(s*(i==1?.03:.02))-up*(s*(i==1?.01:.035));
        for(int k=0;k<2;k++){
            const double out=k?1:-1,beat=std::sin(clock*9+k*2.1)*.028*s;
            // Neck to elbow, neck to wrist: hanging, then forearms folded up in front of the chest.
            V rest[2]={{out*.27,-.29,.01},{out*.255,-.53,-.06}},fold[2]={{out*.30,-.27,-.10},{out*.10,-.10+beat+(k?.05:0),-.33+beat}};
            auto place=[&](int j){V l=rest[j]*(1-s)+fold[j]*s;return body[1]+side*l.x+up*l.y-ahead*l.z;};
            V elbow=place(0),wrist=place(1);
            body[4+2*k]=wrist;body[3+2*k]=People::hinge(body[1],body[4+2*k],People::segment(1,3),People::segment(3,4),elbow-(body[1]+wrist)*.5);
            // Knees keep over the shoes while the pelvis turns with the trunk.
            V joint=hip+side*(out*.1)-up*.09;
            body[7+2*k]=People::hinge(joint,body[8+2*k],.395,.395,(ahead+V{base.z,0,-base.x})*.5);
        }
    }
    bool settled()const{return w.state==People::Walker::Stroll&&w.progress>=1;}
};
}

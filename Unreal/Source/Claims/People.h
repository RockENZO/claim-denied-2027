#pragma once
#include "Vehicle.h"
#include "Gait.h"
#include <cstdint>
namespace Roof {
// Passers-by shared by the street and the yard: how they stand, take fright and get knocked over.
struct People {
    enum Role:uint8_t {Sweeper,Cane,Magenta,Cap};
    struct Walker {
        enum State:uint8_t {Stroll,Dodge,Down,Rise} state=Stroll;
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
        // The recorded walk, shortened to this person's step: the right foot is out in front at phase 0.
        double t=phase/(2*M_PI)+Gait::walkReach+.5,step=role==Cane?.37:.70,go=swing*(1-alarm);
        auto moved=[&](int j,bool r){return (Gait::joint(Gait::walk,j,r,t)-Gait::mean(Gait::walk,j,r))*go;};
        out[0]={0,.95-.05*alarm,0};out[1]={0,1.35-.06*alarm,-.02+.05*alarm};out[2]={0,1.61-.06*alarm,-.03+.06*alarm};
        for(int j=0;j<3;j++){V m=moved(j,false);out[j]=out[j]+V{m.x*.8,m.y*step,m.z*step};}
        if(role==Cane){out[1].z-=.09;out[2].z-=.15;out[2].y-=.03;}
        for(int k=0;k<2;k++){
            double sign=k?1:-1;
            V foot=moved(Gait::Ankle,k),raised=Gait::joint(Gait::walk,Gait::Ankle,k,t);
            V ankle={sign*(.12+.1*alarm),.15+std::max(0.,raised.y-.172)*step*go,foot.z*step+sign*.12*alarm};
            out[8+2*k]=ankle;
            V hip=out[0]+V{sign*.1,-.09,0},leg=ankle-hip;V along=unit(leg),bend=unit(V{0,0,-1}-along*dot(V{0,0,-1},along));
            out[7+2*k]=(hip+ankle)*.5+bend*std::sqrt(std::max(.0004,.395*.395-dot(leg,leg)*.25));
            V fore=moved(Gait::Elbow,k),palm=moved(Gait::Wrist,k);
            double arm=role==Cane?.45:.85;
            V elbow=V{sign*.27,1.06,.02}+fore*arm,wrist=V{sign*.26,.83,-.10}+palm*arm;
            if(role==Sweeper){
                // Both hands on the handle, brushing across the pavement.
                double brush=.16*std::sin(phase);
                elbow={sign*.27,1.06,-.14};wrist={brush*(k?1:.6)+.04*sign,k?.92:1.14,-.33};
            }else if(role==Cane&&k){elbow={.25,1.07,-.08};wrist={.26,.86,-.26+palm.z*.2};}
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
    // How level a walking shoe is drawn: flat while it bears weight, free to peel and swing once it lifts.
    static double level(const Walker &w,int k){return 1-.85*Game::ease((w.body[8+2*k].y-w.p.y-.158)/.05)*w.gait*(1-w.alarm);}
    // Commit to a direction, then brake even if the threat disappears in one tick.
    static V evade(Walker &w,double speed){
        V delta=w.escape*speed-w.drift;
        w.drift=w.drift+delta*std::min(1.,(speed>0?19.:15.)*dt/std::max(1e-8,delta.len()));
        return w.drift*dt;
    }
    // apart: at least this much between the ankles, so a quick sidestep shuffles instead of crossing the legs. 0 leaves it to luck. stride: seconds per such step.
    // Somebody on a stick takes small slow steps as it is, and keeps them.
    static double shuffle(Role r){return r==Cane?0:.18;}
    static void balance(Walker &w,Role role,V face,bool walking,double apart=0,double stride=.135){
        V right={-face.z,0,face.x},up={0,1,0};
        if(w.posed){
            double angle=std::atan2(w.side.x*right.z-w.side.z*right.x,dot(w.side,right));
            double turn=std::clamp(angle,-6*dt,6*dt);
            right=w.side*std::cos(turn)+V{-w.side.z,0,w.side.x}*std::sin(turn);
            // The hips wait for the shoes: whoever spins round to look must bring a foot along before turning any further.
            if(apart>0&&w.state==Walker::Dodge&&w.alarm>.3){
                auto shoe=[&](int k){return w.progress<1&&w.foot==k?w.landing:w.body[8+2*k];};   // one in the air counts where it will land
                const V feet=shoe(1)-shoe(0);const double open=dot(feet,right);
                if(open<.12&&open<dot(feet,w.side))right=w.side;
            }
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
            double worst=.105;const int last=w.foot;
            for(int n=0;n<2;n++){
                const int k=apart>0&&last?1-n:n;
                V goal=w.p+right*(k?.17:-.17)+w.drift*.135+up*.15,landing=goal+w.drift*.043;
                if(apart>0){
                    const double sign=k?1:-1;
                    auto clear=[&](V p){return p+right*(sign*std::max(0.,apart-sign*dot(p-feet[1-k],right)));};
                    goal=clear(goal);landing=clear(landing);
                }
                double gap=(goal-feet[k]).len();
                // A shuffle takes turns: the same foot twice in a row would end in the splits.
                if(gap>worst||(apart>0&&k!=last&&gap>.105)){worst=gap;w.foot=k;w.launch=feet[k];w.landing=landing;w.progress=0;}
            }
        }
        if(w.progress<1){
            w.landing.y=w.p.y+.15;   // on a slope the ground has moved since the step began
            double t=w.progress=std::min(1.,w.progress+dt/(role==Cane?.235:apart>0?stride:.148));
            const double rise=std::sin(M_PI*t);
            feet[w.foot]=w.launch+(w.landing-w.launch)*(t*t*(3-2*t))+up*(apart>0?.08*rise*rise:.105*rise);
        }
        // The support shoe may still be above the ground when startled mid-stride.
        int planted=1-w.foot;
        feet[planted].y=std::max(w.p.y+.15,feet[planted].y-1.8*dt);
        double brace=std::min(1.,w.alarm*3);
        w.body[0]=w.body[0]-up*(.067*w.alarm+.035*std::sin(M_PI*w.progress)*brace);
        w.body[1]=w.body[1]+w.lean-up*(.09*w.alarm);
        w.body[2]=w.body[2]+w.lean*1.4-up*(.12*w.alarm);
        // Low enough that the trailing leg still has some bend left when it pushes off.
        if(apart>0)for(int k:{0,1,2})w.body[k]=w.body[k]-up*(.06*w.alarm);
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
    // Middle joint of a two-bone limb, bent toward a hint. The far end is pulled in when out of reach.
    static V hinge(V root,V &end,double upper,double lower,V hint){
        V d=end-root;double reach=std::max(1e-6,d.len()),most=(upper+lower)*.995,least=std::abs(upper-lower)+.02;
        if(reach>most||reach<least){double to=reach>most?most:least;d=d*(to/reach);end=root+d;reach=to;}
        V along=unit(d),bend=hint-along*dot(hint,along);
        if(bend.len()<1e-4)bend=V{along.y,-along.x,0}+V{0,0,.01};
        double a=(upper*upper-lower*lower+reach*reach)/(2*reach);
        return root+along*a+unit(bend)*std::sqrt(std::max(0.,upper*upper-a*a));
    }
    static double segment(int a,int b){return (pose[a]-pose[b]).len();}
    // Back on their feet: sit up or push up, one knee, hands on thighs, upright. The right shoe is planted
    // where they will stand, and every stage is solved with the ragdoll's own bone lengths.
    struct Recovery {
        std::array<V,11> from{};V fromSide{1,0,0},base{},face{0,0,-1};double time=0,slow=1;bool prone=false;
        static constexpr double stages[]={.95,.45,.85,.65,.30,.65};
        double length()const{double t=0;for(double s:stages)t+=s;return t*slow;}
    };
    struct Frame {V hip,spine,head,hand[2],foot[2],elbow[2],knee[2];};
    static Frame read(const std::array<V,11> &b){
        Frame f;f.hip=b[0];f.spine=unit(b[1]-b[0]);f.head=unit(b[2]-b[1]);
        for(int k=0;k<2;k++){f.hand[k]=b[4+2*k];f.foot[k]=b[8+2*k];f.elbow[k]=unit(b[3+2*k]-(b[1]+b[4+2*k])*.5);f.knee[k]=unit(b[7+2*k]-(b[0]+b[8+2*k])*.5);}
        return f;
    }
    // Key poses with the feet's final spot as origin, facing -z.
    static Frame key(int which,bool prone){
        constexpr V ahead{0,.3,-1},under{0,-1,-.25},back{0,-.2,1};
        if(which==0&&prone)return {{0,.585,.42},unit({0,.22,-.97}),unit({0,.12,-1}),{{-.21,.08,-.08},{.21,.08,-.08}},{{-.13,.09,.80},{.13,.09,.80}},{{-1,0,.5},{1,0,.5}},{under,under}};
        if(which==0)return {{0,.18,.44},unit({0,.93,.36}),unit({0,.95,-.3}),{{-.30,.08,.84},{.30,.08,.84}},{{-.15,.15,.03},{.13,.15,0}},{back,back},{{-.15,1,-.2},{.15,1,-.2}}};
        if(which==1)return {{0,.585,.42},unit({0,.93,-.37}),unit({0,.96,-.28}),{{-.04,.67,.02},{.14,.64,0}},{{-.13,.09,.80},{.13,.15,0}},{{-1,-.2,.3},{1,-.2,.3}},{under,ahead}};
        return {{0,.80,.15},unit({0,.82,-.57}),unit({0,.86,-.5}),{{-.17,.62,-.09},{.17,.62,-.09}},{{-.13,.15,0},{.13,.15,0}},{{-1,0,.6},{1,0,.6}},{ahead,ahead}};
    }
    // floor(x,z) gives the height of the ground. Returns false once they stand.
    template<class Floor> static bool recover(Walker &w,Recovery &r,Role role,Floor floor){
        r.time+=dt;double t=r.time/r.slow;int at=0;while(at<5&&t>=Recovery::stages[at])t-=Recovery::stages[at++];
        double u=std::clamp(t/Recovery::stages[at],0.,1.),s=u*u*(3-2*u);V right={-r.face.z,0,r.face.x},up={0,1,0};
        auto turn=[&](V l){return right*l.x+up*l.y-r.face*l.z;};
        auto place=[&](V l){V p=r.base+turn(l);p.y+=std::clamp(floor(p.x,p.z)-r.base.y,-.25,.25);return p;};
        std::array<V,11> stood;{V local[11];stance(role,w.phase,0,0,0,local);for(int k=0;k<11;k++)stood[k]=r.base+turn(local[k]);}
        auto posed=[&](int k)->Frame{
            if(k<0)return read(r.from);
            if(k>2)return read(stood);
            Frame f=key(k,r.prone);f.hip=place(f.hip);f.spine=turn(f.spine);f.head=turn(f.head);
            for(int j=0;j<2;j++){f.hand[j]=place(f.hand[j]);f.foot[j]=place(f.foot[j]);f.elbow[j]=turn(f.elbow[j]);f.knee[j]=turn(f.knee[j]);}
            return f;
        };
        // Stages 1 and 4 are pauses: a shake of the head, then a breath with both hands on the thighs.
        static constexpr int before[]={-1,0,0,1,2,2},after[]={0,0,1,2,2,3};
        Frame a=posed(before[at]),b=posed(after[at]);
        auto mix=[&](V p,V q){return p+(q-p)*s;};auto way=[&](V p,V q){V d=mix(p,q);return d.len()>.05?unit(d):unit(d+up*.1);};
        auto carry=[&](V p,V q){V d=q-p;d.y=0;return mix(p,q)+up*(std::min(.13,d.len()*.22)*std::sin(M_PI*u));};
        double sway=at==1||at==4?.22*std::sin(u*4*M_PI)*std::sin(u*M_PI):0;
        auto &o=w.body;w.prev=o;
        o[0]=mix(a.hip,b.hip);o[1]=o[0]+way(a.spine,b.spine)*segment(0,1);o[2]=o[1]+unit(way(a.head,b.head)+right*sway)*segment(1,2);
        // Elbows and knees swing round from where they last were, so a limb never flips through itself.
        auto bend=[&](int root,int mid,int end,V want){
            V was=w.prev[mid]-(w.prev[root]+w.prev[end])*.5;was=was.len()>.02?unit(was):want;
            V along=unit(o[end]-o[root]),side{along.y*want.z-along.z*want.y,along.z*want.x-along.x*want.z,along.x*want.y-along.y*want.x};
            V hint=was*.9+want*.1+side*(dot(was,want)<-.8?.04:0.)+up*(want.y>.5?.08:0.);
            return hinge(o[root],o[end],segment(root,mid),segment(mid,end),hint);
        };
        for(int k=0;k<2;k++){
            o[4+2*k]=carry(a.hand[k],b.hand[k]);o[8+2*k]=carry(a.foot[k],b.foot[k]);
            o[3+2*k]=bend(1,3+2*k,4+2*k,way(a.elbow[k],b.elbow[k]));o[7+2*k]=bend(0,7+2*k,8+2*k,way(a.knee[k],b.knee[k]));
        }
        // Meet the ragdoll's last pose and the standing pose exactly.
        if(!at)for(int k=0;k<11;k++)o[k]=o[k]+(w.prev[k]-o[k])*std::max(0.,1-t*6);
        if(at==5)for(int k=0;k<11;k++)o[k]=o[k]*(1-s*s)+stood[k]*(s*s);
        for(int k=0;k<11;k++){double low=std::max(-.25,floor(o[k].x,o[k].z)-r.base.y)+r.base.y+(k==2?.15:k<2?.16:.06);if(o[k].y<low)o[k].y=std::min(low,o[k].y+(at?1.:s)*(low-o[k].y));}
        w.side=way(at?right:r.fromSide,right);w.p=V{o[0].x,r.base.y,o[0].z};w.v={};
        if(at<5||u<1)return true;
        w.p=r.base;w.side=right;w.state=Walker::Stroll;w.posed=true;w.progress=1;w.gait=w.alarm=w.noticed=w.still=0;
        w.drift=w.lean=w.leanRate={};w.body=stood;w.prev=stood;return false;
    }
    // She never lets go of the handle, not even on her back, as in the original. The ferrule is a
    // constrained point mass, so the shaft can swing clear during a fall.
    struct Stick {
        static constexpr double length=.80,rubber=.018;
        // The middle of the handle, in the fist: a hand's length past the wrist.
        static V handle(const Walker &w){return w.body[6]+unit(w.body[6]-w.body[5])*.09;}
        V tip{},velocity{};
        // Swing the ferrule up out of the ground without changing the length. True if it had to.
        template<class Floor> static bool rest(V grip,V &next,V front,Floor floor){
            bool planted=false;
            for(int j=0;j<5;j++){
                double ground=floor(next)+rubber;
                if(next.y>=ground-1e-6)break;
                double dy=std::min(length,ground-grip.y);
                V across={next.x-grip.x,0,next.z-grip.z};
                if(across.len()<.0001)across=front;
                next=grip+unit(across)*std::sqrt(std::max(0.,length*length-dy*dy))+V{0,dy,0};
                planted=true;
            }
            return planted;
        }
        // floor(p): height of the ground under p.
        template<class Floor> void step(const Walker &w,const Recovery &up,Floor floor,bool start=false){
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
            bool planted=rest(grip,next,front,floor);
            V v=(next-tip)*(1/dt);
            velocity=start?V{}:v*(std::min(1.,12./std::max(.001,v.len()))*
                std::exp(-dt*(1.6+control*31+(planted?18:0))));
            tip=next;
        }
    };
    // A raised fist for whoever did this. Weight 0 leaves the pose exactly as it was.
    static void complain(Walker &w,double weight,double time,bool left=false){
        if(weight<=0)return;
        auto &o=w.body;V right=w.side,front={right.z,0,-right.x},up={0,1,0};
        // Keep the cane in the right hand, shake the free fist instead.
        int elbow=left?3:5,hand=elbow+1;
        V out=left?right*(-1):right;
        V hint=unit(o[elbow]-(o[1]+o[hand])*.5)*(1-weight)+(out*.8-up*.7)*weight;
        V fist=o[1]+out*.30+front*.24+up*(.36+.05*std::sin(time*19));
        o[hand]=o[hand]+(fist-o[hand])*weight;
        o[elbow]=hinge(o[1],o[hand],segment(1,3),segment(3,4),hint);
    }
    // Knees bent, weight down, both palms out at whatever is coming: a groundskeeper trying to stop a cart.
    // Weight 0 leaves the pose exactly as it was.
    static void halt(Walker &w,double weight){
        if(weight<=0)return;
        auto &o=w.body;V right=w.side,front={right.z,0,-right.x},up={0,1,0};
        V drop=up*(-.13*weight)+front*(-.04*weight);
        for(int k:{0,1,2,3,4,5,6})o[k]=o[k]+drop;
        o[1]=o[1]+front*(.06*weight);o[2]=o[2]+front*(.08*weight);
        for(int k=0;k<2;k++){
            double sign=k?1:-1;
            V hip=o[0]+right*(sign*.1)-up*.09;
            o[7+2*k]=hinge(hip,o[8+2*k],.395,.395,unit(front+right*(sign*.35)));
            V palm=o[1]+right*(sign*.27)+front*.5+up*.12;
            o[4+2*k]=o[4+2*k]+(palm-o[4+2*k])*weight;
            o[3+2*k]=hinge(o[1],o[4+2*k],segment(1,3),segment(3,4),unit(right*sign-up*.8));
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

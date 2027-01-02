#pragma once
#include "Yard.h"
namespace Roof {
struct Boulder {double x,d,r;};
constexpr Boulder rocks[]={
    {-3,8,1.4},{2,13,1.3},{-.5,19,.82},{5,24,2},{-5,27,1.9},
    {1,34,1.6},{-3,39,1.2},{4,44,1.4},{-5,53,2},{2,57,1.2},
    {-1,63,.9},{5,72,2},{-4,77,1.55},{.6,83,1.3},{-6,92,1.9},
    {4,98,1.6},{-2,104,1.15},{2,112,1.2},{-5,117,1.7}
};
struct Canyon {
    enum State{Ready,Charging,Flying,Done} state=Ready;
    bool sling=false;
    static constexpr double finish=124;
    static constexpr double prompt=30;               // the flag's own clock: down inside it earns the finish bonus
    double time=0, power=0, angle=38, distance=0, last=-9, abrasion=0, peak=0;
    double slideYards=0;
    int zone=-1, streak=0, best=0, base=0, bonus=0, style=0, hits=0;
    double stamp[6]={-9,-9,-9,-9,-9,-9};
    Game man;
    double balance=.5;   // performer trait: steady people steer their tumble better
    double control()const{return .75+.5*balance;}
    static constexpr double splits[]={22,60,101};
    int gateMask=0,gates=0,lastExtra=0;
    double extraAt=-10;
    static constexpr int gateFee=300,goalFee=200,comboFee=80,abrasionFee=4,bystanderFee=120;
    // Both events run on one 90 second clock. Sling takes: three launches into the same block. Damage stays between launches.
    static constexpr int launches=3,quota=3;static constexpr double shift=90,draw=1.7;
    Yard yard;
    double mass=79./11;                              // one joint's share of the performer
    int broken=0,flown=0,throwHits=0;unsigned goals=0;int lastGoal=-1;
    double clock=0,still=0,drag=0,farthest=0,touchdown=-1;
    bool wet=false,sprung=false,aboard=false,forwarded=false;
    static constexpr double slideGoal=12;            // yards along the ground in one launch
    int addresses()const{int n=0;for(int i=0;i<Yard::GoalCount;i++)n+=goals>>i&1;return n;}
    int extra()const{return sling?yard.salvage:gates*gateFee;}
    static double lane(int i){return i==1?3.4:-3.4;}
    // Keep the precise joints in replay snapshots, separate from six scoring zones.
    int hitPart=-1, previousPart=-1, peakPart=-1;
    V hitLocation{},hitVelocity{};
    double hitSpeed=0;
    // Pinned against the uphill face of a boulder: how long, and which way round it.
    double pinned=0,around=0;V anchor{};
    // Deepest point so far, how long ago, and the side taken once steering alone has not freed the body.
    double mark=0,idle=0,way=0;
    static constexpr double patience=6;
    bool wedged()const{return !sling&&state==Flying&&idle>1.5;}
    double force()const{return std::clamp((idle-patience)/1.2,0.,1.);}
    double slip()const{return std::clamp((pinned-.7)/.8,0.,1.);}
    // The player picks the side. Without input, or where the valley wall closes the gap, take the open one.
    double wayRound(double steer)const{
        V hip=man.body[0];const Boulder *rock=nullptr;double near=1.2*man.stature;
        for(auto &b:rocks){
            double ahead=b.d+hip.z,gap=(hip-center(b)).len()-b.r;
            if(ahead>-.3*b.r&&gap<near){near=gap;rock=&b;}
        }
        if(!rock)return std::abs(steer)>.3?std::copysign(1.,steer):0;
        for(double side:{-1.,1.})if(6.4-(side*rock->x+rock->r)<.5)return -side;
        if(std::abs(steer)>.3)return std::copysign(1.,steer);
        return hip.x>=rock->x?1:-1;
    }
    static double ground(double x,double z,bool flat=false){
        if(flat)return Yard::ground(x,z);
        double d=-z;
        double edge=std::max(0.,std::abs(x)-6.);
        // A raised sandstone spine splits the slope into two playable channels.
        double ridge=0;
        for(double at:splits)if(std::abs(d-at)<8&&std::abs(x)<2.7){
            double u=(d-at)/8,v=x/2.7;
            ridge=1.45*std::pow((1-u*u)*(1-v*v),2);
        }
        return ridge-.57*d+.5*std::sin(d*.45+x*.18)+.19*std::sin(d*1.15-x*.34)
            +.28*std::cos(x*.85+d*.18)+.12*edge*edge;
    }
    // The start: a slab of rock sticking out of the slope. Flat on top, steep sides, `floor` is whatever is there to stand on.
    static constexpr double slab=1.43;
    struct Edge{double x,z;};
    static constexpr Edge rim[]={{-1.25,-.26},{1.75,-.60},{3.1,.55},{3.3,4.2},{-2.4,4.2},{-2.05,.9}};
    // Metres inside the edge of the top; negative beyond it.
    static double inside(double x,double z){
        double least=9;constexpr int n=6;
        for(int i=0;i<n;i++){
            Edge a=rim[i],b=rim[(i+1)%n];double dx=b.x-a.x,dz=b.z-a.z;
            least=std::min(least,(dx*(z-a.z)-dz*(x-a.x))/std::sqrt(dx*dx+dz*dz));
        }
        return least;
    }
    static double floor(double x,double z){
        double h=ground(x,z);if(z<-1.4||z>4.6||x<-3||x>4)return h;
        return std::max(h,slab+4*std::min(0.,inside(x,z)));
    }
    static V center(Boulder b){return {b.x,ground(b.x,-b.d)+.08,-b.d};}
    // Standing start: feet under the hips, everything scaled to the performer's height.
    V start(int i)const{return (pose[i]-V{0,0,1.26})*man.stature+V{0,.32,0};}
    // Sling stroke: the pouch pushes the hips from the draw to the release point, so speed builds over about 0.2 s.
    double stroke=0,throwTime=0,flightPitch=0;
    V muzzle{},exitSpeed{};
    bool cradled()const{return sling&&state==Flying&&stroke<1;}
    double footing()const{return ground(0,0,true)+.13*man.stature;}
    // Middle joint of a two-bone limb, bent toward a hint. The end is pulled in if it is out of reach.
    V hinge(V root,V &end,double upper,double lower,V hint)const{
        upper*=man.stature;lower*=man.stature;
        V d=end-root;double reach=d.len(),most=(upper+lower)*.995;
        if(reach>most){d=d*(most/reach);end=root+d;reach=most;}
        V along=unit(d);double a=(upper*upper-lower*lower+reach*reach)/(2*reach);
        V bend=unit(hint-along*dot(hint,along));
        return root+along*a+bend*std::sqrt(std::max(0.,upper*upper-a*a));
    }
    static double limb(int a,int b){return (pose[a]-pose[b]).len();}
    // Leaning back into the drawn pouch, hands on its ends, heels braced on the lawn.
    std::array<V,11> seat(double pull)const{
        double size=man.stature;std::array<V,11> q;
        double lean=-.10+.52*pull;
        V hip={0,footing()+(.76-.17*pull)*size,pull*draw};
        V up={0,std::cos(lean),std::sin(lean)};
        q[0]=hip;q[1]=hip+up*(limb(0,1)*size);
        double nod=lean-.30-.25*pull;
        q[2]=q[1]+V{0,std::cos(nod),std::sin(nod)}*(limb(1,2)*size);
        for(int k=0;k<2;k++){
            double sign=k?1:-1;
            V hand=hip+V{sign*.36,.10,.02}*size;
            q[3+2*k]=hinge(q[1],hand,limb(1,3),limb(3,4),{sign*1.,-.1,.25});q[4+2*k]=hand;
            V foot={sign*.15*size,footing(),pull*(draw-.53)+(k?-.10:.06)*size};
            q[7+2*k]=hinge(hip,foot,limb(0,7+2*k),limb(7+2*k,8+2*k),{sign*.25,.1,-1});q[8+2*k]=foot;
        }
        return q;
    }
    // Thrown off the pouch: chest first, arms reaching, legs trailing. `pitch` is the trunk's lean from upright.
    std::array<V,11> thrown(V hip,double pitch)const{
        double size=man.stature;std::array<V,11> q;
        V up={0,std::cos(pitch),-std::sin(pitch)},front={0,-std::sin(pitch),-std::cos(pitch)};
        auto at=[&](double x,double u,double f){return (V{x,0,0}+up*u+front*f)*size;};
        q[0]=hip;q[1]=hip+up*(limb(0,1)*size);
        q[2]=q[1]+unit(at(0,1,.12))*(limb(1,2)*size);
        for(int k=0;k<2;k++){
            double sign=k?1:-1;
            V hand=q[1]+at(sign*.46,k?.26:.12,k?.30:.36);
            q[3+2*k]=hinge(q[1],hand,limb(1,3),limb(3,4),V{sign,0,0}-front*.3);q[4+2*k]=hand;
            V foot=hip+at(sign*.17,k?-.80:-.70,k?-.12:-.26);
            q[7+2*k]=hinge(hip,foot,limb(0,7+2*k),limb(7+2*k,8+2*k),front+V{sign*.2,0,0});q[8+2*k]=foot;
        }
        return q;
    }
    // Downhill nobody jumps. The performer squats on the lip with his back to the drop, facing the man who is going to
    // put a boot in his stomach. The clock is already running while the boot is on its way, as in the original.
    static constexpr double punt=.68,shove=.10,freed=punt+shove,heels=-.10;
    static constexpr double shoved=4.6,lifted=2.1;   // m/s down the slope and up when the boot leaves him
    double wait=0,swing=0;                           // seconds on the lip; which way the camera has come round
    bool perched()const{return !sling&&(state==Ready||(state==Flying&&time<freed));}
    double boot()const{return state==Flying?time:0;}
    // Head down at first, then one look over the shoulder at what is behind him, then eyes on the boot.
    double glance()const{
        if(state==Flying&&boot()>.3)return 0;
        double w=std::fmod(wait,6.2);return .95*(Game::ease((w-1.25)/.32)-Game::ease((w-2.05)/.34));
    }
    static V spun(V v,double a){double c=std::cos(a),n=std::sin(a);return {v.x*c-v.z*n,v.y,v.x*n+v.z*c};}
    std::array<V,11> squat()const{
        double size=man.stature,t=boot(),u=std::clamp((t-punt)/shove,0.,1.),yaw=glance();std::array<V,11> q;
        double w=state==Flying?9:std::fmod(wait,6.2),shy=1-Game::ease((w-.95)/.4)*(1-Game::ease((w-5.4)/.6));
        double brace=Game::ease((t-.38)/.25),breath=.012*std::sin(wait*4.4);
        V at={0,slab+(.415-.02*brace)*size,heels-.13*size};
        // Constant push for as long as the boot is in contact; the trunk folds round it.
        q[0]=at+V{0,lifted,-shoved}*(.5*shove*u*u);
        double pitch=.40+.12*shy+breath+.10*brace+.42*u*u,nod=pitch+.10+.55*shy+.25*brace+.2*u*u;
        q[1]=q[0]+spun({0,std::cos(pitch),std::sin(pitch)},yaw)*(limb(0,1)*size);
        q[2]=q[1]+spun({0,std::cos(nod),std::sin(nod)},yaw)*(limb(1,2)*size);
        for(int k=0;k<2;k++){
            double sign=k?-1:1;   // he faces up the slope, so his left is on +x
            V foot={sign*.15*size,slab+.15*size,heels},knee=hinge(q[0],foot,limb(0,7+2*k),limb(7+2*k,8+2*k),{sign*.42,.35,1});
            q[7+2*k]=knee;q[8+2*k]=foot;
            // Hands on the knees. Looking round takes one off; the kick leaves both behind.
            V rest=hinge(at,foot,limb(0,7+2*k),limb(7+2*k,8+2*k),{sign*.42,.35,1})+V{sign*.0,.045,-.085}*size;
            V hand=rest+spun(V{0,.10,.05},yaw)*(yaw*(k?1.1:.5))+V{sign*.05,.14,.14}*u;
            q[3+2*k]=hinge(q[1],hand,limb(1,3),limb(3,4),spun({sign*1.,-.15,-.35},yaw));q[4+2*k]=hand;
        }
        return q;
    }
    // Where the sole meets him: just above the belt, on the front of whatever way he is folded.
    static V belly(const std::array<V,11> &b,double size){V up=unit(b[1]-b[0]);return b[0]+up*(.10*size)+V{0,-up.z,up.y}*(.115*size);}
    // Arms wide, legs spread: the shape he opens into on the way down.
    std::array<V,11> sprawl()const{
        double size=man.stature;std::array<V,11> q;
        q[0]={};q[1]=V{0,limb(0,1),0}*size;q[2]=q[1]+unit(V{0,1,-.25})*(limb(1,2)*size);
        for(int k=0;k<2;k++){
            double sign=k?-1:1;V hand=q[1]+V{sign*.47,k?-.05:-.14,.14}*size,foot=V{sign*.36,k?-.52:-.44,k?.46:.56}*size;
            q[3+2*k]=hinge(q[1],hand,limb(1,3),limb(3,4),{sign*1.,-.4,-.3});q[4+2*k]=hand;
            q[7+2*k]=hinge(q[0],foot,limb(0,7+2*k),limb(7+2*k,8+2*k),{sign*.3,.3,1});q[8+2*k]=foot;
        }
        return q;
    }
    struct Hold{int a,b;double length;};
    std::array<Hold,16> tone{},tucked{};
    void brace(){
        static constexpr int pairs[16][2]={{0,2},{3,5},{7,9},{1,7},{1,9},{1,8},{1,10},{0,8},{0,10},{8,10},{1,4},{1,6},{0,4},{0,6},{2,8},{2,10}};
        auto shape=sling?thrown({},.55):sprawl();
        if(!sling)for(int i=0;i<16;i++)tucked[i]={pairs[i][0],pairs[i][1],(man.body[pairs[i][0]]-man.body[pairs[i][1]]).len()};
        for(int i=0;i<16;i++)tone[i]={pairs[i][0],pairs[i][1],(shape[pairs[i][0]]-shape[pairs[i][1]]).len()};
    }
    void settle(){
        // The pouch holds the hips. The rest of the body follows on fixed-length bones.
        V hip=man.body[0];
        for(int k=0;k<12;k++)for(auto j:bones){
            man.constrain(j,1);
            V off=hip-man.body[0];
            if(j.a==0){man.body[0]=hip;man.body[j.b]=man.body[j.b]+off;}
        }
    }
    explicit Canyon(bool launch=false,double stature=1):sling(launch){
        man.stature=stature;
        for(int i=0;i<11;i++)man.body[i]=start(i);
        if(sling){man.body=seat(0);man.side={1,0,0};}
        else{man.body=squat();man.side={-1,0,0};}
        man.phase=Game::Fall;
    }
    int claims()const{return sling?yard.bystanders()*bystanderFee:0;}
    int score()const{return std::max(0,base+bonus+style+extra()+int(abrasion*abrasionFee)-claims());}
    bool late()const{return !sling&&time>prompt;}
    // Rolling in after the flag's clock still pays for every hit on the way, but the objective is gone.
    bool win()const{return sling?addresses()>=quota:distance>=finish&&!late();}
    void press(){if(state==Ready){if(sling)state=Charging;else launch();}}
    void launch(){
        if(state!=(sling?Charging:Ready))return;
        state=Flying;
        if(sling){
            flown++;throwHits=0;still=drag=0;touchdown=-1;wet=sprung=aboard=forwarded=false;
            double a=angle*.01745329252, s=9+power*21;
            // Leave the pouch on the arc that this draw and angle have always given.
            V v={0,s*std::sin(a),-s*std::cos(a)},from=start(0)+V{0,-.18*power,power*draw};
            double t=std::min((draw*power+1.5)/(s*std::cos(a)),(1.35+power)/s);
            muzzle=from+v*t-V{0,.5*gravity*t*t,0};
            exitSpeed=v-V{0,gravity*t,0};
            throwTime=2*t;stroke=0;
            double air=(exitSpeed.y+std::sqrt(exitSpeed.y*exitSpeed.y+2*gravity*std::max(.1,muzzle.y-.3)))/gravity;
            // Enough forward rotation to come down face first rather than feet first.
            flightPitch=std::clamp((1.50-.55)/air,.18,1.6);
            man.prev=man.body;time=0;brace();
            return;
        }
        man.prev=man.body;time=0;
    }
    // He keeps his arms in front of him on the way down and through the first blow. Thrown over his head they would fold
    // up behind his back and stay there for the rest of the slope.
    static constexpr double guard=.5,ahead=.08;
    void shoulders(){
        if(touchdown>=0&&time>touchdown+guard)return;
        auto &p=man.body;V axis=unit(p[1]-p[0]),side=unit(man.side-axis*dot(man.side,axis));
        V front={side.z*axis.y-side.y*axis.z,side.x*axis.z-side.z*axis.x,side.y*axis.x-side.x*axis.y};
        for(int i:{3,5,4,6}){
            V v=p[i]-p[1];double wide=std::max(0.,std::abs(dot(v,side))/man.stature-.17);
            double past=(ahead-.6*wide)*man.stature-dot(v,front);if(past<=0)continue;
            V fix=front*(past*.10);p[i]=p[i]+fix;p[1]=p[1]-fix;
        }
    }
    // An arm can still be folded up behind the back by a later blow, and nothing in the tumble would bring it out again.
    // He starts to pull it free at once, sideways, as anybody does who feels his arm going the wrong way. Waiting a third of a
    // second first left it there for up to 1.3 s.
    double caught[2]={};
    void freeArms(bool count){
        if(touchdown<0||time<=touchdown+guard)return;
        auto &p=man.body;V axis=unit(p[1]-p[0]),side=unit(man.side-axis*dot(man.side,axis));
        V front={side.z*axis.y-side.y*axis.z,side.x*axis.z-side.z*axis.x,side.y*axis.x-side.x*axis.y};
        for(int k=0;k<2;k++){
            V v=p[4+2*k]-p[1];const double out=dot(v,side)*(k?1:-1),s=man.stature;
            const bool folded=out<.21*s&&dot(v,axis)<.12&&dot(v,front)<-.05*s;
            if(count)caught[k]=folded?std::min(1.,caught[k]+dt):std::max(0.,caught[k]-2*dt);
            const double pull=Game::ease(caught[k]/.15);if(pull<=0)continue;
            V fix=(side*(k?.8:-.8)+front*.6)*(.0011*s*pull);
            p[4+2*k]=p[4+2*k]+fix;p[3+2*k]=p[3+2*k]+fix*.6;p[1]=p[1]-fix*.8;p[0]=p[0]-fix*.8;
        }
    }
    // Hips, then everything else, leave at the boot's speed and go over backwards.
    void sendOff(){
        V centre;for(auto q:man.body)centre=centre+q*(1/11.);
        const double fall=1.35*man.stature+1.,air=(lifted+std::sqrt(lifted*lifted+2*gravity*fall))/gravity,over=(tumble+3.5*(man.stature-1))/air;
        for(int i=0;i<11;i++){V arm=man.body[i]-centre;man.prev[i]=man.body[i]-(V{0,lifted+over*arm.z,-shoved-over*arm.y})*dt;}
        brace();
    }
    static constexpr double tumble=6.25;              // as if he stayed curled up; opening out slows it to half a turn, head first
    static constexpr double rash=18;int grazed=0;    // every so much skin left on the slope gets a line of its own
    // Last few events for the caption under the performer: an injury, a struck object, a goal, or a bystander.
    struct Note {int kind=-1,id=0;double power=0,at=-9;};
    std::array<Note,4> notes{};int noted=0;
    void note(int kind,int id,double power=0){notes[noted++%notes.size()]={kind,id,power,time};}
    int chainPayment()const{return streak>0&&streak%5==0?comboFee:0;}
    void award(int part,double speed){
        int id=part<=2?part:part<=4?3:part<=6?4:5;
        if(speed<1.38||time-last<.14||time-stamp[id]<.51)return;
        streak=time-last<1.7?streak+1:1;
        previousPart=streak>1?hitPart:-1;
        hitPart=part;
        if(speed>peak)peakPart=part;
        hitLocation=man.body[part];
        hitSpeed=speed;hitVelocity=(hitLocation-man.prev[part])*(1./dt);
        last=stamp[id]=time;zone=id;
        best=std::max(best,streak);hits++;throwHits++;note(0,part,speed);
        base+=int(speed*speed*1.5)+10;
        bonus+=chainPayment();
        peak=std::max(peak,speed);
    }
    void reach(int goal){
        bool fresh=!(goals&(1u<<goal));
        // Anything struck after a trampoline bounce counts as forwarded mail.
        if(goal!=Yard::Slide&&goal!=Yard::Forward&&sprung&&!forwarded){forwarded=true;reach(Yard::Forward);}
        if(!fresh)return;
        goals|=1u<<goal;style+=goalFee;lastGoal=goal;note(2,goal);lastExtra=goalFee;extraAt=time;
    }
    void regroup(){
        // Back in the pouch. Streaks and timers belong to one launch, the block keeps its damage.
        state=Ready;time=power=0;stroke=0;man.body=seat(0);man.prev=man.body;man.side={1,0,0};
        last=extraAt=-9;std::fill(std::begin(stamp),std::end(stamp),-9.);streak=0;zone=-1;noted=0;notes={};hitPart=previousPart=-1;hitSpeed=0;
        wet=sprung=aboard=false;
    }
    // Let the draw off without spending a launch.
    void relax(){if(state==Charging)regroup();}
    void step(double steer,double pitch){
        if(state==Done)return;
        if(state==Charging||state==Ready){
            if(sling)angle=std::clamp(angle+pitch*dt*42.,18.,65.);
            if(sling){
                yard.step(nullptr,false);
                if(flown||state==Charging)clock+=dt;
                if(clock>=shift&&flown){state=Done;return;}
            }else{wait+=dt;man.body=man.prev=squat();man.side=spun({-1,0,0},glance());}
            if(state==Charging){
                time+=dt;power=.5-.5*std::cos(time*3.);
                man.body=seat(power);
            }
            return;
        }
        time+=dt;if(sling){clock+=dt;yard.step(cradled()?nullptr:&man,aboard);}
        auto &p=man.body,&old=man.prev;
        double before=-p[0].z;
        if(cradled()){
            stroke=std::min(1.,time/throwTime);
            auto from=seat(power),to=thrown(muzzle,.55);
            V hip=from[0]+(muzzle-from[0])*(stroke*stroke);
            // Hips lead, chest follows, head and limbs whip through last.
            auto ease=[&](double lag){double u=std::clamp((stroke-lag)/(1-lag),0.,1.);return u*u*(3-2*u);};
            old=p;
            for(int i=0;i<11;i++){
                double w=ease(i<2?0.:i==2?.10:i<7?.22:.12);
                p[i]=hip+(from[i]-from[0])*(1-w)+(to[i]-muzzle)*w;
            }
            p[0]=hip;settle();
            if(stroke>=1){
                V centre;for(auto q:p)centre=centre+q*(1/11.);
                for(int i=0;i<11;i++){
                    V arm=p[i]-centre;
                    old[i]=p[i]-(exitSpeed+V{0,flightPitch*arm.z,-flightPitch*arm.y})*dt;
                }
            }
            man.trackRoll();
            return;
        }
        if(perched()||(!sling&&time-dt<freed)){
            old=p;wait+=dt;p=squat();man.side=spun({-1,0,0},glance());
            if(time>=freed)sendOff();
            return;
        }
        if(!sling){
            // Judge by ground covered: contact solving leaves a resting body with a nonzero step.
            if((p[0]-anchor).len()>.45){anchor=p[0];pinned*=.6;}
            else pinned=std::min(2.,pinned+dt);
            if(pinned<=.7||std::abs(steer)>.3)around=wayRound(steer);
            // Holding a line that runs through a boulder would otherwise keep the body there for the rest of the clock.
            if(-p[0].z>mark+.8){mark=-p[0].z;idle=way=0;}
            else idle+=dt;
            if(idle>patience){
                if(!way)way=wayRound(0);
                if(!way)way=p[0].x>0?-1:1;
                if(idle>patience+4){way=-way;idle=patience;}   // that side is closed as well
                around=way;if(steer*way<0)steer*=1-force();
            }
        }
        if(sling){fly(steer);return;}
        const V hipStart=p[0];
        bool onSlope=false;
        double loose=std::max(slip(),force());
        for(int i=0;i<11;i++){
            V v=(p[i]-old[i])*.9984;
            old[i]=p[i];
            // Bias the shoulders more than the feet so tilt also rolls the body.
            double lateral=steer*control()*6.*(i==2?1.9:i>=7?.6:1);
            lateral+=around*(loose*7.+force()*5.);
            if(std::abs(p[i].x)>5.6)lateral-=std::copysign(14.*(std::abs(p[i].x)-5.6),p[i].x);
            p[i]=p[i]+v+V{lateral,-gravity,0}*(dt*dt);
        }
        double speed=0,slide=0;
        int part=0;
        for(int pass=0;pass<6;pass++){
            for(auto j:bones)man.constrain(j,1);
            if(touchdown<0){
                // Winded, not limp yet: he opens out in the air and the first thing he hits undoes it.
                double open=Game::ease((time-freed)/.42);
                for(int k=0;k<16;k++){
                    auto &t=tone[k];V d=p[t.b]-p[t.a];double want=tucked[k].length+(t.length-tucked[k].length)*open;
                    V fix=d*((1-want/std::max(.0001,d.len()))*.5*.12);p[t.a]=p[t.a]+fix;p[t.b]=p[t.b]-fix;
                }
            }else for(auto j:braces)man.constrain(j,.21*Game::ease((time-touchdown)/.3));   // the blow does not straighten him in one tick
            man.jointLimits();
            shoulders();freeArms(pass==0);
            if(pass==0)man.torsoContacts();
            man.limbContacts();
            for(int i=0;i<11;i++){
                V &q=p[i];
                double r=man.stature*(i==2?.22:i<2?.18:.105);
                auto contact=[&](V n,double depth,double bounce){
                    if(depth<=0)return;
                    V v=q-old[i];
                    double inward=std::max(0.,-dot(v,n));
                    if(inward/dt>speed){part=i;speed=inward/dt;}
                    V tangent=v+n*inward;
                    slide=std::max(slide,tangent.len());
                    q=q+n*depth;
                    old[i]=q-(tangent*(1-(1-.85*loose)*std::min(.17,inward*.21/(1e-6+tangent.len())))+n*(bounce*inward));
                };
                double edge=7.35-r;
                if(std::abs(q.x)>edge)contact({q.x>0?-1.:1.,0,0},std::abs(q.x)-edge,.5);
                double h=floor(q.x,q.z);
                if(q.y<h+r*1.8){
                    V n=unit({(h-floor(q.x+.02,q.z))*50,1,(h-floor(q.x,q.z+.02))*50});
                    double depth=r-(q.y-h)*n.y;
                    if(depth>0)onSlope=true;
                    contact(n,depth,.34);
                }
                for(auto b:rocks){
                    if(std::abs(q.z+b.d)>b.r+r)continue;
                    V d=q-center(b);contact(unit(d),r+b.r-d.len(),.55);
                }
            }
        }
        man.trackRoll();
        // Count horizontal travel once per grounded tick. Solver passes and
        // individual limbs still affect abrasion, but cannot multiply distance.
        double travel=std::hypot(p[0].x-hipStart.x,p[0].z-hipStart.z);
        if(onSlope&&travel>dt*.25)slideYards+=travel/0.9144;
        abrasion+=slide;
        if(onSlope&&touchdown<0)touchdown=time;
        award(part,speed);
        if(int(abrasion/rash)>grazed){grazed=int(abrasion/rash);note(4,grazed);}
        {
            // The camera comes round behind whichever way he is rolling, as in the original.
            V v=(p[0]-hipStart)*(1/dt);double pace=std::hypot(v.x,v.z);
            double want=touchdown>=0&&pace>.7&&v.z<0?std::clamp(std::atan2(v.x,-v.z),-.95,.95):swing;
            swing+=std::clamp((want-swing)*1.5,-.75,.75)*dt;
        }
        distance=std::max(distance,-p[0].z);
        if(time-last>1.7)streak=0;
        for(int i=0;i<3;i++)if(distance>=splits[i]&&before<splits[i]&&-p[0].z>=splits[i]&&
            !(gateMask&(1<<i))&&std::abs(p[0].x-lane(i))<2.1){
            gateMask|=1<<i;gates++;extraAt=time;lastExtra=gateFee;
        }
        if(distance>=finish){if(!late())style=200+int((prompt-time)*20);state=Done;}
        if(time>=shift-1e-8)state=Done;
    }
    // Free flight, then whatever the block has in the way.
    void fly(double steer){
        auto &p=man.body,&old=man.prev;
        bool loose=throwHits>0,bed=false,water=wet;V hip=p[0];const auto began=p;
        for(int i=0;i<11;i++){
            V v=(p[i]-old[i])*.9998;
            V a=yard.force(man,i,v*(1/dt),water,bed);
            old[i]=p[i];
            // Arms steer in the air. On the ground there is nothing to push against.
            double lateral=loose||touchdown>=0?0:steer*control()*4.2*(i==2?1.5:i>=7?.7:1)-v.x/dt*.35;
            p[i]=p[i]+v+(a+V{lateral,-gravity,0})*(dt*dt);
        }
        if(bed&&!sprung){sprung=true;touchdown=-1;}
        if(water&&!wet){
            wet=true;
            double drop=std::max(0.,(old[0].y-p[0].y)/dt),flat=1-std::abs(unit(p[1]-p[0]).y);
            // A belly flop costs more than a clean dive.
            award(flat>.6?1:2,drop*(.18+.34*flat));
            if(Yard::inPool(p[0].x,p[0].z))reach(Yard::Pool);
        }
        Yard::Report r;
        yard.yield(man,mass,r);
        for(int pass=0;pass<6;pass++){
            for(auto j:bones)man.constrain(j,1);
            if(!throwHits&&!wet){
                // In the air muscles hold the stretched shape. The first impact breaks it.
                for(auto &t:tone){
                    V d=p[t.b]-p[t.a];
                    V fix=d*((1-t.length/std::max(.0001,d.len()))*.5*.12);
                    p[t.a]=p[t.a]+fix;p[t.b]=p[t.b]-fix;
                }
            }else for(auto j:braces)man.constrain(j,.21);
            man.jointLimits();
            if(pass==0)man.torsoContacts();
            man.limbContacts();
            for(int i=0;i<11;i++)yard.contacts(man,i,mass,r,began);
        }
        man.trackRoll();
        abrasion+=r.slide;
        if(r.touched&&touchdown<0)touchdown=time;
        // A brush with the kerb must not mask the truck that follows a tenth of a second later.
        if(time-last<.51&&r.speed>hitSpeed*1.6+2){last=-9;std::fill(std::begin(stamp),std::end(stamp),-9.);}
        award(r.part,r.speed);
        for(int g=0;g<Yard::GoalCount;g++)if(r.goals&(1u<<g))reach(g);
        if(r.vehicle>=0&&r.aboard)aboard=true;
        else if(aboard&&p[0].y<.6)aboard=false;
        if(touchdown>=0&&Yard::inBay(p[0]))reach(Yard::Bay);
        if(yard.noteHit>=0){note(3,yard.noteHit);yard.noteHit=-1;}
        if(yard.smashed!=broken){broken=yard.smashed;note(1,yard.lastKind,broken);}
        if(yard.smashed>=2)reach(Yard::Smash);
        // Yards covered along the ground, not through the air or on the back of a truck.
        if(r.touched&&!aboard&&!wet){
            drag+=std::hypot(p[0].x-hip.x,p[0].z-hip.z)*1.0936;farthest=std::max(farthest,drag);
            if(drag>=slideGoal)reach(Yard::Slide);
        }
        distance=std::max(distance,-p[0].z);
        if(time-last>1.7)streak=0;
        double pace=0;for(int i=0;i<11;i++)pace+=(p[i]-old[i]).len()/dt/11;
        bool landed=touchdown>=0||wet;
        still=landed&&pace<(wet?.6:.45)?still+dt:std::max(0.,still-dt);
        bool gone=std::abs(p[0].x)>26;
        if(still>1.1||gone||time>13){
            if(flown>=launches||clock>=shift)state=Done;else regroup();
        }
    }
};
}

#pragma once
#include <algorithm>
#include <cmath>
#include <array>

namespace Roof {
struct V {
    double x=0,y=0,z=0;
    V operator+(V q) const {return {x+q.x,y+q.y,z+q.z};}
    V operator-(V q) const {return {x-q.x,y-q.y,z-q.z};}
    V operator*(double s) const {return {x*s,y*s,z*s};}
    double len() const {return std::sqrt(x*x+y*y+z*z);}
};
struct Joint {int a,b;};
constexpr Joint bones[]={{0,1},{1,2},{1,3},{3,4},{1,5},{5,6},{0,7},{7,8},{0,9},{9,10}};
constexpr Joint braces[]={{0,2},{3,5},{7,9},{1,7},{1,9},{0,3},{0,5}};
constexpr V pose[]={{0,.96,1.26},{0,1.29,1.03},{0,1.54,.93},{-.36,1.1,.9},{-.29,1.055,.64},{.36,1.1,.9},{.29,1.055,.64},{-.14,.5,1.18},{-.16,.15,1.39},{.14,.5,1.18},{.16,.15,1.13}};
constexpr double dt=1./120;
constexpr double gravity=9.81;
constexpr double wheelRadius=.056;
inline double dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V unit(V a){return a*(1/std::max(1e-8,a.len()));}
// Contact impulses in metres/second. Tangential speed cannot reverse under friction.
inline V groundImpact(V velocity,V normal,double restitution,double friction){
    double closing=-dot(velocity,normal);
    if(closing<=0)return velocity;
    double rebound=closing<.42?0:closing*restitution;
    V slip=velocity+normal*closing;
    double loss=std::min(1.,friction*(closing+rebound)/std::max(1e-9,slip.len()));
    return slip*(1.-loss)+normal*rebound;
}
// The kicking foot: anchored in the world while it pushes, then carried forward.
struct Foot { V anchor; bool planted=false; double swing=1; };
struct Crate { V p,v; bool hit=false; double spin=0,omega=0;
    // Yaw torque about the box centre. A 1 m cube has I/m = 1/6.
    void kick(V contact,V dv){
        V arm=contact-p;
        omega=std::clamp(omega+6.*(arm.z*dv.x-arm.x*dv.z),-10.,10.);
        v=v+dv;
    }
    void rotateBox(bool grounded){
        spin+=omega*dt;
        omega*=grounded?.947:.998;
    }
};
struct Game {
    enum Phase { Ready, Drive, Fall, Result } phase=Ready;
    V cart{}, vel{};
    std::array<V,11> body{},prev{};
    std::array<Crate,30> crates{};
    Foot feet[2];
    double wheelAngle=0, pitch=0, pitchRate=0;
    bool rebounded=false;
    double time=0,fall=0,rest=0,impact=0;
    int hits=0, worst=0;
    bool manual=false;
    double heft=1;   // performer mass relative to the 79 kg reference
    double stature=1;   // performer height relative to 1.78 m; scales limbs and contact radii
    // Push pose for this height. Hands stay on the handle, the body scales around the grip.
    // Tall people reach down to it, so they stand closer to keep their elbows bent.
    double standoff(double z)const{return pose[4].z+(z-pose[4].z)*stature-1.1*std::max(0.,stature-1);}
    V stance(int i)const{
        if(i==4||i==6)return pose[i];
        return {pose[i].x*stature,pose[i].y*stature,standoff(pose[i].z)};
    }
    // Torso pitch in radians (0.59 is the running push). The start crouch,
    // drive lean and braking lean back blend around it; the renderer reads it.
    double lean=.59, crouchAmount=0, drive=0, skid=0;
    // Pushing, scooter style: the left foot rides the lower rack while the right one kicks
    // the roof. footing blends from standing on both feet (0) to that stance (1).
    double footing=0, pullback=0;   // pullback drives the wide braking shot; drawing only
    static constexpr double kickTime=.42,kickAhead=.28,kickBehind=.42;
    double pushHip()const{return standoff(pose[0].z)-.13*stature;}
    V rackFoot()const{return cart+V{-.125,shelf+.145*stature,.40+.14*stature};}
    V landing()const{return cart+V{.15*stature+vel.x*.05,.145*stature,pushHip()-kickAhead*stature};}
    // Drawn sole pitch: peels toe-down behind the hips, levels out before landing.
    double peel()const{double t=feet[1].swing;return feet[1].planted?0:-1.15*footing*ease(t/.2)*(1-ease((t-.45)/.45))*(1-skim());}
    // Braking cuts the kick short: the shoe levels out at once and skims forward along the roof.
    double skim()const{return ease(hang()*2.5);}
    // Sole of the braced shoe: toes tipped up against the upright while skidding. Long feet tip further, or they reach the basket.
    double brace()const{return (1.05+2.5*std::max(0.,stature-1))*ease(hang());}
    // Sole of the dragged shoe: nearly flat, toes just off the roof, so it fits under the rack.
    double heel()const{return .08*ease(hang());}
    // Braking is one pose however it starts, as in the original: sat right down behind the cart with the back straight,
    // arms level and stretched, left sole up on the rear post, right leg nearly straight with its shoe dragging
    // between the casters, toes under the rack.
    double hang()const{return std::max(skid,ease(drag)*ease(ride));}
    // Tall people sit up a little more, or their knees fold.
    double hangLean()const{return -.20+.3*std::max(0.,stature-1);}
    V hangHips()const{
        const double size=stature,high=.56*size;
        const V spine=rotate(pose[1]-pose[0],.59-hangLean())*size;
        // As far back as the arms allow, with a trace of bend left in the elbows.
        const double arm=.89*size*((pose[3]-pose[1]).len()+(pose[4]-pose[3]).len()),rise=high+spine.y-pose[4].y;
        return cart+V{0,high,pose[4].z+std::sqrt(std::max(.01,arm*arm-pose[4].x*pose[4].x-rise*rise))-spine.z};
    }
    V hangFoot(int i)const{
        const double size=stature;
        return cart+(i?V{.12*size,.141*size,.256+.19*size+.1*std::max(0.,size-1)}:V{-.265,.33+.11*size-.1*std::max(0.,size-1),.486+.18*size});
    }
    // How far a point of a shoe is below the roof, or below the rack when it is over it. Drawing only.
    double below(V p)const{
        V q=p-cart;
        bool over=std::abs(q.x)<.26&&q.z<.41&&q.z>-.35&&q.y>shelf-.07;
        return (over?shelf:0)-q.y;
    }
    // Clearance behind the basket's sloping rear gate; large when level with neither end of it.
    double wire(V p)const{
        V q=p-cart;
        return q.y<.45||q.y>.98||std::abs(q.x)>.36?9:q.z-(.415+(q.y-.494)*.2);
    }
    void kick(){
        Foot &f=feet[1];
        if(f.planted){
            V o=f.anchor-cart;
            // Leave the ground once the leg has run out of reach, never drag the sole.
            if(o.z>=pushHip()+kickBehind*stature||std::abs(o.x-.12*stature)>.27*stature){f.planted=false;f.swing=0;f.anchor=o;}
        }else{
            f.swing=std::min(1.,f.swing+dt/kickTime);
            if(f.swing>=1&&footing>=1&&skid<.01&&!mounted){f.planted=true;f.anchor=landing();}
        }
    }
    V kickFoot()const{
        const Foot &f=feet[1];
        if(f.planted)return f.anchor;
        double t=f.swing,h=t*t*(3-2*t),size=stature;
        V from=cart+f.anchor,to=landing(),at=from*(1-h)+to*h;
        // Follow through behind, come down already moving back with the roof.
        at.z+=.45*kickTime*std::max(0.,-vel.z)*t*(1-t)*(1-2*t);
        double arc=std::sin(3.14159265*t);
        at.y=.145*size+.30*size*arc*arc*(1.4-.8*t);
        return at;
    }
    bool braking=false,holdingBrake=false;
    bool parkingCue()const{return phase==Drive&&(holdingBrake||rest>0);}

    // Riding: after a run-up the performer hops onto the lower rack, coasts, and
    // can drag one foot to stop. ride blends running to standing, drag is the foot brake.
    bool mounted=false,stopped=false,released=false;
    std::array<V,4> letgo{}; // knees and ankles from the hips at release, for drawing only
    double ride=0,drag=0,mountTime=0,mountSpeed=0,mountZ=0,rideDistance=0;
    static constexpr double mountMin=3,shelf=.231,bar=-25.1;
    bool canMount()const{return phase==Drive&&!mounted&&!braking&&vel.len()>=mountMin&&cart.z>-19;}
    bool mount(){
        if(!canMount())return false;
        mounted=true;mountTime=time;mountSpeed=vel.len();mountZ=cart.z;return true;
    }
    double barGap()const{return std::max(0.,cart.z-bar);}
    // Rubber left on the roof, newest overwriting oldest. Kept here so replays match.
    struct Mark{float x,z,x2,z2,wide;};
    static constexpr int markCount=24;
    std::array<Mark,markCount> marks{};
    int markTotal=0;bool marking=false;
    static double ease(double u){u=std::clamp(u,0.,1.);return u*u*(3-2*u);}
    bool won()const{return manual&&hits>=5;}
    double lane;
    Game(double center=0):lane(center){
        cart.x=lane;
        seat();
        for(int i=0;i<30;i++){
            int j=i%15;
            crates[i].p={lane+double(j%5-2)*1.07+(i<15?0:(lane==0?2.5:.25)),.51+1.02*(j/5),i<15?-29.:-33.};
        }
    }
    // A planted foot stays in world space. During swing, bring it forward
    // before the next stance. Keep joint targets in the replay, not the renderer.
    // Set position on the start line: low hips, rear foot back, chest over the handle.
    void crouch(){
        crouchAmount=1;footing=1;lean=.8;
        feet[1].planted=true;feet[1].anchor=cart+V{.15*stature,.145*stature,pushHip()+.3*stature};
        seat();
    }
    void posture(bool brake){
        if(mounted){
            // Once the cart has stopped, step back down and stand behind it.
            bool halted=rest>0;
            ride=halted?std::max(0.,ride-dt/.6):std::min(1.,ride+dt/.45);
            drag+=((brake&&ride>=1&&!halted?1.:0.)-drag)*std::min(1.,dt*(brake&&!halted?7:5));
        }
        bool push=phase==Drive&&!brake&&!mounted&&vel.z>-6.4;
        drive+=((push?1.:0.)-drive)*std::min(1.,dt*7);
        bool slide=phase==Drive&&brake&&!mounted&&vel.len()>.25;
        skid+=((slide?1.:0.)-skid)*std::min(1.,dt*(slide?9:5));
        if(phase==Drive)crouchAmount=std::max(0.,crouchAmount-dt/.45);
        braking=slide;
        // Hopping on keeps the left foot where it already stands.
        if(!mounted||rest>0)footing=std::clamp(footing+(phase==Drive&&!brake&&!mounted?dt/.3:-dt/.22),0.,1.);
        kick();
        double wide=phase==Drive&&(slide||drag>.3||rest>0)?1:0;
        pullback+=std::clamp(wide-pullback,-dt/.8,dt/1.1);
        double on=ease(ride);
        double back=ease((kickFoot().z-cart.z-(pushHip()-kickAhead*stature))/((kickAhead+kickBehind)*stature));
        lean=.59+.21*crouchAmount+(.05+.05*back)*drive*(1-crouchAmount);
        if(mounted&&rest>0)lean-=.05*(1-on);
        if(mounted)lean+=(.5-lean)*on;
        lean+=(hangLean()-lean)*hang();
    }
    void seat(){
        for(int i=0;i<11;i++)body[i]=cart+stance(i);
        double size=stature,push=ease(footing);
        // The hips sink and the chest follows as the kicking leg extends behind.
        double back=ease((kickFoot().z-cart.z-(pushHip()-kickAhead*size))/((kickAhead+kickBehind)*size));
        body[0].z+=(pushHip()-stance(0).z)*push;
        body[0].y-=size*push*(.03+.035*back);
        // Hips drop for the start.
        body[0].y-=size*.1*crouchAmount;
        body[0].z+=size*.06*crouchAmount;
        double on=ease(ride);
        // Ride stance: weight back over the rear edge so the knees clear the basket.
        double settle=mounted?.045*std::exp(-5*std::max(0.,time-mountTime-.4))*on*(1-drag):0;
        if(mounted){
            V stand=cart+V{0,shelf+(.145+.664-settle)*size,.40+.55*size};
            body[0]=body[0]*(1-on)+stand*on;
        }
        const double hung=hang(),stoop=(body[0].y-cart.y-.96*size)*.65*(1-on)*(1-hung);
        body[0]=body[0]*(1-hung)+hangHips()*hung;
        // Pitch the neck and head about the hips; hands stay on the handle.
        double tilt=lean-.59;   // lean already carries the kick
        for(int i:{1,2}){
            V o=(pose[i]-pose[0])*size;
            // Crouching shortens the back a little; hanging lowers the whole trunk at full length.
            o.y+=i==1?stoop:0;
            body[i]=body[0]+rotate(o,-tilt);
        }
        for(int i=0;i<2;i++){
            double sign=i?1:-1;
            V ankle=cart+stance(8+2*i);
            if(footing>0){
                V on=i?kickFoot():rackFoot();
                if(!i)ankle.y+=.07*size*std::sin(3.14159265*footing);
                ankle=ankle*(1-push)+on*push;
            }
            if(mounted){
                // Left foot steps up first. The right one follows, and comes down again to brake.
                double step=ease(ride*1.7-(i?.7:0));
                V rack=cart+V{sign*.125,shelf+.145*size,.40+.1*size};
                ankle=ankle*(1-step)+rack*step+V{0,(i||rest>0?.11:0)*size*std::sin(3.14159265*step),0};
            }
            if(hung>0){
                if(i&&!mounted)ankle.y-=std::max(0.,ankle.y-.16*size)*skim();
                ankle=ankle*(1-hung)+hangFoot(i)*hung;
                // Off the rack a shoe comes back out from under the basket before it goes anywhere else.
                ankle.z+=(i?.22:.10)*size*on*std::sin(3.14159265*hung);
            }
            V thigh=body[0]+V{sign*.1*size,-.09*size,0};
            if(mounted){
                // The running stride overreaches slightly; ease that out, then never let a leg stretch.
                V span=ankle-thigh;double limit=.79*size*(1.08-.081*ease(ride/.15));
                if(span.len()>limit)ankle=thigh+span*(limit/span.len());
            }
            V leg=ankle-thigh;
            V forward={0,0,-1};
            V bend=unit(forward-unit(leg)*dot(forward,unit(leg)));
            double reach=std::sqrt(std::max(.001,.395*.395*size*size-dot(leg,leg)*.25));
            body[7+2*i]=(thigh+ankle)*.5+bend*reach;
            body[8+2*i]=ankle;
            // Elbows solve between the neck and the fixed grip with bind lengths.
            V root=body[1],grip=body[4+2*i];
            double upper=size*(pose[3+2*i]-pose[1]).len(),lower=size*(pose[4+2*i]-pose[3+2*i]).len();
            double span=std::clamp((grip-root).len(),.05,upper+lower-1e-4);
            V axis=unit(grip-root),pole=pose[3+2*i]-pose[1]+V{sign*hung,0,0};   // stretched arms swing out and down, never through the shoulder
            double along=(upper*upper-lower*lower+span*span)/(2*span);
            double bendOut=std::sqrt(std::max(0.,upper*upper-along*along));
            body[3+2*i]=root+axis*along+unit(pole-axis*dot(pole,axis))*bendOut;
        }
    }
    // Shortfall between the neck-to-handle distance and full arm length (0 when the grip holds).
    double gripGap()const{
        double worst=0;
        for(int i=0;i<2;i++){
            double arm=stature*((pose[3+2*i]-pose[1]).len()+(pose[4+2*i]-pose[3+2*i]).len());
            worst=std::max(worst,(body[4+2*i]-body[1]).len()-arm);
        }
        return worst;
    }
    void eject(bool voluntary){
        if(phase!=Drive) return;
        phase=Fall; manual=voluntary;released=true;braking=false;
        for(int i=0;i<4;i++)letgo[i]=body[7+i]-body[0];
        for(int i=0;i<11;i++)
            prev[i]=body[i]-(vel+V{(i%2?.4:-.4),voluntary?4.35:1.25,-.25-pose[i].y*1.65})*dt;
        // The rack foot steps back out from under the basket as the body springs up.
        if(voluntary&&!mounted)for(int i:{7,8})prev[i].z-=(i==8?1.5:.75)*footing*dt;
    }
    static constexpr int boxFee=200,impactFee=20,bailFee=300,rideFee=15,parkFee=500;
    static constexpr double parkRange=4;
    int ridePay()const{return int(rideDistance*rideFee);}
    // Parking pays for nerve: nothing four metres out, full fee touching the bar.
    int parkPay()const{return stopped?int(parkFee*std::clamp(1-barGap()/parkRange,0.,1.)):0;}
    int score()const{return hits*boxFee+int(impact*impactFee)+(manual&&hits?bailFee:0)+ridePay()+parkPay();}
    void leaveMarks(){
        double speed=vel.len();
        bool rub=phase==Drive&&speed>.35&&(mounted?drag>.5:skid>.45);
        if(!rub){marking=false;return;}
        double wide=0;   // one shoe drags, the other is on the cart
        V at=body[10];
        if(!marking||std::hypot(marks[(markTotal-1)%markCount].x-at.x,marks[(markTotal-1)%markCount].z-at.z)>.45){
            Mark next={float(at.x),float(at.z),float(at.x),float(at.z),float(wide)};
            if(marking){auto &last=marks[(markTotal-1)%markCount];next.x=last.x2;next.z=last.z2;}
            marks[markTotal++%markCount]=next;marking=true;
        }
        auto &now=marks[(markTotal-1)%markCount];now.x2=float(at.x);now.z2=float(at.z);
    }
    void constrain(Joint j,double strength){constrain(j,strength,stature*(pose[j.b]-pose[j.a]).len());}
    void constrain(Joint j,double strength,double length){
        V d=body[j.b]-body[j.a];
        V adjust=d*((1-length/std::max(.0001,d.len()))*.5*strength);
        body[j.a]=body[j.a]+adjust; body[j.b]=body[j.b]-adjust;
    }
    // Minimum endpoint separation limits folding at the elbow, knee and neck.
    // Move both Verlet samples so depenetration does not create launch speed.
    void separate(int a,int b,double minimum){
        minimum*=stature;
        V axis=body[b]-body[a];
        double d=axis.len();
        if(d>=minimum)return;
        V n=d>1e-7?axis*(1/d):unit(pose[b]-pose[a]);
        V correction=n*((minimum-d)*.16);
        double closing=std::max(0.,dot((body[a]-prev[a])-(body[b]-prev[b]),n));
        body[a]=body[a]-correction;body[b]=body[b]+correction;
        prev[a]=prev[a]-correction+n*(closing*.1);
        prev[b]=prev[b]+correction-n*(closing*.1);
    }
    void jointLimits(){
        separate(0,2,.48);
        for(int s:{0,2}){
            separate(1,4+s,.235);
            separate(0,8+s,.28);
            separate(2,4+s,.225);
            separate(2,8+s,.275);
        }
        separate(8,10,.15);
    }
    // A hand caught across the torso should slide around it, not tunnel through.
    void torsoContacts(){
        V axis=body[1]-body[0];
        for(int i:{4,6,8,10}){
            double t=std::clamp(dot(body[i]-body[0],axis)/std::max(1e-8,dot(axis,axis)),0.,1.);
            V d=body[i]-(body[0]+axis*t);
            double radius=stature*(i<7?.176:.205);
            if(d.len()>=radius)continue;
            V n=d.len()<1e-7?unit(pose[i]-pose[0]):unit(d);
            V offset=n*((radius-d.len())*.52);
            V torso=(body[0]-prev[0])*(1-t)+(body[1]-prev[1])*t;
            double closing=std::max(0.,dot(torso-(body[i]-prev[i]),n));
            body[i]=body[i]+offset;prev[i]=prev[i]+offset-n*(closing*.55);
        }
    }
    // Which way the chest faces. Hips and neck alone cannot say how far a body has
    // rolled, so follow the elbows and knees. Drawing only; the physics never reads it.
    V side{1,0,0};
    void trackRoll(){
        V axis=unit(body[1]-body[0]);
        auto across=[&](V v){return v-axis*dot(v,axis);};
        V now=across(side);
        if(now.len()<.05)now=across(V{1,0,0});
        now=unit(now);
        V limbs=across((body[5]-body[3])+(body[9]-body[7]));
        double trust=std::min(1.,limbs.len()/(.5*stature));
        if(trust>.15){
            // Turn about the spine toward the limbs, at most 12 rad/s.
            V front={axis.y*now.z-axis.z*now.y,axis.z*now.x-axis.x*now.z,axis.x*now.y-axis.y*now.x};
            double angle=std::atan2(dot(limbs,front),dot(limbs,now));
            double turn=std::clamp(angle*trust*18*dt,-12*dt,12*dt);
            now=now*std::cos(turn)+front*std::sin(turn);
        }
        side=now;
    }
    // Legs and forearms are capsules: push apart where they would pass through each other.
    void limbContacts(){
        struct Limb{int a,b;double r;};
        static constexpr Limb limbs[]={{7,8,.055},{9,10,.055},{0,7,.07},{0,9,.07},{3,4,.04},{5,6,.04}};
        static constexpr int pairs[][2]={{0,1},{0,3},{1,2},{4,0},{4,1},{5,0},{5,1},{4,2},{4,3},{5,2},{5,3},{4,5}};
        for(auto &pair:pairs){
            auto &m=limbs[pair[0]],&n=limbs[pair[1]];
            V u=body[m.b]-body[m.a],v=body[n.b]-body[n.a],w=body[m.a]-body[n.a];
            double a=std::max(1e-9,dot(u,u)),b=dot(u,v),c=std::max(1e-9,dot(v,v)),d=dot(u,w),e=dot(v,w),det=a*c-b*b;
            double s=det>1e-9?std::clamp((b*e-c*d)/det,0.,1.):.5,t=(b*s+e)/c;
            if(t<0){t=0;s=std::clamp(-d/a,0.,1.);}else if(t>1){t=1;s=std::clamp((b-d)/a,0.,1.);}
            V gap=w+u*s-v*t;double reach=(m.r+n.r)*stature,length=gap.len();
            if(length>=reach)continue;
            V normal=length>1e-6?gap*(1/length):side;
            double wa=1-s,wb=s,wc=1-t,wd=t,total=wa*wa+wb*wb+wc*wc+wd*wd;
            double push=(reach-length)*.5/total;
            auto pace=[&](int i){return body[i]-prev[i];};
            double closing=std::max(0.,-dot(pace(m.a)*wa+pace(m.b)*wb-pace(n.a)*wc-pace(n.b)*wd,normal))*.3/total;
            // Shift both Verlet samples, then damp the closing speed, so contact adds no energy.
            auto shift=[&](int i,double k){V move=normal*(push*k);body[i]=body[i]+move;prev[i]=prev[i]+move-normal*(closing*k);};
            shift(m.a,wa);shift(m.b,wb);shift(n.a,-wc);shift(n.b,-wd);
        }
    }
    void freeFall(double edge){
        for(int i=0;i<11;i++){
            V p=body[i];body[i]=p+(p-prev[i])*.999+V{0,-gravity*dt*dt,0};prev[i]=p;
        }
        for(int pass=0;pass<6;pass++){
            for(auto j:bones)constrain(j,1);
            for(auto j:braces)constrain(j,.2);
            jointLimits();torsoContacts();
            for(int i=0;i<11;i++){
                // The roof is a solid block with a worn edge: rest on top, roll over the rim, hang down the outside wall.
                // Swinging in under the deck used to end with the whole body snatched back up through it.
                V &p=body[i];const double floor=stature*(i==2?.21:i<2?.16:.105),past=std::max(std::abs(p.x),std::abs(p.z))-edge;
                if(p.y>=floor||past>=floor)continue;
                const V side=std::abs(p.x)>std::abs(p.z)?V{std::copysign(1.,p.x),0,0}:V{0,0,std::copysign(1.,p.z)};
                V n{0,1,0};double gap=p.y;
                if(past>0&&p.y>0){gap=std::hypot(past,p.y);n=(side*past+V{0,p.y,0})*(1/gap);}
                else if(p.y<=0&&past>p.y){gap=past;n=side;}
                if(gap>=floor)continue;
                V v=(p-prev[i])*(1./dt);
                if(n.y>.7&&-v.y>impact){impact=-v.y;worst=i;}
                p=p+n*(floor-gap);prev[i]=p-groundImpact(v,n,.19,.43)*dt;
            }
        }
        trackRoll();
    }
    V basketOrigin()const{return cart+V{0,-.456*std::sin(pitch),0};}
    static V rotate(V v,double radians){
        double c=std::cos(radians),s=std::sin(radians);
        return {v.x,c*v.y-s*v.z,s*v.y+c*v.z};
    }
    // Resolve against the tipped basket in cart space and the fixed stop bar.
    // Corrections move the previous position too, avoiding spurious launch energy.
    void solid(int i,V origin,V half,double angle,V surfaceVelocity){
        V local=rotate(body[i]-origin,-angle);
        double r=stature*(i==2?.17:(i<2?.14:.075));
        V depth={half.x+r-std::abs(local.x),half.y+r-std::abs(local.y),half.z+r-std::abs(local.z)};
        double d=std::min({depth.x,depth.y,depth.z});
        if(d<=0)return;
        V n=rotate(d==depth.x?V{std::copysign(1.,local.x),0,0}:
                   d==depth.y?V{0,std::copysign(1.,local.y),0}:V{0,0,std::copysign(1.,local.z)},angle);
        V v=body[i]-prev[i];
        double speed=std::max(0.,dot(surfaceVelocity*dt-v,n));
        body[i]=body[i]+n*d;
        prev[i]=body[i]-v-n*(speed*1.12);
        if(speed/dt>impact){impact=speed/dt;worst=i;}
    }
    void step(double axis,bool brake){
        if(phase==Ready||phase==Result)return;
        time+=dt;
        if(phase==Drive){
            if(mounted){
                // Nobody is pushing: lean to steer, roll to a stop, or drag a foot.
                vel.x+=(axis*6-vel.x*2.6)*dt;
                vel.z=std::clamp(vel.z+(.30+3.4*drag)*dt,-6.45,0.);
                rideDistance=std::max(0.,mountZ-cart.z);
            }else{
                vel.x+=(axis*11-vel.x*4.)*dt;
                vel.z=std::clamp(vel.z+(brake?7.5:-4.6)*dt,-6.45,0.);
            }
        }
        wheelAngle+=vel.z*dt/wheelRadius;
        cart=cart+vel*dt;
        double limit=lane==0?7.4:2.65;
        if(std::abs(cart.x-lane)>limit){cart.x=lane+std::copysign(limit,cart.x-lane);vel.x*=-.5;}
        if(phase==Drive){
            holdingBrake=brake;
            posture(brake);
            seat();
            leaveMarks();
            if(cart.z<=-25.1 || time>12) eject(false);
            else if(mounted?rest>0||(ride>=1&&vel.z>-.02):brake&&cart.z<-1&&vel.z>-.02){
                // Stopping dead on the heels counts as parked too, if the brake is held.
                rest+=dt;vel={};
                if(rest>.7){stopped=true;phase=Result;}
            }else rest=0;
        }
        if(phase!=Fall)return;
        fall+=dt;
        // Wheels keep rolling after the rider leaves. Only the stop bar reverses them.
        vel=vel*.998;
        if(cart.z<=-25.1&&!rebounded){
            rebounded=true;
            pitchRate=vel.z*1.15;cart.z=-25.1;vel.z=std::abs(vel.z)*.22;
        }
        pitchRate+=(-90*pitch-5*pitchRate)*dt;
        pitch+=pitchRate*dt;
        if(pitch>0){pitch=0;pitchRate*=-.28;}
        if(vel.z>0)vel=vel*.975;
        for(int i=0;i<11;i++){
            V p=body[i],v=(p-prev[i])*.999;
            prev[i]=p;
            body[i]=p+v+V{0,-gravity*dt*dt,0};
            for(auto& c:crates){
                // Sphere against box. A hit earns points once but remains solid.
                V d=body[i]-c.p;
                V delta=d-V{std::clamp(d.x,-.5,.5),std::clamp(d.y,-.5,.5),std::clamp(d.z,-.5,.5)};
                double radius=stature*(i==2?.19:(i<2?.18:.105));
                if(dot(delta,delta)>=radius*radius)continue;
                V n=unit(delta);
                if(delta.len()<1e-6)n=unit(d);
                double depth=radius-delta.len();
                V speed=(body[i]-prev[i])*(1/dt);
                double closing=dot(c.v-speed,n);
                // Effective body segment mass 6 kg (scaled by heft), empty carton 2 kg.
                double push=1.18*std::max(0.,closing);
                double share=2./(2.+6.*heft);
                body[i]=body[i]+n*(depth*share);
                c.p=c.p-n*(depth*(1-share));
                prev[i]=body[i]-(speed+n*(push*share))*dt;
                c.kick(body[i],n*(-push*(1-share)));
                if(closing>.65&&!c.hit){c.hit=true;hits++;}
                if(closing>impact){impact=closing;worst=i;}
            }
        }
        V basket=basketOrigin()+rotate({0,.66,-.035},pitch);
        for(int k=0;k<7;k++){
            for(auto j:bones)constrain(j,1);
            for(auto j:braces)constrain(j,.22);
            if(k==6){jointLimits();torsoContacts();}
            for(int i=0;i<11;i++){
                solid(i,basket,{.34,.22,.51},pitch,vel);
                solid(i,{0,.21,-26},{8,.21,.20},0,{});
                auto& p=body[i];
                double floor=stature*(i==2?.21:.115);
                if(p.y<floor){
                    V v=p-prev[i];
                    if(-v.y/dt>impact){impact=-v.y/dt;worst=i;}
                    p.y=floor;
                    prev[i]=p-V{v.x*.88,std::abs(v.y)*.23,v.z*.88};
                }
                p.x=std::clamp(p.x,lane-limit-.4,lane+limit+.4);
                p.z=std::max(-63.,p.z);
            }
        }
        for(auto& c:crates){
            c.v.y-=gravity*dt; c.p=c.p+c.v*dt;
            c.rotateBox(c.p.y<=.51);
            if(c.p.y<.51){c.p.y=.51;c.v=groundImpact(c.v,{0,1,0},.34,.48);}
        }
        // Resolve stacked box contacts bottom-up, including the boxes above a gap.
        for(int pass=0;pass<3;pass++)for(size_t a=0;a<crates.size();a++)
            for(size_t b=a+1;b<crates.size();b++){
                auto &u=crates[a], &w=crates[b];
                V d=w.p-u.p;
                double x=std::abs(d.x),y=std::abs(d.y),z=std::abs(d.z);
                if(x>=1||y>=1||z>=1)continue;
                if(y>=x&&y>=z){
                    auto &lo=d.y>=0?u:w, &hi=d.y>=0?w:u;
                    hi.p.y=lo.p.y+1;
                    if(hi.v.y<lo.v.y)hi.v.y=lo.v.y;
                }else{
                    bool alongX=x>z;
                    double &p=alongX?u.p.x:u.p.z, &q=alongX?w.p.x:w.p.z;
                    double &v=alongX?u.v.x:u.v.z, &r=alongX?w.v.x:w.v.z;
                    double dir=q>=p?1:-1;
                    double offset=(dir-(q-p))*.5;
                    p-=offset;q+=offset;
                    if((v-r)*dir>0){double impulse=(v-r)*.58;v-=impulse;r+=impulse;}
                }
            }
        trackRoll();
        rest=(body[0]-prev[0]).len()<.005?rest+dt:0;
        if(rest>1.15||fall>5)phase=Result;
    }
};
}

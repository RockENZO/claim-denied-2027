#pragma once
#include "Performer.h"
#include "Stunt.h"

namespace Roof {
// Indoor body poses: standing, sitting down, swinging the legs up, lying back, and
// reaching for a knob. Limb lengths come from the shared 24-joint rig, so nothing
// stretches whatever the actor's height.
//
// Local frame: the floor below the edge of the seat is the origin, the actor faces -z,
// the seat is on +z, and the head goes to -x when lying down.
struct Rest {
    static constexpr double thigh=.3815,shin=.3666,upper=.2547,lower=.2613;
    static constexpr double ankle=.156,standing=.318;   // sole to ankle; feet to edge of the seat
    static constexpr double bed=.50;                    // top of the bedding, both homes
    double stature=1,heft=1;
    double back=.127,rear=.237,palm=.03;                         // body thickness behind the spine and below the hips
    double ground=0;                        // rug under the feet, when the bed stands on one
    double settle=0,belly=0;                // fitted on the skinned body: seat height, room for the stomach at the railing
    V grip[2]={{0,.05,.10},{0,.05,.10}};    // from the middle of the handrail to each wrist
    std::array<V,11> body{};
    V side{1,0,0};
    double strain=0;   // furthest any limb target was beyond its reach, metres

    // Measured on the skinned scans. Kit never takes the backpack off, Vic keeps the raincoat on.
    void wear(const Claims::Performer &p){
        constexpr double depth[]={.127,.285,.12,.19},under[]={.237,.236,.297,.275},cuff[]={.03,.05,.09,.06};
        int i=std::clamp(p.base,0,3);palm=cuff[i];
        stature=p.stature();heft=p.heft();
        back=depth[i]+.045*std::max(0.,p.girth);rear=under[i]+.03*std::max(0.,p.girth);
    }
    // Heavier people sink further into the mattress.
    double sink()const{return .052*std::sqrt(heft);}

    struct Pose {
        V hip; double roll=0,yaw=0,pitch=0,nod=0;
        V foot[2],knee[2],hand[2],elbow[2];
        Pose operator+(const Pose &q)const{
            Pose r=*this;r.hip=hip+q.hip;r.roll+=q.roll;r.yaw+=q.yaw;r.pitch+=q.pitch;r.nod+=q.nod;
            for(int s=0;s<2;s++){r.foot[s]=foot[s]+q.foot[s];r.knee[s]=knee[s]+q.knee[s];
                r.hand[s]=hand[s]+q.hand[s];r.elbow[s]=elbow[s]+q.elbow[s];}
            return r;
        }
        Pose operator*(double k)const{
            Pose r;r.hip=hip*k;r.roll=roll*k;r.yaw=yaw*k;r.pitch=pitch*k;r.nod=nod*k;
            for(int s=0;s<2;s++){r.foot[s]=foot[s]*k;r.knee[s]=knee[s]*k;r.hand[s]=hand[s]*k;r.elbow[s]=elbow[s]*k;}
            return r;
        }
    };
    // Lean forward, then turn towards the foot of the bed, then recline.
    static V turn(const Pose &p,V v){
        double c=std::cos(p.pitch),s=std::sin(p.pitch);
        v={v.x,v.y*c+v.z*s,v.z*c-v.y*s};
        c=std::cos(p.yaw);s=std::sin(p.yaw);
        v={v.x*c+v.z*s,v.y,v.z*c-v.x*s};
        c=std::cos(p.roll);s=std::sin(p.roll);
        return {v.x*c-v.y*s,v.x*s+v.y*c,v.z};
    }
    // Middle joint of a two-link limb. A target out of reach is pulled in, never stretched.
    void limb(V from,V &to,V pole,double a,double b,V &mid){
        V d=to-from;double far=std::max(1e-6,d.len()),reach=std::clamp(far,std::abs(a-b)+.02,(a+b)*.998);
        strain=std::max(strain,far-reach);
        d=d*(1/far);to=from+d*reach;
        double along=(a*a-b*b+reach*reach)/(2*reach);
        V out=unit(pole-d*dot(pole,d));
        mid=from+d*along+out*std::sqrt(std::max(0.,a*a-along*along));
    }
    void solve(Pose p){
        double k=stature;strain=0;
        body[0]=p.hip;side=turn(p,{1,0,0});
        body[1]=p.hip+turn(p,{0,.345*k,0});
        body[2]=body[1]+turn(p,V{0,std::cos(p.nod),-std::sin(p.nod)}*(.25*k));
        for(int s=0;s<2;s++){
            double sign=s?1:-1;
            V socket=p.hip+turn(p,{sign*.098*k,-.0945*k,0}),shoulder=p.hip+turn(p,{sign*.2*k,.397*k,.015*k});
            body[8+2*s]=p.foot[s];limb(socket,body[8+2*s],p.knee[s],thigh*k,shin*k,body[7+2*s]);
            body[4+2*s]=p.hand[s];limb(shoulder,body[4+2*s],p.elbow[s],upper*k,lower*k,body[3+2*s]);
        }
    }
    Pose stand()const{
        double k=stature;Pose p;p.hip={0,.955*k+ground,-standing-.01};p.pitch=.02;
        for(int s=0;s<2;s++){
            double sign=s?1:-1;
            p.foot[s]={sign*.115*k,ankle*k+ground,-standing};p.knee[s]={sign*.1,0,-1};
            p.hand[s]=p.hip+V{sign*.27*k,-.075*k,-.07*k};p.elbow[s]={sign*.5,-.2,1};
        }
        return p;
    }
    // Sitting on something of the given height. inset is how far the pelvis is from its edge.
    Pose sit(double height,double inset,double give)const{
        double k=stature;Pose p=stand();
        p.hip={0,height-give+rear*k,inset};p.pitch=.16;p.nod=.05;
        for(int s=0;s<2;s++){
            double sign=s?1:-1;
            p.foot[s]={sign*.135*k,ankle*k+ground,-standing};p.knee[s]={sign*.12,.9,-.6};
            p.hand[s]={sign*.17*k,p.hip.y+.085*k,inset-.25*k};p.elbow[s]={sign*1.,-.35,.5};
        }
        return p;
    }
    // Lying on the back, depth metres in from the edge of the bed.
    Pose lie(double depth)const{
        double k=stature;Pose p;
        p.hip={0,bed-sink()+back*k,depth};p.roll=M_PI_2-.10;p.yaw=-M_PI_2;p.nod=.2;
        for(int s=0;s<2;s++){
            double sign=s?1:-1;
            p.foot[s]={(s?.775:.79)*k,bed+.082*k,depth+sign*(s?.13:.10)*k};p.knee[s]={-.1,1,sign*.12};
            p.elbow[s]={0,-.5,sign};
        }
        // One arm along the body, the other hand on the stomach.
        p.hand[0]={.035*k,bed+.01+palm*.8,depth-.31*k};
        p.hand[1]={-.13*k,p.hip.y+.165*k,depth+.03*k};
        return p;
    }
    // t: 0 standing with the back to the bed, 1 lying down. Plays backwards to get up.
    void recline(double t,double depth,double breath=0){
        double k=stature;
        Pose key[7];constexpr double at[]={0,.15,.31,.42,.60,.80,1};
        key[0]=stand();key[2]=sit(bed,.15*k*k*k,sink()*1.25);key[6]=lie(depth);
        // Short legs perch on the edge: further back, the thighs would press through it.
        key[2].hip.z-=.9*std::max(0.,.95-k);
        // Lowering: hips back and trunk forward keep the weight over the feet.
        key[1]=(key[0]+key[2])*.5;key[1].hip.z-=.02;key[1].pitch=.62;key[1].nod=-.2;
        for(int s=0;s<2;s++)key[1].hand[s]=key[1].hip+V{(s?1:-1)*.2*k,.06*k,-.31*k};
        // Hands go to the mattress and the trunk turns towards the foot of the bed.
        double low=key[2].hip.y;
        key[3]=key[2];key[3].hip={0,low,.20*k*k};key[3].yaw=-.55;key[3].roll=.30;key[3].pitch=.02;key[3].nod=.12;
        key[3].hand[0]={-.33*k,bed+.05+palm,.10};key[3].elbow[0]={-.6,.1,-1};
        key[3].hand[1]={.05*k,low+.17*k,-.02};key[3].elbow[1]={.4,-.4,1};
        key[3].foot[0]={.10*k,.29,-.31};key[3].foot[1]={.27*k,.32,-.27};
        for(int s=0;s<2;s++)key[3].knee[s]={.3,1,-.5};
        // Knees up, both shoes clear the edge.
        key[4]=key[3];key[4].hip={0,low+.004,depth*.5+.12};key[4].yaw=-1.25;key[4].roll=.68;key[4].pitch=0;key[4].nod=.3;
        key[4].hand[0]={-.42*k,bed+.05+palm,depth-.25*k};key[4].elbow[0]={-1,.1,-.4};
        key[4].hand[1]={-.05*k,low+.23*k,depth+.12*k};key[4].elbow[1]={-.3,-.4,1};
        key[4].foot[0]={.50*k,bed+.23*k,depth-.27};key[4].foot[1]={.53*k,bed+.20*k,depth-.02};
        for(int s=0;s<2;s++)key[4].knee[s]={.2,1,0};
        // Ease down on one elbow with the heels sliding out.
        key[5]=(key[4]+key[6])*.5;key[5].hip={0,(low+key[6].hip.y)*.5,depth-.01};key[5].roll=1.13;key[5].yaw=-1.5;key[5].nod=.36;
        key[5].foot[0]={.68*k,bed+.10*k,depth-.13*k};key[5].foot[1]={.66*k,bed+.11*k,depth+.10*k};
        key[5].hand[0]={-.28*k,bed+.035+palm,depth-.33*k};key[5].hand[1]={-.12*k,key[6].hip.y+.2*k,depth+.09*k};
        key[5].elbow[0]={-.8,-.3,-.8};
        t=std::clamp(t,0.,1.);
        int i=0;while(i<5&&t>at[i+1])i++;
        // Hermite through the keys, at rest at both ends, no overshoot of the end poses.
        auto tangent=[&](int j){
            return j==0||j==6?Pose{}*0:(key[j+1]+key[j-1]*-1)*(1/(at[j+1]-at[j-1]));
        };
        double h=at[i+1]-at[i],u=(t-at[i])/h,u2=u*u,u3=u2*u;
        Pose p=key[i]*(2*u3-3*u2+1)+tangent(i)*(h*(u3-2*u2+u))+key[i+1]*(3*u2-2*u3)+tangent(i+1)*(h*(u3-u2));
        // Planted soles stay planted until the legs lift.
        if(t<=at[2])for(int s=0;s<2;s++)p.foot[s]={(s?1:-1)*(.115+.02*Game::ease(t/at[2]))*k,ankle*k+ground,-standing};
        // Keep shoes above the bedding whenever they are over it, and off its side on the way.
        double sole=bed+(.14-.058*Game::ease((t-.7)/.3))*k;
        if(t>at[2])for(auto &f:p.foot)f.y+=std::max(0.,sole-f.y)*Game::ease((f.z+.30)/.26);
        if(t>.8)p.roll+=breath*Game::ease((t-.8)*5);
        solve(p);
    }
    // Short legs sit nearer the front.
    double inset()const{return .16*std::min(1.,stature*stature*stature);}
    // Sitting down on a low seat, for the reading pouf.
    void perch(double t,double height,double inset,double breath=0){
        double u=Game::ease(t);
        Pose a=stand(),b=sit(height,inset,.03);
        b.hip.y+=settle;
        a=a*(1-u)+b*u;a.pitch+=.5*std::sin(M_PI*u)+breath;a.nod-=.2*std::sin(M_PI*u);
        for(int s=0;s<2;s++)a.foot[s]={(s?1:-1)*.115*stature,ankle*stature,-standing};
        solve(a);
    }
    // Both hands on a railing: height of its middle above the floor, distance in front of the feet.
    void railing(double t,double height,double far,double breath=0){
        double k=stature,u=Game::ease(t);
        Pose p=stand();p.hip.z+=(belly-.035)*u;p.pitch+=(.10+.10*k+breath)*u;p.nod-=.12*u;
        for(int s=0;s<2;s++){
            double sign=s?1:-1;V wrist=V{sign*(.29+.03*k),height,-standing-far}+grip[s];
            // Up first, then out over the rail and down onto it, so the fingers never pass through. Gloves need more room.
            double up=Game::ease(t/.5),out=Game::ease((t-.28)/.40);V from=p.hand[s];
            p.hand[s]={from.x+(wrist.x-from.x)*out,from.y+(wrist.y-from.y)*up+(.09+.35*std::max(0.,palm-.06))*up*(1-Game::ease((t-.5)/.35)),from.z+(wrist.z-from.z)*out};
            p.elbow[s]=V{sign*.5,-.2,1}*(1-u)+V{sign*.8,-.9,.55}*u;
        }
        solve(p);
    }
    // Stand and touch a point in front with the right hand. The trunk leans only as far as needed.
    void reach(double t,V target){
        double k=stature,u=Game::ease(t);
        Pose p=stand();V idle=p.hand[1];
        V wrist=target+V{0,.11,.10};
        for(int i=0;i<40;i++){
            V shoulder=p.hip+turn(p,{.2*k,.397*k,.015*k});
            if((wrist-shoulder).len()<(upper+lower)*k*.95)break;
            p.pitch+=.02;p.hip.z+=.0025;
        }
        double lean=p.pitch;V hip=p.hip;p=stand();
        p.pitch+=(lean-p.pitch)*u;p.hip=p.hip+(hip-p.hip)*u;p.nod=.3*u;
        p.hand[1]=idle+(wrist-idle)*u+V{0,.05*std::sin(M_PI*u),0};
        p.elbow[1]={.8,-.6,.6};
        solve(p);
    }
};
}

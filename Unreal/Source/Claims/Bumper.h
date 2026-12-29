#pragma once
#include "Stunt.h"
namespace Roof {
// Square arena with an open drop. All impulses use metres and seconds.
struct Bumper {
    static constexpr double edge=15;
    struct Car {
        V p,v;
        double yaw=0,spin=0,cooldown=0,drop=0;
        // Tipping over the parapet: `out` is the way it faces, `lean` the angle about the rim.
        V out{};double lean=0,leanRate=0;
        // Body rock on its tyre after a knock, as a tilt direction in radians.
        V sway{},swayRate{};
        bool teeter()const{return !drop&&lean>.02;}
        V nose()const{return {std::sin(yaw),0,-std::cos(yaw)};}
        // Car axes (x right, y up, z back) to the world, rocking and tipping exactly as the shell is drawn.
        V turned(V q)const{
            V f=nose();q=V{-f.z,0,f.x}*q.x+V{0,q.y,0}-f*q.z;
            auto tilt=[&](V way,double angle){
                if(std::abs(angle)<1e-4)return;
                V k=unit({way.z,0,-way.x}),w{k.y*q.z-k.z*q.y,k.z*q.x-k.x*q.z,k.x*q.y-k.y*q.x};
                q=q*std::cos(angle)+w*std::sin(angle)+k*(dot(k,q)*(1-std::cos(angle)));
            };
            tilt(sway,sway.len());tilt(out,lean+leanRate*drop);return q;
        }
    };
    enum Phase {Ready,Driving,Exit,Done} phase=Ready;
    Car cars[4]={{{0,0,10},{},0},{{-9,0,0},{},1.57},{{0,0,-10},{},3.14},{{9,0,0},{},-1.57}};
    unsigned broken=0;
    std::array<Crate,24> vent{};   // hit means knocked loose; `broken` is what the player is paid for
    double time=0,ending=0,peak=0,last=-1,camYaw=0;
    bool bailed=false;
    // Bailing out starts in the seat: push up off the floor pan and the wheel, then let go over the cowl.
    static constexpr double climbTime=38*dt;   // whole ticks: a short last one would rob the take-off of its speed
    double climb=0;
    bool aboard()const{return bailed&&climb<climbTime-1e-9&&!cars[0].drop;}
    Game rider;
    Bumper(){for(int i=0;i<24;i++)vent[i].p=prop(i);}
    static V prop(int i){
        double d=(i%6-2.5)*3.9;
        switch(i/6){
            case 0:return {d,0,13.35};
            case 1:return {d,0,-13.35};
            case 2:return {13.35,0,d};
            default:return {-13.35,0,d};
        }
    }
    int rivals()const{return !cars[1].drop+!cars[2].drop+!cars[3].drop;}
    bool fell()const{return bailed?rider.body[0].y<-.5:cars[0].drop>0;}
    bool won()const{return !bailed&&!cars[0].drop&&rivals()==0;}
    int smashed()const{int n=0;for(unsigned b=broken;b;b>>=1)n+=b&1;return n;}
    static constexpr int rivalFee=350,ventFee=70,survivorFee=1800;
    int score()const{return (3-rivals())*rivalFee+smashed()*ventFee+(won()?survivorFee:0);}
    void boost(){
        auto &c=cars[0];
        if(phase==Driving&&c.cooldown<=0){c.v=c.v+c.nose()*9.8;c.cooldown=2.8;}
    }
    void bail(){
        if(phase!=Driving)return;
        bailed=true;phase=Exit;rider.phase=Game::Fall;climb=0;
        perch();rider.prev=rider.body;
    }
    // Real bone lengths, with elbows and knees left on the side they were already bent to.
    static void solve(std::array<V,11> &p,double size){
        auto length=[&](int a,int b){return size*(pose[a]-pose[b]).len();};
        p[1]=p[0]+unit(p[1]-p[0])*length(0,1);p[2]=p[1]+unit(p[2]-p[1])*length(1,2);
        auto bend=[&](int a,int m,int e){
            double upper=length(a,m),lower=length(m,e);V d=p[e]-p[a];double far=std::min(d.len(),(upper+lower)*.995);
            V along=unit(d),hint=p[m]-(p[a]+p[e])*.5;hint=unit(hint-along*dot(hint,along));p[e]=p[a]+along*far;
            double x=(upper*upper-lower*lower+far*far)/(2*far);p[m]=p[a]+along*x+hint*std::sqrt(std::max(0.,upper*upper-x*x));
        };
        for(int s:{0,2}){bend(1,3+s,4+s);bend(0,7+s,8+s);}
    }
    // Joints of a seated driver in car axes: feet on the pedals, hands on the wheel.
    static std::array<V,11> seated(double size){
        std::array<V,11> p;p[0]={0,.39+.09*size,.30};p[1]=p[0]+V{0,.398,.04}*size;p[2]=p[1]+V{0,.262,-.035}*size;
        for(int s=0;s<2;s++){
            double x=s?1:-1;
            p[4+s*2]={x*.16,.77,-.22};p[8+s*2]={x*.13,.18+.149*size,-.42};
            p[3+s*2]=(p[1]+p[4+s*2])*.5+V{x*.2,-.2,.05};p[7+s*2]=(p[0]+p[8+s*2])*.5+V{x*.16,.3,0};
        }
        solve(p,size);return p;
    }
    // Where the climb has got to. Every joint speeds up evenly from the seat to its speed at take-off, so nothing jerks.
    void perch(){
        double size=rider.stature,u=std::min(1.,climb/climbTime),in=u*u*(3-2*u),run=climbTime*u*u*(u-1);
        auto from=seated(size),p=from;
        const V top{0,1.1,-.05};
        for(int i=0;i<11;i++){
            V q=(pose[i]-pose[0])*size;
            // Knees come up on the way out, which is what gets the shoes over the cowl.
            if(i==8||i==10)q=V{q.x,-.46*size,q.z+.04};
            if(i==7||i==9)q=V{q.x,-.2*size,-.3*size};
            p[i]=from[i]+(top+q-from[i])*in+V{0,4,-(3+q.y*2)}*run;
        }
        solve(p,size);
        rider.prev=rider.body;
        for(int i=0;i<11;i++)rider.body[i]=cars[0].p+cars[0].turned(p[i]);
        rider.side=cars[0].turned({1,0,0});
    }
    static double reach(V p){return std::max(std::abs(p.x),std::abs(p.z));}
    static V outward(V p){return std::abs(p.x)>std::abs(p.z)?V{std::copysign(1.,p.x),0,0}:V{0,0,std::copysign(1.,p.z)};}
    // The take ends once the outcome is known: nobody still sliding toward the edge or balanced on it.
    bool resolved()const{
        if(cars[0].teeter()&&!bailed)return false;
        if(!bailed)return true;
        bool gone=rider.body[0].y<-.5;double room=edge-reach(rider.body[0]);
        V v;for(int i=0;i<11;i++)v=v+(rider.body[i]-rider.prev[i])*(1/dt/11);
        if(!gone&&(room<=0||v.len()>=(room>.5?.3:.06)))return false;
        if(rider.body[0].y<-2||(room>1.3&&!gone))return true;
        // Sprawled across the parapet: legs over the side can still drag somebody down, or an arm hold them.
        // Look ahead before calling it, a few times a second.
        if(int(ending/dt+.5)%24)return false;
        Game after=rider;for(int i=0;i<900&&after.body[0].y>-2;i++)after.freeFall(edge);
        return after.body[0].y<-.5==gone;
    }
    void rim(Car &c){
        if(!c.lean)c.out=outward(c.p);
        double over=dot(c.p,c.out)-edge;
        if(over<=0&&!c.lean){c.p.y=0;return;}
        // Centre of mass past the parapet: the car pivots on it, and slides as the floor steepens.
        c.leanRate+=gravity*over*std::cos(c.lean)/(.5+over*over)*dt;
        c.lean+=c.leanRate*dt;
        if(c.lean<=0){c.lean=c.leanRate=0;c.p.y=0;return;}
        c.v=c.v+c.out*(gravity*.8*std::sin(c.lean)*dt);
        c.p.y=-std::max(0.,over)*std::sin(c.lean);
        if(over>1.||c.lean>1.){
            c.drop=dt;
            double away=dot(c.v,c.out);
            c.v=c.v+c.out*(std::max(away,1.7)-away);
            c.v.y=-std::max(0.,over)*std::cos(c.lean)*c.leanRate;
        }
    }
    void looseVents(){
        for(int k=0;k<24;k++){
            Crate &n=vent[k];
            if(n.p.y<-44)continue;
            for(int i=0;i<4;i++){
                Car &c=cars[i];
                if(c.drop||n.p.y>.6||n.p.y<-.3)continue;
                V d=n.p-c.p;d.y=0;double gap=d.len();
                if(gap>=1.36)continue;
                V way=gap>1e-6?unit(d):c.nose();
                double closing=std::max(0.,dot(c.v-n.v,way));
                if(!n.hit){
                    // About 25 kg of sheet metal against a loaded car.
                    n.hit=true;c.v=c.v*(i?.94:.88);rock(c,c.v*(-.12));
                }
                if(!i&&!(broken&(1u<<k))){broken|=1u<<k;last=time;}
                n.p=n.p+way*(1.36-gap);
                n.kick(n.p-way*.3+V{-way.z,0,way.x}*(k%2?.12:-.12),way*(closing*1.25)+V{0,std::min(3.4,closing*.34),0});
            }
            if(!n.hit)continue;
            n.v.y-=gravity*dt;n.p=n.p+n.v*dt;
            bool deck=reach(n.p)<edge&&n.p.y<=0&&n.p.y>-.4;
            if(deck){n.p.y=0;n.v=groundImpact(n.v,{0,1,0},.28,.5);}
            n.rotateBox(deck);
        }
    }
    static void rock(Car &c,V change){c.swayRate=c.swayRate-change*.42;}
    // A rider on the roof is an obstacle: cars shove the body aside instead of passing through it.
    void runOver(){
        for(int k=0;k<4;k++){
            Car &c=cars[k];
            if(c.drop||(!k&&ending<.6+climbTime))continue;
            for(int i=0;i<11;i++){
                V &p=rider.body[i],d=p-c.p;double up=d.y;d.y=0;
                double gap=d.len();
                if(gap>=1.14||up>.85||up<-.3)continue;
                // Out by the nearer way, over the top or off the side: somebody leaning on the shell is not hoisted onto it.
                const bool top=up>.3&&.85-up<1.14-gap;
                V v=(p-rider.prev[i])*(1/dt),n=top?V{0,1,0}:gap>1e-6?unit(d):V{1,0,0};
                double closing=dot(c.v-v,n);
                V shift=n*(top?.85-up:1.14-gap);
                p=p+shift;rider.prev[i]=rider.prev[i]+shift;
                if(closing<=0)continue;
                rider.prev[i]=rider.prev[i]-n*(closing*1.1*dt);
                if(closing>rider.impact){rider.impact=closing;rider.worst=i;}
            }
        }
    }
    void step(double steer,double gas){
        if(phase==Ready||phase==Done)return;
        if(phase==Exit){
            ending+=dt;
            if(bailed&&!aboard()){rider.freeFall(edge);runOver();}
            if((ending>=1.6&&resolved())||(ending>=6&&!(bailed&&reach(rider.body[0])>edge&&rider.body[0].y>-.5))){phase=Done;return;}
        }else time+=dt;
        for(int i=0;i<4;i++){
            auto &c=cars[i];
            if(c.drop){c.drop+=dt;c.v.y-=gravity*dt;c.p=c.p+c.v*dt;continue;}
            V settle=c.sway*(-190)-c.swayRate*11;
            c.swayRate=c.swayRate+settle*dt;c.sway=c.sway+c.swayRate*dt;
            if(c.sway.len()>.34)c.sway=unit(c.sway)*.34;
            V f=c.nose(),side={-f.z,0,f.x};
            double drive=gas,turn=steer;
            bool over=c.teeter();
            if(phase==Exit&&!(over&&!i&&!bailed)){
                // Cut. Everyone lifts off and rolls to a stop. Only an empty car may still roll off the roof.
                drive=turn=0;
                bool empty=!i&&bailed;
                c.v=c.v*(empty?.998:.965);
                V n=outward(c.p);double away=dot(c.v,n);
                if(!empty&&!over&&reach(c.p)>edge-.3&&away>0)c.v=c.v-n*away;
            }else if(i&&over){
                // Back off the edge, whichever end is nearer the roof.
                drive=dot(f,c.out)>0?-.5:.5;turn=0;
            }else if(i){
                int target=(i+1)%4;
                if(cars[target].drop||std::fmod(time+i*1.9,7.)<3.)target=0;
                V seek=cars[target].p+cars[target].v*.24-c.p;
                V aim=unit(seek);
                if(reach(c.p)>13.8)aim=unit(aim-unit(c.p)*1.12);
                turn=std::clamp(std::atan2(dot(aim,side),dot(aim,f))*1.6,-1.,1.);
                drive=dot(f,aim)>.5?.83:.12;
                if(c.cooldown<=0&&seek.len()<5&&dot(f,aim)>.97){c.v=c.v+f*3;c.cooldown=4;}
            }
            c.cooldown=std::max(0.,c.cooldown-dt);
            c.yaw+=(turn*2.55+c.spin)*dt;c.spin*=.967;
            if(over)drive*=.55;   // half the tyre is off the roof
            c.v=c.v+(f*(drive*(i?12.:14.))-side*(dot(c.v,side)*3.6)-c.v*(i?1.04:1.56))*dt;
            c.p=c.p+c.v*dt;
            rim(c);
        }
        looseVents();
        for(int i=0;i<4;i++)for(int j=i+1;j<4;j++){
            auto &a=cars[i],&b=cars[j];
            if(a.drop||b.drop)continue;
            V d=b.p-a.p;double dist=d.len();
            if(dist>=2.22)continue;
            d.y=0;V n=dist>1e-7?unit(d):V{1,0,0};
            a.p=a.p-n*((2.22-dist)*.5);b.p=b.p+n*((2.22-dist)*.5);
            double closing=dot(a.v-b.v,n);
            if(closing<=0)continue;
            V kick=n*(closing*.87);
            a.v=a.v-kick;b.v=b.v+kick;rock(a,kick*(-1));rock(b,kick);
            double slip=dot(a.v-b.v,V{-n.z,0,n.x})*.14;
            a.spin+=slip;b.spin-=slip;
            if(!i&&closing>1){peak=std::max(peak,closing);last=time;}
        }
        if(aboard()){climb+=dt;perch();}
        if(phase!=Driving)return;
        camYaw+=std::remainder(cars[0].yaw-camYaw,6.283185307)*dt*7.;
        if(cars[0].drop||!rivals()||time>=90.-1e-7)phase=Exit;
    }
};
}

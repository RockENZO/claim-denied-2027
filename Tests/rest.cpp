// Getting in and out of bed, sitting and the stove, for every body size.
#include "../Unreal/Source/Claims/Career.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
static double gap(V a,V b,double want){return std::abs((a-b).len()-want);}
int main(){
    double worstSpeed=0,worstStrain=0,worstBone=0,lowShoe=9;
    for(int who=0;who<64;who++){
        auto p=Claims::Performer::make(who,721);
        // Extremes of the generator, beyond what 64 hires happen to give.
        if(who==62){p.height=1.60;p.mass=48.6;p.girth=-.8;}
        if(who==63){p.height=1.97;p.mass=139.7;p.girth=1;}
        for(double depth:{.45,.62}){
            Rest r;r.wear(p);
            double k=r.stature;std::array<V,11> last{};
            int steps=int(District::lieTime*120);
            for(int i=0;i<=steps;i++){
                r.recline(double(i)/steps,depth);
                worstStrain=std::max(worstStrain,r.strain);
                for(int s=0;s<2;s++){
                    worstBone=std::max({worstBone,gap(r.body[7+2*s],r.body[8+2*s],Rest::shin*k),gap(r.body[3+2*s],r.body[4+2*s],Rest::lower*k)});
                    V foot=r.body[8+2*s];
                    if(i<steps*.3)assert(std::abs(foot.z+Rest::standing)<1e-6&&std::abs(foot.y-Rest::ankle*k)<1e-6);
                    if(foot.z>0)lowShoe=std::min(lowShoe,foot.y-Rest::bed);
                }
                for(int j=0;j<11&&i;j++)worstSpeed=std::max(worstSpeed,(r.body[j]-last[j]).len()*120);
                last=r.body;
            }
            // Lying: level, head up the bed, face up, everybody inside a 2.45 m mattress.
            assert(r.body[2].x<-.5*k&&r.body[8].x>.7*k&&std::abs(r.body[2].z-depth)<.03);
            assert(std::abs(r.side.z-1)<.02&&r.body[0].y-r.back*k<Rest::bed&&r.body[0].y-r.back*k>Rest::bed-.08);
        }
        for(double t=0;t<=1;t+=.05){
            Rest r;r.wear(p);r.perch(t,.461,r.inset());
            assert(r.strain<.004&&std::abs(r.body[8].y-Rest::ankle*r.stature)<.004);
            r.reach(t,{.12,.86,-Rest::standing-.47});assert(r.strain<.004);
        }
    }
    printf("bed: joint speed %.2f m/s, unreachable %.4f m, bone error %.1e m, shoe clearance %.3f m\n",worstSpeed,worstStrain,worstBone,lowShoe);
    assert(worstSpeed<4&&worstStrain<.012&&worstBone<1e-6&&lowShoe>0);
    // The errand itself: walk over, lie down, stay, get up, and land on walkable floor.
    for(bool villa:{false,true})for(double build:{.9,1.,1.107})for(double z:{-1.2,1.}){
        District d;d.enter(villa);d.roomX=villa?2.1:-1;d.roomZ=villa?z:std::min(z,.3);
        assert(d.lieDown(build)&&!d.lieDown(build));
        int n=0;double px=d.roomX,pz=d.roomZ;
        while(d.nap<1&&n<1200){
            d.step(1,1,dt);n++;
            assert(std::hypot(d.roomX-px,d.roomZ-pz)<=2.*dt+1e-9);px=d.roomX;pz=d.roomZ;
            if(villa)assert(d.roomX<2.31||d.roomZ>1.49);   // never through the bed
        }
        assert(d.nap==1&&n/120.<6.5);
        d.step(1,1,1);assert(d.resting&&d.nap==1);          // still asleep
        d.step(0,0,1);d.step(0,0,5);assert(d.nap==1);       // and never thrown out
        d.step(1,0,dt);assert(!d.resting);
        for(int i=0;i<400;i++)d.step(0,0,dt);
        assert(d.errand==District::Idle&&d.nap==0&&d.atBed());
        px=d.roomX;pz=d.roomZ;d.step(0,0,dt);assert(std::hypot(d.roomX-px,d.roomZ-pz)<1e-9);
    }
    // Sitting down: the shoe that carries the weight stays put, and pressing sit in mid-stride ends the stride first.
    {District d;d.enter(true);d.roomX=-.96;d.roomZ=1.2;
     for(int leg=0;leg<2;leg++){
         d.seat=0;V start=d.chairFoot(leg,1);assert(std::abs(std::abs((start-d.chairPath(0)).x*cos(d.chairYaw(0))-(start-d.chairPath(0)).z*sin(d.chairYaw(0)))-.13)<1e-9);
         int still=0,moved=0;V last=start;
         for(int k=1;k<=288;k++){d.seat=k/288.;V f=d.chairFoot(leg,1);((f-last).len()<1e-9?still:moved)++;last=f;}
         assert(moved>40&&still>120);
     }
     d.enter(true);d.roomX=-.96;d.roomZ=1.2;for(int i=0;i<30;i++)d.step(0,i%2?.4:-.4,dt);
     assert(d.strideBlend>0&&d.atLight());d.seated=true;
     while(d.strideBlend>0){d.step(0,0,dt);assert(d.seat==0||d.strideBlend==0);}
     d.step(0,0,dt);assert(d.seat>0);}
    // Changing your mind on the way costs nothing.
    {District d;d.enter();d.roomX=-1;d.roomZ=-.5;assert(d.lieDown(1));d.step(0,0,dt);d.getUp();assert(d.errand==District::Idle);
     d.enter();assert(!d.lieDown(1)&&!d.useStove());}
    // Stove: on, boil, serve; and what happens if nobody serves.
    for(bool forget:{false,true}){
        District d;d.enter();d.roomX=2;d.roomZ=.8;assert(d.useStove()&&!d.useStove());
        for(int i=0;i<480;i++)d.step(1,0,dt);
        assert(d.burner&&d.errand==District::Idle&&d.atLight()&&d.heat>0&&d.heat<1);
        d.step(0,0,dt);for(int i=0;i<900;i++)d.step(0,0,dt);assert(d.simmering());
        if(forget){for(int i=0;i<2400;i++)d.step(0,0,dt);assert(!d.burner&&d.burnt);}
        else{assert(d.useStove());for(int i=0;i<240;i++)d.step(0,0,dt);assert(!d.burner&&!d.burnt);}
        for(int i=0;i<1300;i++)d.step(0,0,dt);
        assert(!d.busy()&&!d.burnt);
        d.enter(true);assert(!d.useStove());
    }
    // Terrace: the doorway is the only way out, the railing the only end of it.
    {
        auto stroll=[](District &d,double x,double y,int n,double dt){
            for(int i=0;i<n;i++){
                double from=d.roomZ;d.step(x,y,dt);
                // Between the panes only inside the opening.
                if(d.roomZ<-3.22&&d.roomZ>-3.92)assert(d.roomX>=District::doorLeft+.299&&d.roomX<=District::doorRight-.299);
                assert(d.roomZ>=District::rail+.34-1e-9&&(!d.outside()||(d.roomX>=-3.02-1e-9&&d.roomX<=.92+1e-9)));
                assert(std::abs(d.roomZ-from)<=2.45*dt+1e-9);
            }
        };
        for(double dt:{1/120.,1/20.}){
            int n=int(5/dt);
            for(double x:{-1.5,.5,2.}){                       // behind the glass: no way through
                District d;d.enter(true);d.roomX=x;d.roomZ=-2;stroll(d,0,1,n,dt);
                assert(d.outside()==(x==-1.5));
            }
            District d;d.enter(true);d.roomX=-1;d.roomZ=0;stroll(d,0,1,n,dt);
            assert(d.outside()&&d.atRail()&&!d.atBed()&&!d.atLight()&&!d.lieDown(1)&&!d.useStove());
            stroll(d,0,0,int(3/dt),dt);assert(d.lean==1);
            stroll(d,-1,0,1,dt);assert(d.lean<1);             // walking off lets go
            for(int corner=0;corner<4;corner++)stroll(d,corner&1?1:-1,corner&2?1:-1,n,dt);
            unsigned seed=7;
            for(int k=0;k<400;k++){seed=seed*1664525u+1013904223u;
                stroll(d,(int(seed>>8)%3)-1,(int(seed>>16)%3)-1,int(.4/dt),dt);}
            District flat;flat.enter();flat.roomX=-1;for(int i=0;i<n;i++)flat.step(0,1,dt);
            assert(!flat.outside()&&!flat.atRail()&&flat.lean==0);
        }
        for(int i=0;i<64;i++){
            auto who=Claims::Performer::make(i,721);Rest r;r.wear(who);
            V last[2];double height=District::railY+.01;
            for(int k=0;k<=96;k++){                          // 0.8 s: up, over and down, never through the rail and never a leap
                r.railing(k/96.,height,.34);assert(r.strain<.01);
                for(int s=0;s<2;s++){
                    V h=r.body[s?6:4];
                    assert(std::hypot(h.y-height,h.z+Rest::standing+.34)>District::railR+.02);
                    if(k)assert((h-last[s]).len()<.03);
                    last[s]=h;
                }
            }
            for(double x:{-1.53,-.96,-.76})for(double z:{.71,1.8})for(int leg=0;leg<2;leg++)for(int k=0;k<288;k++){
                District d;d.enter(true);d.roomX=x;d.roomZ=z;assert(d.atLight());
                d.seat=k/288.;V a=d.chairFoot(leg,who.stature());
                d.seat=(k+1)/288.;V b=d.chairFoot(leg,who.stature());assert((a-b).len()*120<6.2);   // a brisk step, never a jump
            }
        }
    }
    puts("Bed, seat, stove and terrace passed for 64 bodies");
}

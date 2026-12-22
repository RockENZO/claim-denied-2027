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
    puts("Bed, seat and stove passed for 64 bodies");
}

#include "../Unreal/Source/Claims/People.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
// How far the loaded foot slides over the ground during one cycle, per metre covered.
template<class Foot> static double slip(double stride,Foot foot){
    constexpr int n=720;double sum=0;
    for(int i=0;i<n;i++){
        double a=double(i)/n,b=double(i+1)/n,best=9;V from,to;
        for(int s=0;s<2;s++)for(int toe=0;toe<2;toe++){V p=foot(s,toe,a);if(p.y<best){best=p.y;from=p;to=foot(s,toe,b);}}
        sum+=std::abs(to.z-from.z-stride/n);
    }
    return sum/stride;
}
int main(){
    struct {const char *name;const Gait::Take &take;double stride,limit;} takes[]={{"walk",Gait::walk,Gait::walkStride,.20},{"run",Gait::run,Gait::runStride,.75}};
    for(auto &t:takes){
        double jump=0,low=9,bone=0;
        for(int i=0;i<720;i++)for(int s=0;s<2;s++){
            double p=i/720.;
            for(int j=0;j<10;j++)jump=std::max(jump,(Gait::joint(t.take,j,s,p+1/720.)-Gait::joint(t.take,j,s,p)).len());
            low=std::min({low,Gait::joint(t.take,Gait::Ankle,s,p).y-.149,Gait::joint(t.take,Gait::Toe,s,p).y-.032});
            bone=std::max(bone,std::abs((Gait::joint(t.take,Gait::Knee,s,p)-Gait::joint(t.take,Gait::Ankle,s,p)).len()-.3666));
            V l=Gait::joint(t.take,Gait::Ankle,false,p),r=Gait::joint(t.take,Gait::Ankle,true,p+.5);
            assert(std::abs(l.x+r.x)<1e-9&&std::abs(l.y-r.y)<1e-9&&std::abs(l.z-r.z)<1e-9);
        }
        double slide=slip(t.stride,[&](int s,int toe,double p){V v=Gait::joint(t.take,toe?Gait::Toe:Gait::Ankle,s,p);v.y-=toe?.032:.149;return v;});
        printf("%s: %.2f m a cycle, loaded foot slides %.0f%%, lowest sole %.3f m, shin error %.3f m\n",t.name,t.stride,slide*100,low,bone);
        assert(jump<.05&&low>-.002&&bone<.03&&slide<t.limit);
    }
    // While the ball of the foot is on the ground it travels back exactly as fast as the runner goes forward.
    for(double reach:{1.,Gait::jog}){
        double drag=0,held=0,stride=Gait::jog*Gait::runStride;constexpr int n=720;
        for(int i=0;i<n;i++){
            V a=Gait::leg(Gait::run,Gait::Toe,false,double(i)/n,reach),b=Gait::leg(Gait::run,Gait::Toe,false,double(i+1)/n,reach);
            if(a.y>.047)continue;
            held+=stride/n;drag+=b.z-a.z-stride/n;
        }
        printf("run between lots, legs reaching %.0f%%: planted shoe slides %.1f cm in %.0f cm of contact\n",reach*100,drag*100,held*100);
        assert(held>.2&&(reach==1?drag>.05:std::abs(drag)<.03));
    }
    // Passers-by: steady joints, unbroken arms, and nothing left of the walk once they stand still.
    for(auto role:{People::Sweeper,People::Cane,People::Magenta,People::Cap}){
        V a[11],b[11];double step=0;
        for(int i=0;i<720;i++){
            People::stance(role,i*2*M_PI/720,0,1,0,a);People::stance(role,(i+1)*2*M_PI/720,0,1,0,b);
            for(int k=0;k<11;k++)step=std::max(step,(a[k]-b[k]).len());
            for(int k=0;k<2;k++){assert(std::abs((a[3+2*k]-a[1]).len()-(pose[3]-pose[1]).len())<1e-9);assert(a[8+2*k].y>=.1499);}
        }
        assert(step<.02);
        double cycle=role==People::Cane?2*M_PI/11:2*M_PI/6.2;
        printf("role %d: loaded foot slides %.0f%%\n",int(role),100*slip(cycle,[&](int s,int,double p){V q[11];People::stance(role,p*2*M_PI,0,1,0,q);return q[8+2*s];}));
        if(role==People::Sweeper)continue;
        People::stance(role,1.1,0,0,0,a);People::stance(role,4.3,0,0,0,b);
        for(int k:{0,1,2,7,8,9,10})assert((a[k]-b[k]).len()<1e-9);
    }
    puts("Gait checks passed");
}

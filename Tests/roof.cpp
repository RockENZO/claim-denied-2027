#include "../Unreal/Source/Claims/Stunt.h"
#include <cassert>
#include <cstdio>
using namespace Roof;

int main(){
    V skid=groundImpact({4,-2,0},{0,1,0},.25,.5);
    assert(skid.x==2.75&&skid.y==.5);
    assert(groundImpact({.01,-.1,0},{0,1,0},.4,.5).len()==0);
    assert(groundImpact({1,2,0},{0,1,0},.4,.5).y==2);
    V n=unit({-.25,1,0}),v={2,-4,.2};
    auto bounced=groundImpact(v,n,.3,.2);
    assert(dot(n,bounced)>0&&bounced.len()<v.len());
    Crate center{},left{},right{};
    center.kick({0,0,.5},{0,0,-2});
    left.kick({-.4,0,.5},{0,0,-2});
    right.kick({.4,0,.5},{0,0,-2});
    assert(center.omega==0 && left.omega<0 && left.omega==-right.omega);
    left.rotateBox(true);right.rotateBox(false);
    assert(left.spin==-right.spin && -left.omega<right.omega);
    Game folded;
    folded.body[8]=folded.body[0];folded.prev=folded.body;
    folded.jointLimits();
    assert((folded.body[8]-folded.body[0]).len()>0);
    for(int i=0;i<11;i++)assert((folded.body[i]-folded.prev[i]).len()<1e-9);
    int wins=0, runs=0, plants=0, maxHits=0;
    double slip=0, peak=0;
    for(int launch=0;launch<=600;launch+=4)for(int steer=-1;steer<=1;steer++){
        Game g;g.phase=Game::Drive;
        int counted=0;
        for(int i=0;i<2200&&g.phase!=Game::Result;i++){
            if(i==launch){
                auto poseBefore=g.body;
                g.eject(true);
                for(int j=0;j<11;j++)assert((g.body[j]-poseBefore[j]).len()==0);
            }
            V left=g.body[8],right=g.body[10];
            bool anchored[]={g.feet[0].planted,g.feet[1].planted};
            bool moving=g.vel.len()>=2;
            g.step(i<60?steer:0,false);
            if(g.phase==Game::Drive&&moving&&g.vel.len()>=2){
                for(int k=0;k<2;k++)if(anchored[k]&&g.feet[k].planted){
                    plants++;
                    slip=std::max(slip,(g.body[8+k*2]-(k?right:left)).len());
                }
            }
            for(auto b:bones){
                auto l=(g.body[b.a]-g.body[b.b]).len();
                assert(std::isfinite(l)&&l<1);
            }
            int hit=0;
            for(auto &c:g.crates){hit+=c.hit;assert(std::isfinite(c.p.len()));}
            assert(hit==g.hits&&hit>=counted);
            counted=hit;
            peak=std::max(peak,g.impact);
        }
        assert(g.phase==Game::Result);
        if(launch==600)assert(!g.manual&&g.rebounded&&!g.won());
        if(launch==516&&steer==0)assert(g.won()&&g.rebounded);
        if(g.won())wins++;
        maxHits=std::max(maxHits,g.hits);
        runs++;
    }
    assert(plants>5000&&slip<1e-6&&wins>0&&peak<30);
    Game g;g.phase=Game::Drive;
    for(int i=0;i<2200;i++)g.step(0,true);
    assert(g.phase==Game::Result&&!g.won());
    printf("%d runs passed, %d wins, max %d boxes, peak %.2f m/s\n",runs+1,wins,maxHits,peak);
    printf("%d full-speed planted ankle checks, max displacement %.6f m\n",plants,slip);
}

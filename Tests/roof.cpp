#include "../Unreal/Source/Claims/Stunt.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
int main(){
    int maxHits=0;
    for(int launch=0;launch<=360;launch+=6) for(int steer=-1;steer<=1;steer++){
        Game g; g.phase=Game::Drive;
        for(int i=0;i<2200&&g.phase!=Game::Result;i++){
            if(i==launch)g.eject(true);
            g.step(i<60?steer:0,false);
            for(auto b:bones)assert((g.body[b.a]-g.body[b.b]).len()<1);
        }
        assert(g.phase==Game::Result);
        if(launch==360)assert(!g.manual);
        if(g.manual)maxHits=std::max(maxHits,g.hits);
        if(!steer&&launch%24==0)printf("%d %.2f %d\n",launch,-g.cart.z,g.hits);
    }
    assert(maxHits>=3);
    Game g;g.phase=Game::Drive;
    for(int i=0;i<2200;i++)g.step(0,true);
    assert(g.phase==Game::Result);
    printf("184 runs passed, best %d boxes\n",maxHits);
}

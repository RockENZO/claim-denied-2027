#include "../Unreal/Source/Claims/Tow.h"
#include <cstdio>
#include <cassert>
using namespace Roof;
int main(){
    for(int route=0;route<5;route++){
        Tow t;t.jump();bool pulled=false;
        for(int i=0;i<3200&&t.phase!=Tow::Done;i++){
            if(route==0)for(double d:hurdles)if(d-t.distance()<=5.2&&d>t.distance())t.jump();
            if(route==2&&i==140)t.spill(true);
            t.step(route==3?1:route==4?-1:0);
            assert(std::isfinite(t.board.len())&&t.tension>=0&&t.tension<=38);
            if(t.phase==Tow::Ride){
                assert((t.man.body[8]-t.deckPoint({-.09,.26,-.29})).len()<1e-8);
                assert((t.man.body[10]-t.deckPoint({.09,.26,.30})).len()<1e-8);
            }
            pulled|=t.tension>0;
        }
        printf("%d %.1fm %.2fs %d cleared %d pts\n",route,t.distance(),t.time,t.cleared,t.score());
        assert(t.phase==Tow::Done&&pulled&&t.won()==(route==0));
        if(route==0)assert(t.cleared==3);
        if(route==2)assert(t.released);
    }
}

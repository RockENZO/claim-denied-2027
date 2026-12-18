#include "../Unreal/Source/Claims/Duel.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
int main(){
    Game g;
    Duel match;
    match.reset(g,true);
    for(int round=1;round<=3;round++){
        assert(match.round==round&&!match.settled);
        assert(g.phase==Game::Ready&&match.rival.phase==Game::Ready);
        assert(g.cart.x<0&&match.rival.cart.x>0);
        assert(g.lean>.79&&match.rival.lean>.79&&g.crouchAmount==1&&match.rival.crouchAmount==1);
        g.phase=Game::Drive;
        for(int tick=0;tick<2200&&!match.done(g);tick++){
            if(round==1&&tick==516)g.eject(true);
            if(round==2&&tick==500)g.eject(true);
            match.step(g,0,false);
        }
        assert(match.done(g)&&match.settled);
        assert(match.playerWins==1&&match.rivalWins==(round==3?1:0));
        int elapsed=match.ticks;
        for(int i=0;i<500;i++)match.step(g,1,false);
        assert(match.ticks==elapsed);
        assert(match.playerWins==1&&match.rivalWins==(round==3?1:0));
        printf("round %d: %d vs %d, series %d-%d\n",round,Duel::points(g),Duel::points(match.rival),match.playerWins,match.rivalWins);
        match.advance(g);
    }
    assert(match.round==1&&!match.playerWins&&!match.rivalWins);
    match.reset(g,false);
    assert(g.lane==0);
    g.phase=Game::Drive;
    for(int i=0;i<2200;i++)match.step(g,0,false);
    assert(match.done(g)&&match.rival.phase==Game::Ready);
}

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
            if(round==1&&tick==522)g.eject(true);
            if(round==2&&tick==500)g.eject(true);
            match.step(g,0,false);
        }
        assert(match.done(g)&&match.settled);
        assert(match.playerWins==1&&match.rivalWins==(round==3?1:0));
        // Ed parks in round one, goes for the boxes in two, and again in three because he trails.
        if(round==1)assert(match.rival.stopped&&!match.rival.hits&&std::abs(match.rival.barGap()-match.target())<.1);
        else assert(!match.rival.mounted&&match.rival.manual);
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

    // Parking duel: a closer stop beats Ed, a shorter one loses, and the same input repeats exactly.
    int won=0,lost=0,barred=0;
    for(int drag=380;drag<=520;drag+=4){
        int first=-1;
        for(int repeat=0;repeat<2;repeat++){
            Game p;Duel m;m.reset(p,true);p.phase=Game::Drive;bool ridden=false;
            for(int i=0;i<3000&&!m.done(p);i++){if(p.cart.z<-8&&!ridden)ridden=p.mount();m.step(p,0,i>=drag);}
            assert(ridden&&m.settled&&m.rival.stopped);
            assert(p.stopped?(p.barGap()<m.rival.barGap()-.1?m.playerWins==1:p.barGap()>m.rival.barGap()+.1?m.rivalWins==1:true):!m.playerWins);
            int tag=Duel::points(p)*10000+Duel::points(m.rival);
            if(!repeat){first=tag;won+=m.playerWins;lost+=p.stopped&&m.rivalWins;barred+=!p.stopped;}
            else assert(tag==first);
        }
    }
    assert(won&&lost&&barred);
    // Braking on foot pays no ride money, but a closer stop still takes the round.
    int near=0,far=0;
    for(int brake=460;brake<=500;brake+=2){
        Game p;Duel m;m.reset(p,true);p.phase=Game::Drive;
        for(int i=0;i<3000&&!m.done(p);i++)m.step(p,0,i>=brake);
        if(!p.stopped)continue;
        bool closer=p.barGap()<m.rival.barGap();
        assert(!p.mounted&&m.playerWins==closer&&m.rivalWins==!closer);
        near+=closer;far+=!closer;
    }
    assert(near&&far);
    // Leading into round three, Ed parks early and safe; level or behind he jumps.
    for(int lead=-1;lead<=1;lead++){
        Game p;Duel m;m.reset(p,true);m.round=3;m.rivalWins=lead>0;m.playerWins=lead<0;m.setup(p);p.phase=Game::Drive;
        for(int i=0;i<3000&&!m.done(p);i++)m.step(p,0,false);
        assert(m.rival.stopped==(lead>0)&&m.rival.manual==(lead<=0));
        if(lead>0){
            assert(std::abs(m.rival.barGap()-2.4)<.1);
            // Stopped for good, he steps off the rack and ends upright on both feet.
            auto &e=m.rival;
            assert(e.ride<.05&&e.drag<.1&&e.body[0].y>.88&&e.body[8].y<.2&&e.body[10].y<.2&&e.gripGap()<=1e-6);
        }
    }
    printf("parking duel: %d closer wins, %d short stops lost, %d hit the bar\n",won,lost,barred);
}

#pragma once
#include "Stunt.h"

namespace Roof {
// Independent lanes use the same physics. Each round has a fixed opponent
// release point so replaying a take cannot change its outcome.
struct Duel {
    int round=1, playerWins=0, rivalWins=0, ticks=0;
    bool enabled=false, settled=false;
    Game rival;
    double heft=1,stature=1;   // the player's mass relative to 79 kg and height relative to 1.78 m
    void setup(Game& player){
        ticks=0;settled=false;
        player=Game(enabled?-3.25:0);player.heft=heft;player.stature=stature;player.crouch();
        rival=Game(3.25);rival.crouch();
    }
    void reset(Game& player,bool versus){
        enabled=versus;round=1;playerWins=rivalWins=0;setup(player);
    }
    void advance(Game& player){
        if(!enabled||!settled)return;
        if(round==3)reset(player,true);
        else{round++;setup(player);}
    }
    bool done(const Game& player)const{
        return player.phase==Game::Result&&(!enabled||rival.phase==Game::Result);
    }
    static int points(const Game& g){return g.won()||g.stopped?g.score():0;}
    void step(Game& player,double axis,bool brake){
        if(player.phase==Game::Ready||settled)return;
        if(enabled){
            constexpr int reaction[]={16,9,5};
            int rivalTick=ticks-reaction[round-1];
            if(rivalTick==0)rival.phase=Game::Drive;
            constexpr int launch[]={484,500,528};
            if(rivalTick==launch[round-1])rival.eject(true);
            rival.step(0,false);
        }
        ticks++;
        player.step(axis,brake);
        if(done(player)){
            settled=true;
            if(enabled){
                playerWins+=points(player)>points(rival);
                rivalWins+=points(player)<points(rival);
            }
        }
    }
};
}

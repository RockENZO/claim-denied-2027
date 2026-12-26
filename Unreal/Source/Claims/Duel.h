#pragma once
#include "Marshal.h"

namespace Roof {
// Independent lanes use the same physics. Ed's play depends only on
// the round and the series score, so replaying a take cannot change its outcome.
struct Duel {
    int round=1, playerWins=0, rivalWins=0, ticks=0;
    bool enabled=false, settled=false, dragging=false;
    Game rival;
    Marshal marshal;
    double heft=1,stature=1;   // the player's mass relative to 79 kg and height relative to 1.78 m
    void setup(Game& player){
        ticks=0;settled=dragging=false;
        player=Game(enabled?-3.25:0);player.heft=heft;player.stature=stature;player.crouch();
        rival=Game(3.25);rival.crouch();marshal=Marshal(enabled);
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
        // Not while the marshal is in the middle of a step: the result card would freeze him on one leg.
        return player.phase==Game::Result&&(!enabled||rival.phase==Game::Result)&&marshal.settled();
    }
    // Round one is a parking contest, like the original's braking line. After that Ed
    // bails for boxes, unless he already leads and only has to post a safe number.
    enum Play{Bail,Park};
    Play plan()const{return round==1||(round==3&&rivalWins>playerWins)?Park:Bail;}
    double target()const{return round==1?1.5:2.4;}   // metres Ed leaves to the bar
    // Rolling distance to a stop with one foot down: friction plus the time the foot takes to bite.
    static double stopping(double speed){return speed*speed/(2*3.7)+speed*.131;}
    static int points(const Game& g){return g.won()||g.stopped?g.score():0;}
    // Two parked carts settle it the original way: whoever stopped closer to the bar.
    // Anything else compares the money. Positive when a wins.
    static int verdict(const Game& a,const Game& b){
        if(a.stopped&&b.stopped)return (a.barGap()<b.barGap())-(a.barGap()>b.barGap());
        return (points(a)>points(b))-(points(a)<points(b));
    }
    void step(Game& player,double axis,bool brake){
        if(player.phase==Game::Ready||settled)return;
        if(enabled){
            constexpr int reaction[]={16,9,5};
            int rivalTick=ticks-reaction[round-1];
            if(rivalTick==0)rival.phase=Game::Drive;
            constexpr int launch[]={484,500,528};
            bool brake=false;
            if(plan()==Bail){if(rivalTick==launch[round-1])rival.eject(true);}
            else{
                if(rival.cart.z<-8)rival.mount();
                brake=rival.mounted&&(dragging||rival.barGap()-target()<=stopping(rival.vel.len()));
                dragging=brake;
            }
            rival.step(0,brake);
        }
        ticks++;
        player.step(axis,brake);
        marshal.step(player,enabled?&rival:nullptr);
        if(done(player)){
            settled=true;
            if(enabled){
                int result=verdict(player,rival);
                playerWins+=result>0;rivalWins+=result<0;
            }
        }
    }
};
}

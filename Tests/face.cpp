#include "../Unreal/Source/Claims/Face.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using Claims::Face;

static double channel(const Face &f,int i){
    const double v[]={f.tense,f.shock,f.squint,f.pain,f.jaw};return v[i];
}

int main(){
    const double dt=1./120;
    Face prior,quiet;quiet.step(0,dt);quiet.step(0,dt);
    assert(quiet.canHold(prior));quiet.step(0,dt);quiet.step(0,dt);
    assert(!quiet.canHold(prior));
    Face fast=prior;fast.step(1,dt);assert(!fast.canHold(prior));
    fast=prior;fast.blinkAge=.08;assert(!fast.canHold(prior));
    fast=prior;fast.gazeX=.15;assert(!fast.canHold(prior));
    fast=prior;fast.reduced=true;assert(!fast.canHold(prior));
    assert(!prior.canHold(quiet));
    // Idle: a settled face that still blinks and breathes.
    Face idle;int blinks=0;bool shut=false;
    for(int i=0;i<120*8;i++){
        idle.step(0,dt);
        if(idle.blink>.9&&!shut)blinks++;
        shut=idle.blink>.9;
        for(int c=0;c<5;c++)assert(channel(idle,c)<1e-6);
    }
    assert(blinks>=2&&blinks<=5);

    // Impact: eyes shut inside 80 ms, no channel moves more than a small step per tick.
    Face f;double worst=0,worstHead=0,thrown=0;
    for(int i=0;i<120;i++)f.step(.1,dt);
    double before[5];for(int c=0;c<5;c++)before[c]=channel(f,c);
    double shutAt=-1;
    for(int i=0;i<120*4;i++){
        double prev[5],py=f.yaw,pp=f.pitch;
        for(int c=0;c<5;c++)prev[c]=channel(f,c);
        f.step(i<60?1.:0.,dt);
        for(int c=0;c<5;c++)worst=std::max(worst,std::abs(channel(f,c)-prev[c]));
        worstHead=std::max({worstHead,std::abs(f.yaw-py),std::abs(f.pitch-pp)});
        if(shutAt<0&&f.squint>.7)shutAt=i*dt;
        assert(std::abs(f.yaw)<.5&&std::abs(f.pitch)<.6&&std::abs(f.roll)<.32);
        thrown=std::max(thrown,f.thrown);
    }
    (void)before;
    assert(shutAt>=0&&shutAt<.08);
    assert(worst<.3);
    assert(worstHead<.06);
    // The head is thrown back by the hit and comes round again.
    assert(thrown>.4&&f.thrown<.02);
    // Recovered after four seconds of calm.
    assert(f.tense<.1&&f.shock<.1&&f.squint<.12&&f.flinch<.05);

    // Sustained strain builds tension, then shock as it peaks, without flinching.
    Face ramp;double peakTense=0;int tierChanges=0,last=0;
    for(int i=0;i<240;i++){
        double s=i/240.;
        int tier=s>.74?2:s>.26?1:0;if(tier!=last)tierChanges++;last=tier;
        double prev=ramp.tense;
        ramp.step(s,dt);
        peakTense=std::max(peakTense,ramp.tense);
        assert(std::abs(ramp.tense-prev)<.05);
    }
    assert(peakTense>.5&&ramp.shock>.5&&ramp.flinch<.05);

    // Deterministic for identical input, so replays play the same face.
    Face a,b;
    for(int i=0;i<600;i++){double s=std::fmod(i*.037,1.);a.step(s,dt);b.step(s,dt);}
    assert(a.yaw==b.yaw&&a.blink==b.blink&&a.jaw==b.jaw&&a.gazeX==b.gazeX&&a.gazeY==b.gazeY);

    Face cast[4];
    for(unsigned i=0;i<4;i++){
        auto &actor=cast[i];actor.reset(0x5eed0000u+i);
        for(int tick=0;tick<60;tick++)actor.step(1.,dt);
        assert(std::abs(actor.gazeX)>std::abs(actor.lookBack));
    }
    assert(cast[2].glance>cast[0].glance&&cast[0].glance>cast[1].glance&&cast[1].glance>cast[3].glance);
    assert(cast[3].jaw<cast[2].jaw&&cast[2].jaw<cast[0].jaw);
    assert(cast[0].gazeX*cast[1].gazeX<0);

    Face reaction;double inhale=0,smile=0;
    for(int tick=0;tick<360;tick++){
        reaction.step(tick<75?1.:0.,dt);
        if(tick<40)assert(!reaction.catchBreath&&!reaction.smirk);
        inhale=std::max(inhale,reaction.catchBreath);
        smile=std::max(smile,reaction.smirk);
        assert(reaction.jaw>=0&&reaction.jaw<=1);
    }
    assert(inhale>.4&&smile>.25&&reaction.smirk<.001);
    // Reduced motion keeps the expression but drops head shake and drift.
    Face calm;calm.reduced=true;double sway=0;
    for(int i=0;i<480;i++){calm.step(i%120<10?1.:0.,dt);sway=std::max(sway,std::abs(calm.yaw));}
    assert(sway<1e-9&&calm.thrown==0&&calm.squint>=0&&calm.gazeX==0&&calm.gazeY==0);

    // A landing at the end of a fall: the stress was already at its peak, and the eyes still have to shut.
    Face fall;for(int i=0;i<120;i++)fall.step(std::min(1.,i/40.),dt);
    assert(fall.flinch<.05&&fall.ache<.01);
    Face steady=fall;fall.knock(.6);double shutFor=0,tip=0,tipStep=0,sideways=0;
    for(int i=0;i<240;i++){
        double was=fall.tongue;fall.step(1,dt);steady.step(1,dt);
        if(fall.squint>.4)shutFor+=dt;
        tip=std::max(tip,fall.tongue);tipStep=std::max(tipStep,std::abs(fall.tongue-was));sideways=std::max(sideways,std::abs(fall.tongueSide));
        assert(fall.tongue>=-.2&&fall.tongue<=1.2&&std::abs(fall.tongueSide)<=1);
    }
    assert(shutFor>.1&&steady.squint<.05&&tip>.5&&tipStep<.08&&sideways>.05);
    // The same hit reported again while it is still building is one hit.
    Face once=steady,twice=steady;once.knock(.6);twice.knock(.3);twice.knock(.6);assert(std::abs(once.ache-twice.ache)<1e-9);
    assert(calm.tongueSide==0);

    // A 60 Hz display frame still changes each channel gradually.
    Face slow;double step60=0;
    for(int i=0;i<240;i++){double p=slow.squint;slow.step(i==30?1.:i>30&&i<60?1.:0.,1./60);step60=std::max(step60,std::abs(slow.squint-p));}
    assert(step60<.45);
    printf("face ok: %d blinks in 8 s, eyes shut %.0f ms after impact, max channel step %.3f at 120 Hz, %.3f at 60 Hz, old tiers %d cuts\n",
           blinks,shutAt*1000,worst,step60,tierChanges);
}

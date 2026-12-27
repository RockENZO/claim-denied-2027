#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
// Continuous facial performance for the reaction window. Input is a 0..1 stress
// signal sampled on the simulation clock. Output channels drive mesh deltas and
// head motion. No channel may jump between frames: everything is filtered.
namespace Claims {
struct Face {
    // Expression channels, all 0..1.
    double tense=0,shock=0,squint=0,pain=0,blink=0,jaw=0;
    // Head motion in radians and the breath phase.
    double yaw=0,pitch=0,roll=0,breath=0,thrown=0;
    // Eyes lead the head. The sideways check comes after the reflex, once the lids reopen.
    double catchBreath=0,smirk=0;
    // The tongue hangs behind the jaw: 1 is lifted off the floor of the mouth, side is where a shaken head leaves it.
    double tongue=0,tongueSide=0,tongueV=0,tongueSideV=0;
    double gazeX=0,gazeY=0,lookBack=0,glance=0,fixation=0,nextLook=.65;
    // Internal state.
    double level=0,speed=0,input=0,flinch=0,hurt=0,clock=0,nextBlink=1.7,blinkAge=9;
    double ache=0,jolt=0,joltAge=9,side=1,shakeYaw=0,shakePitch=0,shakeVy=0,shakeVp=0;
    uint32_t style=0,seed=0x9e3779b9u;
    bool reduced=false;

    static double smooth(double a,double b,double x){
        double t=std::clamp((x-a)/(b-a),0.,1.);return t*t*(3-2*t);
    }
    double random(){seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.;}
    void reset(uint32_t s=0x9e3779b9u){bool r=reduced;*this=Face();seed=s;style=s&3u;reduced=r;}

    bool canHold(const Face &last)const{
        double age=clock-last.clock;
        if(age<0||age>=1./30-1e-6||style!=last.style||reduced!=last.reduced)return false;
        if(blinkAge<.19||joltAge<.24||last.blink>.01)return false;
        return std::max({std::abs(jaw-last.jaw),std::abs(squint-last.squint),std::abs(shock-last.shock),
                         std::abs(gazeX-last.gazeX),std::abs(gazeY-last.gazeY),std::abs(tense-last.tense)})<.055
            && std::max({std::abs(yaw-last.yaw),std::abs(pitch-last.pitch),std::abs(roll-last.roll)})<.012;
    }
    // A blow the stress signal cannot show because it is already high: a falling body meeting the ground.
    void knock(double force){
        force=std::clamp(force,0.,1.);jolt=std::max(jolt,force);
        if(joltAge<.1){ache=std::max(ache,force*.9);return;}   // the same hit, still building
        side=(random()<.5?-1:1)*(style%2?-1:1);joltAge=0;ache=std::min(1.,ache+force*.9);
        if(!reduced){shakeVy+=side*force*7.;shakeVp-=force*5.;}
    }
    // Advance by dt seconds toward a new stress sample.
    void step(double stress,double dt){
        stress=std::clamp(stress,0.,1.);
        dt=std::clamp(dt,0.,.1);
        if(dt<=0)return;
        clock+=dt;
        // A sharp rise in stress is an impact: shut the eyes and recoil.
        double rise=stress-input;input=stress;
        if(rise>.22){
            if(jolt<.3)side=(random()<.5?-1:1)*(style%2?-1:1);
            jolt=std::max(jolt,std::min(1.,rise*1.6));joltAge=0;
            ache=std::min(1.,ache+rise*.9);
            if(!reduced){
                shakeVy+=side*rise*7.;shakeVp-=rise*5.;
            }
        }
        // Critically damped follow: quick to react, slow to recover.
        double omega=stress>level?13.:4.2;
        double accel=omega*omega*(stress-level)-2*omega*speed;
        speed+=accel*dt;level+=speed*dt;
        level=std::clamp(level,0.,1.);
        // Flinch and pain decay toward a settled face.
        // The blink reflex closes in about 40 ms rather than in a single frame.
        // Eyes stay shut through the hit itself, then open over about half a second.
        joltAge+=dt;
        if(joltAge>.14)jolt*=std::exp(-dt/.2);
        flinch+=(jolt-flinch)*(1-std::exp(-dt/.03));
        ache*=std::exp(-dt/1.6);
        hurt+=(ache-hurt)*(1-std::exp(-dt/.09));
        // Head shake is a damped spring that never leaves the neck limits.
        auto spring=[&](double &x,double &v){double a=-110*x-13*v;v+=a*dt;x+=v*dt;x=std::clamp(x,-.42,.42);};
        if(reduced)shakeYaw=shakePitch=shakeVy=shakeVp=0;
        spring(shakeYaw,shakeVy);spring(shakePitch,shakeVp);
        // Blinks: random intervals, faster under strain, held shut while flinching.
        blinkAge+=dt;
        if(clock>=nextBlink){blinkAge=0;nextBlink=clock+(2.2+random()*2.6)*(1-.45*level);}
        double lid=blinkAge<.07?blinkAge/.07:blinkAge<.17?1-(blinkAge-.07)/.10:0;
        blink=std::max(lid,0.);
        // Channels from the filtered level.
        double s=level;
        shock=smooth(.52,.92,s)*(1-.7*flinch);
        tense=smooth(.10,.55,s)*(1-.65*shock);
        squint=std::max(flinch,.35*hurt);
        pain=std::max(hurt*(1-flinch),.0);
        double drop=style==3?.66:style==1?1.05:style==2?.86:1.;
        jaw=std::clamp((shock*.95+pain*.35+tense*.05)*drop,0.,1.);
        breath+=dt*2*M_PI*(.24+.5*s);
        if(breath>2*M_PI)breath-=2*M_PI;
        if(clock>=nextLook){
            // Independent of the blink/recoil RNG so an eye movement cannot change a hit.
            fixation=std::sin(nextLook*8.31+double(seed%41))*.42;
            nextLook=clock+.8+.53*std::abs(fixation);
        }
        double beat=joltAge-(style==1?.035:style==2?-.055:style==3?.115:0.);
        double check=smooth(.27,.51,beat)*(1-smooth(.71,1.14,beat))*std::min(1.,ache*2);
        glance+=(check-glance)*(1-std::exp(-dt*17));
        // A second intake of breath, then a crooked attempt to play it cool.
        double inhale=smooth(.36,.56,beat)*(1-smooth(.62,.92,beat))*hurt;
        catchBreath+=(inhale-catchBreath)*(1-std::exp(-dt*19));
        double suppress=smooth(.73,.98,beat)*(1-smooth(1.21,1.72,beat))*hurt;
        smirk+=(suppress-smirk)*(1-std::exp(-dt*12));
        jaw=std::clamp(jaw+catchBreath*(.14-.27*shock)-smirk*.22,0.,1.);
        // The original throws the head back over one shoulder, mouth open, before it comes round again.
        double lash=smooth(.05,.16,joltAge)*(1-smooth(.30,.78,joltAge))*std::min(1.,ache*1.5);
        thrown+=((reduced?0:lash)-thrown)*(1-std::exp(-dt*16));
        double glanceSide=glance*side;
        double aim=fixation*(1-s)+.76*glanceSide;
        gazeX+=((reduced?0:aim)-gazeX)*(1-std::exp(-dt*30));
        gazeY+=((reduced?0:.20*shock-.33*pain+.07*fixation)-gazeY)*(1-std::exp(-dt*22));
        lookBack+=(glanceSide-lookBack)*(1-std::exp(-dt*6));
        // It lifts to shout and to gasp, and arrives late because it is soft.
        double lift=std::clamp(.75*shock+.8*catchBreath+.25*pain-.5*flinch,0.,1.);
        tongueV+=(260*(lift-tongue)-17*tongueV)*dt;tongue=std::clamp(tongue+tongueV*dt,-.2,1.2);
        double swing=reduced?0:std::clamp(-shakeVy*.22-.35*thrown*side,-1.,1.);
        tongueSideV+=(300*(swing-tongueSide)-15*tongueSideV)*dt;tongueSide=std::clamp(tongueSide+tongueSideV*dt,-1.,1.);
        double drift=reduced?0:1;
        yaw=drift*(.07*std::sin(clock*.53)+.03*std::sin(clock*1.31))+shakeYaw-.18*flinch*side*drift+.115*lookBack*drift;
        pitch=drift*.025*std::sin(clock*.71)-.2*shock+.14*flinch+shakePitch-.17*thrown;
        roll=drift*.03*std::sin(clock*.37)+(.05*pain-.085*smirk*side+.23*thrown*side)*drift;
    }
};
}

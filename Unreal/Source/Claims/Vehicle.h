#pragma once
#include "Stunt.h"
#include <algorithm>
#include <array>
namespace Roof {
// What a blow does to a car: momentum, rocking on the springs, dents, and a driver who stops to look.
struct Chassis {
    struct Dent {V at;double deep=0;};        // forward, up, right of the car's centre on the ground
    double v=0,mass=1250,roll=0,rollRate=0,pitch=0,pitchRate=0,heave=0,heaveRate=0,shock=0,wait=0,horn=-9;
    int dents=0;bool struck=false;
    std::array<Dent,5> dent{};
    // push: velocity the car gains, in its own axes. blow: velocity change of the body part, m/s.
    void take(V at,V push,double blow,bool soft){
        v=std::max(0.,v+push.x);rollRate+=push.z*1.5;pitchRate-=push.x*.55;heaveRate+=push.y*1.3;
        if(blow>1.5){shock=std::max(shock,blow);if(!soft)struck=true;}
        if(blow>5&&!soft)bend(at,std::min(.22,blow*.012));
    }
    void bend(V at,double deep){
        for(int k=0;k<dents;k++)if((dent[k].at-at).len()<.5){dent[k].deep=std::max(dent[k].deep,deep);return;}
        if(dents<int(dent.size()))dent[dents++]={at,deep};
    }
    void settle(){
        rollRate+=(-95*roll-5.5*rollRate)*dt;roll=std::clamp(roll+rollRate*dt,-.16,.16);
        pitchRate+=(-110*pitch-7*pitchRate)*dt;pitch=std::clamp(pitch+pitchRate*dt,-.09,.09);
        heaveRate+=(-150*heave-9*heaveRate)*dt;heave=std::clamp(heave+heaveRate*dt,-.16,.12);
    }
};
// The fleet. Half width without mirrors, height of the body below the glass, roof height, half length.
enum Model {Pickup,SedanA,SedanB,Wagon,Hatch,Taxi,Van,ModelCount};
struct Shape {double wide,waist,roof,half,mass,cabin,cabinAt;};
inline const Shape& shape(int model){
    static constexpr Shape table[]={{.90,.98,1.68,2.47,1750,.62,.47},{.85,.82,1.25,2.40,1600,1.02,-.22},{.83,.86,1.36,2.22,1250,1.02,-.12},
        {.85,.90,1.42,2.32,1400,1.52,-.62},{.80,.92,1.38,1.95,950,1.05,-.32},{.84,.95,1.48,2.27,1350,1.02,-.16},{.94,1.15,2.08,2.42,1900,1.75,-.50}};
    return table[model];
}
}

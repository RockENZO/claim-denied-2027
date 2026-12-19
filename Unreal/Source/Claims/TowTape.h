#pragma once
#include "Tow.h"
#include <vector>
namespace Roof {
// A ninety second street is too long to store tick by tick. The tape keeps the inputs and a full copy
// every four seconds, and plays back by running the same fixed steps again.
struct TowTape {
    static constexpr size_t every=480;
    static constexpr uint8_t Jump=1,Bail=2;
    struct Beat {double steer;uint8_t act;};
    std::vector<Beat> beats;
    std::vector<Tow> marks;
    Tow shown;
    size_t at=0;
    uint8_t pending=0;
    bool empty()const{return beats.empty();}
    void clear(){beats.clear();marks.clear();pending=0;at=0;}
    void jump(Tow &t){t.jump();if(!(pending&Bail))pending|=Jump;}
    void bail(Tow &t){t.spill(true);pending|=Bail;}
    void step(Tow &t,double steer){
        // A copy already contains whatever was pressed since the last step.
        bool mark=beats.size()%every==0;
        if(mark)marks.push_back(t);
        beats.push_back({steer,mark?uint8_t(0):pending});pending=0;
        t.step(steer);
    }
    // Play the last stretch. Half speed, so sixteen seconds already take half a minute.
    void rewind(double seconds){
        size_t from=size_t(std::max(0.,beats.size()-seconds/dt))/every;
        shown=marks[from];at=from*every;
    }
    bool advance(){
        if(at>=beats.size())return false;
        const Beat &b=beats[at++];
        if(b.act&Jump)shown.jump();
        if(b.act&Bail)shown.spill(true);
        shown.step(b.steer);return at<beats.size();
    }
};
}

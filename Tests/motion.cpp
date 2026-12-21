#include "../Mac/MenuMotion.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main(){
    MenuMotion m;
    assert(m.envelope(.001,.56,.04,.1)==1&&m.envelope(.56,.56,.04,.1)==0);
    m.turn(1);
    assert(m.weight(2,2)==1);
    m.cross(false);assert(m.reveal==0);
    m.cross(true);assert(m.reveal==1);
    m.enabled=true;
    assert(m.envelope(-.1,.56,.04,.1)==0);
    assert(std::abs(m.envelope(.02,.56,.04,.1)-.5)<1e-8);
    assert(std::abs(m.envelope(.51,.56,.04,.1)-.5)<1e-8);
    assert(m.envelope(.3,.56,.04,.1)==1);
    int current=1;
    for(int step:{1,1,1,-1,-1,1}){
        double old[MenuMotion::count];
        for(int i=0;i<MenuMotion::count;i++)old[i]=m.weight(i,current);
        m.turn(current);
        current=(current+step+MenuMotion::count)%MenuMotion::count;
        for(int i=0;i<MenuMotion::count;i++)assert(m.weight(i,current)==old[i]);
        m.advance(.047,true);
        double sum=0;
        for(int i=0;i<MenuMotion::count;i++)sum+=m.weight(i,current);
        assert(std::abs(sum-1)<1e-10);
    }
    m.cross(false);
    m.advance(.15,false);
    assert(std::abs(m.reveal-.5)<1e-9);
    m.cross(true);
    m.advance(.075,true);
    assert(std::abs(m.reveal-.75)<1e-9);
    m.advance(.15,true);
    assert(!m.advance(.01,true)&&m.weight(current,current)==1);
    puts("Menu: reduced motion, repeated input, reversal and idle checks passed");
}

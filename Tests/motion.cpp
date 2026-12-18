#include "../Mac/MenuMotion.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main(){
    MenuMotion m;
    m.turn(1);
    assert(m.weight(2,2)==1);
    m.cross(false);assert(m.reveal==0);
    m.cross(true);assert(m.reveal==1);
    m.enabled=true;
    int current=1;
    for(int step:{1,1,1,-1,-1,1}){
        double old[5];
        for(int i=0;i<5;i++)old[i]=m.weight(i,current);
        m.turn(current);
        current=(current+step+5)%5;
        for(int i=0;i<5;i++)assert(m.weight(i,current)==old[i]);
        m.advance(.047,true);
        double sum=0;
        for(int i=0;i<5;i++)sum+=m.weight(i,current);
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

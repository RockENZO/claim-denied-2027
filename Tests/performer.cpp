#include "../Unreal/Source/Claims/Career.h"
#include "../Unreal/Source/Claims/Stunt.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>
using Claims::Performer;
using Roof::Career;

static double corr(const std::vector<double> &a,const std::vector<double> &b){
    double ma=0,mb=0;for(size_t i=0;i<a.size();i++){ma+=a[i];mb+=b[i];}
    ma/=a.size();mb/=b.size();
    double sab=0,sa=0,sb=0;
    for(size_t i=0;i<a.size();i++){sab+=(a[i]-ma)*(b[i]-mb);sa+=(a[i]-ma)*(a[i]-ma);sb+=(b[i]-mb)*(b[i]-mb);}
    return sab/std::sqrt(sa*sb);
}
int main(){
    // Founders are authored, and Max is the neutral reference.
    auto max=Performer::make(0,123);
    assert(max.founder&&max.base==0&&max.damageScale()==1&&max.recovery==1&&max.care==1&&max.heft()==1&&max.stressScale()==1);
    for(int i=0;i<4;i++)assert(Performer::make(i,1).base==i&&Performer::make(i,7).toughness==Performer::make(i,99).toughness);

    // Deterministic per (cast, salt); a different save salt hires different people.
    auto a=Performer::make(17,42),b=Performer::make(17,42),c=Performer::make(17,43);
    assert(a.seed==b.seed&&a.mass==b.mass&&a.first==b.first&&a.base==b.base);
    assert(a.seed!=c.seed);

    const int n=5000;
    std::vector<double> age,rec,mus,tough,height,bal,mass,care;
    int bases[4]={},bad=0;std::set<std::string> names;
    double minMass=1e9,maxMass=0;
    for(int i=0;i<n;i++){
        auto p=Performer::make(4+i,0xC1A1D);
        assert(p.age>=19&&p.age<=63);
        assert(p.height>=1.6&&p.height<=1.97&&p.mass>=19*1.6*1.6-1e-9&&p.mass<=36*1.97*1.97+1e-9);
        for(double t:{p.toughness,p.balance,p.nerve,p.muscle})assert(t>=.05&&t<=.98);
        assert(p.recovery>=.45&&p.recovery<=1.3&&p.care>=.8&&p.care<=1.5&&p.girth>=-.8&&p.girth<=1);
        // Scans only appear in their plausible age range.
        if((p.base==3&&p.age<48)||(p.base==2&&p.age>38)||(p.base==1&&p.age>50))bad++;
        bases[p.base]++;
        assert(p.first>=4&&p.last>=4);
        names.insert(std::string(Performer::firsts[p.first])+" "+Performer::lasts[p.last]);
        age.push_back(p.age);rec.push_back(p.recovery);mus.push_back(p.muscle);tough.push_back(p.toughness);
        height.push_back(p.height);bal.push_back(p.balance);mass.push_back(p.mass);care.push_back(p.care);
        minMass=std::min(minMass,p.mass);maxMass=std::max(maxMass,p.mass);
    }
    assert(!bad);
    for(int k=0;k<4;k++)assert(bases[k]>n/12);
    assert(names.size()>400);
    double rAgeRec=corr(age,rec),rMusTough=corr(mus,tough),rHeightBal=corr(height,bal),rAgeCare=corr(age,care);
    assert(rAgeRec<-.4&&rMusTough>.3&&rHeightBal<-.05&&rAgeCare>.4);
    double meanMass=0;for(double m:mass)meanMass+=m;meanMass/=n;
    assert(meanMass>70&&meanMass<90);

    // Career effects: a tough, quick healer pays less than a fragile, slow one for the same stunt.
    auto pick=[&](bool tough){
        for(int i=4;;i++){auto p=Performer::make(i,5);if(tough?p.toughness>.7&&p.care<.95:p.toughness<.3&&p.care>1.15)return i;}
    };
    Career hard,soft;hard.cast=pick(true);soft.cast=pick(false);hard.salt=soft.salt=5;
    hard.settle(1000,14,6);soft.settle(1000,14,6);
    assert(hard.injury<soft.injury&&hard.cost()<soft.cost());
    // Recasting keeps the save's salt and moves to the next generated hire.
    Career x;x.salt=77;x.cast=9;x.cash=0;x.settle(0,15,5);assert(x.unconscious());x.wake();
    assert(x.cast==10&&x.salt==77&&x.performer().seed==Performer::make(10,77).seed);
    // Heft: a heavier performer moves the cardboard further on the same bail-out.
    auto scatter=[](double heft){
        Roof::Game g;g.heft=heft;g.phase=Roof::Game::Drive;
        auto start=g.crates;
        for(int i=0;i<2200&&g.phase!=Roof::Game::Result;i++){if(i==516)g.eject(true);g.step(0,false);}
        double moved=0;for(int k=0;k<30;k++)moved+=(g.crates[k].p-start[k].p).len();
        return moved;
    };
    double light=scatter(.7),heavy=scatter(1.5);
    assert(heavy>light);
    printf("Heft: boxes moved %.1f m at 55 kg, %.1f m at 119 kg\n",light,heavy);
    printf("Performer: %d hires, %zu names, bases %d/%d/%d/%d, mass %.0f-%.0f kg (mean %.1f), r(age,recovery)=%.2f r(muscle,toughness)=%.2f r(height,balance)=%.2f r(age,care)=%.2f\n",
           n,names.size(),bases[0],bases[1],bases[2],bases[3],minMass,maxMass,meanMass,rAgeRec,rMusTough,rHeightBal,rAgeCare);
}

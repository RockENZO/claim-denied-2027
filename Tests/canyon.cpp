#include "../Unreal/Source/Claims/Canyon.h"
#include <cstdio>
#include <cassert>
using namespace Roof;
int main(){
    Canyon score;
    score.award(2,4);
    score.time=.16;score.award(2,6);
    assert(score.hits==1&&score.peak==4&&score.previousPart==-1);
    score.time=.25;score.award(3,3);
    assert(score.streak==2&&score.bonus==0);
    assert(score.hitPart==3&&score.previousPart==2&&score.peakPart==2);
    Canyon replayFrame=score;
    score.time=2.1;score.award(4,3);
    assert(score.streak==1&&score.best==2);
    assert(score.hitPart==4&&score.previousPart==-1&&score.peakPart==2);
    assert(replayFrame.hitPart==3&&replayFrame.previousPart==2);
    for(int i=0;i<11;i++){
        score.time+=.6;score.award(i,8+i);
        assert(score.hitPart==i&&score.peakPart==i);
    }
    assert(score.best>=5&&score.bonus==score.best/5*Canyon::comboFee);
    int finishes=0,perfect=0,miss=0,gold=0,delivery=0;
    double legGap=9,armGap=9,rollError=0,rollStep=0;
    for(int i=-8;i<=8;i++){
        Canyon h;
        for(int i:{8,10}){
            V ankle=h.man.body[i];
            assert(std::abs(ankle.y-Canyon::ground(ankle.x,ankle.z)-.15)<1e-8);
        }
        h.press();
        V before{};
        for(int f=0;f<3600;f++){
            h.step(std::sin(i*h.time),0);
            for(auto p:h.man.body)assert(std::isfinite(p.len())&&std::abs(p.x)<=7.36);
            if(h.state==Canyon::Done)continue;
            auto &b=h.man.body;
            // Closest points sampled along both shins, and each forearm against each shin.
            auto apart=[&](int a0,int a1,int b0,int b1){double d=9;for(int u=0;u<=10;u++)for(int v=0;v<=10;v++)
                d=std::min(d,(b[a0]*(1-u*.1)+b[a1]*(u*.1)-b[b0]*(1-v*.1)-b[b1]*(v*.1)).len());return d;};
            legGap=std::min(legGap,apart(7,8,9,10));
            for(int a:{3,5})for(int l:{7,9})armGap=std::min(armGap,apart(a,a+1,l,l+1));
            // The drawn chest follows the limbs and never flips.
            V axis=unit(b[1]-b[0]),side=h.man.side,limbs=(b[5]-b[3])+(b[9]-b[7]);
            limbs=limbs-axis*dot(limbs,axis);
            if(limbs.len()>.25)rollError=std::max(rollError,std::acos(std::clamp(dot(unit(limbs),side),-1.,1.)));
            if(f)rollStep=std::max(rollStep,std::acos(std::clamp(dot(side,before),-1.,1.)));
            before=side;
        }
        assert(h.state==Canyon::Done&&h.hits>0&&h.abrasion>0&&h.peak<50);
        assert(h.gates>=0&&h.gates<=3&&h.extra()==Canyon::gateFee*h.gates);
        if(h.win()&&h.gates)gold++;
        finishes+=h.win();
        int total=h.score();h.step(1,0);assert(total==h.score());
    }
    for(int angle:{18,30,38,47,65})for(int ticks=10;ticks<=120;ticks+=10){
        Canyon h(true);h.angle=angle;h.press();
        for(int t=0;t<ticks;t++)h.step(0,0);
        assert(h.state==Canyon::Charging&&h.power>=0&&h.power<=1);
        V pocket=h.man.body[0];
        assert(std::abs(pocket.z-h.power*1.15)<1e-8);
        h.launch();
        assert((pocket-h.man.body[0]).len()<1e-8);
        for(int f=0;f<700;f++)h.step(0,0);
        assert(h.state==Canyon::Done&&h.style==h.rings()*Canyon::ringFee);
        int broken=0;
        for(auto &parcel:h.freight){broken+=parcel.hit;assert(std::isfinite(parcel.p.len()));}
        assert(broken==h.parcels&&h.extra()==broken*Canyon::parcelFee);
        if(h.win()&&broken>=2)delivery++;
        if(angle==38&&ticks==80)assert(h.rings()==3&&broken>=2);
        auto total=h.score();h.step(1,0);assert(h.score()==total);
        perfect+=h.rings()==3;
        miss+=!h.win();
    }
    {
        // Nobody stays pinned against a boulder: ground covered, over many fixed inputs.
        double stalled=0,total=0,longest=0;int done=0;
        for(int r=-30;r<=30;r++){
            Canyon h,twin;h.press();twin.press();V spot=h.man.body[0];double since=0;
            while(h.state!=Canyon::Done){
                h.step(std::sin(r*.5*h.time),0);if(r%10==0){twin.step(std::sin(r*.5*twin.time),0);assert((twin.man.body[0]-h.man.body[0]).len()==0);}
                total+=dt;since+=dt;
                if((h.man.body[0]-spot).len()>.5){if(since>1.5)stalled+=since;spot=h.man.body[0];since=0;}
                longest=std::max(longest,since);
            }
            if(since>1.5)stalled+=since;
            done+=h.win();
        }
        printf("Pinned: %.1f%% of time, longest %.1f s, %d/61 fixed inputs finish\n",100*stalled/total,longest,done);
        assert(longest<8&&stalled/total<.15&&done>25);
    }
    assert(gold>0&&gold<finishes&&delivery>0);
    printf("Sponsor runs: %d gold finishes, %d freight finishes\n",gold,delivery);
    assert(finishes>0&&miss>0&&perfect>0);
    printf("Tumble: shins stay %.3f m apart, forearms %.3f m from shins, chest within %.0f deg of the limbs, %.1f deg per tick at most\n",legGap,armGap,rollError*57.3,rollStep*57.3);
    assert(legGap>.08&&armGap>.06&&rollError<1.3&&rollStep<.2);
    printf("17 downhill routes (%d finishes), 60 launches (%d perfect), combo and cooldown checks passed\n",finishes,perfect);
}

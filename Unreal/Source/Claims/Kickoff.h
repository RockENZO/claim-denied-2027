#pragma once
#include "Canyon.h"
#include "Rest.h"

namespace Roof {
// The crew member behind the performer at the top of the slope. He sits on the slab, rocks back on his elbows, pulls one
// knee up and puts the boot in, then sits up again to see how it went. A function of the take alone, so a replay needs
// nothing extra. Frame: feet of the slab's top at y 0, world x and z, facing down the slope.
struct Kickoff {
    Rest rest;
    double flat[2]={1,1},look=0,tense=0;
    static constexpr double reach=.60;       // from his hips to the sole at the moment it lands
    static constexpr double sole=.10;        // ankle to the sole under the arch, along the shin
    static V up(V v){return {v.x,v.y-Canyon::slab,v.z};}
    // Ankle of the kicking foot when the sole is on the performer.
    static V target(const Canyon &c,double when){
        Canyon then(false,c.man.stature);then.state=Canyon::Flying;then.time=when;
        return up(Canyon::belly(then.squat(),c.man.stature))+V{0,-.02,sole};
    }
    explicit Kickoff(const Canyon &c){
        using P=Rest::Pose;const double t=c.boot(),idle=c.wait;
        const V hit=target(c,Canyon::punt),gone=target(c,Canyon::freed);
        const double seat=hit.z+reach+.52;     // where he sits before he shuffles in
        P sit;sit.hip={.02,.215,seat};sit.pitch=-.10;sit.nod=.20;
        sit.foot[0]={-.20,.156,seat-.52};sit.foot[1]={.19,.156,seat-.47};
        sit.knee[0]={-.40,1,-.2};sit.knee[1]={.40,1,-.2};
        for(int s=0;s<2;s++){double g=s?1:-1;sit.hand[s]={g*.30,.40,seat-.30};sit.elbow[s]={g*1.,-.1,.35};}
        P back=sit;back.hip={.02,.20,seat-.20};back.pitch=-.86;back.nod=.50;
        back.foot[1]={.09,.40,seat-.50};back.knee[1]={.25,1,.1};
        for(int s=0;s<2;s++){double g=s?1:-1;back.hand[s]={g*.60,.05,seat-.02};back.elbow[s]={g*.25,-1,.6};}
        P cocked=back;cocked.hip={.02,.20,seat-.42};cocked.pitch=-1.10;cocked.nod=.62;
        cocked.foot[1]=hit+V{.02,.02,.27};
        for(auto &h:cocked.hand)h.z-=.16;
        P strike=cocked;strike.hip={.02,.225,seat-.52};strike.pitch=-1.22;strike.foot[1]=hit;strike.nod=.62;
        P through=strike;through.hip={.02,.265,gone.z+.70};through.pitch=-1.32;through.nod=.60;through.foot[1]=gone;
        P hang=through;hang.hip.y=.235;hang.foot[1]={.03,gone.y-.02,gone.z+.03};
        P down=back;down.pitch=-.62;down.nod=.35;down.hip={.02,.205,through.hip.z+.06};down.foot[1]={.16,.20,down.hip.z-.60};down.foot[0]={-.20,.156,down.hip.z-.50};
        P watch=sit;watch.hip.z=down.hip.z+.02;watch.pitch=.10;watch.nod=.16;
        for(int s=0;s<2;s++){watch.foot[s].z=watch.hip.z-(s?.50:.50);watch.hand[s].z=watch.hip.z-.34;}
        // Arms up once he is sure it worked. The original only shows him sitting up again.
        P cheer=watch;for(int s=0;s<2;s++){double g=s?1:-1;cheer.hand[s]={g*.33,1.13,watch.hip.z-.12};cheer.elbow[s]={g*1.,.2,.2};}
        const P key[]={sit,back,cocked,strike,through,hang,down,watch,cheer,cheer,watch};
        constexpr double at[]={.10,.38,Canyon::punt-.10,Canyon::punt,Canyon::freed,1.02,1.42,1.95,2.35,3.3,3.9};
        constexpr int n=11;P p=t<=at[0]?key[0]:key[n-1];
        for(int i=0;i+1<n;i++)if(t>at[i]&&t<=at[i+1]){
            double u=(t-at[i])/(at[i+1]-at[i]);
            u=i==2?u*u:i==3?u*u:Game::ease(u);   // the boot lands at full speed and pushes at a constant rate
            p=key[i]*(1-u)+key[i+1]*u;
        }
        if(t>=Canyon::punt&&t<=Canyon::freed)p.foot[1]=target(c,t);   // the sole stays on him for the whole push
        // Until then he looks about: at the drop, at the performer, over his shoulder at whoever is counting.
        double calm=1-Game::ease((t-.05)/.25);
        look=calm*(.34*std::sin(idle*.9)+.16*std::sin(idle*2.3+1));p.yaw+=-look*.8;p.roll+=calm*.05*std::sin(idle*1.3);
        p.pitch+=.012*std::sin((idle+t)*4.1);
        // With both elbows down behind him the shoulders cannot be anywhere but above them.
        flat[1]=t<.12?1:t<.40?1-Game::ease((t-.12)/.2):t>1.30?Game::ease((t-1.30)/.25):0;
        tense=t<Canyon::punt-.15?.05:std::clamp(1.1-(t-Canyon::punt)*.8,.12,.85);
        rest.solve(p);
    }
};
}

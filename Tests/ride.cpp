#include "../Unreal/Source/Claims/Duel.h"
#include "../Unreal/Source/Claims/Career.h"
#include <cassert>
#include <cstdio>
#include <utility>
using namespace Roof;
struct Run{Game g;double mountAt=0,mountSpeed=0,stopAt=0,brakeDistance=0,jump=0,hand=0,foot=0,limb=0,reach=0,bodyStep=0;};
// Push, hop on at tick `on`, drag a foot from tick `drag`.
static Run ride(double size,int on,int drag,double steer=0){
    Run r;Game &g=r.g;g.stature=size;g.crouch();g.phase=Game::Drive;double from=0;
    for(int i=0;i<2400&&g.phase==Game::Drive;i++){
        if(i==on){assert(g.mount());assert(!g.mount());r.mountAt=g.time;r.mountSpeed=g.vel.len();}
        if(i==drag)from=g.cart.z;
        V v=g.vel,c=g.cart;auto old=g.body;bool was=g.mounted;
        g.step(steer,i>=drag);
        if(g.phase!=Game::Drive)break;
        if(!was)continue;
        r.jump=std::max(r.jump,(g.vel-v).len());
        V moved=g.cart-c;
        for(int p=0;p<(int)g.body.size();p++)r.bodyStep=std::max(r.bodyStep,(g.body[p]-old[p]-moved).len());
        r.hand=std::max(r.hand,g.gripGap());
        // Arms and spine keep bind lengths; legs are solved from the hip joint as two .395 segments.
        for(int k:{0,1}){
            for(auto [p,q]:{std::pair{1,3+2*k},std::pair{3+2*k,4+2*k}})
                r.limb=std::max(r.limb,std::abs((g.body[p]-g.body[q]).len()/(size*(pose[p]-pose[q]).len())-1));
            V joint=g.body[0]+V{(k?1:-1)*.1*size,-.09*size,0};
            if(g.ride>=.15)for(auto [p,q]:{std::pair{joint,g.body[7+2*k]},std::pair{g.body[7+2*k],g.body[8+2*k]}})
                r.limb=std::max(r.limb,std::abs((p-q).len()/(.395*size)-1));
        }
        for(int k=0;k<2;k++){
            double sign=k?1:-1;V thigh=g.body[0]+V{sign*.1*size,-.09*size,0};
            r.reach=std::max(r.reach,(g.body[8+2*k]-thigh).len()/(.79*size));
            if(g.ride<1)continue;
            V rack=g.cart+V{sign*.125,Game::shelf+.145*size,.40+.1*size};
            if(!k||g.drag<1e-3)r.foot=std::max(r.foot,(g.body[8+2*k]-rack).len());
        }
    }
    r.stopAt=g.time;r.brakeDistance=from-g.cart.z;return r;
}
int main(){
    for(double size:{1.60/1.78,1.,1.97/1.78}){
        auto a=ride(size,220,330),b=ride(size,220,330);
        assert(a.g.stopped&&a.g.phase==Game::Result&&!a.g.won()&&!a.g.hits&&a.g.impact==0);
        assert(a.g.time==b.g.time&&a.g.cart.z==b.g.cart.z&&a.g.score()==b.g.score()&&a.g.markTotal==b.g.markTotal);
        for(int i=0;i<(int)a.g.body.size();i++)assert((a.g.body[i]-b.g.body[i]).len()==0);
        printf("ride %.0f cm: on at %.2f s %.2f m/s, rode %.2f m, stopped %.2f s after %.2f m of braking, %.2f m from bar, pays %d | speed step %.4f m/s, body step %.3f m, hand gap %.3f, foot gap %.4f m, limb %.4f, leg reach %.3f, marks %d\n",
            size*178,a.mountAt,a.mountSpeed,a.g.rideDistance,a.stopAt,a.brakeDistance,a.g.barGap(),a.g.score(),a.jump,a.bodyStep,a.hand,a.foot,a.limb,a.reach,a.g.markTotal);
        assert(a.jump<.06&&a.hand<=1e-6&&a.foot<1e-6&&a.limb<=.017&&a.g.markTotal>0);
    }
    // Every braking point: who parks, who hits the bar, and what each pays.
    int parked=0,barred=0,best=0;
    for(int on=170;on<=400;on+=10)for(int drag=on;drag<=on+400;drag+=5){
        Run r;Game &g=r.g;g.crouch();g.phase=Game::Drive;bool got=false;
        for(int i=0;i<2400&&g.phase!=Game::Result;i++){if(i==on)got=g.mount();g.step(0,got&&i>=drag);
            for(auto p:g.body)assert(std::isfinite(p.len()));}
        assert(g.phase==Game::Result);if(!got)continue;
        if(g.stopped){parked++;best=std::max(best,g.score());assert(g.hits==0);}else barred++;
    }
    assert(parked&&barred);
    // Bailing from the rack still works and can still win.
    int wins=0,top=0,wonBest=0;
    for(int on=170;on<=400;on+=10)for(int launch=on+20;launch<=640;launch+=4){
        Game g;g.crouch();g.phase=Game::Drive;bool got=false;
        for(int i=0;i<2400&&g.phase!=Game::Result;i++){if(i==on)got=g.mount();if(i==launch&&g.phase==Game::Drive)g.eject(true);g.step(0,false);}
        if(got&&g.manual){wins+=g.won();top=std::max(top,g.hits);if(g.won())wonBest=std::max(wonBest,g.score());}
    }
    // Standing pushes cannot mount; too slow, braking, or too late is refused.
    {Game g;g.crouch();assert(!g.mount());g.phase=Game::Drive;assert(!g.mount());for(int i=0;i<200;i++)g.step(0,false);g.step(0,true);assert(!g.mount());}
    // Economy: a perfect park is a clean take, so it earns half fee and less than a plain win.
    Career safe,win;int parkPay=safe.settle(best,0,0),winPay=win.settle(1676,9,20);
    printf("ride sweep: %d parked, %d hit the bar, best park fee %d; bail from rack %d wins, max %d boxes, best %d; settled park $%d vs bail win $%d\n",parked,barred,best,wins,top,wonBest,parkPay,winPay);
    assert(parkPay<winPay/2);
    // Duel: park and settle.
    Game g;Duel m;m.reset(g,true);g.phase=Game::Drive;
    for(int i=0;i<2600&&!m.done(g);i++){if(i==220)assert(g.mount());m.step(g,0,i>=330);}
    assert(m.done(g)&&m.settled&&g.stopped&&Duel::points(g)==g.score());
    printf("duel ride: %d vs %d, series %d-%d\n",Duel::points(g),Duel::points(m.rival),m.playerWins,m.rivalWins);
}

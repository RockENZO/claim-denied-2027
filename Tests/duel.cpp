#include "../Unreal/Source/Claims/Duel.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
int main(){
    Game g;
    Duel match;
    match.reset(g,true);
    for(int round=1;round<=3;round++){
        assert(match.round==round&&!match.settled);
        assert(g.phase==Game::Ready&&match.rival.phase==Game::Ready);
        assert(g.cart.x<0&&match.rival.cart.x>0);
        assert(g.lean>.79&&match.rival.lean>.79&&g.crouchAmount==1&&match.rival.crouchAmount==1);
        g.phase=Game::Drive;
        for(int tick=0;tick<2200&&!match.done(g);tick++){
            if(round==1&&tick==522)g.eject(true);
            if(round==2&&tick==500)g.eject(true);
            match.step(g,0,false);
        }
        assert(match.done(g)&&match.settled);
        assert(match.playerWins==1&&match.rivalWins==(round==3?1:0));
        // Ed parks in round one, goes for the boxes in two, and again in three because he trails.
        if(round==1)assert(match.rival.stopped&&!match.rival.hits&&std::abs(match.rival.barGap()-match.target())<.1);
        else assert(!match.rival.mounted&&match.rival.manual);
        int elapsed=match.ticks;
        for(int i=0;i<500;i++)match.step(g,1,false);
        assert(match.ticks==elapsed);
        assert(match.playerWins==1&&match.rivalWins==(round==3?1:0));
        printf("round %d: %d vs %d, series %d-%d\n",round,Duel::points(g),Duel::points(match.rival),match.playerWins,match.rivalWins);
        match.advance(g);
    }
    assert(match.round==1&&!match.playerWins&&!match.rivalWins);
    match.reset(g,false);
    assert(g.lane==0);
    g.phase=Game::Drive;
    for(int i=0;i<2200;i++)match.step(g,0,false);
    assert(match.done(g)&&match.rival.phase==Game::Ready);

    // Parking duel: a closer stop beats Ed, a shorter one loses, and the same input repeats exactly.
    int won=0,lost=0,barred=0;
    for(int drag=380;drag<=520;drag+=4){
        int first=-1;
        for(int repeat=0;repeat<2;repeat++){
            Game p;Duel m;m.reset(p,true);p.phase=Game::Drive;bool ridden=false;
            for(int i=0;i<3000&&!m.done(p);i++){if(p.cart.z<-8&&!ridden)ridden=p.mount();m.step(p,0,i>=drag);}
            assert(ridden&&m.settled&&m.rival.stopped);
            assert(p.stopped?(p.barGap()<m.rival.barGap()-.1?m.playerWins==1:p.barGap()>m.rival.barGap()+.1?m.rivalWins==1:true):!m.playerWins);
            int tag=Duel::points(p)*10000+Duel::points(m.rival);
            if(!repeat){first=tag;won+=m.playerWins;lost+=p.stopped&&m.rivalWins;barred+=!p.stopped;}
            else assert(tag==first);
        }
    }
    assert(won&&lost&&barred);
    // Braking on foot pays no ride money, but a closer stop still takes the round.
    int near=0,far=0;
    for(int brake=460;brake<=500;brake+=2){
        Game p;Duel m;m.reset(p,true);p.phase=Game::Drive;
        for(int i=0;i<3000&&!m.done(p);i++)m.step(p,0,i>=brake);
        if(!p.stopped)continue;
        bool closer=p.barGap()<m.rival.barGap();
        assert(!p.mounted&&m.playerWins==closer&&m.rivalWins==!closer);
        near+=closer;far+=!closer;
    }
    assert(near&&far);
    // Leading into round three, Ed parks early and safe; level or behind he jumps.
    for(int lead=-1;lead<=1;lead++){
        Game p;Duel m;m.reset(p,true);m.round=3;m.rivalWins=lead>0;m.playerWins=lead<0;m.setup(p);p.phase=Game::Drive;
        for(int i=0;i<3000&&!m.done(p);i++)m.step(p,0,false);
        assert(m.rival.stopped==(lead>0)&&m.rival.manual==(lead<=0));
        if(lead>0){
            assert(std::abs(m.rival.barGap()-2.4)<.1);
            // Stopped for good, he steps off the rack and ends upright on both feet.
            auto &e=m.rival;
            assert(e.ride<.05&&e.drag<.1&&e.body[0].y>.88&&e.body[8].y<.2&&e.body[10].y<.2&&e.gripGap()<=1e-6);
        }
    }
    printf("parking duel: %d closer wins, %d short stops lost, %d hit the bar\n",won,lost,barred);
    // The marshal by the bar. Every late swing at him, five ways, all three rounds of Ed's play.
    {
        double cartGap=9,riderGap=9,slip=0,far=0,limb=0,jump=0,feet=9;int crossed=0,cries[4]{},words[3]{},runs=0,dodged=0,unsettled=0;
        auto reach=[&](const Marshal &m,const Game &g){
            for(auto &n:People::limbs){
                for(auto &b:People::limbs)riderGap=std::min(riderGap,People::nearest(g.body[b.a],g.body[b.b],m.body[n.a],m.body[n.b]).gap-b.r*g.stature-n.r);
                for(double t:{0.,.5,1.}){V q=m.body[n.a]+(m.body[n.b]-m.body[n.a])*t-g.cart;
                    cartGap=std::min(cartGap,std::hypot(std::max(0.,std::abs(q.x)-.339),std::max(0.,std::abs(q.z-.008)-.61))-n.r);}
            }
        };
        for(int way=0;way<5;way++)for(int from=190;from<=514;from+=2)for(double size:{1.60/1.78,1.97/1.78}){
            Game g;Duel d;d.stature=size;d.reset(g,true);d.round=1+runs%3;d.setup(g);g.phase=Game::Drive;runs++;
            for(int i=0;i<2600&&!d.settled;i++){
                auto was=d.marshal;
                if(way==3&&i==220)g.mount();
                if(way==1&&g.cart.z<-22)g.eject(true);
                d.step(g,i<from?0:way==4&&i>=from+36?-1:1,way==2?g.barGap()<3.4:way==3&&g.barGap()<5.5);
                auto &m=d.marshal;
                for(auto p:m.body)assert(std::isfinite(p.len()));
                {V f=m.body[10]-m.body[8];const double part=f.x*m.w.side.x+f.z*m.w.side.z;feet=std::min(feet,part);crossed+=part<0;}
                // A shoe that is not swinging stays where it is.
                for(int k=0;k<2;k++)if(m.w.alarm>.34&&was.w.alarm>.34&&(m.w.progress>=1||m.w.foot!=k)){V s=m.body[8+2*k]-was.body[8+2*k];slip=std::max(slip,std::hypot(s.x,s.z));}
                for(int k=0;k<11;k++)jump=std::max(jump,(m.body[k]-was.body[k]).len());
                for(int k=0;k<2;k++)limb=std::max(limb,std::abs((m.body[1]-m.body[3+2*k]).len()-People::segment(1,3)));
                far=std::max(far,std::abs(m.w.p.x));
                if((g.body[0]-m.w.p).len()<4||(g.cart-m.w.p).len()<4)reach(m,g);
                if((d.rival.body[0]-m.w.p).len()<4)reach(m,d.rival);
            }
            assert(d.settled&&d.marshal.cries<=3);cries[std::min(3,d.marshal.cries)]++;words[d.marshal.cry]++;dodged+=d.marshal.moved>0;unsettled+=!d.marshal.settled();
        }
        printf("marshal: ankles %.3f m apart at worst, crossed on %d ticks | shouts per take 0/1/2/3: %d/%d/%d/%d, last one passing/at him/in the air %d/%d/%d\n",feet,crossed,cries[0],cries[1],cries[2],cries[3],words[0],words[1],words[2]);assert(words[0]&&words[1]&&words[2]);assert(!crossed&&feet>.17&&!cries[3]);
        printf("marshal: %d late swings, stepped aside in %d | cart no closer than %.2f m, riders %.2f m | goes to %.2f m | planted slip %.4f m, joint step %.3f m, arm error %.1e | still moving at the end %d\n",
            runs,dodged,cartGap,riderGap,far,slip,jump,limb,unsettled);
        assert(cartGap>.5&&riderGap>.15&&dodged>runs/3&&far<=1.25&&slip<.012&&jump<.12&&limb<1e-6&&!unsettled);
        // He has no collision of his own, so nobody may ever reach him: anything a hand on the controls could do, at random.
        double body=9,cart=9;unsigned seed=20261230;auto roll=[&]{seed=seed*1664525u+1013904223u;return (seed>>8)/16777216.;};
        for(int take=0;take<3000;take++){
            Game g;Duel d;d.stature=.9+.2*roll();d.heft=.7+.7*roll();d.reset(g,true);d.round=1+take%3;d.setup(g);g.phase=Game::Drive;
            const int hop=roll()<.4?int(180+roll()*300):-1,bail=roll()<.6?int(200+roll()*400):-1,flip=20+int(roll()*150),from=int(150+roll()*380);
            const double brake=roll()<.4?1+roll()*8:-1;double axis=1;
            for(int i=0;i<2600&&!d.settled;i++){
                if(i%flip==0)axis=roll()<.65?1:roll()<.5?-1:0;
                if(i==hop)g.mount();if(i==bail)g.eject(true);
                d.step(g,i<from?0:axis,g.barGap()<brake);
                auto &m=d.marshal;const bool near=(g.body[0]-m.w.p).len()<3,close=(g.cart-m.w.p).len()<2.5;if(!near&&!close)continue;
                for(auto &n:People::limbs){
                    if(near)for(auto &b:People::limbs)body=std::min(body,People::nearest(g.body[b.a],g.body[b.b],m.body[n.a],m.body[n.b]).gap-b.r*g.stature-n.r);
                    if(close)for(double t:{0.,.5,1.}){V q=m.body[n.a]+(m.body[n.b]-m.body[n.a])*t-g.cart;cart=std::min(cart,std::hypot(std::max(0.,std::abs(q.x)-.339),std::max(0.,std::abs(q.z-.008)-.61))-n.r);}
                }
            }
        }
        printf("marshal: 3000 random takes, nobody closer than %.2f m, no cart closer than %.2f m\n",body,cart);assert(body>.10&&cart>.30);
        // A straight run leaves him where he is, but his hands still go up as the carts come past.
        Game g;Duel d;d.reset(g,true);g.phase=Game::Drive;double hands=0;
        for(int i=0;i<2600&&!d.settled;i++){d.step(g,0,false);if(g.phase==Game::Drive)hands=std::max(hands,d.marshal.shock);}
        assert(d.marshal.moved==0&&d.marshal.w.p.x==Marshal::home&&hands>.9);
        // Alone, he watches from next door.
        d.reset(g,false);g.phase=Game::Drive;assert(d.marshal.shock==0);
        for(int i=0;i<2600&&!d.settled;i++)d.step(g,1,false);
        assert(d.marshal.w.p.x==8.75&&d.marshal.moved==0);
    }
}

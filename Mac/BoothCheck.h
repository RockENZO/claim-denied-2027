#pragma once
#include <set>
// --booth: every ending resolves to its own caption, replay and redraw never rotate it. Saves the screens.
static int boothCheck(Play *view){
    using S=Booth::Script;
    assert(!saveEnabled);
    auto shot=[&](NSString *name){
        [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
        pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
        auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
        NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.93}];
        if(![jpg writeToFile:[NSString stringWithFormat:@".build/booth-%@.jpg",name] atomically:YES])abort();
    };
    const char *names[]={"cart-won","cart-parked","cart-passenger","cart-lost","duel-won","duel-lost","duel-tied","round-won","round-lost","round-tied",
        "hill-won","hill-gold","hill-lost","air-won","air-lost","public","tow-car","tow-won","tow-released","tow-lost","riot-fell","riot-won","riot-bailed","riot-time","golf-bail","golf-time","golf-roll"};
    static_assert(sizeof(names)/sizeof(*names)==S::MomentCount);
    int silent=0,voiced=0;
    for(int m=0;m<S::MomentCount;m++)@autoreleasepool{
        life=Career{};life.cash=20000;life.salt=721;wardrobe();
        S::Moment found;
        if(m<=S::RoundTied){
            bool versus=m>=S::DuelWon;
            [view selectEvent:versus?19:18];
            game.phase=match.rival.phase=Game::Result;match.settled=true;game.impact=7;game.worst=7;
            game.manual=m!=S::CartParked&&m!=S::CartPassenger;game.stopped=m==S::CartParked;
            game.hits=m==S::CartWon||m==S::DuelWon||m==S::RoundWon?5:3;
            if(versus){
                match.round=m<=S::DuelTied?3:1;match.playerWins=match.rivalWins=1;
                if(m==S::DuelWon)match.playerWins=2;
                if(m==S::DuelLost)match.rivalWins=2;
                if(m==S::RoundWon){match.playerWins=1;match.rivalWins=0;}
                if(m==S::RoundLost){match.playerWins=0;match.rival.manual=true;match.rival.hits=5;match.rival.impact=7;}
                if(m==S::RoundTied)match.playerWins=match.rivalWins=0;
            }
            payout(1200,7,3);found=ending(game,match);
        }else if(m<=S::AirLost||m==S::Public){
            bool sling=m>=S::AirWon;[view selectEvent:sling?21:20];Booth::slate=4;
            hill.state=Canyon::Done;hill.peak=8;hill.peakPart=7;
            if(sling){hill.goals=m==S::AirLost?3:7;if(m==S::Public)hill.yard.people[0].struck=true;}
            else{hill.distance=m==S::HillLost?80:124;hill.gates=m==S::HillGold?3:1;}
            payout(hill.score(),8,5);found=ending(hill);
        }else if(m<=S::TowLost){
            [view selectEvent:23];tow.phase=Tow::Done;tow.station=m==S::TowWon?Tow::finish:300;tow.fall=m==S::TowWon?0:1;
            tow.strikes=m==S::TowCar;tow.released=m==S::TowReleased;
            payout(tow.score(),8,0);found=ending(tow);
        }else if(m<=S::RiotTime){
            [view selectEvent:22];matchCars.phase=Bumper::Done;
            if(m==S::RiotWon)for(int i=1;i<4;i++)matchCars.cars[i].drop=1;
            if(m==S::RiotFell)matchCars.cars[0].drop=1;
            matchCars.bailed=m==S::RiotBailed;
            payout(matchCars.score(),8,0);found=ending(matchCars);
        }else{
            [view selectEvent:26];roundGolf.phase=Golf::Done;
            roundGolf.age=m==S::GolfTime?0:4;roundGolf.ejected=m==S::GolfRoll;
            payout(roundGolf.score(),8,0);found=Links::ending(roundGolf);
        }
        assert(found==m&&!life.unconscious());
        int turn=Booth::script.turn;
        Booth::verdict(found);
        assert(Booth::script.turn==turn+1&&Booth::script.moment==m&&!Booth::host);
        NSString *line=Booth::caption(found);
        [view.hud display];shot(@(names[m]));
        assert(Booth::script.turn==turn+1&&[line isEqual:Booth::caption(found)]);
        for(int i:S::options(found))silent+=!Booth::clip(i);
        // The live path, stopped before the delayed start, so the check itself stays quiet and saves nothing.
        auto keep=Booth::script;int keepLevel=Booth::level;Booth::script=S();Booth::level=2;
        std::set<int> queued;
        for(size_t k=0;k<S::options(found).size();k++){
            saveEnabled=true;Booth::verdict(found);saveEnabled=false;
            int i=Booth::script.line;
            assert(Booth::host==Booth::clip(i));
            if(Booth::host){assert(Booth::host.playing&&Booth::host.volume>.8);[Booth::host stop];queued.insert(i);}
        }
        voiced+=int(queued.size());
        saveEnabled=true;Booth::verdict(found);assert(!Booth::host);            // same line again too soon
        Booth::script=S();Booth::level=0;Booth::verdict(found);assert(!Booth::host);   // commentary off
        saveEnabled=false;Booth::script=keep;Booth::level=keepLevel;
        printf("%-15s %s\n",names[m],line.UTF8String);
    }
    // The original counts downhill in and calls action on the roof.
    motion.enabled=false;
    for(int key:{20,21}){
        [view selectEvent:key];
        int beat=0;for(double t:{.1,.8,1.5,2.2}){Booth::slate=t;shot([NSString stringWithFormat:@"slate-%d-%d",key,beat++]);}
    }
    for(int key:{18,19}){
        [view selectEvent:key];[view action:49];[view simulate:.3];
        assert(game.phase==Game::Drive);shot([NSString stringWithFormat:@"action-%d",key]);
    }
    printf("Booth: %d endings matched, %d lines queued to the speaker, %d options still caption-only\n",int(S::MomentCount),voiced,silent);
    return 0;
}

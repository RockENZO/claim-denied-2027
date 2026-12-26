#pragma once
// --screens: drives the menu, call sheet, settings, pause and district through the pad and keyboard, and saves each page.
static int screenCheck(Play *view,bool cuts=false){
    assert(!saveEnabled);
    auto shot=[&](NSString *name){
        [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
        pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
        auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
        NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.93}];
        if(![jpg writeToFile:[NSString stringWithFormat:@".build/screen-%@.jpg",name] atomically:YES])abort();
    };
    auto device=[GCController controllerWithExtendedGamepad];auto g=device.extendedGamepad;[view poll:g];
    auto tap=[&](GCControllerButtonInput *b){[b setValue:1];[view poll:g];[b setValue:0];[view poll:g];};
    auto press=[&](int k){padUI=false;[view action:k];[view releaseKey:k];};
    if(cuts){
        motion.enabled=true;motion.reveal=0;Booth::level=0;
        [view selectEvent:18];game.phase=Game::Drive;
        for(int i=0;i<55;i++)match.step(game,0,false);
        syncScene(game);shot(@"cut-action");
        [view selectEvent:20];press(49);
        int contact=-1;
        for(int i=0;i<11000&&hill.state!=Canyon::Done;i++){
            hill.step(0,0);hillTape.push_back(hill);
            if(contact<0&&hill.hitPart>=0)contact=i;
            if(contact>=0&&i==contact+7){syncHill();shot(@"cut-hit");}
        }
        assert(contact>=0&&resultVisible());syncHill();
        billAge=.09;shot(@"cut-in");billAge=1;shot(@"cut-bill");
        auto balance=life.cash;
        press(34);Receipt::advance(.23);
        tap(g.buttonY);assert(replay&&padUI);
        cursor=hillTape.size()/3;syncHill();shot(@"cut-play");
        cursor=contact+7;syncHill();shot(@"cut-replay-hit");
        press(35);assert(!replay&&!padUI);
        assert(!Receipt::open&&Receipt::progress==0&&billAge==0);
        for(int i=0;i<8;i++){
            press(34);Receipt::advance(.06);tap(g.buttonY);
            assert(replay&&padUI&&!Receipt::open&&Receipt::progress==0);
            press(35);assert(!padUI&&!replay&&billAge==0);
        }
        // Run the real half-speed cursor through the end, then open and reverse the receipt.
        press(35);cursor=hillTape.size()-4;
        for(int i=0;i<36;i++)@autoreleasepool{
            [view simulate:5*dt];
            if(!replay)billAge+=1./24;
            if(i==13||i==26)press(34);
            Receipt::advance(1./24);
            shot([NSString stringWithFormat:@"timeline-%03d",i]);
        }
        assert(!replay&&!Receipt::open&&Receipt::progress==0);
        motion.enabled=false;press(35);assert(replay);
        cursor=hillTape.size()-1;[view simulate:2*dt];
        assert(!replay&&resultVisible()&&billAge==1);
        press(34);assert(Receipt::progress==1);shot(@"cut-detail");
        assert(life.cash==balance);
        puts("Take transitions passed");return 0;
    }
    assert([cash(0) isEqual:@"$0"]&&[cash(999) isEqual:@"$999"]&&[cash(1000) isEqual:@"$1,000"]&&[cash(-1234567) isEqual:@"-$1,234,567"]);
    const int events[]={18,20,21,23,22,26};
    for(int i=0;i<Sheet::EventCount;i++){
        for(int j=0;j<i;j++)assert(strcmp(Sheet::page(i).record,Sheet::page(j).record));
        assert(Sheet::submit(Sheet::Event(i),1200+i)==1200+i);
        assert(Sheet::submit(Sheet::Event(i),900)==1200+i);
    }

    // Menu: every event, its call sheet, and the three states of the payroll strip.
    padUI=false;life=Career{};life.cash=1234567;life.takes=12;
    for(int i=0;i<6;i++){
        selection=i;shot([NSString stringWithFormat:@"menu%d",i]);
        press(34);assert(Sheet::open&&menu);shot([NSString stringWithFormat:@"sheet%d",i]);
        press(53);assert(!Sheet::open&&menu);
    }
    selection=1;life.injury=33;life.completed=1;shot(@"menu-hurt");
    tap(g.rightTrigger);assert(Sheet::open);shot(@"sheet-pad");
    [g.dpad setValueForXAxis:1 yAxis:0];[view poll:g];[g.dpad setValueForXAxis:0 yAxis:0];[view poll:g];
    assert(selection==2&&Sheet::open);   // the sheet turns its page with the film strip
    tap(g.buttonB);assert(!Sheet::open&&menu);
    life.injury=85;shot(@"menu-unfit");
    tap(g.buttonA);assert(town&&!menu);tap(g.buttonB);assert(menu);life.injury=0;

    // Settings from the menu. X and Y never leak through to the duel or the sponsor board.
    press(31);assert(Booth::paused&&menu);shot(@"settings");
    press(31);assert(!Booth::paused);
    tap(g.buttonMenu);assert(Booth::paused&&menu);
    int level=Booth::level;tap(g.buttonX);assert(Booth::level==(level+1)%3&&menu);tap(g.buttonX);tap(g.buttonX);assert(Booth::level==level);
    tap(g.buttonY);assert(calm&&!motion.enabled);shot(@"settings-pad");
    tap(g.buttonY);assert(!calm&&motion.enabled==!Sheet::systemCalm());motion.enabled=false;
    tap(g.buttonA);tap(g.leftShoulder);assert(Booth::paused&&menu&&!town);
    tap(g.buttonB);assert(!Booth::paused&&menu);

    // Every event: opening screen and pause page.
    for(int i=0;i<7;i++){
        int key=i<6?events[i]:19;
        [view selectEvent:key];padUI=false;shot([NSString stringWithFormat:@"ready%d",i]);
        press(36);assert(Booth::paused&&!menu);padUI=i%2;shot([NSString stringWithFormat:@"pause%d",i]);
        if(i==0){tap(g.buttonY);assert(calm&&!game.mounted&&game.phase==Game::Ready);tap(g.buttonY);motion.enabled=false;}
        press(53);assert(!Booth::paused&&!menu);press(53);assert(menu);
    }
    // Letting go of the rope on a pad must not leave the footage hurried in the next air mail.
    [view selectEvent:23];tap(g.buttonA);tap(g.rightShoulder);assert(!keys[14]);press(53);
    // Space retries a solo cart take like every other event.
    [view selectEvent:18];press(49);[view simulate:516*dt+.00001];press(49);[view simulate:6.];
    assert(match.done(game)&&resultVisible());padUI=false;shot(@"result");press(49);assert(game.phase==Game::Ready&&!menu&&!resultVisible());

    // District: street, file, a purchase that clears, one that does not.
    life=Career{};life.cash=24000;life.takes=7;life.injury=33;life.hype=262;life.completed=1;
    press(48);assert(town);district.distance=32;syncTown();shot(@"town");
    tap(g.rightTrigger);assert(Sheet::open);shot(@"staff");tap(g.buttonB);assert(!Sheet::open&&town);
    district.distance=50;syncTown();padUI=false;shot(@"shop");
    press(49);assert(confirmBuy);shot(@"confirm");press(53);assert(!confirmBuy&&town&&!life.car);
    life.cash=18500;long long before=life.cash;
    shot(@"short");press(49);assert(!confirmBuy&&life.cash==before&&!life.car&&notice);shot(@"refused");
    life.cash=18000+life.cost();press(49);assert(confirmBuy);press(49);assert(life.car&&life.cash==life.cost());shot(@"owned");
    district.distance=122;syncTown();notice=nil;shot(@"villa");
    press(35);assert(jobs);shot(@"board");
    auto expected=life.cash+life.ready();press(49);assert(life.cash==expected&&!life.ready());
    shot(@"board-paid");press(49);assert(life.cash==expected);press(53);assert(!jobs&&town);press(53);assert(menu);
    // Drive the actual settlement paths in capture mode. Never touch player defaults.
    life=Career{};Sheet::records={};Sheet::submit(Sheet::Checkout,17);
    [view selectEvent:19];game.phase=match.rival.phase=Game::Result;game.manual=true;game.hits=6;
    [view simulate:dt];assert(match.settled&&Sheet::records[Sheet::VersusEd]==game.score()&&game.score()>17);
    assert(Sheet::records[Sheet::Checkout]==17);
    [view selectEvent:22];matchCars.phase=Bumper::Exit;matchCars.ending=6;matchCars.cars[1].drop=1;
    [view simulate:dt];assert(Sheet::records[Sheet::Riot]==matchCars.score()&&matchCars.score()>0&&Sheet::fresh[Sheet::Riot]);
    [view selectEvent:26];roundGolf.phase=Golf::Drive;roundGolf.ticks=10799;roundGolf.flags=1;
    [view simulate:dt];assert(Sheet::records[Sheet::Parole]==550&&Sheet::fresh[Sheet::Parole]&&!Sheet::fresh[Sheet::AirMail]);shot(@"golf-record");
    [view selectEvent:20];Booth::slate=4;hill.press();
    bool captured=false;
    for(int i=0;i<11000&&hill.state!=Canyon::Done;i++){
        hill.step(0,0);
        if(!captured&&hill.chainPayment()&&hill.time-hill.last>.08){
            syncHill();shot(@"downhill-chain");captured=true;
        }
    }
    assert(captured);
    puts("Screens: seven records, downhill chain, menu, pause, retry and district passed");
    return 0;
}

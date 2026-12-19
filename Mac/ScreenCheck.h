#pragma once
// --screens: drives the menu, call sheet, settings, pause and district through the pad and keyboard, and saves each page.
static int screenCheck(Play *view){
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
    assert([cash(0) isEqual:@"$0"]&&[cash(999) isEqual:@"$999"]&&[cash(1000) isEqual:@"$1,000"]&&[cash(-1234567) isEqual:@"-$1,234,567"]);
    const int events[]={18,20,21,23,22};

    // Menu: every event, its call sheet, and the three states of the payroll strip.
    padUI=false;life=Career{};life.cash=1234567;life.takes=12;
    for(int i=0;i<5;i++){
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
    for(int i=0;i<6;i++){
        int key=i<5?events[i]:19;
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
    press(35);assert(jobs);shot(@"board");press(53);assert(!jobs&&town);press(53);assert(menu);
    puts("Screens: menu, call sheet, settings, pause, retry and district checks passed");
    return 0;
}

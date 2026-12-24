#pragma once
// --layout [width]: prints every page with the longest name, the fullest wallet and the largest bill,
// then reads the text back. Nothing may collide, leave its sheet or come out too small to read.
constexpr double readable=10;   // points on screen, the smallest size macOS uses for controls
static int layoutCheck(Play *view,double width){
    assert(!saveEnabled);
    if(width<=0)width=smallest.width;
    [view setFrameSize:NSMakeSize(width,width*9/16)];view.hud.frame=view.bounds;
    motion.enabled=false;motion.reveal=1;liveFaces=true;
    const double scale=width/1280;
    int faults=0,pages=0;double least=1e9;NSString *leastText=nil,*leastPage=nil;
    std::vector<Print> found;
    auto look=[&](NSString *name){@autoreleasepool{
        [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;pic.size=view.bounds.size;
        found.clear();prints=&found;
        [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
        prints=nullptr;pages++;
        auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
        NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}];
        if(![jpg writeToFile:[NSString stringWithFormat:@".build/layout-%.0f-%@.jpg",width,name] atomically:YES])abort();
        auto fault=[&](NSString *what,const Print &p){
            faults++;printf("  %-16s %-9s %5.1f pt  %s\n",name.UTF8String,what.UTF8String,p.size*scale,p.text.UTF8String);
        };
        // A sheet covers the page below it, so each is judged on its own.
        for(size_t i=0;i<found.size();i++){
            auto &p=found[i];
            if(p.size*scale<least){least=p.size*scale;leastText=p.text;leastPage=name;}
            if(p.size*scale<readable)fault(@"tiny",p);
            NSRect room=p.sheet>0?NSMakeRect(8,0,470,p.sheet):NSMakeRect(0,0,1280,720),box=p.sheet>0?p.local:p.page;
            if(!NSContainsRect(room,box)||NSMaxY(p.page)>720)fault(@"outside",p);
            for(size_t j=0;j<i;j++){
                auto &q=found[j];if(p.sheet!=q.sheet)continue;
                NSRect both=NSIntersectionRect(p.sheet>0?p.local:p.page,p.sheet>0?q.local:q.page);
                if(both.size.width>1&&both.size.height>1){
                    fault(@"collides",p);printf("  %44s with %s\n","",q.text.UTF8String);
                }
            }
        }
    }};
    // Widest name the hiring desk can produce.
    life=Career{};life.salt=721;
    int longest=0;double span=0;
    for(int i=0;i<4000;i++){double w=textWidth(talent(i),26);if(w>span){span=w;longest=i;}}
    printf("%.0f x %.0f, longest name %s\n",width,width*9/16,talent(longest).UTF8String);
    const long long rich=999999999;
    const int every=(1<<Career::JobCount)-1;
    auto fill=[&](long long money,int injury){
        life=Career{};life.salt=721;life.cast=longest;life.cash=money;life.injury=injury;life.takes=9999;life.hype=2150;wardrobe();
        // Longest event name, a five-figure day count, the largest fee and the last postponement.
        life.plan.clock=299994+(injury==79?12:0);life.plan.event=Sheet::Downhill;life.plan.fee=99990;life.plan.moved=injury==100?2:1;
        life.plan.slot=life.plan.shift()+(injury==0?0:injury==79?2:1);
    };
    for(int pass=0;pass<2;pass++){
        padUI=pass;NSString *hand=pass?@"pad":@"key";
        auto name=[&](NSString *s){return [NSString stringWithFormat:@"%@-%@",s,hand];};
        // Call sheets from the menu and from the pause page, through all three sponsor states.
        for(int i=0;i<Sheet::EventCount;i++){
            fill(rich,79);life.completed=i%3?every:0;life.paid=i%3==2?every:0;
            Sheet::records[i]=i%2?0:9999999;
            menu=true;town=false;Booth::paused=false;
            if(i<6){selection=i;Sheet::open=true;Sheet::progress=1;look(name([NSString stringWithFormat:@"sheet%d",i]));}
            Sheet::open=false;Sheet::progress=0;
            const int keys[]={18,20,21,23,22,26,19};
            [view selectEvent:keys[i]];Booth::paused=true;look(name([NSString stringWithFormat:@"pause%d",i]));Booth::paused=false;
        }
        menu=true;motion.reveal=1;
        for(int hurt:{0,79,100}){fill(rich,hurt);life.completed=every;look(name([NSString stringWithFormat:@"menu%d",hurt]));}
        Booth::paused=true;look(name(@"settings"));Booth::paused=false;

        // Emergency ward: paid, assets sold, rescue failed, bill unpaid. Closed and open.
        for(int i=0;i<4;i++){
            fill(i==3?0:i==1?1:rich,100);life.coma=i<3;life.rescueOk=i!=2;life.car=life.home=i==1||i==2;life.rescues=6;
            menu=town=false;blackout=99;
            assert(life.unconscious()&&life.bankrupt()==(i>1));
            Receipt::reset();look(name([NSString stringWithFormat:@"ward%d",i]));
            Receipt::open=true;Receipt::progress=1;look(name([NSString stringWithFormat:@"ward%d-open",i]));
            Receipt::reset();
        }
        // Sponsor board with everything to collect, half collected, and nothing left.
        for(int i=0;i<3;i++){
            fill(rich,79);life.completed=every;life.paid=i==2?every:i?5:0;
            [view enterTown];jobs=true;look(name([NSString stringWithFormat:@"board%d",i]));jobs=false;
        }
        // Street, shops and the personnel file.
        for(int i=0;i<4;i++){
            fill(i%2?life.cash:rich,i%2?79:100);if(i%2)life.cash=12345;life.completed=every;
            [view enterTown];district.distance=Career::blocks[i];syncTown();
            look(name([NSString stringWithFormat:@"shop%d",i]));
        }
        fill(rich,79);life.completed=every;life.lease=6;[view enterTown];Sheet::open=true;Sheet::progress=1;look(name(@"staff"));
        Sheet::open=false;Sheet::progress=0;
        // Discharged late: a notice, its second line and the card at once.
        fill(rich,79);life.plan.slot=life.plan.shift();life.elapse(12,Schedule::Care);[view enterTown];
        tell(Booth::text(Booth::Care),Sheet::missed());look(name(@"discharged"));
        // Both homes, by the bed and by the lamp.
        for(int i=0;i<2;i++){
            fill(rich,79);if(i)life.home=true;else life.lease=6;
            [view enterTown];district.enter(i);syncTown();look(name([NSString stringWithFormat:@"home%d",i]));
            // Beside the bed with a call running, and waking up having missed it.
            life.plan.slot=life.plan.shift();life.injury=60;
            if(i){district.roomX=2.1;district.roomZ=1;}else{district.roomX=-1;district.roomZ=.2;}
            syncTown();assert(district.atBed());look(name([NSString stringWithFormat:@"bed%d",i]));
            district.errand=District::Bed;district.resting=true;district.nap=.999;auto was=district;district.nap=1;
            homeEvents(was);syncTown();assert(life.plan.miss.event>=0&&detail());look(name([NSString stringWithFormat:@"woke%d",i]));
        }
        // Receipts after the largest fee, clean and hurt.
        for(int i=0;i<6;i++){
            fill(rich,i==1?100:79);life.completed=every;town=false;
            const int keys[]={18,22,20,19,23,26};[view selectEvent:keys[i]];
            // Half of them answered a call, the others let the longest one go by.
            life.last={99999,407000,9150,6000,i%2?425810:422150,life.takes-1,i%2?3660:0,4.07,i==0};
            if(i%2==0)life.plan.miss={Sheet::Downhill,Schedule::Worked,i==4};
            if(i==0){game.phase=Game::Result;game.manual=true;game.hits=30;match.settled=true;}
            else if(i==1){matchCars.phase=Bumper::Done;for(int k=1;k<4;k++)matchCars.cars[k].drop=1;}
            else if(i==3){
                game.phase=match.rival.phase=Game::Result;game.manual=match.rival.manual=true;game.hits=match.rival.hits=30;
                match.settled=true;match.round=3;match.playerWins=2;match.rivalWins=1;
            }else if(i==4)tow.phase=Tow::Done;
            else if(i==5)roundGolf.phase=Golf::Done;
            else{hill.state=Canyon::Done;hill.base=99999;hill.bonus=99999;hill.style=99999;hill.peakPart=4;hill.peak=19.9;hill.best=99;}
            if(i%2==0){Sheet::Event fresh[]={Sheet::Checkout,Sheet::Downhill,Sheet::RushHour};Sheet::records[fresh[i/2]]=0;Sheet::submit(fresh[i/2],99999);}
            billAge=1;assert(resultVisible());
            look(name([NSString stringWithFormat:@"bill%d",i]));
            Receipt::open=true;Receipt::progress=1;look(name([NSString stringWithFormat:@"bill%d-open",i]));Receipt::reset();
        }
    }
    printf("%d pages, smallest text %.1f pt on %s: %s, %d faults\n",pages,least,leastPage.UTF8String,leastText.UTF8String,faults);
    return faults?1:0;
}

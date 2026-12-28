static bool lateCovers();   // NightSets.h

static void showMenu(){
    static NSArray *covers=@[surface(@"Checkout"),surface(@"Downhill"),surface(@"Airmail"),surface(@"RushHour"),surface(@"Riot"),surface(@"Golf")];
    // The same six stills, shot after dark. Read from disk the first time a night call is up.
    static NSArray *evenings;bool late=lateCovers();
    if(late&&!evenings)evenings=@[surface(@"CheckoutNight"),surface(@"DownhillNight"),surface(@"AirmailNight"),surface(@"RushHourNight"),surface(@"RiotNight"),surface(@"GolfNight")];
    NSArray *names=@[@"rooftop checkout",@"downhill deductible",@"air mail",@"rush hour",@"roof riot",@"parole in one"];
    NSArray *notes=@[@"Bail out and flatten five boxes.",@"Roll 124 m. Paid per hit, more inside 30 s.",@"Pool, garage, traffic. Reach three addresses.",@"Nine streets on a rope. Mind the mail.",@"Four cars. One roof. No guardrails.",@"Break the signs. Take the flags. Bail out."];
    panel(0,0,1280,720,blackInk);
    auto photo=[&](int which,NSRect dst,double opacity=1){
        NSImage *im=covers[which];NSImage *shown=late?evenings[which]:im;
        NSSize sz=im.size;
        bool roofCover=im==covers[0]&&dst.size.width>500;
        double w=sz.width*(im==covers[5]?.95:roofCover?.81:.60),h=w*dst.size.height/dst.size.width;
        if(!roofCover&&im!=covers[5]&&h>sz.height*.66){h=sz.height*.66;w=h*dst.size.width/dst.size.height;}
        [shown drawInRect:dst fromRect:NSMakeRect((sz.width-w)*(roofCover?.34:dst.size.width>500?.13:.43),(sz.height-h)*(roofCover?.48:dst.size.width>500?.15:.40),w,h) operation:NSCompositingOperationSourceOver fraction:opacity respectFlipped:YES hints:nil];
    };
    // Normalize source-over weights so quick reversals never flash black.
    double sum=0;
    for(int i=0;i<MenuMotion::count;i++){
        double w=motion.weight(i,selection);
        if(w<=0)continue;
        sum+=w;
        double margin=22*(1-w);
        photo(i,NSMakeRect(-margin*.45,-margin*.5625,
                                   1280+margin*2,720+margin*1.125),w/sum);
    }
    overlay(0,0,1280,720,blackInk,.17);
    for(int y=0;y<720;y+=5)overlay(0,y,1280,1,blackInk,.09);
    rotatePrint(38,48,-3);
    cut(0,0,501,95,paper);
    type(@"CLAIM DENIED",20,0,78,blackInk,0,@"Impact",false,457);
    cut(17,90,321,36,redInk);
    type(@"STUNT SHOW   /   VOL. 01",36,94,21,paper,0,@"HelveticaNeue-Bold",false);
    [NSGraphicsContext restoreGraphicsState];
    // Keep a single outgoing label even when three covers are blending.
    int previous=(selection+1)%MenuMotion::count;
    for(int i=0;i<MenuMotion::count;i++)if(i!=selection&&motion.from[i]>motion.from[previous])previous=i;
    for(int i:{previous,selection}){
        double current=motion.weight(selection,selection);
        double w=i==selection?current:1-current;
        if(w<=0)continue;
        rotatePrint(45,337,-1.5);
        // Keep the title and objective in separate tracks during the roll.
        double shift=(1-w)*(i==selection?1:-1);
        [NSGraphicsContext saveGraphicsState];
        [NSBezierPath clipRect:NSMakeRect(-12,0,533,78)];
        if(i==previous||current==1)cut(0,0,496,80,blackInk);
        type(names[i],22,2+shift*78,60,paper,0,@"Arial-Black",false,450);
        [NSGraphicsContext restoreGraphicsState];
        [NSGraphicsContext saveGraphicsState];
        [NSBezierPath clipRect:NSMakeRect(0,78,525,44)];
        if(i==previous||current==1)cut(8,76,498,44,paper);
        type(notes[i],30,83+shift*44,23,blackInk,0,@"HelveticaNeue-Bold",false,457);
        [NSGraphicsContext restoreGraphicsState];
        [NSGraphicsContext restoreGraphicsState];
    }
    overlay(0,512,1280,208,blackInk,.91);
    for(int i=0;i<42;i++)panel(10+i*31,520,18,8,0xaca89e);
    for(int i=0;i<MenuMotion::count;i++){
        double lift=motion.weight(i,selection),height=105+40*lift;
        rotatePrint(36+i*203,540-43*lift,-2*lift);
        overlay(3,6,191,height,blackInk,.55*lift);
        panel(0,0,191,height,0x605f5c);
        overlay(0,0,191,height,paper,lift);
        photo(i,NSMakeRect(4,4,183,height-8));
        overlay(4,4,183,height-8,blackInk,.43*(1-lift));
        cut(0,2,54,34,lift>.5?redInk:blackInk);
        type([NSString stringWithFormat:@"0%d",i+1],13,4,22);
        type(names[i],12,68+34*lift,22,paper,0,@"HelveticaNeue-Bold",true,171);
        // The booked event wears its call on the film strip. Ed's duel shares the rooftop frame.
        if(life.plan.event==i||(i==0&&life.plan.event==Sheet::VersusEd)){
            bool on=life.plan.calling();
            cut(on?104:122,4,on?84:66,28,on?lime:paper);type(on?@"ON CALL":@"CALL",on?146:155,7,17,blackInk,.5,@"HelveticaNeue-Bold",false,72);
        }
        [NSGraphicsContext restoreGraphicsState];
    }
    // Who is on the payroll, what they hold, and whether they can still work. Steps aside for the call sheet.
    auto strip=NSGraphicsContext.currentContext;[strip saveGraphicsState];
    CGContextSetAlpha(strip.CGContext,1-MenuMotion::ease(Sheet::progress*2));CGContextBeginTransparencyLayer(strip.CGContext,nullptr);
    type([NSString stringWithFormat:@"REC  CAM 0%d",selection+1],1238,45,24,paper,1,@"Menlo-Bold");
    disc(1238-12*14.45-20,61,8,redInk);
    cut(850,86,396,98,blackInk);
    // A long name keeps its size. The money gives way.
    double name=std::min(170.,textWidth(talent(),23));
    double room=std::min(210.,1222-874-18-name),figure=std::min(42.,42*room/textWidth(cash(life.cash),42));
    type(cash(life.cash),1222,92+.6*(42-figure),figure,paper,1,@"HelveticaNeue-Bold",false,room+1);
    type(talent(),874,104,23,paper,0,@"HelveticaNeue-Bold",false,170);
    type(life.grounded()?[NSString stringWithFormat:@"unfit for work   /   care %@",cash(life.cost())]:
         life.injury?[NSString stringWithFormat:@"injury %d%%   /   care %@",life.injury,cash(life.cost())]:@"in one piece, so far",
         1222,147,20,life.grounded()?0xff725b:life.injury?0xffce42:paper,1,@"HelveticaNeue-Bold",false,346);
    Sheet::callCard(850,192,396,life.plan.clock);
    CGContextEndTransparencyLayer(strip.CGContext);[strip restoreGraphicsState];
    Sheet::draw(selection,Sheet::progress);
    std::vector<Hint> keys={{@"select",padUI?@"LS":@"← →"},{Sheet::open?@"close":@"call sheet",padUI?@"RT":@"I"},{@"settings",padUI?@"MENU":@"O"},
        {life.ready()?[@"district +" stringByAppendingString:cash(life.ready())]:@"district",padUI?@"LB":@"TAB",life.ready()?0xffce42:paper}};
    if(life.grounded())keys.push_back({@"see a doctor",padUI?@"A":@"SPACE",0xff725b});
    else{
        if(selection==0)keys.push_back({@"race ed",padUI?@"X":@"2"});
        keys.push_back({@"start",padUI?@"A":@"SPACE"});
    }
    footer(keys);
}
// The level's standing objectives, drawn small enough to sit in one row. The first five are the original's.
static void goalIcon(int goal,double x,bool done,NSString *count){
    tile(x,done,done?@"":count,86,[&]{
    switch(goal){
        case Yard::Glasshouse:stroke({{8,46},{8,24},{28,12},{48,24},{48,46}},0x5f8d88,0,true);for(double u:{8.,18.,28.,38.,48.})stroke({{u,46},{u,24.-(u==28?12:u==18||u==38?6:0)}},0xe8f5f2,2);stroke({{8,24},{28,12},{48,24},{8,24}},0xe8f5f2,2);stroke({{6,47},{50,47}},0xcabba0,5);break;
        case Yard::Parked:stroke({{7,42},{7,31},{20,27},{36,27},{50,33},{50,42}},0xeeeeea,0,true);stroke({{20,27},{9,10}},0xeeeeea,5);stroke({{24,27},{28,19},{40,19},{45,30}},0xa9b4ba,3);disc(16,43,6,0x111214);disc(41,43,6,0x111214);panel(46,34,4,4,redInk);break;
        case Yard::Smash:stroke({{10,20},{28,12},{46,20},{28,28}},0xd9d9d6,0,true);stroke({{10,20},{28,28},{28,48},{10,39}},0x8b8e90,0,true);stroke({{46,20},{28,28},{28,48},{46,39}},0x63676a,0,true);stroke({{16,30},{24,36},{19,40}},0x1d1f22,2.5);stroke({{34,44},{38,33},{42,36}},0x1d1f22,2.5);break;
        case Yard::Slide:stroke({{8,12},{24,28}},0x365d9c,9);stroke({{22,26},{36,36}},0xb8b2a6,11);disc(42,40,6,0xd9a47c);stroke({{34,32},{46,22}},0xd9a47c,5);stroke({{6,50},{50,50}},0x6b8f4d,4);break;
        case Yard::Pool:stroke({{4,38},{20,18},{52,18},{52,50},{12,50}},0x3f93ad,0,true);stroke({{4,38},{20,18},{52,18}},0xf1f1ec,5);disc(37,30,7,0xe03a2d);stroke({{32,36},{42,25}},0x2b58b5,4);break;
        case Yard::Bay:stroke({{7,47},{7,16},{49,16},{49,47}},0xd8c9a8,0,true);panel(13,23,30,24,0x17191b);for(int i=0;i<3;i++)panel(13,23+4*i,30,2,0xb9bfc2);stroke({{19,40},{37,40}},0xd6a51b,4);panel(7,10,42,6,redInk);break;
        case Yard::Traffic:panel(5,25,28,14,0xd9b880);panel(34,16,16,23,0x6fa7ad);panel(42,20,7,8,0x20303a);disc(14,42,6,0x0f1012);disc(41,42,6,0x0f1012);stroke({{4,50},{52,50}},0xf3e9c9,2);break;
        case Yard::Forward:stroke({{6,44},{50,44}},0x2c6fe0,5);stroke({{10,46},{10,52}},0xb7bcc0,3);stroke({{46,46},{46,52}},0xb7bcc0,3);stroke({{14,16},{25,38},{44,12}},lime,4);stroke({{36,11},{45,11},{45,21}},lime,4);break;
    }
    });
}
static NSString *goalName(int goal){
    static NSArray *names=@[@"through the greenhouse",@"dented the project car",@"smashed 2 objects",@"lawn mowed by face",@"wet signature",@"walk-in service",@"right of way",@"forwarded mail"];
    return names[goal];
}
static NSString *injuryName(int part,double speed,int turn){
    // The original reads like a chart: one named injury per blow. Four grades by speed, two readings each; `turn` picks one.
    static NSArray *chart=@[
        @[@"bruised tailbone",@"bruised left testicle",@"strained groin",@"displaced hip",@"fractured pelvis",@"cracked sacrum",@"shattered pelvis",@"pelvis, several pieces"],
        @[@"bruised ribs",@"winded",@"cracked rib",@"sprained sternum",@"fractured clavicle",@"fractured ribs",@"collapsed lung",@"shattered ribcage"],
        @[@"bitten tongue",@"split lip",@"dislocated jaw",@"broken nose",@"fractured cheekbone",@"concussion",@"fractured skull",@"brain, rearranged"],
        @[@"scraped %@ elbow",@"bruised %@ elbow",@"hyperextended %@ elbow",@"dislocated %@ shoulder",@"fractured %@ humerus",@"fractured %@ radius",@"shattered %@ elbow",@"shattered %@ ulna"],
        @[@"jammed %@ finger",@"bent %@ thumb",@"dislocated %@ finger",@"sprained %@ wrist",@"fractured %@ wrist",@"fractured %@ hand",@"shattered %@ wrist",@"%@ hand, retired"],
        @[@"skinned %@ knee",@"bruised %@ shin",@"twisted %@ knee",@"torn %@ hamstring",@"fractured %@ femur",@"fractured %@ kneecap",@"shattered %@ knee",@"shattered %@ femur"],
        @[@"stubbed %@ toe",@"scraped %@ ankle",@"sprained %@ ankle",@"dislocated %@ toe",@"fractured %@ fibula",@"fractured %@ ankle",@"shattered %@ ankle",@"shattered %@ tibia"]];
    const int row=part<3?part:part<7?3+(part-3)%2:5+(part-7)%2,grade=speed>13?3:speed>8?2:speed>4?1:0;
    NSString *line=chart[row][2*grade+turn%2];
    return part<3?line:[line stringByReplacingOccurrencesOfString:@"%@" withString:part==3||part==4||part==7||part==8?@"left":@"right"];
}
static NSString *metName(int who){
    static NSArray *names=@[@"met the neighbour",@"no lifeguard on duty",@"mechanic needs a mechanic",@"signed for by the courier",@"site visitor, unannounced"];
    return names[who];
}
static void drawNotes(const Canyon &h){
    int shown=0;
    // A new line goes in at the top and pushes the older ones down.
    const double fresh=h.noted?h.time-h.notes[(h.noted-1)%4].at:9,push=motion.enabled?1-MenuMotion::ease(fresh/.14):0;
    for(int k=h.noted-1;k>=std::max(0,h.noted-4);k--){
        auto &n=h.notes[k%4];double age=h.time-n.at;if(n.kind<0||age>3.2)continue;
        double fade=std::clamp((3.2-age)*1.6,0.,1.)*(1-.2*shown)*(shown?1:1-push);
        NSString *line=n.kind==0?injuryName(n.id,n.power,k):n.kind==4?@"road rash":n.kind==1?[NSString stringWithFormat:@"smashed %@",@(Yard::spec(std::max(0,n.id)).name)]:n.kind==3?metName(n.id):goalName(n.id);
        Ink::Fresh fresh;auto look=[NSGraphicsContext currentContext];[look saveGraphicsState];CGContextSetAlpha(look.CGContext,fade);
        type(line,640,548+29*(shown-push),25,n.kind==0||n.kind==4?white:n.kind==1?0xffd75e:n.kind==3?0xff9268:lime,.5,@"HelveticaNeue-Bold");[look restoreGraphicsState];
        shown++;
    }
}
static Booth::Script::Moment ending(const Canyon &h){
    using S=Booth::Script;
    if(h.sling)return h.yard.bystanders()?S::Public:h.win()?S::AirWon:S::AirLost;
    return !h.win()?S::HillLost:h.gates==3?S::HillGold:S::HillWon;
}
static void drawHill(){
    const auto& h=runNow();
    if(h.state==Canyon::Done&&!replay){
        settlement(h.peakPart,h.peak,h.win()?@"claim approved":@"claim denied",Booth::caption(ending(h)),
            @[@[@"base injury cost",cash(h.base)],@[@"abrasion bonus",cash(int(h.abrasion*Canyon::abrasionFee))],@[@"combo bonus",cash(h.bonus)],
              @[h.sling?@"delivery bonus":@"finish bonus",cash(h.style)],
              h.claims()?@[[NSString stringWithFormat:@"property %@   third parties × %d",cash(h.extra()),h.yard.bystanders()],cash(h.extra()-h.claims())]
                        :@[h.sling?@"property damage":@"gold gates",cash(h.extra())]],
            cash(h.score()));
        if(Receipt::progress>=.45)return;
        rotatePrint(700+600*MenuMotion::ease(Receipt::progress/.45),-48,0);
        Sheet::standing(h.sling?Sheet::AirMail:Sheet::Downhill,265-500*MenuMotion::ease(Receipt::progress/.45),185,.5);
        if(h.peakPart>=0){
            type([NSString stringWithFormat:@"%@    %.1f m/s",partName(h.peakPart),h.peak],265,480,23,white,.5);
        }
        type([NSString stringWithFormat:@"peak combo    %d×",h.best],167,531,24);
        if(h.sling)type([NSString stringWithFormat:@"addresses    %d / %d",h.addresses(),Canyon::quota],167,563,24,h.win()?lime:paper);
        [NSGraphicsContext restoreGraphicsState];
        return;
    }
    clockBug(Canyon::shift-(h.sling?h.clock:h.time),h.sling?@"air mail":@"downhill deductible");
    if(h.sling){
        for(int i=0;i<Yard::GoalCount;i++)
            goalIcon(i,tileX(i,Yard::GoalCount,90)+(i>4?13:-13),h.goals>>i&1,i==Yard::Smash?[NSString stringWithFormat:@"%d/2",std::min(2,h.yard.smashed)]:i==Yard::Slide?[NSString stringWithFormat:@"%.0f/%.0f yd",std::min(h.farthest,Canyon::slideGoal),Canyon::slideGoal]:@"");
        earnings(h.score(),[NSString stringWithFormat:@"launch %d/%d",std::min(Canyon::launches,h.flown+(h.state<Canyon::Flying)),Canyon::launches]);
        type([NSString stringWithFormat:@"%d/%d addresses",h.addresses(),Canyon::quota],1238,107,19,h.win()?lime:paper,1);
    }else{
        // The flag runs a clock of its own under the main one, as in the original.
        int left=std::max(0,int((Canyon::prompt-h.time)*100+.0001));
        objective(tileX(0,5),Finish,h.late()?@"too late":[NSString stringWithFormat:@"%02d:%02d",left/100,left%100],h.win(),true);
        objective(tileX(1,5),Ring,[NSString stringWithFormat:@"%d/3 gates",h.gates],h.gates==3);
        objective(tileX(2,5),Chain,[NSString stringWithFormat:@"best %d×",h.best]);
        objective(tileX(3,5),FirstAid,cash(h.base));
        objective(tileX(4,5),Slide,[NSString stringWithFormat:@"%d yd",int(h.slideYards)]);
        earnings(h.score(),[NSString stringWithFormat:@"%.0f / %.0f m",std::min(h.distance,Canyon::finish),Canyon::finish]);
    }
    if(h.state==Canyon::Flying&&h.time-h.extraAt<1.1)
        banner([NSString stringWithFormat:@"%@   +%@",h.sling?goalName(std::max(0,h.lastGoal)):@"gold gate",cash(h.lastExtra)],nil,blackInk,0xffde72);
    else if(h.late()&&h.state==Canyon::Flying&&h.time<Canyon::prompt+2.2)banner(@"finish bonus: gone",@"you, unfortunately, are still here");
    else if(h.wedged())banner(@"the rock is winning",@"hold left or right");
    if(h.sling&&h.state!=Canyon::Flying){
        headshot(-9,496,235,h.power*6,h.power,h.time);
        if(h.state==Canyon::Ready&&!h.flown)banner(@"reach any three addresses");
        meter(358,537,558,h.power,true);
        type([NSString stringWithFormat:@"%.0f°",h.angle],932,530,28);
        controls({{@"in-flight direction",padUI?@"LS":@"A D"},{@"launch low / high",padUI?@"LS":@"↑ ↓"},
                  {h.state==Canyon::Charging?@"release to launch":@"hold for power",padUI?@"A":@"SPACE",h.state==Canyon::Charging?0xffde72:paper}});
    }else if(h.state==Canyon::Ready){
        banner(@"reach the bottom in 30 seconds",@"transport is provided");
        controls({{@"tilt",padUI?@"LS":@"A D"},{@"get it over with",padUI?@"A":@"SPACE"}});
    }else{
        if(h.sling&&h.touchdown>=0){
            // Same corner as the original, key first.
            double w=keycap(padUI?@"RB":@"E",47,531,0);type(@"fast",57+w,533,21);
            w=keycap(padUI?@"LB":@"Q",47,567,0);type(@"slow",57+w,569,21);drawNotes(h);
        }
        if(!h.sling)drawNotes(h);
        type(@"abrasion bonus",47,607,24);
        meter(47,647,269,h.abrasion/75.);
        double age=h.time-h.last;
        if(age<.7)broadcastLayer(motion.envelope(age,.7,.055,.14),0,[&]{
            headshot(28,411,182,motion.enabled?-7*std::max(0.,1.-age*3):0,std::clamp(h.hitSpeed*.2*(1-age/.7),0.,1.),h.time,-1,age);
        });
        if(h.hitPart>=0&&age<1.7){
            double pop=motion.enabled?std::max(0.,1.-age*5):0;
            double show=motion.envelope(age,1.7,.095,.22);
            film(h.previousPart,1028,440,172,-2,.68*show);
            film(h.hitPart,1065+32*(1-show),501-16*pop,174+pop*9,1-5*pop,.90*show);
            if(show>0&&age<.26&&motion.enabled){
                double scan=MenuMotion::ease(age/.26);
                overlay(1073+32*(1-show),508-16*pop+scan*156,157,3,0xc5edff,.72*show);
            }
            broadcastLayer(show,8*(1-show),[&]{
                type([NSString stringWithFormat:@"%d×",h.streak],1019,596,52+pop*14,white,1);
                // Downhill the injury is already named in the middle of the picture.
                if(h.sling)type(partName(h.hitPart),1006,548,28,white,1);
                if(h.sling&&h.previousPart>=0)
                    type([NSString stringWithFormat:@"also hit   /   %@",partName(h.previousPart)],1006,516,21,white,1);
                int bonus=h.chainPayment();
                if(bonus>0)type([NSString stringWithFormat:@"+%@ combo",cash(bonus)],1019,480,24,0xffdd94,1);
            });
        }else if(!h.sling||h.touchdown<0)controls({{h.sling?@"in-flight direction":@"tilt",padUI?@"LS":@"A D"}});
    }
}
static Booth::Script::Moment ending(const Game &g,const Roof::Duel &m){
    using S=Booth::Script;
    if(!m.enabled)return g.stopped?S::CartParked:!g.manual?S::CartPassenger:g.won()?S::CartWon:S::CartLost;
    const bool last=m.round==3;
    const int diff=last?m.playerWins-m.rivalWins:Roof::Duel::verdict(g,m.rival);
    return diff>0?(last?S::DuelWon:S::RoundWon):diff<0?(last?S::DuelLost:S::RoundLost):last?S::DuelTied:S::RoundTied;
}
static NSString *takeNote(const Game &g){
    return g.stopped?[NSString stringWithFormat:@"parked %.1f m",g.barGap()]:[NSString stringWithFormat:@"%d boxes",g.hits];
}
static void drawRoof(const Game &g){
    if(!replay&&match.done(g)){
        if(match.enabled){
            int diff=match.playerWins-match.rivalWins;
            NSString *heading=match.round==3?(diff>0?[talent() stringByAppendingString:@" wins"]:diff<0?@"ed wins":@"dead heat"):[NSString stringWithFormat:@"round %d / 3",match.round];
            settlement(g.worst,g.impact,heading,Booth::caption(ending(g,match)),
                @[@[[NSString stringWithFormat:@"%@   /   %@",talent(),takeNote(g)],cash(Duel::points(g))],
                  @[[NSString stringWithFormat:@"ed   /   %@",takeNote(match.rival)],cash(Duel::points(match.rival))]],
                [NSString stringWithFormat:@"%@   %d – %d   ED",talent(),match.playerWins,match.rivalWins],
                match.round==3?@"rematch":@"next round");
        }else{
            settlement(g.worst,g.impact,g.won()?@"claim approved":g.stopped?@"no claim filed":@"claim denied",
                Booth::caption(ending(g,match)),
                g.stopped?@[@[g.mounted?[NSString stringWithFormat:@"ride    %.1f m",g.rideDistance]:@"stopped on foot",cash(g.ridePay())],
                  @[[NSString stringWithFormat:@"parked    %.1f m from the barrier",g.barGap()],cash(g.parkPay())]]:
                @[@[[NSString stringWithFormat:@"boxes    × %d",g.hits],cash(Game::boxFee*g.hits)],
                  @[[NSString stringWithFormat:@"impact    %.1f m/s",g.impact],cash(int(g.impact*Game::impactFee))],
                  @[g.mounted?@"bail out bonus + ride":@"bail out bonus",cash((g.manual&&g.hits?Game::bailFee:0)+g.ridePay())]],
                cash(g.score()));
        }
        Sheet::standing(match.enabled?Sheet::VersusEd:Sheet::Checkout);
        resultPortrait(std::clamp(g.impact*.10,0.,1.));return;
    }
    clockBug(g.time,match.enabled?@"rooftop duel":@"rooftop checkout");
    type(replay?@"½×":[NSString stringWithFormat:@"round %d",match.round],640,29,37,paper,.5);
    for(int i=0;i<5;i++){
        panel(556+i*35,87,28,24,paper);panel(558+i*35,89,24,20,g.hits>i?redInk:blackInk);
    }
    earnings(g.score(),match.enabled?[NSString stringWithFormat:@"%@  %d – %d  ed",talent(),match.playerWins,match.rivalWins]:talent());
    if(!replay&&g.phase==Game::Drive&&g.time<.56){
        double scale=motion.enabled?1-MenuMotion::ease(g.time/.17):0;
        broadcastLayer(motion.envelope(g.time,.56,.045,.16),0,[&]{
            rotatePrint(640,198,-4);
            type(@"action!",0,-68,105+scale*30,0xfff9ed,.5,@"Impact");
            [NSGraphicsContext restoreGraphicsState];
        });
    }
    if(match.enabled){
        const auto &other=opponent();
        type(other.stopped?[@"ed    " stringByAppendingString:takeNote(other)]:other.mounted&&other.phase==Game::Drive?[NSString stringWithFormat:@"ed    barrier %.1f m",other.barGap()]:[NSString stringWithFormat:@"ed    %d/5 boxes",other.hits],1238,111,19,paper,1);
    }
    if(g.phase==Game::Ready){
        if(match.enabled)banner([NSString stringWithFormat:@"outscore ed   /   round %d of 3",match.round],match.plan()==Duel::Park?@"ed plans to park. get closer, or flatten five boxes":@"ed is after the boxes. so are you");
        else banner(@"bail out and flatten five boxes",@"or brake late and park at the striped barrier");
        controls({{@"events",padUI?@"B":@"ESC"},{@"push",padUI?@"A":@"SPACE"}});
    }else if(g.phase==Game::Drive){
        if(g.mounted||g.parkingCue())type([NSString stringWithFormat:@"barrier  %.1f m",g.barGap()],1238,468,27,g.barGap()<7?0xffcc64:paper,1);
        std::vector<Hint> keys;
        if(g.canMount())keys.push_back({@"hop on",padUI?@"Y":@"W"});
        keys.insert(keys.end(),{{@"steer",padUI?@"LS":@"A D"},{g.rest>0?@"hold brake":g.mounted?@"drag foot":@"brake",padUI?@"LT":@"S"},{@"bail out",padUI?@"A":@"SPACE"}});
        if(g.parkingCue())cut(987,595,263,47,redInk);
        else if(g.cart.z< -21.5)cut(987,637,263,47,redInk);
        controls(keys);
    }else if(g.phase==Game::Result)type(@"waiting for ed",1238,620,26,paper,1);
    else{
        type([NSString stringWithFormat:@"%d×",g.hits],1238,565,46,paper,1);
        type(g.worst==2?@"head impact":g.worst>=7?@"leg impact":@"body impact",1238,627,25,paper,1);
    }
}

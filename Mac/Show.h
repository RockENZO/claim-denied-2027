// Atlas rows are ordered from the top. AppKit source rectangles start at the bottom.
static NSString *partName(int part){
    static NSArray *names=@[@"pelvis",@"ribs",@"skull",@"left elbow",@"left wrist",@"right elbow",
                            @"right wrist",@"left knee",@"left ankle",@"right knee",@"right ankle"];
    return names[part];
}
static void film(int part,double x,double y,double side,double angle,double alpha){
    if(part<0)return;
    static NSImage *atlas=[[NSImage alloc]initWithContentsOfURL:[NSBundle.mainBundle URLForResource:@"Films" withExtension:@"png"]];
    constexpr int tiles[]={0,1,2,3,4,3,4,6,7,6,7};
    int tile=tiles[part];
    double w=atlas.size.width/3,h=atlas.size.height/3;
    NSRect crop=NSInsetRect(NSMakeRect(tile%3*w,(2-tile/3)*h,w,h),4,4);
    rotatePrint(x+side*.5,y+side*.5,angle);
    double r=side*.5;
    auto border=[NSBezierPath bezierPathWithRect:NSMakeRect(-r+1,-r+1,side-2,side-2)];
    [[rgb(blackInk) colorWithAlphaComponent:.38*alpha]setStroke];border.lineWidth=4;[border stroke];
    [[rgb(paper) colorWithAlphaComponent:alpha]setStroke];border.lineWidth=2;[border stroke];
    if(part==5||part==6||part==9||part==10){
        auto mirror=[NSAffineTransform transform];[mirror scaleXBy:-1 yBy:1];[mirror concat];
    }
    [atlas drawInRect:NSMakeRect(-r+2,-r+2,side-4,side-4) fromRect:crop
             operation:NSCompositingOperationSourceOver fraction:alpha respectFlipped:YES hints:nil];
    [NSGraphicsContext restoreGraphicsState];
}
static NSString *cash(int n){return [NSString stringWithFormat:@"$%d",n];}

static void showMenu(){
    static NSArray *covers=@[surface(@"Checkout"),surface(@"Downhill"),surface(@"Airmail"),surface(@"RushHour"),surface(@"Riot")];
    NSArray *names=@[@"rooftop checkout",@"downhill deductible",@"air mail",@"rush hour",@"roof riot"];
    NSArray *notes=@[@"Bail out and flatten five boxes.",@"Roll 124 m in 30 seconds. Get paid per hit.",@"Thread two rings. Postage paid.",@"Ride the tow for 180 m. Mind the traffic.",@"Four cars. One roof. No guardrails."];
    panel(0,0,1280,720,blackInk);
    auto photo=[](NSImage *im,NSRect dst,double opacity=1){
        NSSize sz=im.size;
        bool roofCover=im==covers[0]&&dst.size.width>500;
        double w=sz.width*(roofCover?.81:.60),h=w*dst.size.height/dst.size.width;
        if(!roofCover&&h>sz.height*.66){h=sz.height*.66;w=h*dst.size.width/dst.size.height;}
        [im drawInRect:dst fromRect:NSMakeRect((sz.width-w)*(roofCover?.34:dst.size.width>500?.13:.43),(sz.height-h)*(roofCover?.48:dst.size.width>500?.15:.40),w,h) operation:NSCompositingOperationSourceOver fraction:opacity respectFlipped:YES hints:nil];
    };
    // Normalize source-over weights so quick reversals never flash black.
    double sum=0;
    for(int i=0;i<MenuMotion::count;i++){
        double w=motion.weight(i,selection);
        if(w<=0)continue;
        sum+=w;
        double margin=22*(1-w);
        photo(covers[i],NSMakeRect(-margin*.45,-margin*.5625,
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
    disc(1034,62,9,redInk);type([NSString stringWithFormat:@"REC    CAM  0%d",selection+1],1055,45,26,paper,0,@"Menlo-Bold");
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
        rotatePrint(36+i*244,540-43*lift,-2*lift);
        overlay(3,6,231,height,blackInk,.55*lift);
        panel(0,0,231,height,0x605f5c);
        overlay(0,0,231,height,paper,lift);
        photo(covers[i],NSMakeRect(4,4,223,height-8));
        overlay(4,4,223,height-8,blackInk,.43*(1-lift));
        cut(0,2,54,34,lift>.5?redInk:blackInk);
        type([NSString stringWithFormat:@"0%d",i+1],13,4,22);
        type(names[i],12,68+34*lift,22,paper,0,@"HelveticaNeue-Bold",true,209);
        [NSGraphicsContext restoreGraphicsState];
    }
    type(padUI?@"D-PAD    select":@"←  →    select",46,667,22);
    cut(750,95,485,89,blackInk);
    type(wallet(),1213,106,24,paper,1,@"HelveticaNeue-Bold",false,425);
    type([NSString stringWithFormat:@"hospital   $%d    /    take %d",life.cost(),life.takes],1213,144,20,paper,1);
    prompt(@"district",padUI?@"LB":@"TAB",663,545);
    prompt(@"rooftop duel",padUI?@"X":@"2",663,967);
    prompt(@"start event",padUI?@"A":@"SPACE",663);
}
static void drawHill(){
    const auto& h=runNow();
    if(h.state==Canyon::Done&&!replay){
        bill(h.win()?@"claim approved":@"claim denied",h.sling?@"Air freight. No signature required.":@"Mountain rescue charged by the bounce.",
            @[@[@"base injury cost",cash(h.base)],@[@"abrasion bonus",cash(int(h.abrasion*Canyon::abrasionFee))],@[@"combo bonus",cash(h.bonus)],
              @[h.sling?@"ring bonus":@"finish bonus",cash(h.style)],
              @[h.sling?@"damaged freight":@"gold gates",cash(h.extra())]],
            cash(h.score()),padUI?@"A   retry     Y   replay     B   events":@"SPACE   retry     P   replay     ESC   events");
        type([NSString stringWithFormat:@"best    $%d",hillHigh],1144,183,23,paper,1);
        if(h.peakPart>=0){
            film(h.peakPart,153,237,225,-3,1);
            type([NSString stringWithFormat:@"%@    %.1f m/s",partName(h.peakPart),h.peak],265,480,23,white,.5);
        }
        type([NSString stringWithFormat:@"peak combo    %d×",h.best],167,531,24);
        return;
    }
    clockBug(h.sling?h.time:30-h.time,h.sling?@"air mail":@"downhill deductible");
    objective(475,h.sling?Ring:Finish,h.sling?[NSString stringWithFormat:@"%d / 3 rings",h.rings()]:[NSString stringWithFormat:@"%.0f / 124 m",h.distance],h.win());
    objective(672,FirstAid,[NSString stringWithFormat:@"%d hits",h.hits]);
    objective(868,Chain,[NSString stringWithFormat:@"best %d×",h.best]);
    objective(1105,Money,cash(h.score()));
    if(h.state==Canyon::Flying){
        type(h.sling?[NSString stringWithFormat:@"%d parcels",h.parcels]:[NSString stringWithFormat:@"%d / 3 gold gates",h.gates],42,113,21);
        if(h.time-h.extraAt<1.1)
            type([NSString stringWithFormat:@"%@   +$%d",h.sling?@"return to sender":@"gold gate",h.lastExtra],640,162,29,0xffde72,.5);
    }
    if(h.sling&&h.state!=Canyon::Flying){
        headshot(-9,496,235,h.power*6,h.power,h.time);
        type([NSString stringWithFormat:@"2 rings, then smash the mail    /    %.0f°",h.angle],637,493,26,paper,.5);
        meter(358,537,558,h.power,true);
        prompt(@"aim",padUI?@"LS":@"↑ ↓",600);
        prompt(h.state==Canyon::Charging?@"release to fly":@"hold for power",padUI?@"A":@"SPACE",644);
    }else if(h.state==Canyon::Ready){
        type(@"finish in 30s   /   gold gates pay $1800",640,520,31,paper,.5);
        prompt(@"tilt",padUI?@"LS":@"A D",600);
        prompt(@"jump",padUI?@"A":@"SPACE",644);
    }else{
        type(@"abrasion bonus",47,607,24);
        meter(47,647,269,h.abrasion/75.);
        double age=h.time-h.last;
        if(age<.7)headshot(28,411,182,-7*std::max(0.,1.-age*3),std::clamp(h.hitSpeed*.2*(1-age/.7),0.,1.),h.time);
        if(h.hitPart>=0&&age<1.7){
            double pop=motion.enabled?std::max(0.,1.-age*5):0;
            double show=motion.enabled?MenuMotion::ease(age/.095)*MenuMotion::ease((1.7-age)/.22):1;
            film(h.previousPart,1028,440,172,-2,.68*show);
            film(h.hitPart,1065+32*(1-show),501-16*pop,174+pop*9,1-5*pop,.90*show);
            if(show>0&&age<.26&&motion.enabled){
                double scan=MenuMotion::ease(age/.26);
                overlay(1073+32*(1-show),508-16*pop+scan*156,157,3,0xc5edff,.72*show);
            }
            type([NSString stringWithFormat:@"%d×",h.streak],1019,596,52+pop*14,white,1);
            type(partName(h.hitPart),1006,548,28,white,1);
            if(h.previousPart>=0)
                type([NSString stringWithFormat:@"also hit   /   %@",partName(h.previousPart)],1006,516,21,white,1);
            int bonus=std::min(h.streak-1,20)*95;
            if(bonus>0)type([NSString stringWithFormat:@"+$%d combo",bonus],1019,480,24,0xffdd94,1);
        }else if(h.sling)prompt(@"steer",padUI?@"LS":@"A D",640);
        else prompt(@"tilt",padUI?@"LS":@"A D",640);
    }
}
static void drawRoof(const Game &g){
    if(!replay&&match.done(g)){
        if(match.enabled){
            int diff=match.playerWins-match.rivalWins;
            NSString *heading=match.round==3?(diff>0?[talent() stringByAppendingString:@" wins"]:diff<0?@"ed wins":@"dead heat"):[NSString stringWithFormat:@"round %d / 3",match.round];
            bill(heading,@"Five boxes and a voluntary exit. Read the fine print.",
                @[@[[NSString stringWithFormat:@"%@   /   %d boxes",talent(),g.hits],cash(Duel::points(g))],
                  @[[NSString stringWithFormat:@"ed   /   %d boxes",match.rival.hits],cash(Duel::points(match.rival))]],
                [NSString stringWithFormat:@"%@   %d – %d   ED",talent(),match.playerWins,match.rivalWins],
                padUI?@"A   continue     Y   replay     B   events":@"SPACE   continue     P   replay     ESC   events");
        }else{
            bill(g.won()?@"claim approved":g.stopped?@"no claim filed":@"claim denied",
                g.stopped?@"Nobody got hurt. Legal is furious.":!g.manual?@"The cart did the stunt. We paid the cart.":g.won()?@"The boxes have filed a joint complaint.":@"Cardboard wins this round.",
                g.stopped?@[@[[NSString stringWithFormat:@"ride    %.1f m",g.rideDistance],cash(g.ridePay())],
                  @[[NSString stringWithFormat:@"parked    %.1f m from the barrier",g.barGap()],cash(g.parkPay())]]:
                @[@[[NSString stringWithFormat:@"boxes    × %d",g.hits],cash(Game::boxFee*g.hits)],
                  @[[NSString stringWithFormat:@"impact    %.1f m/s",g.impact],cash(int(g.impact*Game::impactFee))],
                  @[g.mounted?@"bail out bonus + ride":@"bail out bonus",cash((g.manual&&g.hits?Game::bailFee:0)+g.ridePay())]],
                cash(g.score()),padUI?@"X   retry     Y   replay     B   events":@"R   retry     P   replay     ESC   events");
        }
        if(!match.enabled)type([NSString stringWithFormat:@"best    $%d",best],1144,183,23,paper,1);
        headshot(114,288,280,g.won()?0:-8,std::clamp(g.impact*.10,0.,1.));return;
    }
    clockBug(g.time,@"rooftop checkout");
    type(replay?@"½×":[NSString stringWithFormat:@"round %d",match.round],640,29,37,paper,.5);
    for(int i=0;i<5;i++){
        panel(556+i*35,87,28,24,paper);panel(558+i*35,89,24,20,g.hits>i?redInk:blackInk);
    }
    type(match.enabled?[NSString stringWithFormat:@"%@  %d – %d  ed",talent(),match.playerWins,match.rivalWins]:talent(),1234,32,30,paper,1);
    type(cash(g.score()),1234,74,25,paper,1);
    if(!replay&&g.phase==Game::Drive&&g.time<.56){
        double scale=std::clamp(1.-g.time*6,0.,1.);
        rotatePrint(640,198,-4);
        type(@"ROLL IT!",0,-39,72+scale*30,paper,.5,@"Impact");
        [NSGraphicsContext restoreGraphicsState];
    }
    if(match.enabled){
        const auto &other=opponent();
        type([NSString stringWithFormat:@"ed    %d / 5",other.hits],1234,115,21,paper,1);
    }
    if(g.phase==Game::Ready){
        type(@"jump off and smash five boxes",640,525,32,paper,.5);
        type(@"or hop on and park at the striped barrier",640,566,23,paper,.5);
        prompt(@"events",padUI?@"B":@"ESC",600);
        prompt(@"push",padUI?@"A":@"SPACE",644);
    }else if(g.phase==Game::Drive){
        prompt(@"steer",padUI?@"LS":@"A D",559);
        if(g.canMount())prompt(@"hop on",padUI?@"Y":@"W",517);
        if(g.mounted)type([NSString stringWithFormat:@"barrier  %.1f m",g.barGap()],1234,478,27,g.barGap()<7?0xffcc64:paper,1);
        prompt(g.mounted?@"drag foot":@"brake",padUI?@"LT":@"S",601);
        if(g.cart.z< -21.5)cut(987,637,263,47,redInk);
        prompt(@"bail out",padUI?@"A":@"SPACE",643);
    }else if(g.phase==Game::Result)type(@"waiting for ed",1234,620,26,paper,1);
    else{
        type([NSString stringWithFormat:@"%d×",g.hits],1234,565,46,paper,1);
        type(g.worst==2?@"head impact":g.worst>=7?@"leg impact":@"body impact",1234,627,25,paper,1);
    }
}

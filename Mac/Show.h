static void radiograph(int id,double x=1070,double y=483,double scale=1,double angle=0){
    // Stylized diagnostic film. The brightest bone indicates the scoring region.
    [NSGraphicsContext saveGraphicsState];
    NSAffineTransform *tr=[NSAffineTransform transform];[tr translateXBy:x yBy:y];[tr rotateByDegrees:angle];[tr scaleBy:scale];[tr concat];
    panel(0,0,159,179,0xbac7cf);panel(2,2,155,175,0x101c28);
    auto stroke=[](double x,double y,double u,double v,bool hot,double width){
        auto p=[NSBezierPath bezierPath];p.lineCapStyle=NSLineCapStyleRound;
        [p moveToPoint:NSMakePoint(x,y)];[p lineToPoint:NSMakePoint(u,v)];
        for(double w:{width+6,width,1.5}){
            [[rgb(hot?0xff5260:0xd6efff) colorWithAlphaComponent:w>width?.12:w==width?.7:.9]setStroke];
            p.lineWidth=w;[p stroke];
        }
    };
    auto ellipse=[](double x,double y,double w,double h,bool hot){
        auto p=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x,y,w,h)];
        [[rgb(hot?0xff5260:0xcae3ee) colorWithAlphaComponent:.86]setStroke];p.lineWidth=hot?3:1.6;[p stroke];
    };
    auto bonesOnFilm=[&](){
    ellipse(67,10,24,26,id==2);stroke(74,36,84,36,id==2,5);
    ellipse(72,22,4,4,false);ellipse(82,22,4,4,false);
    stroke(79,40,79,93,id==1,4);
    for(int i=0;i<6;i++)ellipse(60+i,46+i*5,38-2*i,14,id==1);
    for(int s:{-1,1}){
        bool hit=id==(s==1?3:4);
        stroke(79,44,79+s*24,49,hit,4);
        stroke(79+s*25,51,79+s*31,76,hit,5);
        stroke(79+s*32,79,79+s*41,99,hit,4);
        stroke(79,99,79+s*13,91,id==0,7);
        stroke(79+s*11,100,79+s*15,130,id==5,6);
        stroke(79+s*15,134,79+s*18,160,id==5,4);
        stroke(79+s*18,161,79+s*26,165,id==5,3);
    }
    };
    bonesOnFilm();
    for(int y=3;y<175;y+=4)overlay(2,y,155,1,0xbed4e6,.09);
    if(id>=0&&id<6){
        constexpr double centers[][2]={{79,94},{79,62},{79,23},{110,75},{48,75},{94,132}};
        rotatePrint(32,-66,-7);
        panel(0,0,109,85,paper);panel(2,2,105,81,0x152330);
        [NSBezierPath clipRect:NSMakeRect(2,2,105,81)];
        auto zoom=[NSAffineTransform transform];[zoom translateXBy:54 yBy:42];
        [zoom scaleBy:2.35];[zoom translateXBy:-centers[id][0] yBy:-centers[id][1]];[zoom concat];
        bonesOnFilm();
        [NSGraphicsContext restoreGraphicsState];
    }
    [NSGraphicsContext restoreGraphicsState];
}
static NSString *cash(int n){return [NSString stringWithFormat:@"$%d",n];}
static void showMenu(){
    static NSArray *covers=@[surface(@"Checkout"),surface(@"Downhill"),surface(@"Airmail"),surface(@"RushHour")];
    NSArray *names=@[@"rooftop checkout",@"downhill deductible",@"air mail",@"rush hour"];
    NSArray *notes=@[@"Bail out and flatten five boxes.",@"Roll 124 m in 30 seconds. Get paid per hit.",@"Thread two rings. Postage paid.",@"Ride the tow for 180 m. Mind the traffic."];
    panel(0,0,1280,720,blackInk);
    auto photo=[](NSImage *im,NSRect dst){
        NSSize sz=im.size;
        bool roofCover=im==covers[0]&&dst.size.width>500;
        double w=sz.width*(roofCover?.81:.60),h=w*dst.size.height/dst.size.width;
        if(!roofCover&&h>sz.height*.66){h=sz.height*.66;w=h*dst.size.width/dst.size.height;}
        [im drawInRect:dst fromRect:NSMakeRect((sz.width-w)*(roofCover?.34:dst.size.width>500?.13:.43),(sz.height-h)*(roofCover?.48:dst.size.width>500?.15:.40),w,h) operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
    };
    photo(covers[selection],NSMakeRect(0,0,1280,720));
    overlay(0,0,1280,720,blackInk,.17);
    for(int y=0;y<720;y+=5)overlay(0,y,1280,1,blackInk,.09);
    rotatePrint(38,48,-3);
    cut(0,0,501,95,paper);
    type(@"CLAIM DENIED",20,0,78,blackInk,0,@"Impact",false,457);
    cut(17,90,321,36,redInk);
    type(@"STUNT SHOW   /   VOL. 01",36,94,21,paper,0,@"HelveticaNeue-Bold",false);
    [NSGraphicsContext restoreGraphicsState];
    disc(1034,62,9,redInk);type([NSString stringWithFormat:@"REC    CAM  0%d",selection+1],1055,45,26,paper,0,@"Menlo-Bold");
    rotatePrint(45,337,-1.5);
    cut(0,0,496,80,blackInk);
    type(names[selection],22,2,60,paper,0,@"Arial-Black",false,450);
    cut(8,76,498,44,paper);
    type(notes[selection],30,83,23,blackInk,0,@"HelveticaNeue-Bold",false,457);
    [NSGraphicsContext restoreGraphicsState];
    overlay(0,512,1280,208,blackInk,.91);
    for(int i=0;i<42;i++)panel(10+i*31,520,18,8,0xaca89e);
    for(int i=0;i<4;i++){
        bool active=i==selection;
        rotatePrint(41+i*303,active?497:540,active?-2:0);
        panel(0,0,285,active?145:105,active?paper:0x605f5c);
        photo(covers[i],NSMakeRect(4,4,277,active?137:97));
        if(!active)overlay(4,4,277,97,blackInk,.43);
        cut(0,2,54,34,active?redInk:blackInk);
        type([NSString stringWithFormat:@"0%d",i+1],13,4,22);
        type(names[i],12,active?102:68,23);
        [NSGraphicsContext restoreGraphicsState];
    }
    type(padUI?@"D-PAD    select":@"←  →    select",46,667,22);
    prompt(@"rooftop duel",padUI?@"X":@"2",663,967);
    prompt(@"start event",padUI?@"A":@"SPACE",663);
}
static void drawHill(){
    const auto& h=runNow();
    if(h.state==Canyon::Done&&!replay){
        bill(h.win()?@"claim approved":@"claim denied",h.sling?@"Air freight. No signature required.":@"Mountain rescue charged by the bounce.",
            @[@[@"base injury cost",cash(h.base)],@[@"abrasion bonus",cash(int(h.abrasion*38))],@[@"combo bonus",cash(h.bonus)],
              @[h.sling?@"ring bonus":@"finish bonus",cash(h.style)]],
            cash(h.score()),padUI?@"A   retry     Y   replay     B   events":@"SPACE   retry     P   replay     ESC   events");
        type([NSString stringWithFormat:@"best    $%d",hillHigh],1144,183,23,paper,1);
        radiograph(h.zone,154,310,1.16,-5);
        type([NSString stringWithFormat:@"peak combo    %d×",h.best],167,531,24);
        return;
    }
    clockBug(h.sling?h.time:30-h.time,h.sling?@"air mail":@"downhill deductible");
    objective(475,h.sling?Ring:Finish,h.sling?[NSString stringWithFormat:@"%d / 3 rings",h.rings()]:[NSString stringWithFormat:@"%.0f / 124 m",h.distance],h.win());
    objective(672,FirstAid,[NSString stringWithFormat:@"%d hits",h.hits]);
    objective(868,Chain,[NSString stringWithFormat:@"best %d×",h.best]);
    objective(1105,Money,cash(h.score()));
    if(h.sling&&h.state!=Canyon::Flying){
        headshot(-9,496,235,h.power*6);
        type([NSString stringWithFormat:@"hit 2 rings    /    %.0f°",h.angle],637,493,26,paper,.5);
        meter(358,537,558,h.power,true);
        prompt(@"aim",padUI?@"LS":@"↑ ↓",600);
        prompt(h.state==Canyon::Charging?@"release to fly":@"hold for power",padUI?@"A":@"SPACE",644);
    }else if(h.state==Canyon::Ready){
        type(@"reach the flags in 30 seconds",640,520,31,paper,.5);
        prompt(@"tilt",padUI?@"LS":@"A D",600);
        prompt(@"jump",padUI?@"A":@"SPACE",644);
    }else{
        type(@"abrasion bonus",47,607,24);
        meter(47,647,269,h.abrasion/75.);
        double age=h.time-h.last;
        if(h.zone>=0&&age<1.7){
            NSArray *parts=@[@"pelvis",@"ribs",@"skull",@"left arm",@"right arm",@"legs"];
            double pop=std::max(0.,1.-age*5);
            radiograph(h.zone,1058,477-20*pop,1.08+pop*.10,3-9*pop);
            type([NSString stringWithFormat:@"%d×",h.streak],1019,596,52+pop*14,white,1);
            type(parts[h.zone],1019,548,28,white,1);
            int prior=-1;
            for(int i=0;i<6;i++)if(i!=h.zone&&h.time-h.stamp[i]<1.7&&(prior<0||h.stamp[i]>h.stamp[prior]))prior=i;
            if(prior>=0){
                type([NSString stringWithFormat:@"also hit   /   %@",parts[prior]],1019,516,21,white,1);
            }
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
            NSString *heading=match.round==3?(diff>0?@"max wins":diff<0?@"ed wins":@"dead heat"):[NSString stringWithFormat:@"round %d / 3",match.round];
            bill(heading,@"Five boxes and a voluntary exit. Read the fine print.",
                @[@[[NSString stringWithFormat:@"max   /   %d boxes",g.hits],cash(Duel::points(g))],
                  @[[NSString stringWithFormat:@"ed   /   %d boxes",match.rival.hits],cash(Duel::points(match.rival))]],
                [NSString stringWithFormat:@"MAX   %d – %d   ED",match.playerWins,match.rivalWins],
                padUI?@"A   continue     Y   replay     B   events":@"SPACE   continue     P   replay     ESC   events");
        }else{
            bill(g.won()?@"claim approved":@"claim denied",
                !g.manual?@"The cart did the stunt. We paid the cart.":g.won()?@"The boxes have filed a joint complaint.":@"Cardboard wins this round.",
                @[@[[NSString stringWithFormat:@"boxes    × %d",g.hits],cash(500*g.hits)],
                  @[[NSString stringWithFormat:@"impact    %.1f m/s",g.impact],cash(int(g.impact*45))],
                  @[@"bail out bonus",cash(g.manual&&g.hits?750:0)]],
                cash(g.score()),padUI?@"X   retry     Y   replay     B   events":@"R   retry     P   replay     ESC   events");
        }
        if(!match.enabled)type([NSString stringWithFormat:@"best    $%d",best],1144,183,23,paper,1);
        headshot(114,288,280,g.won()?0:-8);return;
    }
    clockBug(g.time,@"rooftop checkout");
    type(replay?@"½×":[NSString stringWithFormat:@"round %d",match.round],640,29,37,paper,.5);
    for(int i=0;i<5;i++){
        panel(556+i*35,87,28,24,paper);panel(558+i*35,89,24,20,g.hits>i?redInk:blackInk);
    }
    type(match.enabled?[NSString stringWithFormat:@"max  %d – %d  ed",match.playerWins,match.rivalWins]:@"max bell",1234,32,30,paper,1);
    type(cash(g.score()),1234,74,25,paper,1);
    if(g.phase==Game::Ready){
        type(@"jump off and smash five boxes",640,525,32,paper,.5);
        prompt(@"events",padUI?@"B":@"ESC",600);
        prompt(@"push",padUI?@"A":@"SPACE",644);
    }else if(g.phase==Game::Drive){
        prompt(@"steer",padUI?@"LS":@"A D",559);
        prompt(@"brake",padUI?@"LT":@"S",601);
        if(g.cart.z< -21.5)cut(987,637,263,47,redInk);
        prompt(@"bail out",padUI?@"A":@"SPACE",643);
    }else if(g.phase==Game::Result)type(@"waiting for ed",1234,620,26,paper,1);
    else{
        type([NSString stringWithFormat:@"%d×",g.hits],1234,565,46,paper,1);
        type(g.worst==2?@"head impact":g.worst>=7?@"leg impact":@"body impact",1234,627,25,paper,1);
    }
}

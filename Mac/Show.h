// All events use the same controller actions and contextual hints.
static void showMenu(){
    static NSArray *covers=@[surface(@"Checkout"),surface(@"Downhill"),surface(@"Airmail"),surface(@"RushHour")];
    panel(0,0,1280,720,0x121416);
    title(@"CLAIM DENIED",66,35,72,0xfff6db);
    title(@"STUNT SHOW    /    2027",922,83,22,0xffca36);
    NSArray *names=@[@"Rooftop checkout",@"Downhill deductible",@"Air mail",@"Rush hour"];
    NSArray *notes=@[@"Carts  /  solo + duel",@"Tumble  /  X-ray combos",@"Slingshot  /  two rings",@"Tow skate  /  180 m"];
    for(int i=0;i<4;i++){
        double x=64+i*291, y=202-(i==selection?16:0);
        int accent=i==selection?0xffca36:0x282c30;
        panel(x,y,279,315,accent);
        NSImage *cover=covers[i];
        NSSize sz=cover.size;
        [cover drawInRect:NSMakeRect(x+5,y+5,269,202) fromRect:NSMakeRect(sz.width*.19,sz.height*.14,sz.width*.62,sz.height*.74) operation:NSCompositingOperationSourceOver fraction:i==selection?1:.72 respectFlipped:YES hints:nil];
        panel(x+16,y+15,52,36,0x101214);
        title([NSString stringWithFormat:@"0%d",i+1],x+28,y+18,21,0xfff6db);
        NSDictionary *attrs=@{NSFontAttributeName:[NSFont systemFontOfSize:23 weight:NSFontWeightHeavy],NSForegroundColorAttributeName:rgb(i==selection?0x151619:0xffffff)};
        [names[i] drawAtPoint:NSMakePoint(x+13,y+225) withAttributes:attrs];
        [notes[i] drawAtPoint:NSMakePoint(x+13,y+269) withAttributes:@{NSFontAttributeName:[NSFont systemFontOfSize:17 weight:NSFontWeightMedium],NSForegroundColorAttributeName:rgb(i==selection?0x262523:0xced0d1)}];
    }
    panel(65,598,1150,1,0x535353);
    title(padUI?@"← →    select           A    start           X    rooftop duel":@"← →    select         space    start          1    solo        2    duel        3    downhill        4    air mail        5    rush hour",68,631,21,0xffffff);
}
static void radiograph(int id){
    // Stylized diagnostic film. The brightest bone indicates the scoring region.
    [NSGraphicsContext saveGraphicsState];
    NSAffineTransform *tr=[NSAffineTransform transform];[tr translateXBy:1070 yBy:483];[tr concat];
    panel(0,0,159,179,0xbac7cf);panel(2,2,155,175,0x101c28);
    auto stroke=[](double x,double y,double u,double v,bool hot,double width){
        auto p=[NSBezierPath bezierPath];p.lineCapStyle=NSLineCapStyleRound;
        [p moveToPoint:NSMakePoint(x,y)];[p lineToPoint:NSMakePoint(u,v)];
        for(double w:{width+6,width,1.5}){
            [[rgb(hot?0xffc06e:0xd6efff) colorWithAlphaComponent:w>width?.12:w==width?.7:.9]setStroke];
            p.lineWidth=w;[p stroke];
        }
    };
    auto ellipse=[](double x,double y,double w,double h,bool hot){
        auto p=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x,y,w,h)];
        [[rgb(hot?0xffba66:0xcae3ee) colorWithAlphaComponent:.86]setStroke];p.lineWidth=hot?3:1.6;[p stroke];
    };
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
    for(int y=3;y<175;y+=4)inkRect(2,y,155,1,0xbed4e6,.09);
    [NSGraphicsContext restoreGraphicsState];
}
static void drawHill(){
    const auto& h=runNow();
    if(h.state==Canyon::Done){
        inkRect(75,82,661,550,0x101319,.79);
        title(h.win()?@"claim approved":@"claim denied",109,108,45,0xffffff);
        title(h.sling?@"Air freight. No signature required.":@"Mountain rescue charged by the bounce.",110,175,21,0xf7c766);
        NSArray *rows=@[@"impact fees",@"abrasion bonus",@"combo bonus",h.sling?@"ring bonus":@"finish bonus",@"total"];
        int amount[]={h.base,int(h.abrasion*38),h.bonus,h.style,h.score()};
        for(int i=0;i<5;i++){
            title(rows[i],111,233+51*i,25,white);
            title([NSString stringWithFormat:@"$ %d",amount[i]],525,233+51*i,25,i==4?0xfac653:white);
        }
        title([NSString stringWithFormat:@"best   $%d      /      peak combo   ×%d",hillHigh,h.best],110,513,20,white);
        title(padUI?@"A   retry     Y   replay     B   events":@"space   retry     P   replay     esc   events",110,574,21,white);
        return;
    }
    title([NSString stringWithFormat:@"$ %06d",h.score()],42,34,32,0xffffff);
    title(h.sling?[NSString stringWithFormat:@"rings    %d / 3",h.rings()]:[NSString stringWithFormat:@"%.0f m  /  124     %.1f s",h.distance,std::max(0.,30.-h.time)],945,36,25,0xffffff);
    title(replay?@"replay   ½×":h.sling?@"air mail":@"downhill deductible",517,36,24,0xffffff);
    if(h.state!=Canyon::Flying){
        if(h.sling){
            panel(363,614,554,18,0x231f21);panel(366,617,548*h.power,12,0xf6bf42);
            title([NSString stringWithFormat:@"%.0f°    /    fly through two rings",h.angle],452,565,24,white);
            title(padUI?@"LS ↑ ↓   aim       hold A to charge, release to fly":@"↑ ↓   aim       hold space to charge, release to fly",353,649,23,white);
        }else{
            title(@"reach the flags in 30 seconds",419,557,29,white);
            title(padUI?@"A   jump      LS   tilt      B   events":@"space   jump      A / D   tilt      esc   events",402,612,23,white);
        }
    }else{
        title(@"abrasion bonus",44,593,21,white);
        panel(44,632,222,18,0xf3f3f3);panel(46,634,218,14,0x30292a);
        panel(46,634,218*std::min(1.,h.abrasion/75.),14,0xc72045);
        if(h.zone>=0&&h.time-h.last<1.7){
            NSArray *parts=@[@"pelvis",@"ribs",@"skull",@"left arm",@"right arm",@"legs"];
            radiograph(h.zone);
            title([NSString stringWithFormat:@"%d×",h.streak],971,612,38,white);
            title([NSString stringWithFormat:@"%@   /   impact %d",parts[h.zone],h.hits],508,624,23,white);
        }
    }
}

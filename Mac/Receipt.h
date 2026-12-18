#pragma once
namespace Receipt {
static double progress=0;
static bool open=false;
static void reset(){progress=0;open=false;}
static bool advance(double dt){
    double old=progress;
    progress=motion.enabled?std::clamp(progress+(open?dt/.46:-dt/.34),0.,1.):double(open);
    return progress!=old;
}
static double focus(){return MenuMotion::ease(progress/.74);}
}
static void bill(NSString *heading,NSString *line,NSArray *rows,NSString *total,NSString *controls){
    double f=Receipt::focus(),u=Receipt::progress;
    bool series=![total hasPrefix:@"$"];
    bool paid=life.takes>0&&life.last.take==life.takes-1;
    int ink=life.grounded()?0xff9268:0xffce42;
    NSGradient *shade=[[NSGradient alloc] initWithStartingColor:[NSColor colorWithWhite:.025 alpha:.95]
                                                   endingColor:[NSColor colorWithWhite:.025 alpha:.24+.48*f]];
    [shade drawInRect:NSMakeRect(0,0,1280,720) angle:0];
    double x=80-14*f;
    type(talent().uppercaseString,x,67,23,paper);
    type(heading.uppercaseString,x,176+8*f,99-9*f,paper,0,@"Impact",true,770-155*f);
    NSString *amount=paid?[NSString stringWithFormat:@"+$%d",life.last.total]:total;
    rotatePrint(x,315-22*(1-MenuMotion::ease(billAge/.22)),-2);
    cut(-4,-3,textWidth(amount,39)+40,60,ink);
    type(amount,12,0,39,blackInk,0,@"HelveticaNeue-Bold",false);
    [NSGraphicsContext restoreGraphicsState];
    if(series)type(total,x,393,24,ink,0,@"HelveticaNeue-Bold",true,610);
    NSArray *parts=[line componentsSeparatedByString:@". "];
    double y=series?444:416;
    if(parts.count==2){
        type([parts[0] stringByAppendingString:@"."],x,y,35,paper,0,@"HelveticaNeue-Bold",true,610);
        type(parts[1],x,y+44,35,paper,0,@"HelveticaNeue-Bold",true,610);
    }else type(line,x,y,34,paper,0,@"HelveticaNeue-Bold",true,620);
    if(life.grounded())type([NSString stringWithFormat:@"Treatment required   $%d",life.cost()],x,554,24,ink);
    else if(life.ready())type([NSString stringWithFormat:@"District pickup   +$%d",life.ready()],x,554,23,ink);
    overlay(0,624,1280,96,blackInk,.72);
    type(Receipt::open?(padUI?@"RT   close":@"I   close"):(padUI?@"RT   details":@"I   details"),76,652,23,ink);
    type(padUI?@"LB   district":@"TAB   district",285,652,23);
    if(!life.grounded())type(controls,1204,652,23,paper,1,@"HelveticaNeue-Bold",true,680);
    if(u<=.12)return;
    double slide=MenuMotion::ease((u-.12)/.8),unroll=MenuMotion::ease((u-.16)/.84);
    rotatePrint(729+560*(1-slide),54-26*(1-slide),1+4*(1-slide));
    double bottom=552*unroll;
    [NSBezierPath clipRect:NSMakeRect(0,0,486,bottom)];
    panel(0,0,486,552,0xf6f0df);
    auto entry=[](NSString *label,NSString *value,double y){
        type(label,24,y,19,blackInk,0,@"HelveticaNeue-Bold",false,303);
        type(value,461,y,19,blackInk,1,@"Menlo-Bold",false,128);
    };
    entry(@"CLAIMS   /   2027",[NSString stringWithFormat:@"%d%% injury",life.injury],22);
    panel(24,57,437,2,blackInk);
    double row=72;
    for(NSArray *pair in rows){entry(pair[0],pair[1],row);row+=31;}
    if(paid){
        auto money=[](long long v){return [NSString stringWithFormat:@"$%lld",v];};
        panel(24,235,437,1,blackInk);
        entry(@"Base fee",money(life.last.fee),249);
        entry([NSString stringWithFormat:@"Fee ×%.2f%@",life.last.multiplier,life.last.clean?@"  ×0.5 clean":@""],money(life.last.paid),280);
        entry(@"Pain bonus",money(life.last.pain),311);
        entry(@"Fan stipend",money(life.last.stipend),342);
        entry(@"Credited",money(life.last.total),373);
        panel(24,411,437,2,blackInk);
        entry(@"Wallet",money(life.cash),419);
        entry(fans(),@"",448);
        entry(@"Care estimate",money(life.cost()),478);
        entry(@"Pending sponsor bonus",money(life.ready()),508);
    }
    if(unroll<1)panel(0,bottom-9,486,9,0xc7bea8);
    [NSGraphicsContext restoreGraphicsState];
}
static void resultPortrait(double stress){
    double shift=MenuMotion::ease(Receipt::progress/.45);
    if(shift<1)headshot(858+500*shift,209,300,-6,stress);
}

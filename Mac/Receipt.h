#pragma once
#include "XRay.h"
namespace Sheet {static NSString *missed();}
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
// A car-body collision alone cannot localize a rider injury.
static void scan(int part,double speed,double u){
    const bool measured=part>=0&&part<11&&speed>0;
    // In the canyon and yard the film already exists on the right.
    // Carry the same sheet across the frame rather than cutting to another copy.
    bool carry=outdoors&&measured;
    if(carry){
        double travel=MenuMotion::ease((u-.12)/.60);
        film(part,853-721*travel,189-88*travel,225+209*travel,-3+travel,1);
    }
    double fade=MenuMotion::ease((u-.28)/.62);
    if(fade<=0)return;
    rotatePrint(0,40*(1-fade),0);
    auto context=NSGraphicsContext.currentContext.CGContext;
    CGContextSetAlpha(context,fade);
    CGContextBeginTransparencyLayer(context,nullptr);
    type(measured?@"IMPACT FILM":@"ROUTINE SCREEN",88,54,19,0xa7dbef,0,@"Menlo-Bold",false);
    type(talent().uppercaseString,608,54,19,paper,1,@"Menlo-Bold",false,280);
    if(!carry)film(measured?part:1,132,101,434,-2-4*(1-fade),1);
    // The light travels on the same timeline as the paper, including reversals.
    if(u<1){
        double y=96+441*fade;
        overlay(116,y-11,466,23,0x89d6ff,.12);
        overlay(112,y,474,2,0xbcecff,.85);
    }
    NSString *caption=measured?[NSString stringWithFormat:@"%@    /    %.1f m/s",partName(part).uppercaseString,speed]:@"CHEST   /   NO LOCALIZED IMPACT";
    type(caption,350,564,22,paper,.5,@"Menlo-Bold",false,545);
    CGContextEndTransparencyLayer(context);
    [NSGraphicsContext restoreGraphicsState];
}
static void settlement(int part,double speed,NSString *heading,NSString *line,NSArray *rows,NSString *total,NSString *next=@"retry"){
    double f=Receipt::focus(),u=Receipt::progress;
    bool series=![total hasPrefix:@"$"];
    bool paid=life.takes>0&&life.last.take==life.takes-1;
    int ink=life.grounded()?0xff9268:0xffce42;
    NSGradient *shade=[[NSGradient alloc] initWithStartingColor:[NSColor colorWithWhite:.025 alpha:.95]
                                                   endingColor:[NSColor colorWithWhite:.025 alpha:.24+.48*f]];
    [shade drawInRect:NSMakeRect(0,0,1280,720) angle:0];
    double exit=MenuMotion::ease(u/.36);
    if(exit<1){
        rotatePrint(-96*exit,0,0);
        auto context=NSGraphicsContext.currentContext.CGContext;
        CGContextSetAlpha(context,1-exit);
        CGContextBeginTransparencyLayer(context,nullptr);
        double x=80-14*f;
        type(talent().uppercaseString,x,67,23,paper);
        type(heading.uppercaseString,x,176+8*f,99-9*f,paper,0,@"Impact",true,770-155*f);
        NSString *amount=paid?[@"+" stringByAppendingString:cash(life.last.total)]:total;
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
        if(life.grounded())type([NSString stringWithFormat:@"Treatment required   %@",cash(life.cost())],x,554,24,ink);
        else if(life.ready())type([NSString stringWithFormat:@"District pickup   +%@",cash(life.ready())],x,554,23,ink);
        // The call sheet: turned up for it, or let it go by while filming something else.
        if(paid&&life.last.call)type([NSString stringWithFormat:@"On time, for once. Call fee +%@",cash(life.last.call)],x,588,23,lime,0,@"HelveticaNeue-Bold",true,620);
        else if(NSString *lost=paid?Sheet::missed():nil)type(lost,x,588,23,0xff9268,0,@"HelveticaNeue-Bold",true,620);
        CGContextEndTransparencyLayer(context);
        [NSGraphicsContext restoreGraphicsState];
    }
    scan(part,speed,u);
    overlay(0,624,1280,96,blackInk,.72);
    std::vector<Hint> keys={{Receipt::open?@"close":@"details",padUI?@"RT":@"I",ink}};
    if(life.grounded())keys.push_back({@"hospital",padUI?@"LB":@"TAB",ink});
    else keys.insert(keys.end(),{{@"district",padUI?@"LB":@"TAB"},{@"events",padUI?@"B":@"ESC"},{@"replay",padUI?@"Y":@"P"},{next,padUI?@"A":@"SPACE"}});
    footer(keys);
    if(u<=.12)return;
    double slide=MenuMotion::ease((u-.12)/.8),unroll=MenuMotion::ease((u-.16)/.84);
    rotatePrint(729+560*(1-slide),54-26*(1-slide),1+4*(1-slide));
    double bottom=552*unroll;
    [NSBezierPath clipRect:NSMakeRect(0,0,486,bottom)];
    panel(0,0,486,552,0xf6f0df);sheetNow=552;
    auto entry=[](NSString *label,NSString *value,double y){
        type(label,24,y,19,blackInk,0,@"HelveticaNeue-Bold",false,303);
        type(value,461,y,19,blackInk,1,@"Menlo-Bold",false,128);
    };
    entry(@"CLAIMS   /   2027",[NSString stringWithFormat:@"%d%% injury",life.injury],22);
    panel(24,57,437,2,blackInk);
    double row=72;
    for(NSArray *pair in rows){entry(pair[0],pair[1],row);row+=31;}
    if(paid){
        panel(24,235,437,1,blackInk);
        // A call fee adds a line. The others close up to make room.
        double y=249,pitch=life.last.call?26:31;
        if(life.last.call)y=246;
        entry(@"Base fee",cash(life.last.fee),y);y+=pitch;
        entry([NSString stringWithFormat:@"Fee ×%.2f%@",life.last.multiplier,life.last.clean?@"  ×0.5 clean":@""],cash(life.last.paid),y);y+=pitch;
        entry(@"Pain bonus",cash(life.last.pain),y);y+=pitch;
        entry(@"Fan stipend",cash(life.last.stipend),y);y+=pitch;
        if(life.last.call){entry(@"Call fee",cash(life.last.call),y);y+=pitch;}
        entry(@"Credited",cash(life.last.total),y);
        panel(24,411,437,2,blackInk);
        entry(@"Wallet",cash(life.cash),419);
        entry(fans(),@"",448);
        entry(life.grounded()?@"Treatment required":@"Care estimate",cash(life.cost()),478);
        entry(@"Pending sponsor bonus",cash(life.ready()),508);
    }
    sheetNow=0;
    if(unroll<1)panel(0,bottom-9,486,9,0xc7bea8);
    [NSGraphicsContext restoreGraphicsState];
}
static void resultPortrait(double stress){
    double shift=MenuMotion::ease(Receipt::progress/.45);
    if(shift<1)headshot(858+500*shift,209,300,-6,stress);
}

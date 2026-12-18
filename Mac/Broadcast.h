#include "FaceCam.h"
static void overlay(double x,double y,double w,double h,int col,double alpha){
    [[rgb(col) colorWithAlphaComponent:alpha] setFill];
    NSRectFillUsingOperation(NSMakeRect(x,y,w,h),NSCompositingOperationSourceOver);
}
// All coordinates are in the 1280 x 720 broadcast safe frame.
constexpr int paper=0xf9f5e8,blackInk=0x131313,redInk=0xd7193e;
static void type(NSString *s,double x,double y,double size,int color=paper,double anchor=0,
                 NSString *face=@"HelveticaNeue-Bold",bool outlined=true,double limit=1240){
    NSFont *font=[NSFont fontWithName:face size:size]?:[NSFont boldSystemFontOfSize:size];
    NSDictionary *attrs=@{NSFontAttributeName:font,NSForegroundColorAttributeName:rgb(color)};
    double width=[s sizeWithAttributes:attrs].width;
    if(width>limit&&size>10){type(s,x,y,size*limit/width-.2,color,anchor,face,outlined,limit);return;}
    NSPoint p=NSMakePoint(x-anchor*width,y);
    if(outlined){
        NSShadow *shadow=[NSShadow new];shadow.shadowColor=NSColor.blackColor;
        shadow.shadowBlurRadius=3;shadow.shadowOffset=NSMakeSize(1,-2);
        [s drawAtPoint:p withAttributes:@{NSFontAttributeName:font,NSStrokeColorAttributeName:rgb(blackInk),NSStrokeWidthAttributeName:@5,NSShadowAttributeName:shadow}];
    }
    [s drawAtPoint:p withAttributes:attrs];
}
static void rotatePrint(double x,double y,double degrees){
    [NSGraphicsContext saveGraphicsState];
    NSAffineTransform *t=[NSAffineTransform transform];[t translateXBy:x yBy:y];[t rotateByDegrees:degrees];[t concat];
}
static void cut(double x,double y,double w,double h,int color){
    auto path=[NSBezierPath bezierPath];[path moveToPoint:NSMakePoint(x+9,y)];
    for(int i=1;i<=36;i++)[path lineToPoint:NSMakePoint(x+9+(w-9)*i/36,y+(i*17%7)*.45)];
    for(int i=0;i<=36;i++)[path lineToPoint:NSMakePoint(x+(w-9)*(36-i)/36,y+h-(i*13%9)*.38)];
    [path closePath];[rgb(color)setFill];[path fill];
}
static void disc(double x,double y,double r,int c){
    [rgb(c)setFill];[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x-r,y-r,2*r,2*r)]fill];
}
static bool liveFaces=true;
static void headshot(double x,double y,double w,double angle,double stress=0,double clock=-1){
    if(NSImage *live=liveFaces?FaceCam::image(std::clamp(stress*jitters,0.,1.),clock,NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion):nil){
        if(y+w<714){
            // A window that floats above the screen edge fades out at the chest instead of a hard crop.
            static NSImage *faded;
            static NSGradient *fade=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:0 alpha:0] endingColor:NSColor.blackColor];
            NSSize size=live.size;
            faded=[[NSImage alloc]initWithSize:size];
            [faded lockFocus];
            [live drawAtPoint:NSZeroPoint fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1];
            [NSGraphicsContext.currentContext setCompositingOperation:NSCompositingOperationDestinationOut];
            [fade drawInRect:NSMakeRect(0,0,size.width,size.height*.24) angle:-90];
            [faded unlockFocus];
            live=faded;
        }
        rotatePrint(x+w*.5,y+w*.5,angle);
        [live drawInRect:NSMakeRect(-w*.5,-w*.5,w,w) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
        [NSGraphicsContext restoreGraphicsState];
        static bool trace=getenv("FACE_TRACE");
        if(trace){auto &f=FaceCam::face;printf("face %.3f %.3f %d %.3f %.3f %.3f %.3f %.3f\n",clock,stress,stress>.74?2:stress>.26?1:0,f.tense,f.shock,f.squint,f.pain,f.blink);}
        return;
    }
    static NSImage *portraits[4][3];
    int state=stress>.74?2:stress>.26?1:0;
    auto &portrait=portraits[look][state];
    if(!portrait){
        NSString *name=[@[@"Max",@"Kit",@"Sam",@"Vic"][look] stringByAppendingString:@[@"",@"Tense",@"Shock"][state]];
        portrait=[[NSImage alloc]initWithContentsOfURL:[NSBundle.mainBundle URLForResource:name withExtension:@"png"]];
    }
    rotatePrint(x+w*.5,y+w*.5,angle);
    [portrait drawInRect:NSMakeRect(-w*.5,-w*.5,w,w) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
    [NSGraphicsContext restoreGraphicsState];
}
static void prompt(NSString *action,NSString *key,double y,double x=1238){
    double w=std::max(35.,key.length*13.+16);
    type(action,x-w-10,y+2,23,paper,1);
    if(padUI&&key.length==1){
        disc(x-17,y+16,18,blackInk);
        disc(x-17,y+15,15,[key isEqual:@"A"]?0x40852a:[key isEqual:@"B"]?0xc42736:[key isEqual:@"X"]?0x216ec9:0xc68a16);
    }else{
        panel(x-w,y,w,32,paper);panel(x-w+2,y+2,w-4,28,blackInk);
    }
    type(key,x-w*.5,y+3,20,paper,.5,@"HelveticaNeue-Bold",false);
}
static void checkers(double x,double y){
    for(int i=0;i<5;i++)for(int j=0;j<4;j++)panel(x+7*i,y+7*j,7,7,(i+j)%2?white:blackInk);
}
enum Icon {Finish,FirstAid,Ring,Chain,Jump,Money};
static void objective(double x,Icon icon,NSString *label,bool complete=false){
    double y=34;
    overlay(x-2,y-2,62,62,blackInk,.65);panel(x,y,58,58,complete?lime:paper);
    panel(x+2,y+2,54,54,0x22242a);
    rotatePrint(x+29,y+29,-8);
    switch(icon){
        case Finish: checkers(-17,-14);break;
        case FirstAid:disc(0,0,21,paper);panel(-6,-16,12,32,redInk);panel(-16,-6,32,12,redInk);break;
        case Ring:disc(0,0,22,flame);disc(0,0,16,blackInk);disc(0,0,6,paper);break;
        case Chain: case Jump: case Money:
            type(icon==Chain?@"×":icon==Jump?@"↑":@"$",0,-26,42,icon==Jump?0xffc23b:lime,.5,@"Arial-Black");break;
    }
    [NSGraphicsContext restoreGraphicsState];
    type(label,x+29,96,20,complete?lime:paper,.5,@"HelveticaNeue-Bold",true,146);
}
static void clockBug(double seconds,NSString *name){
    int ticks=std::max(0,int(seconds*100+.0001));
    type([NSString stringWithFormat:@"%d:%02d:%02d",ticks/6000,ticks/100%60,ticks%100],38,27,43,paper,0,@"HelveticaNeue-Bold");
    type(replay?@"REPLAY   /   ½×":name,42,82,19);
}
static void meter(double x,double y,double w,double value,bool gradient=false){
    panel(x-2,y-2,w+4,25,blackInk);panel(x,y,w,21,paper);panel(x+2,y+2,w-4,17,0x322c2d);
    double amount=(w-4)*std::clamp(value,0.,1.);
    if(gradient){
        static NSGradient *ramp=[[NSGradient alloc]initWithStartingColor:rgb(0x1274bf) endingColor:rgb(0xe51940)];
        // Fills up to the marker, with ticks above and below, as in the original.
        [NSGraphicsContext saveGraphicsState];[NSBezierPath clipRect:NSMakeRect(x+2,y+2,amount,17)];
        [ramp drawInRect:NSMakeRect(x+2,y+2,w-4,17) angle:0];[NSGraphicsContext restoreGraphicsState];
        for(int i=1;i<10;i++)for(double v:{y-5,y+20})panel(x+w*i*.1-1,v,2,6,paper);
        panel(x+amount,y-5,5,31,white);
    }else panel(x+2,y+2,amount,17,redInk);
}
#include "MenuMotion.h"
static double billAge=1.;
static void bill(NSString *heading,NSString *line,NSArray *rows,NSString *total,NSString *controls){
    overlay(0,0,1280,720,blackInk,.24);
    overlay(0,87,1280,536,0x141617,.78);
    panel(0,87,1280,3,paper);panel(0,622,1280,3,paper);
    type(heading,120,115,51,paper,0,@"HelveticaNeue-Bold",true,436);
    type(line,122,182,24);
    for(NSUInteger i=0;i<rows.count;i++){
        double y=246+47*i;
        double reveal=MenuMotion::ease((billAge-i*.073)/.17);
        if(reveal<=0)continue;
        if(reveal<1)overlay(484,y-3,670,40,0xb2dcff,.14*(1-reveal));
        type(rows[i][0],494-28*(1-reveal),y,26);
        type(rows[i][1],1144+32*(1-reveal),y,26,paper,1);
    }
    panel(493,487,660,2,paper);
    double stamp=MenuMotion::ease((billAge-rows.count*.073-.04)/.19);
    if(stamp>0){
        rotatePrint(821,537-24*(1-stamp),-3*(1-stamp));
        cut(-342,-32,685,64,redInk);
        type([total hasPrefix:@"$"]?@"base fee":@"series",-314,-21,33);
        type(total,323,-21,33,paper,1,@"HelveticaNeue-Bold",true,410);
        [NSGraphicsContext restoreGraphicsState];
    }
    type(controls,1155,651,24,paper,1,@"HelveticaNeue-Bold",true,585);
}

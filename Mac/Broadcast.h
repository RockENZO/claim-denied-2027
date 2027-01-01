#include "FaceCam.h"
#include "Ink.h"
static void overlay(double x,double y,double w,double h,int col,double alpha){
    [[rgb(col) colorWithAlphaComponent:alpha] setFill];
    NSRectFillUsingOperation(NSMakeRect(x,y,w,h),NSCompositingOperationSourceOver);
}
// All coordinates are in the 1280 x 720 broadcast safe frame.
constexpr int paper=0xf9f5e8,blackInk=0x131313,redInk=0xd7193e;
// --layout reads back every line of text: where it landed, how big it came out and which sheet it is printed on.
struct Print {NSString *text;NSRect local,page;double size,asked;int sheet;};
static std::vector<Print> *prints=nullptr;
static CGAffineTransform pageBase=CGAffineTransformIdentity;
static int sheetNow=0;
static void note(NSString *s,NSRect box,double size,double asked){
    auto toPage=CGAffineTransformConcat(CGContextGetCTM(NSGraphicsContext.currentContext.CGContext),CGAffineTransformInvert(pageBase));
    prints->push_back({s,box,CGRectApplyAffineTransform(box,toPage),size,asked,sheetNow});
}
static void type(NSString *s,double x,double y,double size,int color=paper,double anchor=0,
                 NSString *face=@"HelveticaNeue-Bold",bool outlined=true,double limit=1240,double asked=0){
    NSFont *font=[NSFont fontWithName:face size:size]?:[NSFont boldSystemFontOfSize:size];
    NSDictionary *attrs=@{NSFontAttributeName:font,NSForegroundColorAttributeName:rgb(color)};
    double width=[s sizeWithAttributes:attrs].width;
    if(width>limit&&size>10){type(s,x,y,size*limit/width-.2,color,anchor,face,outlined,limit,asked?:size);return;}
    NSPoint p=NSMakePoint(x-anchor*width,y);
    if(prints&&s.length)note(s,NSMakeRect(p.x,y+.22*size,width,.76*size),size,asked?:size);
    if(!outlined){[s drawAtPoint:p withAttributes:attrs];return;}
    auto key=std::string(s.UTF8String?:"")+"|"+face.UTF8String;char rest[96];snprintf(rest,sizeof rest,"|%.4f %x %.4f %.4f",size,color,p.x,p.y);
    Ink::line(key+rest,NSMakeRect(p.x-.1*size-10,p.y-10,width+.2*size+20,size*1.6+20),[&]{
        NSShadow *shadow=[NSShadow new];shadow.shadowColor=NSColor.blackColor;
        shadow.shadowBlurRadius=3;shadow.shadowOffset=NSMakeSize(1,-2*Ink::lean);
        [s drawAtPoint:p withAttributes:@{NSFontAttributeName:font,NSStrokeColorAttributeName:rgb(blackInk),NSStrokeWidthAttributeName:@5,NSShadowAttributeName:shadow}];
        [s drawAtPoint:p withAttributes:attrs];
    });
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
static void headshot(double x,double y,double w,double angle,double stress=0,double clock=-1,double injury=-1,double hitAge=-1){
    if(Cutaway::on)return;   // the whole picture is already this face
    FaceCam::late=onAir();
    if(NSImage *live=liveFaces?FaceCam::image(std::clamp(stress*jitters,0.,1.),clock,calm||NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion,injury<0?careerInjury():injury,hitAge):nil){
        if(y+w<714){
            // A window that floats above the screen edge fades out at the chest instead of a hard crop.
            // A quiet face is shown twice; fade it once.
            static NSImage *faded,*source;
            static NSGradient *fade=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:0 alpha:0] endingColor:NSColor.blackColor];
            NSSize size=live.size;
            if(source!=live){source=live;faded=[[NSImage alloc]initWithSize:size];
            [faded lockFocus];
            [live drawAtPoint:NSZeroPoint fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1];
            [NSGraphicsContext.currentContext setCompositingOperation:NSCompositingOperationDestinationOut];
            [fade drawInRect:NSMakeRect(0,0,size.width,size.height*.24) angle:-90];
            [faded unlockFocus];}
            live=faded;
        }
        rotatePrint(x+w*.5,y+w*.5,angle);
        [live drawInRect:NSMakeRect(-w*.5,-w*.5,w,w) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
        [NSGraphicsContext restoreGraphicsState];
        static bool trace=getenv("FACE_TRACE");
        if(trace){auto &f=FaceCam::face;printf("face %.3f %.3f %d %.3f %.3f %.3f %.3f %.3f\n",clock,stress,stress>.74?2:stress>.26?1:0,f.tense,f.shock,f.squint,f.pain,f.blink);}
        return;
    }
    if(liveFaces&&FaceCam::developing)return;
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
static double textWidth(NSString *s,double size){
    return [s sizeWithAttributes:@{NSFontAttributeName:[NSFont fontWithName:@"HelveticaNeue-Bold" size:size]?:[NSFont boldSystemFontOfSize:size]}].width;
}
static NSString *cash(long long n){
    auto digits=[NSMutableString stringWithFormat:@"%lld",std::abs(n)];
    for(int i=int(digits.length)-3;i>0;i-=3)[digits insertString:@"," atIndex:i];
    return [NSString stringWithFormat:@"%@$%@",n<0?@"-":@"",digits];
}
// A button as it looks on the device in hand. Returns its width.
static double keycap(NSString *key,double x,double y,double anchor=1){
    bool round=padUI&&key.length==1;
    double w=round?36:std::max(35.,key.length*13.+16);
    x-=anchor*w;
    if(round){
        disc(x+18,y+16,18,blackInk);
        disc(x+18,y+15,15,[key isEqual:@"A"]?0x40852a:[key isEqual:@"B"]?0xc42736:[key isEqual:@"X"]?0x216ec9:0xc68a16);
    }else{
        panel(x,y,w,32,paper);panel(x+2,y+2,w-4,28,blackInk);
    }
    type(key,x+w*.5,y+3,20,paper,.5,@"HelveticaNeue-Bold",false);
    return w;
}
static double prompt(NSString *action,NSString *key,double y,double x=1238,int color=paper){
    double w=keycap(key,x,y);
    type(action,x-w-10,y+2,23,color,1);
    return w+10+textWidth(action,23);
}
struct Hint {NSString *action,*key;int color=paper;};
// In-play controls, bottom right. The main action always sits on the last line, as in the original.
static void controls(std::vector<Hint> hints){
    double y=643-42*(double(hints.size())-1);
    for(auto &h:hints){prompt(h.action,h.key,y,1238,h.color);y+=42;}
}
// Full-screen pages list theirs along the bottom edge, main action on the right.
static void footer(std::vector<Hint> hints){
    double x=1238;
    for(auto h=hints.rbegin();h!=hints.rend();++h)x-=prompt(h->action,h->key,663,x,h->color)+34;
}
// One message at a time, always in the same place.
static void banner(NSString *text,NSString *detail=nil,int back=blackInk,int ink=paper,double x=640){
    double w=std::min(760.,std::max(textWidth(text,30),detail?textWidth(detail,20):0)+64);
    cut(x-w*.5,130,w,detail?78:50,back);
    type(text,x+2,136,30,ink,.5,@"HelveticaNeue-Bold",false,700);
    if(detail)type(detail,x+2,175,20,0xc9c5b9,.5,@"HelveticaNeue-Bold",false,700);
}
static void checkers(double x,double y){
    for(int i=0;i<5;i++)for(int j=0;j<4;j++)panel(x+7*i,y+7*j,7,7,(i+j)%2?white:blackInk);
}
// Objective tiles: one frame, one row, evenly spaced around the center like the original's five.
constexpr double tileSize=56;
static double tileX(int i,int count,double pitch=132){return 640+(i-(count-1)*.5)*pitch-tileSize*.5;}
template<class Art> static void tile(double x,bool done,NSString *count,double limit,Art art){
    double y=32,w=tileSize;
    overlay(x-2,y-2,w+6,w+6,blackInk,.6);panel(x,y,w,w,done?lime:paper);panel(x+2,y+2,w-4,w-4,0x2b2e33);
    [NSGraphicsContext saveGraphicsState];
    auto shift=[NSAffineTransform transform];[shift translateXBy:x yBy:y];[shift concat];
    art();
    [NSGraphicsContext restoreGraphicsState];
    if(done){
        overlay(x+2,y+2,w-4,w-4,blackInk,.35);[rgb(white) setStroke];
        auto tick=[NSBezierPath bezierPath];[tick moveToPoint:NSMakePoint(x+13,y+29)];[tick lineToPoint:NSMakePoint(x+25,y+42)];[tick lineToPoint:NSMakePoint(x+47,y+11)];
        tick.lineWidth=7;[tick stroke];
    }
    if(count.length)type(count,x+w*.5,93,20,done?lime:paper,.5,@"HelveticaNeue-Bold",true,limit);
}
static void stroke(std::initializer_list<NSPoint> pts,int col,double width,bool fill=false){
    auto p=[NSBezierPath bezierPath];bool first=true;
    for(auto q:pts){if(first)[p moveToPoint:q];else [p lineToPoint:q];first=false;}
    if(fill){[rgb(col) setFill];[p fill];}else{[rgb(col) setStroke];p.lineWidth=width;[p stroke];}
}
enum Icon {Finish,FirstAid,Ring,Chain,Jump,Staff,Slide,Airborne};
static void objective(double x,Icon icon,NSString *label,bool complete=false,bool timed=false){
    tile(x,complete,label,126,[&]{
        rotatePrint(28,28,-8);
        switch(icon){
            case Finish: checkers(-17,-14);break;
            case FirstAid:disc(0,0,21,paper);panel(-6,-16,12,32,redInk);panel(-16,-6,32,12,redInk);break;
            case Ring:disc(0,0,21,0xffc23b);disc(0,0,14,0x2b2e33);break;
            case Airborne:
                // The cart with its nose up and nothing under the wheels.
                stroke({{-15,-1},{16,-1},{19,9},{-19,9}},0xc0202f,0,true);stroke({{-13,-1},{-11,-19}},paper,2.5);stroke({{9,-1},{7,-19}},paper,2.5);stroke({{-16,-20},{13,-20}},paper,5);
                for(double u:{-11.,11.}){disc(u,11,6.5,0x0f0f11);disc(u,11,2.8,paper);}
                stroke({{-12,23},{12,23}},0xffc23b,3);break;
            case Slide:
                disc(13,6,6,paper);
                stroke({{-12,-13},{-6,-3},{7,3}},paper,5);
                stroke({{-16,1},{-6,-3},{-1,-15}},paper,4);
                stroke({{-20,10},{-8,10}},0xffc23b,3);
                stroke({{-12,16},{15,16}},0xffc23b,3);break;
            case Staff:
                // A groundskeeper in blue, both arms up to stop the cart.
                disc(0,-15,7,0xf0c9a5);panel(-7,-23,14,5,0x1d3470);panel(-8,-8,16,17,0x2a4b9c);
                panel(-7,9,6,15,0x1d3470);panel(1,9,6,15,0x1d3470);
                stroke({{-7,-6},{-17,-22}},0x2a4b9c,5);stroke({{7,-6},{17,-22}},0x2a4b9c,5);break;
            case Chain: case Jump:
                type(icon==Chain?@"×":@"↑",0,-26,42,icon==Jump?0xffc23b:lime,.5,@"Arial-Black");break;
        }
        [NSGraphicsContext restoreGraphicsState];
    });
    if(timed){
        // The original pins a red clock to the corner of any goal with a deadline.
        double cx=x-2,cy=32;
        disc(cx,cy,16,paper);disc(cx,cy,14,redInk);
        [NSGraphicsContext saveGraphicsState];auto shift=[NSAffineTransform transform];[shift translateXBy:cx yBy:cy];[shift concat];
        stroke({{0,-9},{0,0},{7,0}},paper,3);[NSGraphicsContext restoreGraphicsState];
    }
}
// Earnings sit top right in every event, with one supporting count below.
static void earnings(long long money,NSString *detail=nil){
    type(cash(money),1238,27,43,lime,1,@"HelveticaNeue-Bold");
    if(detail)type(detail,1238,82,19,paper,1,@"HelveticaNeue-Bold",true,300);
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

// Group text and its drop shadow so the two fade together.
template<class Draw> static void broadcastLayer(double alpha,double dy,Draw draw){
    if(alpha<=0)return;
    if(alpha>=1&&dy==0){draw();return;}
    [NSGraphicsContext saveGraphicsState];
    auto c=NSGraphicsContext.currentContext.CGContext;
    CGContextTranslateCTM(c,0,dy);CGContextSetAlpha(c,alpha);
    CGContextBeginTransparencyLayer(c,nullptr);
    draw();
    CGContextEndTransparencyLayer(c);
    [NSGraphicsContext restoreGraphicsState];
}

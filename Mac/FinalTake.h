#pragma once
// Same beat times as the two original monitor recordings, in seconds.
namespace FinalTake {
// Ordinary unpaid injuries also replace the performer, even without a forced roof restart.
static double reveal(){return !motion.enabled?0:life.bankrupt()?5.67:3.47;}
static void advance(double elapsed){
    double old=blackout;
    blackout+=elapsed;
    if(old==0){
        Booth::clear();
        if(saveEnabled&&motion.enabled){
            Booth::monitor=Booth::clip(life.bankrupt()?Booth::LostBeat:Booth::SavedBeat);
            Booth::monitor.currentTime=0;[Booth::monitor play];
        }
    }
    double start=reveal()+.62;
    if(old<start&&blackout>=start)Booth::say(life.bankrupt()?Booth::Recast:Booth::Saved);
}
static void draw(){
    const bool lost=life.bankrupt();
    int ink=lost?0xff725b:0xffce42;
    double t=blackout,r=reveal();
    if(t<r){
        const double beats[][2]={{.32,1},{1.09,.88},{2.10,.64},{3.46,.33}};
        const double recovery[][2]={{.32,.68},{1.45,.36},{2.35,.65},{3.12,.94}};
        auto events=lost?beats:recovery;
        double pulse=0;
        for(int i=0;i<4;i++)if(t>=events[i][0])pulse+=events[i][1]*exp(-10*(t-events[i][0]));
        overlay(0,0,1280,720,0x08080a,.49+.5*MenuMotion::ease(t/(r-.36)));
        overlay(0,0,1280,720,ink,pulse*.09);
        if(t<r-.42){
            type(lost?@"FINAL TAKE":@"EMERGENCY WARD",80,172,22,ink);
            type(talent().uppercaseString,80,207,76,paper,0,@"Impact",true,980);
            auto trace=[NSBezierPath bezierPath];trace.lineWidth=3;
            [trace moveToPoint:NSMakePoint(0,402)];
            for(int x=1;x<120+195*t;x++){
                double y=402;
                for(int i=0;i<4;i++){
                    double d=(x-120)/195.-events[i][0];
                    if(fabs(d)>.4)continue;
                    auto g=[&](double a,double w){double f=(d-a)/w;return exp(-f*f);};
                    y-=events[i][1]*(12*g(-.15,.032)-18*g(-.035,.015)+85*g(0,.015)-48*g(.04,.019)+20*g(.2,.06));
                }
                [trace lineToPoint:NSMakePoint(x,y)];
            }
            [[rgb(ink) colorWithAlphaComponent:1-MenuMotion::ease((t-r+.96)/.54)] setStroke];[trace stroke];
        }
        return;
    }
    overlay(0,0,1280,720,0x09090a,.95);
    Career after=life;after.wake();
    bool car=life.car&&!after.car,villa=life.home&&!after.home;
    NSString *result=lost?(life.coma&&!life.rescueOk?@"RESCUE FAILED":@"UNPAID BILL"):@"EMERGENCY WARD";
    type(result,78,81,22,ink);
    type(lost?@"RECAST.":villa?@"VILLA SOLD.":car?@"CAR SOLD.":@"STILL HERE.",75,169,112,paper,0,@"Impact");
    rotatePrint(78,321,-2);
    NSString *tag=lost?talent(after.cast):[@"−" stringByAppendingString:cash(life.cost())];
    cut(-4,-3,textWidth(tag,38)+38,57,ink);
    type(tag,12,0,38,blackInk,0,@"HelveticaNeue-Bold",false);
    [NSGraphicsContext restoreGraphicsState];
    if(t>=r+.62||!motion.enabled)type(Booth::text(lost?Booth::Recast:Booth::Saved),78,415,36);
    type([NSString stringWithFormat:@"%@   /   %@ cash   /   hospital %@",talent(),cash(life.cash),cash(life.cost())],80,533,23);
    NSString *status=lost?@"Cash, car and property reset. Records and 15% of fans stay.":
        [NSString stringWithFormat:@"%@   /   %@ left",car&&villa?@"Car and villa sold at 70%":villa?@"Villa sold at 70%":car?@"Car sold at 70%":@"Paid in cash",cash(after.cash)];
    type(status,80,570,23,paper,0,@"HelveticaNeue-Bold",true,1100);
    if(lost)type(profile(after.cast),80,620,20,ink);
    footer({{lost?@"next hire":@"wake up",padUI?@"A":@"SPACE"}});
}
}

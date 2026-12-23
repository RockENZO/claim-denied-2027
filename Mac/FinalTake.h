#pragma once
// Same beat times as the two original monitor recordings, in seconds.
namespace FinalTake {
// Ordinary unpaid injuries also replace the performer, even without a forced roof restart.
static double reveal(){return !motion.enabled?0:life.bankrupt()?5.67:3.47;}
static void advance(double elapsed){
    double old=blackout;
    Receipt::advance(elapsed);
    // Leave time to read the statement without deferring the host or replaying the pulse.
    if(Receipt::open||Receipt::progress>0)elapsed=std::min(elapsed,std::max(0.,reveal()+.62-old));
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
    if(t>=r+.62||!motion.enabled)type(Booth::text(lost?Booth::Recast:Booth::Saved),78,415,36,paper,0,@"HelveticaNeue-Bold",true,630);
    NSString *status=lost?@"$0  ·  15% of fans stay  ·  records kept":
        [NSString stringWithFormat:@"%@   /   %@ left",car&&villa?@"Car and villa sold":villa?@"Villa sold":car?@"Car sold":@"Paid in cash",cash(after.cash)];
    type(status,80,533,24,paper,0,@"HelveticaNeue-Bold",true,615);
    // Only list what there was to take.
    NSString *seized=life.car&&life.home?@"car + villa":life.home?@"villa":life.car?@"car":life.lease?@"apartment lease":nil;
    if(lost)type(seized?life.car&&life.home?@"Cash, car and villa reset.":[NSString stringWithFormat:@"Cash and %@ reset.",seized]:
        life.cash?@"Cash reset. Nothing else to take.":@"Nothing left to repossess.",80,570,22,ink,0,@"HelveticaNeue-Bold",true,615);
    Sheet::paperwork(lost?386:280,Receipt::progress,[&]{
        Sheet::line(@"EMERGENCY WARD",talent(),20);Sheet::rule(53);
        Sheet::line(@"cash on arrival",cash(life.cash),70);
        Sheet::line(lost?@"bill on file":@"treatment",cash(life.cost()),104);
        if(lost){
            Sheet::line(@"assets reset",seized?:@"none on file",138);Sheet::rule(181);
            Sheet::line(@"NEXT HIRE",talent(after.cast),198,21,redInk);
            auto p=after.performer();using P=Claims::Performer;
            Sheet::line(@"age / height / weight",[NSString stringWithFormat:@"%d  /  %.0f cm  /  %.0f kg",p.age,p.height*100,p.mass],244);
            Sheet::line(@"grit / balance",[NSString stringWithFormat:@"%d  /  %d",P::rating(p.toughness),P::rating(p.balance)],280);
            Sheet::line(@"nerve / healing",[NSString stringWithFormat:@"%d  /  %d",P::rating(p.nerve),P::rating(p.recovery/1.3)],316);
        }else{
            Sheet::line(@"asset sales at 70%",cash(after.cash+life.cost()-life.cash),138);
            Sheet::rule(181);Sheet::line(@"balance",cash(after.cash),206,24);
        }
    });
    footer({{Receipt::open?@"close":@"details",padUI?@"RT":@"I"},{lost?@"next hire":@"wake up",padUI?@"A":@"SPACE",ink}});
}
}

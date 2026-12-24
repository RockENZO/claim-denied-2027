#include "../Unreal/Source/Claims/Career.h"
#include "../Unreal/Source/Claims/Tow.h"
#include "../Unreal/Source/Claims/Bumper.h"
static Career life;
static double careerInjury(){return life.injury;}
static District district;
static bool jobs=false;
static int savedRoom=-1;
static double restFade=0;
static bool resumeDuel=false,town=false,confirmBuy=false,saveEnabled=false;
// Checks swap in a scratch domain, so they can write and relaunch without the player's own save.
static NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
static double blackout=0;
static NSString *notice=nil;
// A second, smaller line that only lives as long as the notice it was given with.
static NSString *aside=nil,*asideOf=nil;
static void tell(NSString *line,NSString *more=nil){notice=asideOf=line;aside=more;}
static NSString *detail(){return notice&&notice==asideOf?aside:nil;}
static NSString *talent(int cast=-1){
    auto p=Claims::Performer::make(cast<0?life.cast:cast,life.salt);
    return [NSString stringWithFormat:@"%s %s",Claims::Performer::firsts[p.first],Claims::Performer::lasts[p.last]];
}
// One line of the hire sheet: age, build and the traits that change play.
static NSString *profile(int cast=-1){
    auto p=Claims::Performer::make(cast<0?life.cast:cast,life.salt);
    using P=Claims::Performer;
    return [NSString stringWithFormat:@"age %d   /   %.0f cm   %.0f kg   /   grit %d   balance %d   nerve %d   healing %d",
        p.age,p.height*100,p.mass,P::rating(p.toughness),P::rating(p.balance),P::rating(p.nerve),P::rating(p.recovery/1.3)];
}
// Every take starts with the current performer's height and balance.
static Tow freshTow(){auto p=life.performer();Tow t;t.startInjury=life.injury;t.balance=p.balance;t.man.stature=p.stature();t.poseRider();return t;}
static Canyon freshHill(bool sling){auto p=life.performer();Canyon h(sling,p.stature());h.balance=p.balance;h.mass=p.mass/11;return h;}
static Bumper freshCars(){Bumper b;b.rider.stature=life.performer().stature();return b;}
static NSString *wallet(){
    return [NSString stringWithFormat:@"%@    %@    /    injury %d%%",talent(),cash(life.cash),life.injury];
}
// Popularity sets the multiplier of the next take, not the one just paid.
static NSString *fans(){
    return [NSString stringWithFormat:@"fans %d  (x%.1f next take)",int(life.hype),Career::multiplier(life.hype)];
}
static NSDictionary *record(){
    return @{@"room":@(town&&district.indoors?life.residence():-1),@"rested":@(life.rested),@"forcedRestart":@(life.forcedRestart),@"coma":@(life.coma),@"completed":@(life.completed),@"paid":@(life.paid),@"cash":@(life.cash),@"injury":@(life.injury),@"lease":@(life.lease),
             @"cast":@(life.cast),@"salt":@(life.salt),@"takes":@(life.takes),@"car":@(life.car),@"villa":@(life.home),
             @"hype":@(life.hype),@"rescues":@(life.rescues),@"rescueOk":@(life.rescueOk),
             @"clock":@(life.plan.clock),@"callEvent":@(life.plan.event),@"callSlot":@(life.plan.slot),@"callFee":@(life.plan.fee),@"callMoved":@(life.plan.moved),@"callsBooked":@(life.plan.booked)};
}
static void saveLife(){
    if(saveEnabled)[prefs setObject:record() forKey:@"district.v1"];
}
static void wardrobe(){
    auto p=life.performer();
    look=p.base;bulk=float(p.girth);jitters=float(p.stressScale());
    match.heft=p.heft();match.stature=p.stature();
    static NSArray *tints=@[@"1,1,1",@"1.9,.55,.19",@".18,1.4,.68",@".32,.55,2.1"];
    static NSImage *original=fabric.diffuse.contents;
    static uint32_t dressed=0;
    static uint32_t dyedScan=0;
    if(p.founder||p.base==Claims::Performer::Runner){ownDress=nil;dyedScan=0;}
    else if(independent(p.base)&&dyedScan!=p.seed){
        ownDress=[ownBody[p.base].material copy];ownDress.diffuse.contents=garment(p.base,p.tint);dyedScan=p.seed;
    }
    if(!p.founder&&p.base==Claims::Performer::Runner){
        if(dressed!=p.seed){fabric.diffuse.contents=dyed(p.tint,int(p.seed>>9));dressed=p.seed;}
        fabric.shaderModifiers=nil;return;
    }
    if(dressed){fabric.diffuse.contents=original;dressed=0;}
    fabric.shaderModifiers=p.founder&&life.cast%4?@{SCNShaderModifierEntryPointSurface:
        [NSString stringWithFormat:@"#pragma body\nfloat3 col=_surface.diffuse.rgb; float tee=smoothstep(.0,.005,col.b-col.r); _surface.diffuse.rgb=mix(col,col.g*float3(%@),tee);",tints[life.cast%4]]}:nil;
}
static void loadLife(NSDictionary *d){
    life.completed=[d[@"completed"] intValue]&((1<<Career::JobCount)-1);
    life.paid=[d[@"paid"] intValue]&life.completed;
    life.cash=std::max(0LL,[d[@"cash"] longLongValue]);
    life.injury=std::clamp([d[@"injury"] intValue],0,100);
    life.cast=std::max(0,[d[@"cast"] intValue]);
    life.salt=uint32_t([d[@"salt"] unsignedIntValue]);
    if(!life.salt)life.salt=arc4random()|1;   // old saves keep their founders and gain a hiring seed
    life.coma=[d[@"coma"] boolValue]&&life.grounded();
    life.lease=std::clamp([d[@"lease"] intValue],0,6);
    life.takes=[d[@"takes"] intValue];life.car=[d[@"car"] boolValue];life.home=[d[@"villa"] boolValue];
    if(life.home)life.lease=0;
    life.rested=[d[@"rested"] boolValue];
    savedRoom=d[@"room"]&&!life.unconscious()&&[d[@"room"] intValue]==life.residence()?life.residence():-1;
    life.hype=std::max(0.,[d[@"hype"] doubleValue]);
    life.rescues=std::max(0,[d[@"rescues"] intValue]);
    life.rescueOk=d[@"rescueOk"]?[d[@"rescueOk"] boolValue]:true;
    // Saves from before the call sheet: the days those takes would have filled, and a call for right now.
    auto number=[&](NSString *key,long long low,long long high,long long other)->int{
        id v=d[key];return int(std::clamp([v isKindOfClass:NSNumber.class]?[v longLongValue]:other,low,high));
    };
    Schedule &p=life.plan;p=Schedule{};
    p.clock=number(@"clock",0,Schedule::latest,Schedule::morning+Schedule::takeHours*(long long)std::max(0,life.takes));
    p.booked=number(@"callsBooked",0,Schedule::latest,0);
    p.event=number(@"callEvent",-1,Schedule::events,-1);p.slot=number(@"callSlot",-1,INT_MAX,-1);
    p.fee=number(@"callFee",0,Schedule::topFee,0);p.moved=number(@"callMoved",0,Schedule::chances-1,0);
    if(p.event<0||p.event>=Schedule::events||p.slot<p.shift()||p.slot>p.shift()+2||!p.fee){
        p.event=-1;p.book(life.salt,Career::multiplier(life.hype),true);
    }
    life.forcedRestart=([d[@"forcedRestart"] boolValue]||life.coma)&&life.bankrupt();
    wardrobe();
}
static void payout(int money,double speed,int contacts,int job=-1,int event=-1){
    life.settle(money,speed,contacts,job,event);
    saveLife();
    blackout=0;
}

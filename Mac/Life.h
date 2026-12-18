#include "../Unreal/Source/Claims/Career.h"
#include "../Unreal/Source/Claims/Tow.h"
#include "../Unreal/Source/Claims/Bumper.h"
static Career life;
static District district;
static bool jobs=false;
static bool resumeDuel=false,town=false,confirmBuy=false,saveEnabled=false;
static double blackout=0;
static NSString *notice=nil;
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
static Tow freshTow(){auto p=life.performer();Tow t;t.balance=p.balance;t.man.stature=p.stature();t.poseRider();return t;}
static Canyon freshHill(bool sling){auto p=life.performer();Canyon h(sling,p.stature());h.balance=p.balance;h.mass=p.mass/11;return h;}
static Bumper freshCars(){Bumper b;b.rider.stature=life.performer().stature();return b;}
static NSString *wallet(){
    return [NSString stringWithFormat:@"%@    $%lld    /    injury %d%%",talent(),life.cash,life.injury];
}
// Popularity sets the multiplier of the next take, not the one just paid.
static NSString *fans(){
    return [NSString stringWithFormat:@"fans %d  (x%.1f next take)",int(life.hype),Career::multiplier(life.hype)];
}
static double textWidth(NSString *s,double size){
    return [s sizeWithAttributes:@{NSFontAttributeName:[NSFont fontWithName:@"HelveticaNeue-Bold" size:size]?:[NSFont boldSystemFontOfSize:size]}].width;
}
static NSDictionary *record(){
    return @{@"forcedRestart":@(life.forcedRestart),@"coma":@(life.coma),@"completed":@(life.completed),@"paid":@(life.paid),@"cash":@(life.cash),@"injury":@(life.injury),@"lease":@(life.lease),
             @"cast":@(life.cast),@"salt":@(life.salt),@"takes":@(life.takes),@"car":@(life.car),@"villa":@(life.home),
             @"hype":@(life.hype),@"rescues":@(life.rescues),@"rescueOk":@(life.rescueOk)};
}
static void saveLife(){
    if(saveEnabled)[NSUserDefaults.standardUserDefaults setObject:record() forKey:@"district.v1"];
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
    life.hype=std::max(0.,[d[@"hype"] doubleValue]);
    life.rescues=std::max(0,[d[@"rescues"] intValue]);
    life.rescueOk=d[@"rescueOk"]?[d[@"rescueOk"] boolValue]:true;
    life.forcedRestart=([d[@"forcedRestart"] boolValue]||life.coma)&&life.bankrupt();
    wardrobe();
}
static void payout(int money,double speed,int contacts,int job=-1){
    life.settle(money,speed,contacts,job);
    saveLife();
    blackout=0;
}
static void careerBar(){
    cut(28,23,1225,51,blackInk);
    // Hospital ends before the widest district prompt; the status line shrinks to fit beside it.
    NSString *care=[NSString stringWithFormat:@"hospital   $%d",life.cost()];
    double careEnd=940,careStart=careEnd-textWidth(care,24);
    type(care,careEnd,31,24,life.grounded()?0xff7373:paper,1);
    type([NSString stringWithFormat:@"%@    /    %@",wallet(),fans()],51,31,24,paper,0,@"HelveticaNeue-Bold",true,careStart-30-51);
    // The receipt sits right of the result heading, above the settlement table.
    if(life.last.take==life.takes-1){
        type([NSString stringWithFormat:@"take ×%.2f%@    /    credited   +$%d",life.last.multiplier,life.last.clean?@"   clean ×0.5":@"",life.last.total],1144,104,25,0x9fe3a0,1,@"HelveticaNeue-Bold",true,560);
        type([NSString stringWithFormat:@"fee $%d    +    pain $%d    +    fans $%d",life.last.paid,life.last.pain,life.last.stipend],
             1144,138,19,paper,1,@"HelveticaNeue-Bold",true,560);
    }
    if(life.ready())type([NSString stringWithFormat:@"sponsor   +$%d   /   collect in district",life.ready()],120,651,23,0xffcf5a,0,@"HelveticaNeue-Bold",true,424);
    prompt(life.grounded()?@"treatment required":@"district",padUI?@"LB":@"TAB",31,1221);
}
static void drawBlackout(){
    double opacity=std::clamp((blackout-1.6)*1.3,0.,1.);
    overlay(0,0,1280,720,0x070709,opacity);
    if(opacity<1)return;
    cut(401,159,478,63,redInk);
    type(@"SIGNAL LOST",640,163,42,paper,.5,@"Arial-Black");
    type([NSString stringWithFormat:@"%@    /    $%lld left    /    hospital $%d",talent(),life.cash,life.cost()],640,262,30,paper,.5);
    if(life.coma&&!life.forcedRestart){
        type([NSString stringWithFormat:@"Resuscitation $%d. Insurance declined the stunt.",life.cost()],640,342,31,paper,.5);
        // Preview the exact liquidation order without changing the saved career.
        Career after=life;
        after.wake();
        bool carSold=life.car&&!after.car,homeSold=life.home&&!after.home;
        NSString *sale=carSold&&homeSold?@"Car and villa sold at 70%":carSold?@"Car sold at 70%":homeSold?@"Villa sold at 70%":@"Paid in cash";
        type([NSString stringWithFormat:@"%@    /    $%lld after treatment",sale,after.cash],640,397,23,paper,.5);
        prompt(@"wake up",padUI?@"A":@"SPACE",510,760);return;
    }
    if(life.coma&&!life.rescueOk){
        type(@"Resuscitation failed. Recasting now.",640,342,31,paper,.5);
        type(@"Cash, car and property reset. 15% of the fans stay.",640,397,23,paper,.5);
        return;
    }
    if(life.forcedRestart){
        type(@"Hospital bill unpaid. Recasting now.",640,342,31,paper,.5);
        type(@"Cash, car and property reset. Records and 15% of the fans stay.",640,397,23,paper,.5);
        type([@"next hire   " stringByAppendingString:talent(life.cast+1)],640,470,27,0xffcc64,.5);
        type(profile(life.cast+1),640,512,20,paper,.5);
        return;
    }
    type(@"The show renewed. Your contract didn't.",640,342,31,paper,.5);
    type(@"New performer. No cash, car or property. Records and 15% of the fans stay.",640,397,23,paper,.5);
    type([@"next hire   " stringByAppendingString:talent(life.cast+1)],640,470,27,0xffcc64,.5);
    type(profile(life.cast+1),640,512,20,paper,.5);
    prompt(@"wake up",padUI?@"A":@"SPACE",580,760);
}

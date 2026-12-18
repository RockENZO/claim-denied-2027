#include "../Unreal/Source/Claims/Career.h"
#include "../Unreal/Source/Claims/Tow.h"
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
static Tow freshTow(){Tow t;t.balance=life.performer().balance;return t;}
static NSString *wallet(){
    return [NSString stringWithFormat:@"%@    $%lld    /    injury %d%%",talent(),life.cash,life.injury];
}
static NSDictionary *record(){
    return @{@"forcedRestart":@(life.forcedRestart),@"coma":@(life.coma),@"completed":@(life.completed),@"paid":@(life.paid),@"cash":@(life.cash),@"injury":@(life.injury),@"lease":@(life.lease),
             @"cast":@(life.cast),@"salt":@(life.salt),@"takes":@(life.takes),@"car":@(life.car),@"villa":@(life.home)};
}
static void saveLife(){
    if(saveEnabled)[NSUserDefaults.standardUserDefaults setObject:record() forKey:@"district.v1"];
}
static void wardrobe(){
    auto p=life.performer();
    look=p.base;bulk=float(p.girth);jitters=float(p.stressScale());
    match.heft=p.heft();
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
    life.forcedRestart=[d[@"forcedRestart"] boolValue]&&life.cash<life.cost();
    life.coma=[d[@"coma"] boolValue]&&life.grounded();
    life.lease=std::clamp([d[@"lease"] intValue],0,6);
    life.takes=[d[@"takes"] intValue];life.car=[d[@"car"] boolValue];life.home=[d[@"villa"] boolValue];
    wardrobe();
}
static void payout(int money,double speed,int contacts,int job=-1){
    life.settle(money,speed,contacts,job);
    saveLife();
    blackout=0;
}
static void careerBar(){
    cut(28,23,1225,51,blackInk);
    type(wallet(),51,31,24);
    type([NSString stringWithFormat:@"hospital   $%d",life.cost()],644,31,24,life.grounded()?0xff7373:paper);
    if(life.ready())type([NSString stringWithFormat:@"sponsor   +$%d   /   collect in district",life.ready()],1215,116,23,0xffcf5a,1);
    prompt(life.grounded()?@"treatment required":@"district",padUI?@"LB":@"TAB",31,1221);
}
static void drawBlackout(){
    double opacity=std::clamp((blackout-1.6)*1.3,0.,1.);
    overlay(0,0,1280,720,0x070709,opacity);
    if(opacity<1)return;
    cut(401,159,478,63,redInk);
    type(@"SIGNAL LOST",640,163,42,paper,.5,@"Arial-Black");
    type([NSString stringWithFormat:@"%@    /    $%lld left    /    hospital $%d",talent(),life.cash,life.cost()],640,262,30,paper,.5);
    if(life.coma&&life.cash>=life.cost()){
        type(@"Emergency admission. Insurance declined the stunt.",640,342,31,paper,.5);
        type(@"Your hospital bill will be deducted on discharge.",640,397,23,paper,.5);
        prompt(@"wake up",padUI?@"A":@"SPACE",510,760);return;
    }
    if(life.forcedRestart){
        type(@"Hospital bill unpaid. Recasting now.",640,342,31,paper,.5);
        type(@"Cash, car and property reset. Records stay.",640,397,23,paper,.5);
        type([@"next hire   " stringByAppendingString:talent(life.cast+1)],640,470,27,0xffcc64,.5);
        type(profile(life.cast+1),640,512,20,paper,.5);
        return;
    }
    type(@"The show renewed. Your contract didn't.",640,342,31,paper,.5);
    type(@"New performer. No cash, car or property. Records stay.",640,397,23,paper,.5);
    type([@"next hire   " stringByAppendingString:talent(life.cast+1)],640,470,27,0xffcc64,.5);
    type(profile(life.cast+1),640,512,20,paper,.5);
    prompt(@"wake up",padUI?@"A":@"SPACE",510,760);
}

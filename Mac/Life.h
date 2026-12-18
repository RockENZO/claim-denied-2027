#include "../Unreal/Source/Claims/Career.h"
static Career life;
static District district;
static bool jobs=false;
static bool resumeDuel=false,town=false,confirmBuy=false,saveEnabled=false;
static double blackout=0;
static NSString *notice=nil;
static NSString *talent(){
    static NSArray *names=@[@"Max Bell",@"Kit Fox",@"Sam Vale",@"Vic Reed"];
    return names[life.cast%4];
}
static NSString *wallet(){
    return [NSString stringWithFormat:@"%@    $%lld    /    injury %d%%    /    fans %d  x%.1f",talent(),life.cash,life.injury,int(life.hype),Career::multiplier(life.hype)];
}
static NSDictionary *record(){
    return @{@"forcedRestart":@(life.forcedRestart),@"coma":@(life.coma),@"completed":@(life.completed),@"paid":@(life.paid),@"cash":@(life.cash),@"injury":@(life.injury),@"lease":@(life.lease),
             @"cast":@(life.cast),@"takes":@(life.takes),@"car":@(life.car),@"villa":@(life.home),
             @"hype":@(life.hype),@"rescues":@(life.rescues),@"rescueOk":@(life.rescueOk)};
}
static void saveLife(){
    if(saveEnabled)[NSUserDefaults.standardUserDefaults setObject:record() forKey:@"district.v1"];
}
static void wardrobe(){
    look=life.cast%4;
    static NSArray *tints=@[@"1,1,1",@"1.9,.55,.19",@".18,1.4,.68",@".32,.55,2.1"];
    fabric.shaderModifiers=life.cast%4?@{SCNShaderModifierEntryPointSurface:
        [NSString stringWithFormat:@"#pragma body\nfloat3 col=_surface.diffuse.rgb; float tee=smoothstep(.0,.005,col.b-col.r); _surface.diffuse.rgb=mix(col,col.g*float3(%@),tee);",tints[life.cast%4]]}:nil;
}
static void loadLife(NSDictionary *d){
    life.completed=[d[@"completed"] intValue]&((1<<Career::JobCount)-1);
    life.paid=[d[@"paid"] intValue]&life.completed;
    life.cash=std::max(0LL,[d[@"cash"] longLongValue]);
    life.injury=std::clamp([d[@"injury"] intValue],0,100);
    life.coma=[d[@"coma"] boolValue]&&life.grounded();
    life.lease=std::clamp([d[@"lease"] intValue],0,6);
    life.cast=std::max(0,[d[@"cast"] intValue]);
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
    type(wallet(),51,31,24);
    type([NSString stringWithFormat:@"hospital   $%d",life.cost()],644,31,24,life.grounded()?0xff7373:paper);
    if(life.last.take==life.takes-1)
        type([NSString stringWithFormat:@"credited +$%d   ($%d x%.1f%@  +  pain $%d  +  fans $%d)",life.last.total,life.last.fee,life.last.multiplier,life.last.clean?@" x0.5 clean":@"",life.last.pain,life.last.stipend],51,116,23,0x9fe3a0);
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
    if(life.coma&&!life.forcedRestart){
        type([NSString stringWithFormat:@"Resuscitation $%d. Insurance declined the stunt.",life.cost()],640,342,31,paper,.5);
        type(life.cash>=life.cost()?@"The bill is deducted when you wake up.":@"Short on cash. The car or villa is sold at 70% to cover it.",640,397,23,paper,.5);
        prompt(@"wake up",padUI?@"A":@"SPACE",510,760);return;
    }
    if(life.coma&&!life.rescueOk){
        type(@"Resuscitation failed. Recasting now.",640,342,31,paper,.5);
        type(@"Cash, car and property reset. 15% of the fans stay.",640,397,23,paper,.5);
        return;
    }
    if(life.forcedRestart){
        type(@"Hospital bill unpaid. Recasting now.",640,342,31,paper,.5);
        type(@"Cash, car and property reset. Records stay.",640,397,23,paper,.5);
        return;
    }
    type(@"The show renewed. Your contract didn't.",640,342,31,paper,.5);
    type(@"New performer. No cash, car or property. Records and 15% of the fans stay.",640,397,23,paper,.5);
    prompt(@"wake up",padUI?@"A":@"SPACE",510,760);
}

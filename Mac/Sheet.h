#pragma once
// One page per event, shared by the event picker and the pause screen. Settings live next to it.
namespace Sheet {
struct Control{const char *label,*keyboard,*pad;};
struct Page{const char *title,*gist;std::array<const char*,3> steps;std::vector<Control> controls;int job;const char *record;};
enum Event {Checkout,Downhill,AirMail,RushHour,Riot,Parole,VersusEd,EventCount};
static const Page &page(int event){
    static const std::vector<Control> roof={{"push / bail","SPACE","A"},{"steer","A D","LS"},{"brake / drag foot","S","LT"},{"hop on the cart","W","Y"}};
    static const Page pages[]={
        {"rooftop checkout","Returns are final. So is the barrier.",{"Push the cart up to full speed.","Bail out before it stops for you.","Flatten five boxes, or ride and park."},
            roof,Career::Checkout,"roofBest"},
        {"downhill deductible","Gravity does the work. You do the invoice.",{"124 m down, 90 seconds. Inside 30 pays a bonus.","Every hit pays. Chains pay more.","$300 per gate. $80 every fifth hit in a chain."},
            {{"start","SPACE","A"},{"tilt","A D","LS"}},Career::Descent,"hillBest"},
        {"air mail","Handled with the usual care.",{"Three launches in 90 seconds.","Reach any three of eight addresses.","Each neighbour you flatten costs $120."},
            {{"hold / release","SPACE","A"},{"launch low / high","↑ ↓","LS"},{"in-flight direction","A D","LS"},{"hurry the footage","E","RB"},{"savour it","Q","LB"}},Career::Delivery,"airBest"},
        {"rush hour","A commute with fewer seats.",{"Hold the rope for 940 m.","Jump at the gold lines.","Bins, mailboxes and parked cars pay extra."},
            {{"start / jump","SPACE","A"},{"steer","A D","LS"},{"let go","E","RB"},{"ride cam","C","LT"}},Career::Commute,"towBest"},
        {"roof riot","The exit is on every side.",{"Shove three rivals off in 90 seconds.","Vents pay. Guardrails were not in the budget.","Fall off and 85% arrive unconscious."},
            {{"start","SPACE","A"},{"accelerate","W","A"},{"steer","A D","LS"},{"boost","F","X"},{"reverse","S","LT"},{"bail out","E","RB"}},-1,"riotBest"},
        {"parole in one","The club waives nothing.",{"Drive for 90 seconds or bail to finish.","Signs pay $350. Flags pay $550.","Jump $750, hang 1.5 s $750 more. Wade $450."},
            {{"start","SPACE","A"},{"accelerate","W","A"},{"steer","A D","LS"},{"reverse","S","LT"},{"bail & finish","E","RB"}},-1,"golfBest"},
        {"rooftop duel","Ed has a cart too. And a lawyer.",{"Three rounds, side by side.","Bail out and flatten more than Ed.","Under five boxes pays nothing. Parking counts."},
            roof,Career::Versus,"duelBest"},
    };
    static_assert(std::size(pages)==EventCount);
    return pages[event];
}
static_assert(EventCount==Schedule::events);
static NSString *title(int event){return @(page(event).title);}
static NSString *clockText(int clock){
    Schedule s;s.clock=clock;return [NSString stringWithFormat:@"DAY %d   %02d:00",s.day(),s.hour()];
}
// When a shift is, as somebody standing in this one would say it.
static NSString *when(int slot){
    auto &p=life.plan;int ahead=slot-p.shift();
    return ahead<=0?[NSString stringWithFormat:@"now, until %02d:00",Schedule::closes(slot)]:
        ahead==1?p.night()?@"in the morning":@"tonight":p.night()?@"tomorrow night":@"tomorrow";
}
// Who lost the booking, and to what. Empty when the last stretch of time cost nothing.
static NSString *missed(){
    auto &p=life.plan;auto &m=p.miss;if(m.event<0)return nil;
    NSString *what=title(m.event),*name=[[what substringToIndex:1].uppercaseString stringByAppendingString:[what substringFromIndex:1]];
    if(m.dropped)return [name stringByAppendingString:@" went to somebody punctual."];
    NSString *day=when(p.slot);if([day hasPrefix:@"in "])day=[day substringFromIndex:3];
    NSString *next=[NSString stringWithFormat:@"Moved to %@, for %@.",day,cash(p.due())];
    return m.why==Schedule::Slept?[NSString stringWithFormat:@"Slept through %@. %@",what,next]:
        m.why==Schedule::Care?[NSString stringWithFormat:@"%@ waited. The ward did not. %@",name,next]:
        [NSString stringWithFormat:@"Missed %@. %@",what,next];
}
// Pick up when the production office rings. What is said is also written down.
static bool phone(double delay,bool written=true){
    int line=Booth::ring(delay);if(line<0)return false;
    auto &p=life.plan;if(written)tell(Booth::text(line),missed()?:[NSString stringWithFormat:@"%@   /   %@   /   %@",title(p.event),when(p.slot),cash(p.due())]);
    return true;
}
// The clock and the booking, wherever there is room for one card.
static void callCard(double x,double y,double w,int clock){
    auto &p=life.plan;bool on=p.calling();
    cut(x,y,w,88,blackInk);
    type(clockText(clock),x+19,y+9,18,0xffce64,0,@"HelveticaNeue-Bold",false,w*.5);
    if(p.event<0){type(@"no calls booked",x+19,y+42,22,paper,0,@"HelveticaNeue-Bold",false,w-40);return;}
    type(on?@"ON CALL":@"NEXT CALL",x+w-17,y+9,18,on?lime:0xb6b1a5,1,@"HelveticaNeue-Bold",false,w*.4);
    type(title(p.event),x+19,y+31,25,on?lime:paper,0,@"HelveticaNeue-Bold",false,w-150);
    type(cash(p.due()),x+w-17,y+31,25,on?lime:paper,1,@"HelveticaNeue-Bold",false,108);
    type(when(p.slot),x+19,y+62,17,paper,0,@"HelveticaNeue-Bold",false,w*.55);
    if(p.moved)type(p.moved==1?@"moved once":@"last chance",x+w-17,y+62,17,0xff9268,1,@"HelveticaNeue-Bold",false,w*.38);
}
// Raw fees before career multipliers. A duel record is one player's best round.
static std::array<int,EventCount> records{};
static std::array<bool,EventCount> fresh{};   // set by the take that just settled
constexpr int topRecord=999999999;
static void loadRecords(){
    // Anything that is not a number reads as no record. Never carry a negative or wrapped one.
    for(int i=0;i<EventCount;i++)
        records[i]=int(std::clamp<long long>([prefs integerForKey:@(page(i).record)],0,topRecord));
    fresh={};
}
static int submit(Event event,int fee){
    int &high=records[event];
    fee=std::min(fee,topRecord);
    fresh[event]=fee>high;
    if(fresh[event]){
        high=fee;
        if(saveEnabled)[prefs setInteger:fee forKey:@(page(event).record)];
    }
    return high;
}
// The record above the result portrait. It leaves with the portrait when the receipt opens.
static void standing(Event event,double x=1144,double y=156,double anchor=1){
    double shift=MenuMotion::ease(Receipt::progress/.45);
    if(shift>=1)return;
    NSString *label=event==VersusEd?@"best round":@"best";
    type([NSString stringWithFormat:@"%@%@    %@",fresh[event]?@"new ":@"",label,cash(records[event])],x+500*shift,y,23,fresh[event]?lime:paper,anchor);
}
// What the sponsor board asks for, by Career::Job.
static NSArray *tasks=@[@"Bail out and hit 5 boxes",@"Beat Ed in one round",@"Down in 30 s, through 1 gold gate",
                        @"Reach 3 addresses, one by trampoline",@"Finish with 10 of 13 jumps"];
static NSString *sponsor(int job){
    return life.paid>>job&1?@"paid":life.completed>>job&1?@"collect in district":cash(Career::fees[job]);
}

static bool open=false;
static double progress=0;
static void close(){open=false;if(!motion.enabled)progress=0;}
static void toggle(){open=!open;if(!motion.enabled)progress=open;}
static bool advance(double dt){
    double old=progress;
    progress=motion.enabled?std::clamp(progress+(open?dt/.32:-dt/.24),0.,1.):double(open);
    return progress!=old;
}
// Paper comes in from the right edge, on the same path as the receipt.
template<class Body> static void paperwork(double height,double u,Body body){
    if(u<=0)return;
    double f=MenuMotion::ease(u);
    rotatePrint(729+580*(1-f),40,1+3*(1-f));
    overlay(7,9,486,height,blackInk,.45);
    panel(0,0,486,height,0xf6f0df);
    sheetNow=int(height);body();sheetNow=0;
    [NSGraphicsContext restoreGraphicsState];
}
static void line(NSString *label,NSString *value,double y,double size=19,int ink=blackInk){
    type(label,24,y,size,ink,0,@"HelveticaNeue-Bold",false,value.length?300:438);
    if(value.length)type(value,461,y,size,ink,1,@"HelveticaNeue-Bold",false,220);
}
static void rule(double y){panel(24,y,438,2,blackInk);}
static void draw(int event,double u){
    const Page &p=page(event);
    int cells=int(p.controls.size())+1,deep=(cells+1)/2;
    double foot=212+42*deep;
    bool called=life.plan.event==event;
    paperwork(foot+(p.job>=0?102:50)+32*called,u,[&]{
        line(@"CALL SHEET",[@(p.title) uppercaseString],20);
        rule(53);
        type(@(p.gist),24,64,23,redInk,0,@"HelveticaNeue-Bold",false,438);
        for(int i=0;i<3;i++){
            type([NSString stringWithFormat:@"%d",i+1],24,102+29*i,19,redInk,0,@"HelveticaNeue-Bold",false);
            type(@(p.steps[i]),46,102+29*i,19,blackInk,0,@"HelveticaNeue-Bold",false,416);
        }
        rule(198);
        for(int i=0;i<cells;i++){
            Control c=i<cells-1?p.controls[i]:Control{"pause","RETURN","MENU"};
            double x=24+224*(i%2),y=212+42*(i/2);
            double w=keycap(@(padUI?c.pad:c.keyboard),x,y,0);
            type(@(c.label),x+w+9,y+6,17,blackInk,0,@"HelveticaNeue-Bold",false,214-w-9);
        }
        rule(foot);
        double y=foot+11;
        int top=records[event];
        line(event==VersusEd?@"best round":@"your best",top?cash(top):@"nothing on file",y);y+=32;
        if(called){line(@"on call",[NSString stringWithFormat:@"%@, %@",when(life.plan.slot),cash(life.plan.due())],y,19,redInk);y+=32;}
        if(p.job<0)return;
        line(@"sponsor",sponsor(p.job),y);
        type(tasks[p.job],24,y+27,17,0x5c574c,0,@"HelveticaNeue-Bold",false,438);
    });
}
// The current performer's file, opened on demand in the district.
static void drawStaff(double u){
    auto p=life.performer();using P=Claims::Performer;
    paperwork(438,u,[&]{
        line(@"PERSONNEL FILE",[NSString stringWithFormat:@"take %d",life.takes],20);
        rule(53);
        type(talent(),24,62,36,blackInk,0,@"HelveticaNeue-Bold",false,438);
        type([NSString stringWithFormat:@"%d years   /   %.0f cm   /   %.0f kg",p.age,p.height*100,p.mass],24,108,19,blackInk,0,@"HelveticaNeue-Bold",false);
        rule(145);
        NSArray *names=@[@"grit",@"balance",@"nerve",@"healing"],*notes=@[@"hurts less",@"steers better",@"shows less fear",@"recovers faster"];
        double values[]={p.toughness,p.balance,p.nerve,p.recovery/1.3};
        for(int i=0;i<4;i++){
            double y=158+33*i;int n=P::rating(values[i]);
            type(names[i],24,y,19,blackInk,0,@"HelveticaNeue-Bold",false);
            for(int j=0;j<10;j++)panel(120+17*j,y+4,14,15,j<n?redInk:0xd5cdb8);
            type(notes[i],461,y+1,17,0x5c574c,1,@"HelveticaNeue-Bold",false);
        }
        rule(298);
        line(@"fans",[NSString stringWithFormat:@"%d   (×%.1f next take)",int(life.hype),Career::multiplier(life.hype)],309);
        line(@"home",life.home?@"villa, −12 injury a take":life.lease?[NSString stringWithFormat:@"rented, %d takes left",life.lease]:@"none on file",340);
        line(@"transport",life.car?@"one sedan":@"feet",371);
        line(@"hospital bill",life.cost()?cash(life.cost()):@"nothing owed",402);
    });
}

// Motion follows macOS unless the player asks for less. It never overrides the system setting.
static bool systemCalm(){return NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;}
static void settleMotion(){
    motion.enabled=!calm&&!systemCalm();
    motion.elapsed=.26;motion.reveal=menu?1:0;
    progress=open;Receipt::progress=Receipt::open;
}
static void toggleMotion(){
    calm=!calm;settleMotion();
    if(saveEnabled)[prefs setBool:calm forKey:@"motion.reduced"];
}
static void choice(double y,NSString *label,NSArray *options,int active,NSString *button){
    type(label,85,y,26);
    double x=290;
    for(int i=0;i<int(options.count);i++){
        double w=textWidth(options[i],26);
        type(options[i],x,y,26,i==active?0xffce42:0x8d8a82);
        if(i==active)panel(x,y+34,w,4,0xffce42);
        x+=w+30;
    }
    keycap(button,640,y+1,1);
}
static void drawPause(int event){
    overlay(0,0,1280,720,0x08090a,menu?.96:.76);sheetNow=-1;
    type(menu?@"SETTINGS.":@"CUT.",82,menu?150:120,menu?112:132,paper,0,@"Impact");
    type(menu?@"Safety is not one of them.":Booth::text(Booth::Pause),85,284,34,paper,0,@"HelveticaNeue-Bold",true,600);
    choice(404,@"commentary",@[@"off",@"low",@"full"],Booth::level,padUI?@"X":@"M");
    bool system=systemCalm();
    choice(462,@"motion",system?@[@"reduced by macOS"]:@[@"full",@"reduced"],system?0:calm,padUI?@"Y":@"N");
    if(!menu){draw(event,1);sheetNow=-1;}
    footer({{menu?@"done":@"resume",padUI?(menu?@"B":@"MENU"):menu?@"ESC":@"RETURN"}});
    sheetNow=0;
}
}

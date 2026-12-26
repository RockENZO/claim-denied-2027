// Separate sets beyond the street camera's far clip. Local origin is the centre of the room.
static SCNNode *suite[2];
static V roomOrigin(){return {0,0,life.home?320.:240.};}
#include "Interior.h"
#include "Bedding.h"
#include "Textile.h"
#include "Terrace.h"
#include "Villa.h"
static SCNNode *rental(){
    auto room=[SCNNode node];
    int wood=0x947053,wall=0xb9a38a,trim=0x523c32;
    int linen=0x90afaa,accent=0x295763;
    double span=3.55;
    static_assert(District::hall.top==.016);   // the rug laid below
    // Staggered oak, a low rug, plaster and trim.
    for(int i=0;i<30;i++){
        int shade=(i*7%5)*0x030303;
        finishBox(room,{0,-.05,-2.9+i*.2},{2*span,.1,.199},wood+shade,RoomFinish::Oak);
        for(int j=-1;j<=1;j++)box(room,{2.5*j+.39*(i%5)-.8,.001,-2.9+i*.2},{.008,.001,.199},0x44352a);
    }
    {
        for(int i=-11;i<=11;i++){
            finishBox(room,{.1,.009,.14+.16*i},{2.28,.014,.16},i%4==0?0x305762:0x537375,RoomFinish::Linen);
            for(int end:{-1,1})box(room,{end*.97+.1,.017,.14+.16*i},{.043,.003,.16},0xd3b691);
        }
    }
    // Cut an actual aperture. The scene camera sees the same world-space sky through
    // every pane, with no equirectangular pixels pasted onto a flat plane.
    double width=2.54,centre=.71,sill=.93;
    double left=centre-width*.5,right=centre+width*.5;
    finishBox(room,{(left-span)*.5,1.88,-3.05},{left+span,3.76,.12},wall,RoomFinish::Plaster);
    finishBox(room,{(right+span)*.5,1.88,-3.05},{span-right,3.76,.12},wall,RoomFinish::Plaster);
    finishBox(room,{centre,sill*.5,-3.05},{width,sill,.12},wall,RoomFinish::Plaster);
    finishBox(room,{centre,3.355,-3.05},{width,.81,.12},wall,RoomFinish::Plaster);
    finishBox(room,{0,4.76,-3.05},{2*span,2,.12},wall,RoomFinish::Plaster);
    box(room,{0,.1,-2.96},{2*span,.2,.09},trim);
    for(double side:{-1.,1.}){
        finishBox(room,{side*span,1.85,0},{.14,3.7,6},wall,RoomFinish::Plaster);
        box(room,{side*(span-.1),.1,0},{.1,.2,6},trim);
    }
    // Framed location stills above the headboard.
    for(int i=0;i<2;i++){
        double x=-2.81+i*1.16;
        box(room,{x,2.15,-2.94},{1.16,.9,.06},trim);
        box(room,{x,2.15,-2.9},{1.1,.84,.025},paper);
        auto print=node(room,[SCNPlane planeWithWidth:.98 height:.56],{x,2.15,-2.875},white);
        print.geometry.firstMaterial.diffuse.contents=surface(i?@"Downhill":@"Checkout");
    }
    auto soft=[SCNNode node];
    for(int side:{-1,1}){
        double x=centre+side*(width*.5+.075);
        Textile::curtain(soft,x-.165,x+.165,-2.595,3.045,.90,linen,accent);
        oval(room,{centre+side*1.62,3.06,-2.60},{.034,.034,.034},trim);
    }
    pipe3(room,{centre-1.62,3.06,-2.60},{centre+1.62,3.06,-2.60},.014,trim);
    for(double y:{sill,2.95})box(room,{centre,y,-2.83},{width+.19,.09,.17},trim);
    for(int i=-2;i<=2;i++)box(room,{centre+i*width*.25,(2.95+sill)*.5,-2.83},{.05,2.95-sill,.09},trim);
    for(int i=0;i<10;i++)box(room,{centre,2.9-i*.07,-2.72},{width,.035,.09},0xd1bfa3);
    // Narrow rental bed. The quilt and pillows are soft meshes, see Bedding.h.
    finishBox(room,{-2.46,.44,-2.62},{1.68,.88,.1},wood,RoomFinish::Oak,.03);
    finishBox(room,{-2.46,.13,-1.35},{1.58,.20,2.42},wood,RoomFinish::Oak,.03);
    finishBox(room,{-2.46,.29,-1.35},{1.55,.16,2.40},paper,RoomFinish::Linen,.05);
    box(room,{-.99,.36,-2.44},{.74,.72,.68},wood,.03);
    for(double y:{.24,.54})box(room,{-.99,y,-2.085},{.22,.035,.035},trim);
    {
        pipe3(room,{-.99,.7,-2.43},{-.99,1.26,-2.43},.035,trim);
        auto shade=node(room,[SCNCone coneWithTopRadius:.164 bottomRadius:.26 height:.32],{-.99,1.32,-2.43},0xfbd396);
        shade.geometry.firstMaterial.selfIllumination.contents=rgb(0xffbb68);
    }
    auto cylinder=[&](V pos,double radius,double height,int color){
        return node(room,[SCNCylinder cylinderWithRadius:radius height:height],pos,color);
    };
    auto plant=[&](V pos,double scale){
        cylinder(pos+V{0,.19*scale,0},.22*scale,.38*scale,linen);
        for(int i=0;i<15;i++){
            double a=i*2.4;
            auto leaf=oval(room,pos+V{.23*cos(a),.64+.043*i,.23*sin(a)}*scale,V{.104,.47,.067}*scale,i%2?0x426544:0x708951);
            leaf.eulerAngles=xyz({.82*sin(a),0,-.82*cos(a)});
        }
    };
    {
        // Peg rail, a pair of hanging towels and a checkerboard backsplash.
        box(room,{-3.43,1.86,.64},{.09,.11,1.86},wood);
        for(int i=0;i<5;i++){
            double z=.02+i*.32;
            pipe3(room,{-3.43,1.85,z},{-3.25,1.88,z},.026,trim);
            if(i==1||i==3){
                Textile::towel(soft,{-3.31,1.90,z},.86,i==1?linen:accent,i==1?accent:paper,i);
            }
        }
        for(int i=0;i<14;i++)for(int j=0;j<5;j++)box(room,{3.46,1.08+j*.183,-1.63+i*.194},
            {.03,.179,.19},(i+j)%2?0xd3c8b5:0xacc1b9);
        // The stove and sink share a galley with a fridge full of notices.
        box(room,{2.82,1.02,-2.32},{1.05,2.04,1.04},0xb9c2b7,.07);
        for(int i=0;i<2;i++){
            double y=i?1.71:.69;
            box(room,{2.82,y,-1.77},{1.,i?.59:1.37,.12},0xe4dfcb,.04);
            box(room,{2.44,y,-1.69},{.042,.31,.06},0x545759,.015);
        }
        for(int i=0;i<5;i++){
            V pos={2.66+i%2*.31,1.78-i*.24,-1.696};
            box(room,pos,{.21,.263,.009},i%2?0xf6c55b:paper).eulerAngles=xyz({0,0,.19*sin(i*4.)});
            for(int k=0;k<3;k++)box(room,pos+V{0,.04-.039*k,.007},{.13,.01,.003},0x958770);
            oval(room,pos+V{0,.103,.017},{.031,.031,.018},i%2?accent:0xba4337);
        }
        for(int i=0;i<5;i++){
            double z=-1.45+i*.69;
            box(room,{3.08,.455,z},{.84,.88,.67},accent,.02);
            box(room,{2.64,.69,z},{.05,.035,.22},0xdcb37e,.01);
            if(i<4)box(room,{3.24,2.22,z},{.51,.68,.66},0xcab795,.018);
        }
        box(room,{3.05,.94,-.07},{.93,.09,3.52},0xeee2c9,.022);
        box(room,{3.02,.99,-.89},{.64,.02,.86},0x48433f);
        for(double z:{-1.11,-.67}){
            cylinder({3.02,1.008,z},.185,.024,0x181d21);
            for(int i=0;i<4;i++)box(room,{3.02,1.054,z},{.36,.014,.016},0x0f1113).eulerAngles=xyz({0,i*M_PI_4,0});
            for(int i=0;i<4;i++)box(room,{3.02+.16*cos(i*M_PI_2),1.035,z+.16*sin(i*M_PI_2)},{.016,.04,.016},0x0f1113);
            // Gas knobs on the front rail.
            auto knob=cylinder({2.632,.845,z},.032,.05,0xe4dfcb);knob.eulerAngles=xyz({0,0,M_PI_2});
            box(room,{2.604,.86,z},{.008,.026,.007},0x8c2a1c);
        }
        box(room,{3.05,.99,.43},{.59,.025,.78},0x616e72,.01);
        pipe3(room,{3.38,1,.4},{3.38,1.36,.4},.029,0xaab1b0);
        pipe3(room,{3.38,1.36,.4},{3.12,1.36,.4},.029,0xaab1b0);
        for(int i=0;i<5;i++)cylinder({2.91,1.+i*.027,1.26},.21,.029,i%2?linen:paper);
        // Unpacked boxes and a stack of tapes at the foot of the bed.
        for(int i=0;i<3;i++){
            V pos={i==1?-2.19:-2.98,i==2?.78:.26,.91};
            box(room,pos,{.76,.52,.71},i==2?0x9e633d:0xb38354,.013);
            box(room,pos+V{0,0,.358},{.112,.52,.009},0xc99e6c);
            box(room,pos+V{0,.261,0},{.112,.009,.71},0xc99e6c);
            box(room,pos+V{.2,.055,.36},{.17,.09,.009},paper);
        }
        for(int i=0;i<5;i++)box(room,{-2.19,.544+i*.047,.91},{.34,.046,.19},i%2?0x333339:0xbe553a).eulerAngles=xyz({0,.22*i,0});
        plant({1.69,0,-2.43},.82);
    }
    auto set=room.flattenedClone;
    [set addChildNode:soft.flattenedClone];
    fourthWall(set);
    pane(set,{centre,(sill+2.95)*.5,-2.86},width,2.95-sill,.45);
    spill(set,{-.99,1.31,-2.966},1.49,2.07,0,.43);
    bedLamps[0].push_back({roomLight(set,{-.99,1.2,-2.08},0xffb669,275,3.7),275});
    roomShade(set,{-2.46,.004,-1.22},2.98,4.27);
    roomShade(set,{-2.55,.004,.93},2.62,1.62);
    roomShade(set,{3.1,.004,-.01},2.06,5.5);
    return set;
}
static void dressRoom(){
    int id=life.home?1:0;
    auto &set=suite[id];
    if(!set){
        set=id?hillsRoom():rental();
        set.position=xyz(roomOrigin());[neighborhood.rootNode addChildNode:set];
        beds[id].make(set);if(!id)hob.make(set);else pouf.make(set);
        V pos=id?V{-2.06,1.42,1.32}:V{3.21,1.84,-.43};
        if(id){
            pipe3(set,{-2.06,.03,1.32},pos,.018,0x9b7447);
            node(set,[SCNCylinder cylinderWithRadius:.21 height:.055],{-2.06,.049,1.32},0x443833);
            glow[id]=node(set,[SCNCone coneWithTopRadius:.19 bottomRadius:.28 height:.42],pos,0xd5c3a4);
        }else glow[id]=box(set,pos,{.38,.035,2.43},0xeadcc7);
        practical[id]=node(set,nil,pos+V{0,-.23,0},0);
        if(!id)spill(practical[id],{.22,-.11,0},2.56,.94,-M_PI_2,.35);
        roomLight(practical[id],{},id?0xffb25c:0xffdc9b,id?19:128,id?3.9:2.55);
    }
    practical[id].hidden=!district.lightOn;
    glow[id].geometry.firstMaterial.selfIllumination.contents=rgb(district.lightOn?0xffcf82:0);
}
// What just happened indoors: falling asleep pays out the nap, the stove answers back.
static void homeEvents(const District &was){
    auto &d=district;
    if(was.nap<1&&d.nap>=1&&d.resting){
        // One nap heals per take. Every one of them lasts until the light changes.
        int points=life.rest();life.sleep();
        NSString *slept=points?[NSString stringWithFormat:@"Slept off %d. Still on payroll.",points]:
            life.rested?@"One nap per take. Union rules.":@"Shoes stay on. It is a rental attitude.";
        NSString *woke=[NSString stringWithFormat:@"%02d:00, day %d.",life.plan.hour(),life.plan.day()];
        if(NSString *lost=Sheet::missed())tell(lost,[NSString stringWithFormat:@"%@   %@",woke,slept]);
        else tell(slept,[NSString stringWithFormat:@"%@   Next call %@.",woke,Sheet::when(life.plan.slot)]);
        restFade=motion.enabled?1:0;Sheet::phone(motion.enabled?1.9:.4,false);saveLife();
    }
    if(!was.simmering()&&d.simmering())notice=nil;
    if(was.burner==d.burner)return;
    notice=d.burner?@"Dinner for one. Fire extinguisher not included.":
        d.burnt?@"Dinner is now evidence.":was.simmering()?@"Soup served. No medical benefits.":@"Gas off. Dinner stays theoretical.";
}
static void drawHome(){
    bool bed=district.atBed(),lamp=district.atLight();
    int points=life.restPoints();
    overlay(0,0,1280,99,blackInk,.79);
    type(places[life.residence()],46,17,32,paper);
    type(life.home?@"DEED ON FILE":[NSString stringWithFormat:@"LEASE   /   %d TAKES LEFT",life.lease],47,61,17,0xffce64);
    type([NSString stringWithFormat:@"injury %d%%    /    care %@",life.injury,cash(life.cost())],1234,36,25,life.grounded()?0xff826a:paper,1);
    auto &plan=life.plan;
    type(Sheet::clockText(wallClock()),590,14,28,paper,.5,@"HelveticaNeue-Bold",false,430);
    if(plan.event>=0)type([NSString stringWithFormat:@"%@   /   %@   /   %@",Sheet::title(plan.event),Sheet::when(plan.slot),cash(plan.due())],590,59,18,plan.calling()?lime:0xc9c5b9,.5,@"HelveticaNeue-Bold",false,430);
    overlay(0,595,1280,125,blackInk,.87);
    auto &d=district;
    bool abed=d.errand==District::Bed,cooking=d.errand==District::Stove;
    NSString *line=d.outside()?d.lean>.5?@"Best view in town. The railing is not a stunt.":@"Fresh air. Billed separately.":abed?(d.nap>=1?(notice?:@"Out cold. For once, on purpose."):d.resting?@"Nobody yelled action. Enjoy it.":@"Five more minutes. Denied."):
        lamp?(notice?:life.home?@"Reading light. Books sold separately.":d.simmering()?@"The lid is trying to leave. Serve it.":d.burner?@"Heating up. So is the insurance.":@"One pot, one burner, no witnesses."):
        life.grounded()?@"Hospital first. The bed has no license.":
        notice?notice:life.rested?@"One nap per take. Union rules.":!life.injury?@"Nothing hurts. Suspicious.":
        bed?@"The stunt double gets the floor.":life.home?@"Bed on the right. Reading lamp on the left.":@"Bed on the left. Kitchen on the right.";
    // Say what the bed costs before anybody lies down on it.
    bool offered=!life.grounded()&&((bed&&!lamp&&d.errand==District::Idle)||(abed&&d.resting&&d.nap<1)),clash=offered&&plan.calling();
    if(clash&&!abed&&!notice)line=[NSString stringWithFormat:@"On call for %@. The bed objects.",Sheet::title(plan.event)];
    type(line,46,616,30,paper,0,@"HelveticaNeue-Bold",false,710);
    double foot=47;
    auto small=[&](NSString *s,int ink){type(s,foot,661,21,ink,0,@"HelveticaNeue-Bold",false,680);foot+=textWidth(s,21)+26;};
    if(points&&!lamp&&!(abed&&!d.resting))small([NSString stringWithFormat:@"Free rest   /   injury %d%% → %d%%",life.injury,life.injury-points],0xffce64);
    if(offered)small([NSString stringWithFormat:clash?@"Asleep until %02d:00, misses the call":@"Asleep until %02d:00",Schedule::closes(plan.shift())],clash?0xff826a:0xc9c5b9);
    else if(abed&&d.nap>=1&&detail())small(detail(),0xc9c5b9);
    std::vector<Hint> options={{@"street",padUI?@"B":@"ESC"}};
    if(d.errand==District::Idle&&!d.seated)options.push_back({@"walk",padUI?@"LS":@"WASD"});
    if(abed){if(d.resting&&restFade<=0)options.push_back({@"get up",padUI?@"A":@"SPACE"});}
    else if(lamp&&!cooking){
        options.push_back({life.home?d.seated?@"stand":@"sit":d.simmering()?@"serve":d.burner?@"gas off":@"cook",padUI?@"X":@"R"});
        options.push_back({d.lightOn?@"light off":@"light on",padUI?@"A":@"SPACE"});
    }else if(bed&&!life.grounded())options.push_back({points?@"rest":@"lie down",padUI?@"A":@"SPACE"});
    footer(options);
    blink();
}

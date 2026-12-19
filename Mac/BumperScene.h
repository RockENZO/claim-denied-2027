#include "../Unreal/Source/Claims/Bumper.h"
static bool bumper=false;
static Bumper matchCars;
static std::vector<Bumper> carTape;
static SCNScene *arena;
static SCNNode *boom,*dodgems[4],*drivers[4],*vents[24],*arenaSky,*ejected,*arenaKey;
static const Bumper& derby(){return replay?carTape[cursor]:matchCars;}
static void seatDriver(int i){
    Game seated;seated.phase=Game::Fall;
    auto &p=seated.body;
    p[0]={0,.61,.21};p[1]={0,.99,.12};p[2]={0,1.25,.07};
    for(int s=0;s<2;s++){
        double x=s?1:-1;
        p[3+s*2]={x*.26,.88,-.09};p[4+s*2]={x*.18,.91,-.34};
        p[7+s*2]={x*.17,.63,-.22};p[8+s*2]={x*.16,.28,-.46};
    }
    // Inertia: the upper body keeps going when the car is knocked from under it.
    auto &c=derby().cars[i];V f=c.nose(),side={-f.z,0,f.x};
    V toss={dot(c.sway,side),0,-dot(c.sway,f)};
    p[1]=p[1]+toss*.35;p[2]=p[2]+toss*.95;
    if(!i){
        // Torso and bent joints scale from the seat; hands stay on the wheel and feet on the pedals.
        seated.stature=derby().rider.stature;
        for(int k:{1,2,3,5,7,9})p[k]=p[0]+(p[k]-p[0])*seated.stature;
    }
    seated.time=derby().time;
    float hit=i?0:std::clamp(1.-(derby().time-derby().last)*2.8,0.,1.);
    animateRunner(seated,drivers[i],i?rivalFabric:fabric,nullptr,hit,(look+i)%4);
}
static void makeArena(){
    arena=[SCNScene scene];auto stage=arena.rootNode;
    boom=node(stage,nil,{},0);boom.camera=showLens();boom.camera.zNear=.1;boom.camera.zFar=175;
    arenaSky=[sky clone];[stage addChildNode:arenaSky];
    arena.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;
    arena.lightingEnvironment.intensity=.66;arena.fogStartDistance=29;arena.fogEndDistance=142;arena.fogColor=rgb(0xabb4bc);
    arenaKey=[keyLight clone];arenaKey.light=[keyLight.light copy];arenaKey.light.orthographicScale=24;
    [stage addChildNode:arenaKey];
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;
    fill.light.intensity=560;fill.light.color=rgb(0xb8cddd);
    auto deck=node(stage,[SCNPlane planeWithWidth:30 height:30],{},white);
    deck.eulerAngles=xyz({-M_PI_2,0,0});deck.geometry.firstMaterial=cement(6,6,0xcccccc);
    deck.geometry.firstMaterial.normal.intensity=.42;
    auto city=node(stage,nil,{},0);
    for(int k=-4;k<=4;k++){
        box(city,{k*3.,.002,0},{.018,.003,29.45},0x313132);
        box(city,{0,.002,k*3.},{29.45,.003,.018},0x313132);
    }
    for(int k=0;k<9;k++){
        auto track=node(stage,[SCNTorus torusWithRingRadius:2.4+.15*k pipeRadius:.043],{7*cos(k*1.4),.004,7*sin(k*1.4)},0x201d20);
        track.scale=xyz({1,.05,.86});track.castsShadow=NO;track.opacity=.26;
    }
    auto base=box(city,{0,-22.03,0},{30,44,30},white);
    repeatMap(base.geometry.firstMaterial.diffuse,surface(@"Brick"),10,16);
    box(city,{0,-44.1,0},{118,.2,118},0x414347);
    for(int j=0;j<4;j++){
        auto side=node(city,nil,{},0);side.eulerAngles=xyz({0,j*M_PI_2,0});
        box(side,{0,.01,14.76},{30,.02,.48},0xd2cab8);
        for(int k=-14;k<=14;k+=2)box(side,{double(k),.03,14.76},{.81,.015,.44},0x3a3831);
        for(int k=-5;k<=5;k++)box(side,{k*4.,-43.98,20},{2,.025,.14},0xece2c5);
        for(int k=-1;k<=1;k++){
            double top=5+((j+2)*(k+4)*7)%16;
            auto block=node(side,nil,{17.*k,0,46.+2*k},0);
            auto face=box(block,{0,(top-44)/2,0},{16,top+44,8},white);
            face.geometry.firstMaterial=cement(5,20,(j+k)%2?0xd8c8aa:0x8d8f94);
            for(int col=-3;col<=3;col++){
                box(block,{col*2.1,(top-46)*.5,-4.04},{1.41,top+41,.12},(j*7+k*3+col)%3?0x394452:0x4e5963);
                box(block,{col*2.1+.86,(top-44)*.5,-4.18},{.28,top+44,.38},0xb8ac96);
            }
            for(double y=top-1;y>-44;y-=3.33)box(block,{0,y,-4.16},{16,.82,.28},0xaca696);
        }
    }
    [stage addChildNode:city.flattenedClone];[city removeFromParentNode];
    for(int k=0;k<24;k++){
        auto n=vents[k]=node(stage,nil,Bumper::prop(k),0);
        box(n,{0,.29,0},{.73,.58,.73},0xa7a6a2,.04);
        for(int j=0;j<5;j++)box(n,{0,.1+.08*j,.37},{.6,.032,.024},0x373b40);
        pipe3(n,{0,.59,0},{0,.67,0},.27,0x424343);
    }
    ejected=node(stage,nil,{},0);
    int paint[]={0xf56a19,0x3984df,0xe24995,0x91ce31};
    for(int i=0;i<4;i++){
        auto car=dodgems[i]=node(stage,nil,{},0);
        auto rubber=node(car,[SCNTorus torusWithRingRadius:.914 pipeRadius:.202],{0,.247,0},0x171719);
        rubber.scale=xyz({.94,1,1.07});
        auto shell=oval(car,{0,.48,0},{.93,.36,1.05},paint[i]);
        shell.geometry.firstMaterial.lightingModelName=SCNLightingModelPhysicallyBased;
        shell.geometry.firstMaterial.metalness.contents=@.33;shell.geometry.firstMaterial.roughness.contents=@.25;
        oval(car,{0,.73,.13},{.53,.145,.60},0x23242b);
        box(car,{0,.88,.54},{.79,.64,.22},0x292832,.095);
        box(car,{0,.54,.98},{.48,.15,.05},0xa32514,.02);
        for(double x:{-.48,.48})oval(car,{x,.58,-.84},{.145,.077,.067},0xffe7aa);
        pipe3(car,{0,.66,-.36},{0,.92,-.34},.04,dark);
        node(car,[SCNTorus torusWithRingRadius:.195 pipeRadius:.025],{0,.92,-.34},dark).eulerAngles=xyz({1.21,0,0});
        pipe3(car,{.54,.6,.62},{.54,2.92,.62},.018,0x45464a);
        box(car,{.70,2.76,.62},{.32,.24,.024},paint[i]);
        drivers[i]=node(car,nil,{},0);seatDriver(i);
    }
}
static void syncArena(){
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    auto &b=derby();
    for(int i=0;i<4;i++){
        auto &c=b.cars[i];dodgems[i].position=xyz(c.p);
        // Heading, then the rock on the tyre, then the tip over the parapet about its own edge.
        auto tilt=[](V toward,double angle){
            return simd_quaternion(float(angle),simd_normalize(F3{float(toward.z),0,float(-toward.x)}));
        };
        auto turn=simd_quaternion(float(-c.yaw),F3{0,1,0});
        if(c.sway.len()>1e-4)turn=simd_mul(tilt(c.sway,c.sway.len()),turn);
        double lean=c.lean+c.leanRate*c.drop;
        if(std::abs(lean)>1e-4)turn=simd_mul(tilt(c.out,lean),turn);
        dodgems[i].simdOrientation=turn;
        static bool tossed[4];bool moving=c.sway.len()>.004;
        if(i&&(moving||tossed[i]))seatDriver(i);
        tossed[i]=moving;
        dodgems[i].hidden=c.drop>3;
    }
    for(int k=0;k<24;k++){
        auto &n=b.vent[k];
        vents[k].position=xyz(n.p);vents[k].hidden=n.p.y<-43;
        vents[k].eulerAngles=xyz({n.p.y<0?n.p.y*.35:0,n.spin,n.p.y<0?n.p.y*.21:0});
    }
    if(!b.bailed)seatDriver(0);
    drivers[0].hidden=b.bailed;ejected.hidden=!b.bailed;
    if(b.bailed)animateRunner(b.rider,ejected);
    V p=b.bailed?b.rider.body[0]:b.cars[0].p;
    V forward={sin(b.camYaw),0,-cos(b.camYaw)};
    double edge=std::clamp((std::max(std::abs(p.x),std::abs(p.z))-9)/6.,0.,1.);
    double lift=std::max(edge,std::min(1.,b.ending*2));
    V eye={p.x,4.3+lift*6.2,p.z};
    eye=eye-forward*(6.45-4.8*lift);
    // Swing out over the drop as the fall starts, and look past the rim while the car is balanced on it.
    double gone=b.fell()?std::min(1.,(b.bailed?-.5-p.y:b.cars[0].drop*6.)/2.5):0;gone=gone*gone*(3-2*gone);
    V chaseEye={std::clamp(1.07*p.x,-36.,36.),std::max(2.,p.y+9.),std::clamp(1.07*p.z,-36.,36.)};
    eye=eye+(chaseEye-eye)*gone;
    V jolt=b.bailed||!motion.enabled?V{}:b.cars[0].sway;
    eye=eye+jolt*.55;
    boom.position=xyz(eye);boom.camera.fieldOfView=55;
    V aim=p+forward*(2.9-2.7*lift);
    if(!b.bailed&&!b.fell())aim=aim+b.cars[0].out*std::min(1.6,b.cars[0].lean*3.2);
    if(b.fell()){aim.x=std::clamp(aim.x,-37.,37.);aim.z=std::clamp(aim.z,-37.,37.);}
    [boom lookAt:xyz(aim) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    arenaSky.position=boom.position;arenaKey.position=xyz({-12,12,-7});
    [SCNTransaction commit];
}
static Booth::Script::Moment ending(const Bumper &b){
    using S=Booth::Script;
    return b.fell()?S::RiotFell:b.won()?S::RiotWon:b.bailed?S::RiotBailed:S::RiotTime;
}
static void drawArena(){
    auto &b=derby();
    if(b.phase==Bumper::Done&&!replay){
        settlement(b.rider.worst,b.rider.impact,b.won()?@"last car standing":b.fell()?@"wrong floor":b.bailed?@"early exit":@"time's up",
             Booth::caption(ending(b)),
             @[@[@"rivals out",cash((3-b.rivals())*Bumper::rivalFee)],@[@"vent damage",cash(b.smashed()*Bumper::ventFee)],@[@"survivor",cash(b.won()?Bumper::survivorFee:0)]],
             cash(b.score()),life.forcedRestart?(life.coma&&!life.rescueOk?@"resuscitation failed   /   recasting":@"hospital transfer   /   short on cash"):
             life.coma?@"emergency admission":life.grounded()?(padUI?@"LB    hospital":@"TAB    hospital"):padUI?@"A   retry    Y   replay    B   events":@"SPACE   retry    P   replay    ESC   events");
        resultPortrait(b.won()?0:1);return;
    }
    clockBug(90-b.time,@"roof riot");
    objective(466,Finish,[NSString stringWithFormat:@"%d / 3 out",3-b.rivals()],!b.rivals());
    objective(672,Chain,[NSString stringWithFormat:@"%d / 24 vents",b.smashed()],b.smashed()==24);
    objective(880,Jump,b.cars[0].cooldown>0?@"charging":@"boost",b.cars[0].cooldown<=0);
    objective(1105,Money,cash(b.score()));
    meter(820,129,181,1-b.cars[0].cooldown/2.8);
    if(b.phase==Bumper::Ready)type(@"Last car on the roof wins.",640,162,36,paper,.5);
    if(b.phase==Bumper::Exit)type(b.won()?@"last car standing":b.fell()?@"going down":b.bailed?@"bail out":@"time's up",640,200,44,paper,.5);
    if(b.phase==Bumper::Driving&&b.cars[0].teeter())type(@"back away from the edge!",640,200,40,paper,.5);
    if(b.phase==Bumper::Driving&&b.time-b.last<.6)headshot(12,485,210,-5,std::max(0.,1.-(b.time-b.last)*1.7),b.time);
    if(!replay&&b.phase<=Bumper::Driving){
        prompt(@"bail out",padUI?@"RB":@"E",475);prompt(@"boost",padUI?@"X":@"F",519);
        prompt(@"reverse",padUI?@"LT":@"S",563);
        prompt(@"steer",padUI?@"LS":@"A D",607);
        prompt(b.phase==Bumper::Ready?@"start":@"accelerate",padUI?@"A":b.phase==Bumper::Ready?@"SPACE":@"W",651);
    }
}

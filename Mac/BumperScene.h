#include "../Unreal/Source/Claims/Bumper.h"
#include "Dodgem.h"
static bool bumper=false;
static Bumper matchCars;
static std::vector<Bumper> carTape;
static SCNScene *arena;
static SCNNode *boom,*dodgems[4],*drivers[4],*vents[24],*arenaSky,*ejected,*arenaKey;
static const Bumper& derby(){return replay?carTape[cursor]:matchCars;}
static void seatDriver(int i){
    // Inertia: the upper body keeps going when the car is knocked from under it.
    auto &c=derby().cars[i];V f=c.nose(),side={-f.z,0,f.x};
    V toss={dot(c.sway,side),0,-dot(c.sway,f)};
    int who=(look+i)%4;double size=i?1:derby().rider.stature;float girth=i?0:bulk;
    const double now=derby().time+derby().ending;   // the event's clock stops at the edge, the face must not
    float hit=i?0:std::max(std::clamp(1.-(now-derby().last)*1.7,0.,1.),std::min(1.,c.drop*3));   // the last one: over the edge, still in the seat
    auto &seat=Dodgem::seats[i];
    auto sit=[&](V toss){
        Game seated=Dodgem::pose(size,seat.hip,seat.lift,toss);seated.time=now;
        V shoe{0,-.085,-.126};   // heel down, sole on the pedal
        held.on=true;held.under=[](F3 p){return Dodgem::under({p.x,p.y,p.z});};
        for(int s=0;s<2;s++)extra.hold[s]=onRim(s,Dodgem::hub,Dodgem::rake,Dodgem::rimRadius,s?1.255:-1.255);
        animateRunner(seated,drivers[i],i?rivalFabric:fabric,&shoe,hit,who);held={};extra.grab(0,0);
    };
    if(seat.who!=who||seat.girth!=girth||seat.size!=size){
        seat.who=who;seat.girth=girth;seat.size=size;
        // Slide the seat for the legs, then pack it out to this body's own back and thighs.
        double leg=.70*size,drop=(.39+.09*size-.094*size)-(Dodgem::floorY+.149*size);
        seat.hip=-.42+std::sqrt(leg*leg-drop*drop);
        seat.lift=0;
        for(int pass=0;pass<4;pass++){
            sit({});double back=-1,low=9;
            auto src=[drivers[i].geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
            auto at=(const char*)src.data.bytes+src.dataOffset;
            for(NSInteger k=0;k<src.vectorCount;k++){
                auto p=(const float*)(at+k*src.dataStride);
                if(std::abs(p[0])<.27&&p[1]>.44&&p[1]<1.04)back=std::max(back,p[2]-(p[1]-.76)*std::tan(Dodgem::recline));
                if(std::abs(p[0])<.27&&p[2]>seat.hip-.22)low=std::min(low,double(p[1]));
            }
            seat.back=back-.008;seat.top=low+.02;   // upholstery gives this much
            // Long coats hang lower than hips: keep a pad's thickness between them and the floor pan.
            double thin=Dodgem::floorY+.06-low;if(thin>.001)seat.lift+=thin;
            if(seat.back<=Dodgem::backMax&&thin<=.001)break;
            if(seat.back>Dodgem::backMax)seat.hip-=seat.back-Dodgem::backMax+.004;   // a rucksack needs the room, so its owner perches forward
        }
        auto rest=(SCNBox*)seat.rest.geometry,pad=(SCNBox*)seat.cushion.geometry;
        rest.length=std::max(.06,.715-seat.back);
        seat.rest.position=xyz({0,.76-rest.length/2*std::sin(Dodgem::recline),seat.back+rest.length/2*std::cos(Dodgem::recline)});
        pad.height=seat.top-Dodgem::floorY;pad.length=seat.back+.02-(seat.hip-.24);
        seat.cushion.position=xyz({0,(seat.top+Dodgem::floorY)/2,seat.hip-.24+pad.length/2});
    }
    sit(toss);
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
    [stage addChildNode:fused(city)];[city removeFromParentNode];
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
        static NSString *names[]={@"MY\nFAULT",@"NOT\nMINE",@"SUE\nME",@"UN\nINSURED"};
        Dodgem::build(car,i,paint[i],names[i]);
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
        Dodgem::spark(i,std::clamp((c.cooldown-(i?3.45:2.25))/.35,0.,1.),b.time);
    }
    for(int k=0;k<24;k++){
        auto &n=b.vent[k];
        vents[k].position=xyz(n.p);vents[k].hidden=n.p.y<-43;
        vents[k].eulerAngles=xyz({n.p.y<0?n.p.y*.35:0,n.spin,n.p.y<0?n.p.y*.21:0});
    }
    if(!b.bailed)seatDriver(0);
    drivers[0].hidden=b.bailed;ejected.hidden=!b.bailed;
    if(b.bailed){
        // Out of the seat this body was fitted to: its joints ease into the climb instead of being swapped for it.
        auto rider=b.rider;auto &c=b.cars[0];rider.time=b.time+b.ending;double keep=1-Game::ease(b.ending/(Bumper::climbTime*.9));
        static Stance sat;
        // Soles stay on the floor pan until they leave it.
        double stand=1-Game::ease((b.ending-.18)/.12);
        if(keep>0){
            V f=c.nose(),side={-f.z,0,f.x},toss={dot(c.sway,side),0,-dot(c.sway,f)};double size=rider.stature;auto &seat=Dodgem::seats[0];
            auto fitted=Dodgem::pose(size,seat.hip,seat.lift,toss);auto plain=Bumper::seated(size);
            sat=Stance::between(float(size),[&]{seatDriver(0);},[&]{
                V shoe{0,-.115,-.1};extra.limp=0;extra.whole=true;held.on=stand>0;held.weight=float(stand);held.under=[](F3 p){return Dodgem::under({p.x,p.y,p.z});};
                animateRunner(fitted,ejected,fabric,stand>0?&shoe:nullptr);held={};
            });
            for(int i=0;i<11;i++)rider.body[i]=rider.body[i]+c.turned(fitted.body[i]-plain[i])*keep;
            extra.from=&sat;extra.keep=float(keep);extra.grab(0,float(std::max(0.,keep*2-1)));
        }
        extra.limp=float(Game::ease((b.ending-.2)/.3));extra.whole=true;
        V shoe=c.turned({0,-.115,-.1});
        if(stand>0){
            auto inside=simd_inverse(dodgems[0].simdTransform);
            held.on=true;held.weight=float(stand);held.up=point(c.turned({0,1,0}));
            held.under=[inside](F3 p){auto q=simd_mul(inside,simd_make_float4(p,1));return Dodgem::under({q.x,q.y,q.z});};
        }
        // Under the roof but just inside its edge, the way out is sideways: a hand hanging past the edge must not be
        // thrown up on to the roof the moment it swings back under it.
        extra.ground=[](F3 p){float in=float(Bumper::edge)-std::max(std::abs(p.x),std::abs(p.z));if(in<=0)return -99.f;
            // Further down there is only wall beside it, and nothing to be lifted on to.
            const float down=-p.y,near=std::clamp((.5f-down)/.3f,0.f,1.f);return down<=0?down:std::min(down,in*1.5f)*near*near*(3-2*near);};
        animateRunner(rider,ejected,fabric,stand>0?&shoe:nullptr,std::min(1.,b.ending*3));held={};extra.ground=nullptr;extra.grab(0,0);extra.from=nullptr;extra.keep=0;extra.limp=-1;extra.whole=false;
    }
    double leave=b.bailed?Game::ease(b.ending/.45):0;
    V p=b.cars[0].p*(1-leave)+b.rider.body[0]*leave;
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
    Cutaway::film(boom,arena.rootNode,b.bailed?ejected:drivers[0]);
    arenaSky.position=boom.position;arenaKey.position=xyz({-12,12,-7});nightFollow(p,forward);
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
             cash(b.score()));
        Sheet::standing(Sheet::Riot);
        resultPortrait(b.won()?0:1);return;
    }
    clockBug(90-b.time,@"roof riot");
    objective(tileX(0,3),Finish,[NSString stringWithFormat:@"%d/3 out",3-b.rivals()],!b.rivals(),true);
    objective(tileX(1,3),Chain,[NSString stringWithFormat:@"%d/24 vents",b.smashed()],b.smashed()==24);
    bool charged=b.cars[0].cooldown<=0;
    objective(tileX(2,3),Jump,charged?@"boost":@"");
    if(!charged)meter(tileX(2,3)-12,96,80,1-b.cars[0].cooldown/2.8);
    earnings(b.score());
    if(b.phase==Bumper::Ready)banner(@"last car on the roof wins");
    if(b.phase==Bumper::Exit)banner(b.won()?@"last car standing":b.fell()?@"going down":b.bailed?@"bail out":@"time's up");
    if(b.phase==Bumper::Driving&&b.cars[0].teeter())banner(@"back away from the edge!",nil,redInk);
    if(b.phase==Bumper::Driving&&b.time-b.last<.6)headshot(12,485,210,-5,std::max(0.,1.-(b.time-b.last)*1.7),b.time,-1,b.time-b.last);
    if(!replay&&b.phase<=Bumper::Driving){
        bool ready=b.phase==Bumper::Ready;
        controls({{@"bail out",padUI?@"RB":@"E"},{@"boost",padUI?@"X":@"F",charged?paper:0x9a978f},{@"reverse",padUI?@"LT":@"S"},{@"steer",padUI?@"LS":@"A D"},
                  {ready?@"start":@"accelerate",padUI?@"A":ready?@"SPACE":@"W"}});
    }
}

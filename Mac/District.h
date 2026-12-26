// A continuous street with four independently accessible lots.
static SCNScene *neighborhood;
static SCNNode *townFill;
static SCNNode *localCamera,*resident,*ride,*panorama,*townSun,*footShadow;
static NSArray *places=@[@"Mercy Hospital",@"Repo Motors",@"Sunset Flats",@"The Hills Villa"];
static NSArray *benefits=@[@"Clear all injuries",@"Own a sedan   /   drive anywhere on this road",
                           @"Recover 6 per take for 6 takes",@"Recover 12 per take forever. Replaces rental."];
static int colors[]={0xae1733,0xc86b20,0x196663,0x403058};
#include "Night.h"
#include "Home.h"
#include "Passersby.h"
static void makeTown(){
    neighborhood=[SCNScene scene];auto stage=neighborhood.rootNode;
    localCamera=node(stage,nil,{},0);localCamera.camera=showLens();localCamera.camera.zFar=190;
    panorama=[sky clone];nightSky(panorama);unmirrored(panorama,true);[stage addChildNode:panorama];
    neighborhood.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;
    neighborhood.fogColor=rgb(0xd8c5ae);neighborhood.fogStartDistance=40;neighborhood.fogEndDistance=120;
    townSun=[keyLight clone];townSun.light=[keyLight.light copy];[stage addChildNode:townSun];
    auto fill=townFill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=690;
    auto square=node(stage,nil,{},0);
    lateLights=node(stage,nil,{},0);auto lit=[SCNNode node];
    auto road=node(stage,[SCNPlane planeWithWidth:11 height:202],{0,0,-75},white);
    road.eulerAngles=xyz({-M_PI_2,0,0});
    auto asphalt=[SCNMaterial material];
    repeatMap(asphalt.diffuse,surface(@"asphalt_02_diff_1k"),2,37);
    repeatMap(asphalt.normal,surface(@"asphalt_02_nor_gl_1k"),2,37);
    road.geometry.firstMaterial=asphalt;
    auto tree=[SCNNode node];
    prop(tree,@"Tree0",skin(@"tree_small_02_branch_diff_1k"));
    prop(tree,@"Tree1",skin(@"tree_small_02_leaves_diff_1k",nil,@"tree_small_02_opacity"));
    prop(tree,@"Tree2",skin(@"tree_small_02_diff_1k"));
    for(int side:{-1,1}){
        auto curb=box(square,{side*16.,-.04,-75},{21,.2,202},white);
        curb.geometry.firstMaterial=cement(10,82,0xdddad0);
        box(square,{side*5.3,.008,-75},{.1,.01,202},paper);
        for(int j=0;j<47;j++)box(square,{side*.085,.008,14.-j*4},{.07,.01,2.5},0xf5cb66);
        for(int j=-1;j<10;j++){
            double z=-14.-18*j;
            bool poi=j>=0&&j<=6&&j%2==0&&side==(j%4?1:-1);
            if(!poi&&j>=0&&j%3==0){
                bungalow(stage,{side*17.3,.065,z},-side*M_PI_2,j);
                litHouse({side*17.3,.065,z},-side*M_PI_2,j);
                box(square,{side*13.,.086,z},{7.,.06,1.55},0xc5bdb2);
                continue;
            }
            int i=poi?j/2:0;
            double height=poi?(i==0?13:i==1?4:i==2?17:6.6):5+(j+3)*7%10;
            auto block=node(square,nil,{side*12.,0,z},0);
            auto wall=box(block,{side*5.,height*.5,0},{10,height,15},white);
            wall.geometry.firstMaterial=cement(4,height/2,poi?0xfff6e2:0xaca49a);
            if(!poi&&j%2)repeatMap(wall.geometry.firstMaterial.diffuse,surface(@"Brick"),5,height/3);
            for(int f=0;f*3+2<height;f++){
                for(int k=-2;k<=2;k++){
                    box(block,{0,1.59+3*f,k*2.86},{.14,2.24,2.48},(j+k+f)%9?0x304454:0xb3875e);
                    box(block,{0,1.59+3*f,k*2.86},{.19,2.24,.065},0x777674);
                    litWindow(lit,{side*11.92,1.59+3*f,z+k*2.86},2.36,2.12,-side*M_PI_2,(j+20)*64+f*8+k+2+(side>0?4096:0));
                }
                box(block,{0,3.04+3*f,0},{poi&&i==3?3.:.72,.23,15.5},0xc2b8ad);
            }
            if(poi){
                box(block,{-side*.9,3.13,0},{2.2,.38,13.2},colors[i]);
                for(double dz:{-5.6,5.6})box(block,{-side*.94,1.5,dz},{.18,3,.18},paper);
                auto sign=[NSImage imageWithSize:NSMakeSize(768,144) flipped:YES drawingHandler:^BOOL(NSRect rect){
                    panel(0,0,768,144,colors[i]);
                    type([places[i] uppercaseString],384,21,76,paper,.5,@"Impact",false,711);
                    return YES;
                }];
                auto board=node(block,[SCNPlane planeWithWidth:7.68 height:1.44],{-side*2.04,3.59,0},white);
                board.geometry.firstMaterial.diffuse.contents=sign;
                board.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;
                board.eulerAngles=xyz({0,-side*M_PI_2,0});
                signGlow(lit,side,z,colors[i],i==0);
                if(i==0){
                    box(block,{0,6,0},{.5,3,.94},redInk);
                    box(block,{0,6,0},{.51,.94,3},redInk);
                }
                if(i==1)for(int k:{-1,1}){
                    auto showroom=motor(stage,k>0?Wagon:SedanA,k>0?0xa32215:0x184275);
                    showroom.position=xyz({9,.06,z+3.*k});showroom.eulerAngles=xyz({0,-.6,0});
                }
                if(i==3){
                    for(int j=-5;j<=5;j++)box(block,{-side*1.34,3.76,1.35*j},{.055,1.06,.055},0x473528);
                    box(block,{-side*1.34,4.31,0},{.1,.09,14.5},0x473528);
                    for(double dz:{-6.,6.}){
                        box(block,{-side*2.,.39,dz},{1.2,.74,2.8},0xe4dcc7);
                        oval(block,{-side*2.,.97,dz},{.6,.5,1.32},0x496333);
                    }
                    box(block,{side*4.,6.65,0},{11,.3,16},0x514136);
                    for(double dz:{-6.,6.})box(block,{-side*.96,4.8,dz},{.4,3.6,.4},paper);
                }
            }
            auto t=[tree clone];[stage addChildNode:t];t.position=xyz({side*11.55,.03,z+8});
            t.eulerAngles=xyz({0,2.34*j,0});double s=.81+.21*cos(j);t.scale=xyz({s,s,s});
        }
    }
    for(int i=0;i<4;i++)for(int k=-5;k<=5;k++)
        box(square,{k*.92,.01,-Career::blocks[i]-4},{.48,.009,2.6},0xd3d1c5);
    lampPosts(square,lit);
    [stage addChildNode:square.flattenedClone];[square removeFromParentNode];
    [lateLights addChildNode:lit.flattenedClone];
    curbLamp=roomLight(stage,{},0xffb765,0,9);
    resident=node(stage,nil,{},0);
    footShadow=node(stage,nil,{},0);
    for(int s=0;s<2;s++)roomShade(node(footShadow,nil,{},0),{0,0,0},.24,.46);
    ride=motor(stage,SedanB,0x255289,true);headlamps(ride);
    makePassers(stage);
}
// Scans differ in how much cloth, rucksack or glove sits between bone and surface. Pose each performer once
// against the pouf and the railing, read the skin back, and keep the correction.
constexpr float gathered=.026f;   // trouser cloth that gathers on the rug under a bent knee
static_assert(railRadius==float(District::railR));
struct Fit {int cast=-1;uint32_t salt=0;double settle=0,inset=0,belly=0;V grip[2];};
static Fit fit;
static void fitBody(const Claims::Performer &who){
    if(fit.cast==life.cast&&fit.salt==life.salt)return;
    fit={life.cast,life.salt};
    Rest rest;rest.wear(who);Game w;w.phase=Game::Fall;w.stature=who.stature();
    auto pose=[&](double y){
        for(int i=0;i<11;i++)w.body[i]=rest.body[i]+V{0,0,Rest::standing};
        w.side=rest.side;extra.flat[0]=extra.flat[1]=1;held.on=held.pavement=true;
        held.under=[y](F3 q){return y-q.y;};extra.firm=true;extra.rug=[y](F3 q){return float(q.y-y+.0015);};extra.planted[0]=extra.planted[1]=1;
        animateRunner(w,resident,fabric);held={};extra.firm=false;extra.flat[0]=extra.flat[1]=extra.planted[0]=extra.planted[1]=0;extra.rug=nullptr;
    };
    // Somebody whose shoes would hang in the air moves forward and perches on the edge.
    fit.inset=rest.inset();
    double flat=0;
    for(int i=-1;i<16;i++){
        rest.settle=fit.settle;rest.perch(i<0?0:1,Pouf::top,fit.inset);extra.hem=gathered;pose(.0015);extra.hem=0;
        double hang=-1;
        for(int j:{3,4,7,8})hang=std::max(hang,double(Stance::joint(j,who.stature()).y));
        if(i<0){flat=hang;continue;}   // how high these soles carry the foot when standing
        double sink=Pouf::deepest(resident)-Pouf::give(who.mass);
        fit.settle=std::clamp(fit.settle+sink,-.14,.08);
        if(i<3)continue;
        hang-=flat;
        if(hang<.003&&std::abs(sink)<.004)break;
        if(hang>=.003)fit.inset-=std::clamp(hang*.5,.003,.03);
    }
    // The wrists follow from the shape of the scanned hands. A big stomach stops two centimetres short of the rail.
    constexpr double far=.34;
    int hands=independent(look)?look:-1;
    for(int side=0;side<2;side++){F3 w=railWrist(palmOf(hands,side),side,who.stature());fit.grip[side]={w.x,w.y,w.z};}
    for(int i=0;i<4;i++){
        rest.grip[0]=fit.grip[0];rest.grip[1]=fit.grip[1];rest.belly=fit.belly;
        rest.railing(1,District::railY-District::deck,far);extra.grab(1,1);pose(.0015);extra.grab(0,0);
        auto src=[resident.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
        auto bytes=(const char*)src.data.bytes+src.dataOffset;double front=9;
        for(NSInteger k=0;k<src.vectorCount;k++){
            float q[3];memcpy(q,bytes+k*src.dataStride,12);
            if(std::abs(q[0])<.17&&std::abs(q[1]-District::railY)<.06)front=std::min(front,double(q[2]));
        }
        if(front<9)fit.belly=std::clamp(fit.belly-(front+far-.044),0.,.16);
    }
}
static void syncTown(){
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    auto &d=district;
    // Whoever is asleep misses the light changing, and so does the camera.
    if(!(motion.enabled&&restFade>.76))stageClock=life.plan.clock;
    V p={d.x,std::abs(d.x)>5.5?.06:0.,-d.distance};
    if(d.indoors){
        dressRoom();p=roomOrigin()+V{d.roomX,d.floorY(),d.roomZ};
    }
    for(int i=0;i<2;i++)if(suite[i])suite[i].hidden=!d.indoors||i!=int(life.home);
    resident.hidden=footShadow.hidden=d.driving;ride.hidden=!d.driving;
    if(d.driving){
        ride.position=xyz(p);ride.eulerAngles=xyz({0,d.heading,0});
        spinWheels(ride,d.travel/trim(SedanB).radius);
    }else{
        Game walker;walker.phase=Game::Fall;
        // Walk indoors, run between the lots. Both are the scan's own takes, driven by the ground covered.
        auto who=life.performer();
        double gait=Game::ease(d.strideBlend),size=who.stature();
        const auto &take=d.indoors?Gait::walk:Gait::run;
        const double reach=d.indoors?1:Gait::jog;
        double cycle=d.travel/((d.indoors?Gait::walkStride:Gait::jog*Gait::runStride)*size);
        for(int i=0;i<11;i++)walker.body[i]=pose[i]-V{0,0,1.26};
        walker.body[1]={0,1.31,-.025};walker.body[2]={0,1.57,-.04};
        for(int s=0;s<2;s++){
            double sign=s?1:-1;
            walker.body[3+2*s]={sign*.245,1.12,0};walker.body[4+2*s]={sign*.245,.88,-.1};
            walker.body[7+2*s]={sign*.12,.51,-.09};walker.body[8+2*s]={sign*.13,.15,0};
        }
        if(motion.enabled&&gait<1){
            // Standing about: breathe, and let the weight wander from one hip to the other.
            double still=(1-gait)*Game::ease(d.idle),breath=sin(d.idle*1.75),shift=sin(d.idle*.47)*.022*still;
            walker.body[0].x+=shift;walker.body[1].x+=shift*.35;walker.body[2].x+=shift*.2;
            walker.body[1].z+=.006*still*breath;walker.body[2].z-=.004*still*breath;
            for(int k:{3,5}){walker.body[k].y+=.005*still*breath;walker.body[k+1].z+=.008*still*sin(d.idle*.8+k);}
        }
        if(gait>0){
            auto to=[&](V &p,int j,bool r){p=p*(1-gait)+Gait::joint(take,j,r,cycle)*gait;};
            for(int j=0;j<3;j++)to(walker.body[j],j,false);
            for(int s=0;s<2;s++){
                to(walker.body[3+2*s],Gait::Elbow,s);to(walker.body[4+2*s],Gait::Wrist,s);
                auto step=[&](V &p,int j){p=p*(1-gait)+Gait::leg(take,j,s,cycle,reach)*gait;};
                step(walker.body[7+2*s],Gait::Knee);step(walker.body[8+2*s],Gait::Ankle);
                V toe=Gait::leg(take,Gait::Toe,s,cycle,reach);
                extra.ball[s]=(V{(s?.13:-.13),.035,-.1}*(1-gait)+toe*gait)*size;
            }
            extra.stride=float(gait);
        }
        walker.stature=size;
        walker.time=d.travel/2.45+d.idle;
        if(d.villaRoom&&d.indoors)fitBody(who);
        // Standing still, both soles rest on whatever floor this is.
        // p and facing are read when the figure is drawn, after the pose below has had its say.
        double facing=d.heading;
        if(d.indoors){
            extra.flat[0]=extra.flat[1]=float(1-gait);held.on=held.pavement=true;
            extra.rug=[&](F3 q){
                double c=cos(facing),s=sin(facing),x=p.x+q.x*c+q.z*s,z=p.z-roomOrigin().z-q.x*s+q.z*c;
                return float(p.y+q.y-District::ground(d.villaRoom,x,z));
            };
            held.under=[&](F3 q){return .0015-extra.rug(q);};
        }
        bool abed=d.indoors&&d.errand==District::Bed&&d.nap>0,atStove=d.indoors&&d.errand==District::Stove&&d.reach>0;
        // Poses fitted to furniture keep the back they were measured with.
        extra.firm=d.indoors&&(d.seat>0||d.lean>0||abed||atStove);
        if(d.indoors&&d.seat>0){
            // Hips on the pouf, shoes on the rug in front of it, whatever the leg length.
            Rest rest;rest.wear(who);rest.settle=fit.settle;
            double blend=Game::ease(d.approach()*5);
            rest.perch(d.lower(),Pouf::top,fit.inset,motion.enabled&&d.seated?.012*sin(d.seatTime*1.89):0);
            walker.time+=d.seatTime;
            for(int i=0;i<11;i++)walker.body[i]=walker.body[i]*(walker.stature*(1-blend))+(rest.body[i]+V{0,0,Rest::standing})*blend;
            walker.side=rest.side;extra.flat[0]=extra.flat[1]=1;
            facing=d.chairYaw(d.approach());
            V base=d.chairPath(d.approach());p=roomOrigin()+base;
            for(int leg=0;leg<2;leg++){
                V delta=d.chairFoot(leg,walker.stature)-base;
                V foot={delta.x*cos(facing)-delta.z*sin(facing),delta.y,delta.x*sin(facing)+delta.z*cos(facing)};
                V &ankle=walker.body[8+2*leg];
                walker.body[7+2*leg]=walker.body[7+2*leg]+(foot-ankle)*.5;ankle=foot;
                extra.toe[leg]=float(d.chairToe(leg)-facing);
            }
            extra.hem=gathered;extra.planted[0]=extra.planted[1]=float(blend);
        }else if(d.indoors&&d.lean>0){
            Rest rest;rest.wear(who);rest.grip[0]=fit.grip[0];rest.grip[1]=fit.grip[1];rest.belly=fit.belly;
            rest.railing(d.lean,District::railY-p.y,d.roomZ-District::rail,motion.enabled?.008*sin(d.leanTime*1.6):0);
            double blend=Game::ease(d.lean*4);
            for(int i=0;i<11;i++)walker.body[i]=walker.body[i]*(walker.stature*(1-blend))+(rest.body[i]+V{0,0,Rest::standing})*blend;
            walker.side=rest.side;
            extra.grab(float(Game::ease(d.lean/.8)),float(Game::ease((d.lean-.45)/.55)));
            facing=std::remainder(facing,2*M_PI)*(1-Game::ease(d.lean));
        }else if(abed||atStove){
            Rest rest;rest.wear(who);if(abed&&d.villaRoom)rest.ground=District::bedRug;
            double blend=Game::ease(abed?d.nap*12:d.reach*4);
            V shift={0,0,atStove?Rest::standing:0};
            if(abed){
                rest.recline(d.nap,d.bedDepth(),motion.enabled?.010*sin(d.asleep*1.7):0);
                // Eyes shut once the head is down.
                if(d.nap>.93)walker.time=1.8+3.2-look*.49;
                p=roomOrigin()+V{d.bedX(),0,d.bedZ()};
                for(auto &q:walker.body)q.y+=d.floorY()/walker.stature;
            }else rest.reach(d.reach,{.12,.845,-Rest::standing-(2.60-District::stoveX)});
            for(int i=0;i<11;i++)walker.body[i]=(walker.body[i]*walker.stature+V{0,0,abed?-Rest::standing:0})*(1-blend)+(rest.body[i]+shift)*blend;
            walker.side=rest.side;
            float level=abed?float(Game::ease((.46-d.nap)/.14)):1.f;
            extra.flat[0]=extra.flat[1]=level;
            if(abed){extra.hem=gathered*level*float(blend);extra.planted[0]=extra.planted[1]=level*float(blend);}
        }else for(auto &q:walker.body)q=q*walker.stature;
        animateRunner(walker,resident,fabric);
        extra.flat[0]=extra.flat[1]=extra.toe[0]=extra.toe[1]=extra.stride=extra.hem=extra.planted[0]=extra.planted[1]=0;extra.rug=nullptr;extra.grab(0,0);extra.firm=false;held={};
        if(d.indoors){
            int id=life.home;
            beds[id].press(resident,abed?d.nap:0,id?d.bedX()-2.95:-.12-d.bedZ());
            if(!id)hob.sync(d);else pouf.press(resident,d.lower());
            // Lamps go down for the night, and for anybody standing right beside one.
            for(auto &l:bedLamps[id]){
                double far=std::hypot(d.roomX-l.first.position.x,d.roomZ-l.first.position.z);
                double dim=std::max(abed?Game::ease(d.nap*5):0,Game::ease((1.7-far)/.9));
                l.first.light.intensity=l.second*(1-.965*dim);
            }
        }
        resident.position=xyz(p);resident.eulerAngles=xyz({0,facing,0});
        // One soft contact shadow under each shoe, thinning as it lifts.
        for(int s=0;s<2;s++){
            F3 q=(Stance::joint(3+4*s,float(size))*.35f+Stance::joint(4+4*s,float(size))*.65f),way=Stance::joint(4+4*s,float(size))-Stance::joint(3+4*s,float(size));
            double c=cos(facing),n=sin(facing),x=p.x+q.x*c+q.z*n,z=p.z-q.x*n+q.z*c;
            double under=d.indoors?District::ground(d.villaRoom,x,z-roomOrigin().z):p.y,gap=std::max(0.,p.y+q.y-under-.10*size);
            auto mark=footShadow.childNodes[s];mark.position=xyz({x,under+.004,z});
            mark.eulerAngles=xyz({0,std::atan2(double(way.x),double(way.z))+facing,0});
            mark.scale=xyz({1+2*gap,1,1+2*gap});mark.opacity=.85/(1+gap*14);
        }
        if(abed||d.outside())footShadow.hidden=YES;
        static bool beyond=false;
        if(beyond!=d.outside()){beyond=d.outside();unmirrored(resident,beyond);}
    }
    V eye={p.x*.57,d.driving?5.8:3.45,p.z+(d.driving?10.5:6.7)};
    localCamera.camera.screenSpaceAmbientOcclusionBias=.025;localCamera.position=xyz(eye);localCamera.camera.fieldOfView=55;
    [localCamera lookAt:xyz({p.x*.86,1,p.z-3.1})];
    int location=d.nearby();
    if(confirmBuy&&location>=0){
        double side=location%2?1:-1,z=-Career::blocks[location];
        eye={side*1.2,2.3,z+5.6};
        localCamera.position=xyz(eye);
        [localCamera lookAt:xyz({side*11,3.4,z}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    }
    double glazed=0;   // how much of the view is glass
    if(d.indoors){
        eye=roomOrigin()+V{(motion.enabled?.14*d.roomX:0)+(life.home?-1.52:-.28),life.home?2.78:2.12,life.home?7.44:6.2};
        double lean=motion.enabled?Game::ease(d.seat):0;
        eye=eye*(1-lean)+(roomOrigin()+V{-2.87,1.65,5.65})*lean;
        V focus=V{0,life.home?.76:.91,-.65}*(1-lean)+V{-1.69,.72,1.86}*lean;
        // Follow into the aisle beyond the bed.
        double aisle=life.home?1.1*std::max(0.,d.roomX-2.1):0;
        eye.x+=aisle;focus.x+=aisle;
        // Step up to the glass, then through the open bay.
        if(d.villaRoom){
            double out=Game::ease((-2.2-d.roomZ)/1.9);
            eye=eye*(1-out)+(roomOrigin()+V{std::clamp(.8*d.roomX-.45,-2.6,1.4),1.92,-1.05})*out;
            focus=focus*(1-out)+V{d.roomX,.90,d.roomZ-.7}*out;
            glazed=out;
        }
        // Move in for the bed and the stove.
        if(d.errand!=District::Idle){
            bool abed=d.errand==District::Bed;double t=abed?d.nap*1.7:d.reach;
            t=motion.enabled?Game::ease(t):t>0;
            V near=abed?life.home?V{1.95,1.95,4.55}:V{.35,1.85,1.75}:V{.55,1.75,1.75};
            V aim=abed?life.home?V{4.05,.62,.55}:V{-1.95,.62,-1.25}:V{2.55,1.02,-.62};
            double k=abed?1:.62;
            eye=eye*(1-k*t)+(roomOrigin()+near)*(k*t);focus=focus*(1-k*t)+aim*(k*t);
        }
        // At the outdoor bias, creased cloth and anything behind a mirror pane shade themselves black.
        localCamera.camera.screenSpaceAmbientOcclusionBias=.07+.05*glazed;
        localCamera.position=xyz(eye);localCamera.camera.fieldOfView=life.home?46:44;
        [localCamera lookAt:xyz(roomOrigin()+focus) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    }
    panorama.scale=d.indoors?xyz({-.31,.31,.31}):sky.scale;
    panorama.eulerAngles=d.indoors?xyz({0,life.home?1.69:2.35,0}):sky.eulerAngles;
    lightTown(d,p);
    syncPassers(d,eye,darkness());
    V centre=d.indoors?roomOrigin():p;
    townSun.position=xyz(centre+(d.indoors?V{4.2,7,-15}:V{-12,12,-7}));
    [townSun lookAt:xyz(centre)];panorama.position=xyz(eye);
    [SCNTransaction commit];
}
static void jobBoard(){
    static NSArray *shows=@[@"Rooftop checkout",@"Rooftop duel",@"Downhill deductible",@"Air mail",@"Rush hour"];
    overlay(0,0,1280,720,blackInk,.78);
    cut(83,68,602,90,paper);type(@"SPONSOR BOARD",114,72,68,blackInk,0,@"Impact",false);
    type(talent(),1159,78,22,paper,1);type(cash(life.cash),1159,104,36,paper,1);
    int ready=life.ready();
    type(ready?[NSString stringWithFormat:@"Ready to collect   %@     /     balance after   %@",cash(ready),cash(life.cash+ready)]:
         life.paid==(1<<Career::JobCount)-1?@"Every sponsor paid. Try living.":@"One fee per performer. Hospital bills not included.",102,180,23,ready?lime:paper);
    for(int i=0;i<Career::JobCount;i++){
        int y=243+66*i;bool done=life.completed&(1<<i),paid=life.paid&(1<<i);
        cut(88,y,1100,57,done&&!paid?0x236046:blackInk);
        type(shows[i],112,y+12,24);
        type(Sheet::tasks[i],423,y+13,22);
        type(paid?@"PAID":done?@"READY":@"OPEN",984,y+13,22,paid?0xb6b1a5:done?lime:paper,1);
        type(cash(Career::fees[i]),1159,y+13,22,paid?0xb6b1a5:done?lime:paper,1);
    }
    std::vector<Hint> keys={{@"back",padUI?@"B":@"ESC"}};
    if(life.ready())keys.push_back({[@"collect " stringByAppendingString:cash(life.ready())],padUI?@"A":@"SPACE",0xffce42});
    footer(keys);
}
// Buying anything but care must leave enough for the hospital bill already on file.
static long long shortBy(Career::Place p){
    return std::max(0LL,(long long)(life.price(p)+(p==Career::Hospital?0:life.cost())-life.cash));
}
static void drawTown(){
    if(district.indoors){drawHome();return;}
    if(jobs){jobBoard();return;}
    double filed=MenuMotion::ease(Sheet::progress);
    cut(25,22,1230-700*filed,62,blackInk);
    type(talent(),52,38,26,paper,0,@"HelveticaNeue-Bold",false,230);
    type(cash(life.cash),300,30,38,paper,0,@"HelveticaNeue-Bold",false,230);
    if(filed<.2){   // the open file repeats both
        type([NSString stringWithFormat:@"%d fans   /   ×%.1f next take",int(life.hype),Career::multiplier(life.hype)],560,40,22,paper,0,@"HelveticaNeue-Bold",false,300);
        type(life.injury?[NSString stringWithFormat:@"injury %d%%   /   care %@",life.injury,cash(life.cost())]:@"in one piece, so far",1224,40,22,
             life.grounded()?0xff725b:life.injury?0xffce42:paper,1,@"HelveticaNeue-Bold",false,340);
    }
    int near=district.nearby();
    Sheet::callCard(36,290,334,wallClock());
    for(int i=0;i<4;i++){
        double y=96+47*i,delta=Career::blocks[i]-district.distance;
        bool mine=i&&life.owned(Career::Place(i))&&!(i==Career::Flats&&life.home);
        cut(36,y,334,43,i==near?colors[i]:blackInk);
        type(places[i],55,y+7,21,mine&&i!=near?lime:paper);
        type(i==near?@"HERE":[NSString stringWithFormat:@"%@ %.0f m",delta>0?@"↑":@"↓",std::abs(delta)],349,y+7,20,white,1);
    }
    if(near>=0){
        auto p=Career::Place(near);
        bool owned=life.owned(p);long long missing=owned?0:shortBy(p);
        double top=owned?565:489;
        cut(36,top,567,670-top,blackInk);
        type(places[near],64,top+15,33,paper,0,@"HelveticaNeue-Bold",false);
        type(near==Career::Flats&&life.home?@"Lease ended. Your keys fit the villa.":near==Career::Villa&&life.home?@"Paid in full. Taxes sold separately.":owned?near==0?@"No injuries. A clerical miracle.":p==Career::Flats&&!life.home?[NSString stringWithFormat:@"Yours for %d more takes. Mind the neighbours.",life.lease]:@"Already yours. The deposit is not.":benefits[near],
             64,top+60,21,paper,0,@"HelveticaNeue-Bold",false,510);
        if(near==life.residence())prompt(@"enter",padUI?@"A":@"SPACE",top+17,572);
        if(!owned){
            // Price, then what it does to the wallet, before anything is agreed.
            type([NSString stringWithFormat:@"%@%@",confirmBuy?@"Pay ":@"",cash(life.price(p))],64,586,34,0xffcc64,0,@"HelveticaNeue-Bold",false);
            type(missing?life.cost()&&p?[NSString stringWithFormat:@"%@ short, with %@ held for care",cash(missing),cash(life.cost())]:[cash(missing) stringByAppendingString:@" short"]:
                 [cash(life.cash-life.price(p)) stringByAppendingString:@" left after"],64,630,20,missing?0xff725b:paper,0,@"HelveticaNeue-Bold",false,360);
            if(!missing)prompt(confirmBuy?@"pay":@"review",padUI?@"A":@"SPACE",602,572);
        }
    }
    if(notice)banner(notice,detail(),blackInk,paper,800);
    if(confirmBuy){controls({{@"cancel",padUI?@"B":@"ESC"}});return;}
    Sheet::drawStaff(Sheet::progress);
    std::vector<Hint> keys={{Sheet::open?@"close file":@"personnel file",padUI?@"RT":@"I"},
        {life.ready()?[@"sponsor +" stringByAppendingString:cash(life.ready())]:@"sponsor board",padUI?@"Y":@"P",life.ready()?0xffce42:paper}};
    if(life.car)keys.push_back({district.driving?@"walk":@"call sedan",padUI?@"X":@"R"});
    keys.insert(keys.end(),{{district.driving?@"drive":@"walk",padUI?@"LS":@"WASD"},{resumeDuel?@"duel":@"events",padUI?@"B":@"ESC"}});
    controls(keys);
    blink();
}
static void townAction(int k){
    if(district.indoors){
        if(k==53||k==48){
            district.indoors=false;district.heading=0;restFade=0;notice=nil;syncTown();saveLife();
        }else if(district.errand!=District::Idle){
            // Already on the way: the only thing to say is get up.
            if((k==49||k==36)&&restFade<=0&&district.errand==District::Bed&&district.resting){
                district.getUp();notice=nil;
                if(!motion.enabled){district.nap=0;district.errand=District::Idle;}
                syncTown();
            }
        }else if(k==15&&!district.villaRoom&&district.useStove()){
            notice=nil;
        }else if(k==15&&district.villaRoom&&district.atLight()){
            district.seated=!district.seated;
            notice=district.seated?@"Your first stunt with a safety cushion.":nil;
            if(!motion.enabled)district.seat=district.seated?1:0;
            syncTown();
        }else if((k==49||k==36)&&district.atLight()){
            district.lightOn=!district.lightOn;
            notice=district.lightOn?@"Another bill in the making.":@"Budget cuts.";
            syncTown();
        }else if((k==49||k==36)&&district.atBed()){
            if(!life.grounded()&&district.lieDown(life.performer().stature())){
                notice=nil;
                if(!motion.enabled){
                    auto was=district;auto &d=district;
                    d.roomX=d.bedX()+(d.villaRoom?0:Rest::standing);d.roomZ=d.bedZ()+(d.villaRoom?Rest::standing:0);
                    d.heading=d.bedFacing();d.strideBlend=0;d.nap=1;homeEvents(was);syncTown();
                }
            }
        }
        return;
    }
    if(!jobs&&!confirmBuy&&(k==34||(k==53&&Sheet::open))){Sheet::toggle();return;}
    if(jobs){
        if(k==53||k==35||k==48)jobs=false;
        if((k==49||k==36)&&life.collect())saveLife();
        return;
    }
    if(k==35&&!confirmBuy){jobs=true;Sheet::close();district.speed=0;return;}
    if(k==53||k==48){
        if(confirmBuy){confirmBuy=false;syncTown();return;}
        town=false;menu=true;Sheet::close();return;
    }
    if(k==15&&life.car&&!confirmBuy){
        district.driving=!district.driving;district.speed=0;district.heading=0;
        district.x=std::clamp(district.x,-3.6,3.6);syncTown();return;
    }
    if(k!=49&&k!=36)return;
    int near=district.nearby();if(near<0)return;
    if(near==life.residence()){
        Sheet::close();notice=nil;district.enter(life.home);syncTown();saveLife();return;
    }
    auto p=Career::Place(near);if(life.owned(p))return;
    if(!confirmBuy&&shortBy(p)){notice=@"Not enough. The hospital gets paid first.";return;}
    if(!confirmBuy){confirmBuy=true;Sheet::close();notice=nil;syncTown();return;}
    confirmBuy=false;district.speed=0;syncTown();
    if(life.buy(p)){
        if(p==Career::Hospital&&motion.enabled)restFade=1;
        syncTown();saveLife();
        tell(@[Booth::text(Booth::Care),@"Keys are yours. Try the brakes.",@"Six takes. No drums.",Booth::text(Booth::Villa)][near],p!=Career::Hospital?nil:
             Sheet::missed()?:[NSString stringWithFormat:@"Discharged at %02d:00.",life.plan.hour()]);
        if(p==Career::Villa||p==Career::Hospital)Booth::say(p==Career::Villa?Booth::Villa:Booth::Care);
        if(p==Career::Hospital)Sheet::phone(.4,false);   // after the ward has had its say
    }else notice=@"Not enough after reserving hospital costs.";
}

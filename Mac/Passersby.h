// The people on the street between the lots, drawn from Passers.h. Shared scan, dyed clothes, two of the performers'
// own scans while those are not playing. After dark a phone lights the hand that holds it and a torch lights the pavement.
#include "../Unreal/Source/Claims/Passers.h"
static Passers passers;
static SCNNode *strollers[Passers::crowd],*carried[Passers::crowd],*glare[Passers::crowd];
static SCNMaterial *strollerCloth[Passers::crowd];static WalkerShade strollerShade[Passers::crowd];
static constexpr int strollerBody[Passers::crowd]={0,0,1,0,0,3,0,0},strollerHead[Passers::crowd]={1,2,1,3,2,1,3,1};
static constexpr double phoneLift=.95;
static void makePassers(SCNNode *stage){
    // Office blue, mustard, the hiker in green, grey; scrubs, the repo man's raincoat, brick red, a work shirt.
    static const float shirts[Passers::crowd][3]={{.20f,.30f,.44f},{.74f,.52f,.14f},{.14f,.34f,.20f},{.50f,.50f,.48f},{.16f,.52f,.50f},{.30f,.33f,.36f},{.62f,.17f,.10f},{.80f,.76f,.66f}};
    static constexpr int trousers[]={1,0,2,3,4,1,0,1};
    static constexpr float grey[]={.60f,.59f,.57f},sandy[]={.60f,.40f,.21f};
    passers=Passers{};
    for(int i=0;i<Passers::crowd;i++){
        auto n=strollers[i]=node(stage,nil,{},0);n.hidden=YES;int own=strollerBody[i];auto &b=Passers::beats[i];
        SCNMaterial *m;if(own&&independent(own)){m=[ownBody[own].material copy];m.diffuse.contents=garment(own,shirts[i]);}
        else{m=[fabric copy];m.shaderModifiers=nil;m.multiply.contents=NSColor.whiteColor;m.diffuse.contents=dyed(shirts[i],trousers[i],false,i%4==3?grey:i%4==1?sandy:nullptr);}
        strollerCloth[i]=m;strollerShade[i].build(stage);
        auto gear=carried[i]=b.carry?node(stage,nil,{},0):nil;if(!gear)continue;
        gear.hidden=YES;auto lit=glare[i]=node(gear,nil,{},0);
        if(b.carry==Passers::Phone){
            // Held upright, screen towards the face at +z.
            box(gear,{0,.035,0},{.072,.148,.009},0x16181b,.004);
            auto face=box(gear,{0,.036,.0052},{.063,.132,.001},0x2b3440);face.castsShadow=NO;
            auto on=box(lit,{0,.036,.0058},{.063,.132,.001},0);on.geometry.firstMaterial=shining(0xcfe4ff);on.castsShadow=NO;
        }else{
            // Along -z. The beam lands three metres ahead.
            auto tube=pipe3(gear,{0,0,.07},{0,0,-.09},.017,0x202326);(void)tube;pipe3(gear,{0,0,-.09},{0,0,-.135},.028,0x202326);
            auto lens=oval(lit,{0,0,-.136},{.024,.024,.006},0);lens.geometry.firstMaterial=shining(0xfff6dc);lens.castsShadow=NO;
        }
    }
}
// Whether a circle of `room` metres round this point can be on the screen. Shadows reach in from the side, so be generous.
static bool inShot(SCNNode *lens,double aspect,V at,double room){
    F3 q=simd_act(simd_inverse(lens.simdWorldOrientation),point(at)-lens.simdWorldPosition);
    const double ahead=-q.z,up=std::tan(lens.camera.fieldOfView*M_PI/360),across=up*aspect;
    return ahead>-room&&std::abs(q.x)<ahead*across+room*std::hypot(1,across)&&std::abs(q.y)<ahead*up+room*std::hypot(1,up);
}
static bool poseEverybody=false;static int passersPosed=0;static double passersSpent=0;   // tests: the old way, how many bodies were skinned, how long the last frame took
static SCNNode *torchPool=nil,*phoneWash[Passers::crowd];
static void syncPassers(const District &d,V eye,double dark,double aspect=2.4){
    const double began=CACurrentMediaTime();
    static Game shown;static unsigned beat=0;static double posed[Passers::crowd];static int seen=-1;beat++;
    const bool night=dark>=.5,out=!d.indoors;
    if(!torchPool){
        torchPool=pool(neighborhood.rootNode,{},2.6,4.2,0xfff0cc,.62);
        for(int i=0;i<Passers::crowd;i++)if(Passers::beats[i].carry==Passers::Phone){
            phoneWash[i]=pool(neighborhood.rootNode,{},.62,.62,0x9cc4ff,.34);phoneWash[i].eulerAngles=xyz({0,0,0});phoneWash[i].constraints=@[[SCNBillboardConstraint billboardConstraint]];}
    }
    if(seen!=night){seen=night;std::fill_n(posed,Passers::crowd,-9.);}
    torchPool.hidden=YES;
    for(int i=0;i<Passers::crowd;i++){
        auto &w=passers.people[i];auto &b=Passers::beats[i];auto n=strollers[i];
        const bool here=out&&b.night==night;n.hidden=!here;if(carried[i])carried[i].hidden=!here;if(phoneWash[i])phoneWash[i].hidden=YES;
        const double away=here?(w.body[0]-eye).len():1e3;
        strollerShade[i].sync(w,here?away*.75:1e3,[](V){return Passers::floor;});
        if(!here)continue;
        // Nobody poses for a street they are not seen on. Whoever comes into view is posed on that very frame.
        const bool shot=poseEverybody||inShot(localCamera,aspect,w.body[0],3.2);n.hidden=!shot;if(carried[i])carried[i].hidden=!shot;
        if(!shot){posed[i]=-9;continue;}
        const V front=Passers::facing(w.yaw);n.position=xyz(w.p);
        // Up close every frame, across the street every third one, down the block every sixth.
        const bool fresh=!n.geometry||std::abs(passers.time-posed[i])>.3;
        if(fresh||away<15||(beat+i)%(away<35?3:6)==0){
            posed[i]=passers.time;passersPosed++;
            shown.phase=Game::Fall;shown.released=false;shown.stature=1;shown.side=w.side;shown.time=passers.time+i*.7;shown.fall=shown.impact=0;
            for(int k=0;k<11;k++)shown.body[k]=w.body[k]-w.p;
            if(b.carry){
                // The right arm belongs to whatever it holds, until its owner needs both to stay upright.
                double calm=1-Game::ease(std::min(1.,w.alarm*2.5));V up={0,1,0};
                auto place=[&](V q){return w.side*q.x+up*q.y-front*q.z;};
                V hand=b.carry==Passers::Phone?place({.10,1.27,-.27}):place({.27,.98,-.33+.02*std::sin(passers.time*.9)});
                V wrist=shown.body[6]*(1-calm)+hand*calm;
                shown.body[5]=People::hinge(shown.body[1],wrist,People::segment(1,3),People::segment(3,4),place({.5,-1,.35}));shown.body[6]=wrist;
                auto &grip=extra.hold[1];grip.radius=b.carry==Passers::Phone?.020f:.017f;grip.close=.9f;
            }
            const int own=strollerBody[i];const bool scan=own&&independent(own)&&look!=own;
            auto keepHold=extra.hold[1];extra=Extra{};extra.hold[1]=keepHold;extra.body=scan?own:-1;extra.head=strollerHead[i];
            extra.dress=own&&!scan?nil:strollerCloth[i];if(!extra.dress)extra.dress=fabric;
            for(int k=0;k<2;k++)extra.flat[k]=float(People::level(w,k));
            held.on=held.pavement=true;held.under=[](F3 q){return -q.y;};
            animateRunner(shown,n,strollerCloth[i],nullptr,float(w.alarm*.8));
            const F3 palm=inHand(1,b.carry==Passers::Phone?.020f:.017f);extra={};held={};
            if(auto gear=carried[i]){
                gear.simdPosition=point(w.p)+palm;
                V aim=b.carry==Passers::Phone?front:unit(front+V{0,-.34,0});
                V right=w.side;F3 z=-point(aim),x=point(right),y=simd_normalize(simd_cross(z,x));
                gear.simdOrientation=simd_mul(simd_quaternion(simd_matrix(simd_cross(y,z),y,z)),simd_quaternion(float(b.carry==Passers::Phone?-.42:0),F3{1,0,0}));
            }
        }
        if(auto gear=carried[i]){
            glare[i].hidden=!night&&b.carry==Passers::Torch;
            if(b.carry==Passers::Torch&&night){
                V at=w.p+front*3.1;torchPool.hidden=NO;torchPool.position=xyz({at.x,Passers::floor+.026,at.z});torchPool.eulerAngles=xyz({-M_PI_2,-w.yaw,0});
            }else if(phoneWash[i]&&night){
                phoneWash[i].hidden=NO;V q=w.p+V{gear.position.x-w.p.x,gear.position.y-w.p.y+.10,gear.position.z-w.p.z}-front*.10;phoneWash[i].position=xyz(q);
            }
        }
    }
    passersSpent=(CACurrentMediaTime()-began)*1000;
}

#include "../Unreal/Source/Claims/Tow.h"
static bool street=false;
static Tow tow;
static std::vector<Tow> streetTape;
static int streetBest;
static SCNScene *avenue;
static SCNNode *chase,*tug,*skater,*boardNode,*cars[7],*cable[10],*gates[3],*roadLight,*skyline;
static const Tow& currentTow(){return replay?streetTape[cursor]:tow;}
static SCNNode *sedan(SCNNode *parent,int paint){
    auto body=node(parent,nil,{},0);
    box(body,{0,.64,0},{1.86,.71,4.06},paint,.185);
    box(body,{0,1.14,.17},{1.64,.74,2.4},0x20303e,.29);
    box(body,{0,1.495,.17},{1.42,.09,1.94},paint,.045);
    for(double s:{-1.,1.}){
        box(body,{s*.815,1.21,.17},{.05,.54,.094},paint);
        box(body,{s*.9,1.08,-.82},{.28,.12,.14},paint,.05);
        for(double z:{-1.26,1.26}){
            pipe3(body,{s*.74,.335,z},{s*.969,.335,z},.335,0x17181a);
            pipe3(body,{s*.969,.335,z},{s*.973,.335,z},.212,0x9ba3a4);
            pipe3(body,{s*.974,.335,z},{s*.98,.335,z},.122,0x343b40);
            box(body,{s*.93,.83,z*.33},{.035,.05,.19},0xc2c8c9,.012);
        }
        box(body,{s*.63,.755,1.995},{.44,.164,.10},0xdc2a21,.04);
        box(body,{s*.63,.755,-1.995},{.43,.155,.10},0xfff9d7,.04);
    }
    for(double end:{-1.,1.}){
        box(body,{0,.42,end*2.01},{1.73,.15,.11},0x222528,.04);
        box(body,{0,.68,end*2.045},{.45,.15,.015},0xebe2ca);
    }
    auto car=body.flattenedClone;[body removeFromParentNode];[parent addChildNode:car];return car;
}
static void makeStreet(){
    avenue=[SCNScene scene];auto stage=avenue.rootNode;
    chase=node(stage,nil,{},0);chase.camera=[SCNCamera camera];chase.camera.zFar=176;
    skater=node(stage,nil,{},0);
    skyline=[sky clone];[stage addChildNode:skyline];
    avenue.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;
    avenue.fogColor=rgb(0xa3b1c4);avenue.fogStartDistance=28;avenue.fogEndDistance=116;
    roadLight=[keyLight clone];[stage addChildNode:roadLight];
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=720;fill.light.color=rgb(0xcddcf0);
    auto road=node(stage,[SCNPlane planeWithWidth:10 height:252],{0,0,-106},white);
    road.eulerAngles=xyz({-M_PI_2,0,0});road.geometry.firstMaterial=cement(2,50,0xbfc6cd);
    auto sidewalks=node(stage,nil,{},0);
    for(double s:{-1.,1.}){
        box(sidewalks,{9.99*s,.06,-106},{10,.12,252},0x918d84);
        box(sidewalks,{s*4.85,.008,-106},{.10,.01,252},white);
        for(int j=0;j<54;j++)box(sidewalks,{1.62*s,.008,8.-4*j},{.09,.01,2.25},0xffdf90);
        for(int j=0;j<13;j++){
            double z=4.-18*j,top=8.+(j*7+(s>0?3:0))%18;
            auto facade=node(stage,nil,{s*7.4,0,z},0);
            auto wall=box(facade,{s*4,top*.5,0},{8,top,16},white);
            static NSImage *brick=surface(@"Brick");
            repeatMap(wall.geometry.firstMaterial.diffuse,brick,5,top/3);
            wall.geometry.firstMaterial.multiply.contents=rgb(j%2?0xc3c7cb:0xb69682);
            for(int floor=0;floor*3.2<top-2;floor++){
                double y=1.5+floor*3.2;
                box(facade,{0,y+1.13,0},{.3,.18,16},0x9a9b95);
                for(int i=0;i<6;i++){
                    box(facade,{0,y,-6.5+i*2.6},{.12,1.9,1.84},(i+j+floor)%9?0x243649:0xab9062);
                    box(facade,{0,y,-6.5+i*2.6},{.17,1.9,.07},0x777b78);
                }
            }
            box(facade,{0,2.75,0},{1.7,.32,11.5},j%2?0x327573:0x913c2c);
            [stage addChildNode:facade.flattenedClone];[facade removeFromParentNode];
            pipe3(sidewalks,{s*5.38,0,z},{s*5.38,5.6,z},.07,0x4e5457);
            pipe3(sidewalks,{s*5.38,5.6,z},{s*4,5.6,z},.06,0x4e5457);
            box(sidewalks,{s*4,5.56,z},{.9,.15,.29},white,.05);
            pipe3(sidewalks,{s*6.2,0,z-6},{s*6.2,3.7,z-6},.15,0x513d30);
            for(int n=0;n<5;n++){
                auto leaves=node(sidewalks,outcrop(j*7+n,false),{s*6.2+sin(n),3.6+.37*n,z-6+cos(n)},n%2?0x445f35:0x617748);
                leaves.scale=xyz({1.27,1.43,1.28});
            }
        }
    }
    for(int i=0;i<20;i++)for(int j=0;j<2;j++)box(sidewalks,{-4.75+.5*i,.012,-180.+j*.5},{.50,.02,.5},(i+j)%2?white:dark);
    [stage addChildNode:sidewalks.flattenedClone];[sidewalks removeFromParentNode];
    tug=sedan(stage,0xb6321b);
    for(int i=0;i<7;i++){
        cars[i]=sedan(stage,i%3?0x2d697b:0xe2e1d2);
        if(traffic[i].speed)cars[i].eulerAngles=xyz({0,M_PI,0});
    }
    boardNode=node(stage,nil,{},0);
    box(boardNode,{0,.105,0},{.27,.065,.96},0x232428,.03);
    box(boardNode,{0,.079,0},{.26,.035,.94},0xda472c,.015);
    for(double s:{-1.,1.})for(double z:{-.34,.34})
        pipe3(boardNode,{s*.095,.049,z},{s*.157,.049,z},.049,white);
    for(auto& n:cable)n=pipe3(stage,{0,0,0},{0,1,0},.024,0xffb12b);
    for(int i=0;i<3;i++){
        gates[i]=node(stage,nil,{},0);
        box(gates[i],{0,.26,0},{3.6,.52,.38},0xb92a1e,.045);
        for(int j=-5;j<=5;j++)box(gates[i],{j*.31,.26,.2},{.14,.48,.02},white).eulerAngles=xyz({0,0,-.32});
        for(double s:{-1.,1.})box(stage,{1.7*s,.013,-hurdles[i]+5.5},{.12,.01,3.5},0xffbc30);
    }
}
static void syncTow(){
    const auto &t=currentTow();[SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    animateRunner(t.man,skater,fabric);
    tug.position=xyz(t.hitch+V{0,-.78,-2.07});
    boardNode.position=xyz(t.deck);boardNode.eulerAngles=xyz({t.velocity.y*.042,-t.velocity.x*.052+t.fall*1.5,0});
    for(int i=0;i<7;i++)cars[i].position=xyz(t.vehicle(i));
    for(int i=0;i<3;i++)gates[i].position=xyz({0,-.56*std::clamp((t.hitch.z+hurdles[i]+1.5)/1.35,0.,1.),-hurdles[i]});
    V wrist=(t.man.body[4]+t.man.body[6])*.5,prev=wrist;
    for(int i=0;i<10;i++){
        double u=(i+1)*.1;
        V next=wrist+(t.hitch-wrist)*u;
        next.y-=std::clamp(Tow::slack-(t.hitch-wrist).len()+.075,0.,.55)*4*u*(1-u);
        aim(cable[i],prev,next);cable[i].scale=xyz({1,(next-prev).len(),1});
        cable[i].hidden=t.fall>0||t.phase==Tow::Spill;prev=next;
    }
    V subject=t.man.body[0];
    V eye={subject.x*.67+(replay?2.7:.72),2.6+t.board.y*.4,subject.z+5.05};
    chase.position=xyz(eye);chase.camera.fieldOfView=47;
    [chase lookAt:xyz({subject.x*.82,.61+subject.y*.24,subject.z-4.3}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    roadLight.position=xyz(subject+V{-12,12,-7});skyline.position=chase.position;
    [SCNTransaction commit];
}
static void drawTow(){
    auto &t=currentTow();
    title([NSString stringWithFormat:@"%03d / 180 m",int(t.distance())],40,34,27,white);
    title(replay?@"replay   ½×":@"rush hour",561,35,27,white);
    title([NSString stringWithFormat:@"$ %05d",t.score()],1060,34,27,white);
    if(t.phase==Tow::Done){
        inkRect(55,166,525,364,0x101319,.87);
        title(t.won()?@"clocked in":t.released?@"early checkout":@"sick leave",85,190,44,white);
        title(t.won()?@"Your commute is no longer reimbursable.":@"The board made it. HR has questions.",86,258,21,0xffce64);
        title([NSString stringWithFormat:@"jumps   %d        close calls   %d",t.cleared,t.nearMiss],86,321,23,white);
        title([NSString stringWithFormat:@"total   $%d      best   $%d",t.score(),streetBest],86,376,25,white);
        title(padUI?@"A   retry      Y   replay      B   events":@"space   retry     P   replay     esc   events",86,460,21,white);
        return;
    }
    if(t.phase==Tow::Spill){title(t.released?@"rope released":@"wipeout",75,616,33,white);return;}
    if(t.phase==Tow::Ready)title(@"finish the 180 m tow   /   jump at the gold lines",309,126,26,white);
    for(double d:hurdles)if(d>t.distance()&&d-t.distance()<16){
        title(d-t.distance()<8.6?@"JUMP!":@"get ready",572,159,35,0xffcc42);break;
    }
    title(@"rope tension",42,606,19,white);
    panel(43,642,197,9,dark);panel(43,642,197*t.tension/38,9,0xffcc42);
    title(padUI?@"LS   steer     A   start / jump     RB   let go":@"A D   steer     space   start / jump     E   let go",710,624,21,white);
}

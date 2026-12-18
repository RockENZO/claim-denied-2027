#include "../Unreal/Source/Claims/Tow.h"
static bool street=false;
static Tow tow;
static std::vector<Tow> streetTape;
static int streetBest;
static SCNScene *avenue;
static SCNNode *handle,*chase,*tug,*skater,*boardNode,*cars[7],*cable[10],*gates[3],*roadLight,*skyline;
static const Tow& currentTow(){return replay?streetTape[cursor]:tow;}
static SCNNode *sedan(SCNNode *parent,int paint){
    auto car=node(parent,nil,{},0);
    static auto source=paintedMetal(@"sedan");
    SCNMaterial *metal=[source copy];
    NSColor *color=rgb(paint);
    metal.shaderModifiers=@{SCNShaderModifierEntryPointSurface:
        [NSString stringWithFormat:@"#pragma body\nfloat3 p = _surface.diffuse.rgb; float coat=smoothstep(0.005,0.065,p.b-p.r); _surface.diffuse.rgb=mix(p,float3(%.4f,%.4f,%.4f)*p.b,coat);",
        pow(color.redComponent,2.2)*1.65,pow(color.greenComponent,2.2)*1.65,pow(color.blueComponent,2.2)*1.65]};
    auto body=prop(car,@"Sedan",metal,{0,0,-.027});
    body.eulerAngles=xyz({0,M_PI,0});body.scale=xyz({1.04,1,.89});
    auto glass=[SCNMaterial material];glass.lightingModelName=SCNLightingModelPhysicallyBased;
    glass.diffuse.contents=rgb(0x304252);glass.metalness.contents=@.74;glass.roughness.contents=@.14;
    prop(body,@"Glass",glass);
    for(double side:{-1.,1.})for(double z:{-1.23,1.13}){
        auto wheel=node(car,nil,{side*.78,.30,z},0);
        wheel.name=@"wheel";
        auto tire=pipe3(wheel,{-.11,0,0},{.11,0,0},.30,0x17191b);
        ((SCNCylinder*)tire.geometry).radialSegmentCount=30;
        pipe3(wheel,{0,0,0},{side*.115,0,0},.198,0x393b41);
        for(int i=0;i<5;i++)box(wheel,{side*.12,0,0},{.019,.365,.029},0xb8babd).eulerAngles=xyz({i*M_PI/5.,0,0});
        pipe3(wheel,{0,0,0},{side*.14,0,0},.066,0x80868a);
    }
    for(int i=0;i<4;i++){
        auto patch=oval(car,{0,.021+.001*i,0},{.91+i*.075,.001,1.93+i*.077},0x0d1015);
        patch.opacity=.22-.037*i;patch.castsShadow=NO;
    }
    return car;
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
    road.eulerAngles=xyz({-M_PI_2,0,0});auto asphalt=[SCNMaterial material];
    repeatMap(asphalt.diffuse,surface(@"asphalt_02_diff_1k"),1.7,43);
    repeatMap(asphalt.normal,surface(@"asphalt_02_nor_gl_1k"),1.7,43);
    SCNMatrix4 asphaltUV=SCNMatrix4Rotate(SCNMatrix4MakeScale(1.7,43,1),.39,0,0,1);
    asphalt.diffuse.contentsTransform=asphaltUV;asphalt.normal.contentsTransform=asphaltUV;
    asphalt.normal.intensity=.54;road.geometry.firstMaterial=asphalt;
    auto tree=[SCNNode node];
    prop(tree,@"Tree0",skin(@"tree_small_02_branch_diff_1k"));
    prop(tree,@"Tree1",skin(@"tree_small_02_leaves_diff_1k",nil,@"tree_small_02_opacity"));
    prop(tree,@"Tree2",skin(@"tree_small_02_diff_1k"));
    auto panes=[SCNMaterial material];
    panes.lightingModelName=SCNLightingModelPhysicallyBased;
    panes.diffuse.contents=rgb(0x435464);panes.metalness.contents=@.68;panes.roughness.contents=@.18;
    SCNMaterial *glazing[4];
    int tint[]={0x26333a,0x374550,0x53626a,0x272a2e};
    for(int k=0;k<4;k++){
        glazing[k]=[panes copy];
        glazing[k].diffuse.contents=rgb(tint[k]);glazing[k].metalness.contents=@(.26+.13*k);
    }
    auto sidewalks=node(stage,nil,{},0);
    for(double s:{-1.,1.}){
        auto pavement=box(sidewalks,{9.99*s,.06,-106},{10,.12,252},0x918d84);
        pavement.geometry.firstMaterial=cement(3,79,0xe2d9d0);
        box(sidewalks,{5.05*s,.088,-106},{.2,.14,252},0x999896);
        for(int i=0;i<122;i++)box(sidewalks,{s*6.25,.123,12.-2*i},{2.2,.004,.014},0x454341);
        box(sidewalks,{s*4.85,.008,-106},{.10,.01,252},white);
        for(int j=0;j<54;j++)box(sidewalks,{1.62*s,.008,8.-4*j},{.09,.01,2.25},0xffdf90);
        for(int j=0;j<13;j++){
            double z=4.-18*j,top=8.+(j*7+(s>0?3:0))%18;
            auto facade=node(stage,nil,{s*7.4,0,z},0);
            auto wall=box(facade,{s*4,top*.5,0},{8,top,16},white);
            static NSImage *brick=surface(@"Brick");
            repeatMap(wall.geometry.firstMaterial.diffuse,brick,5,top/3);
            wall.geometry.firstMaterial.multiply.contents=rgb(j%2?0xc3c7cb:0xb69682);
            if(j%3==1)wall.geometry.firstMaterial=cement(5,top/2,0xeddfcd);
            for(int floor=0;floor*3.2<top-2;floor++){
                double y=1.5+floor*3.2;
                box(facade,{0,y+1.13,0},{.3,.18,16},0x9a9b95);
                for(int i=0;i<6;i++){
                    double bay=-6.5+i*2.6;
                    box(facade,{0,y,bay},{.16,2.04,1.94},0x302f2d);
                    auto window=box(facade,{-s*.088,y,bay},{.02,1.9,1.80},0xc19f72);
                    if((i+j*11+floor*5)%17)window.geometry.firstMaterial=glazing[(i*i+j*3+floor*7+i*floor)%4];
                    box(facade,{-s*.11,y,bay},{.04,1.9,.055},0x373837);
                    box(facade,{-s*.11,y+.48,bay},{.04,.06,1.82},0x373837);
                    box(facade,{-s*.09,y-1,bay},{.31,.10,2.06},0x87857c);
                }
            }
            box(facade,{0,2.75,0},{1.7,.32,11.5},j%2?0x327573:0x913c2c);
            [stage addChildNode:facade.flattenedClone];[facade removeFromParentNode];
            pipe3(sidewalks,{s*5.38,0,z},{s*5.38,5.6,z},.07,0x4e5457);
            pipe3(sidewalks,{s*5.38,5.6,z},{s*4,5.6,z},.06,0x4e5457);
            box(sidewalks,{s*4,5.56,z},{.9,.15,.29},white,.05);
            SCNNode *sapling=[tree clone];[stage addChildNode:sapling];
            sapling.position=xyz({s*6.18,.11,z-6});
            sapling.eulerAngles=xyz({0,j*2.39+s,0});
            double h=1.12+.19*sin(j*7+s);
            sapling.scale=xyz({h,h,h});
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
    for(double z:{-.34,.34})pipe3(boardNode,{-.11,.047,z},{.11,.047,z},.017,0xbfc2ca);
    handle=pipe3(stage,{-.18,0,0},{.18,0,0},.023,0x352820);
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
    boardNode.position=xyz(t.deck);boardNode.simdOrientation=simd_mul(
        simd_quaternion(float(t.deckPitch()),F3{1,0,0}),
        simd_quaternion(float(t.deckYaw()),F3{0,1,0}));
    for(int i=0;i<7;i++)cars[i].position=xyz(t.vehicle(i));
    for(int i=-1;i<7;i++){
        SCNNode *car=i<0?tug:cars[i];
        for(SCNNode *child in car.childNodes)if([child.name isEqualToString:@"wheel"])
            child.eulerAngles=xyz({-t.time*(i<0?11.5:traffic[i].speed)/.30,0,0});
    }
    for(int i=0;i<3;i++)gates[i].position=xyz({0,-.56*std::clamp((t.hitch.z+hurdles[i]+1.5)/1.35,0.,1.),-hurdles[i]});
    V wrist=(t.man.body[4]+t.man.body[6])*.5,prev=wrist;
    handle.position=xyz(wrist+V{0,-.034,-.055});handle.hidden=t.fall>0||t.phase==Tow::Spill;
    prev=wrist=wrist+V{0,-.034,-.055};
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
    const auto &t=currentTow();
    if(t.phase==Tow::Done&&!replay){
        bill(t.won()?@"clocked in":t.released?@"early checkout":@"sick leave",
            t.won()?@"Your commute is no longer reimbursable.":@"The board made it. HR has questions.",
            @[@[@"mileage",cash(int(t.distance()*10))],@[[NSString stringWithFormat:@"jumps   × %d",t.cleared],cash(t.cleared*600)],
              @[[NSString stringWithFormat:@"close calls   × %d",t.nearMiss],cash(t.nearMiss*400)],@[@"finish bonus",cash(t.won()?2000:0)]],
            cash(t.score()),padUI?@"A   retry     Y   replay     B   events":@"SPACE   retry     P   replay     ESC   events");
        type([NSString stringWithFormat:@"best    $%d",streetBest],1144,183,23,paper,1);
        headshot(114,288,280,t.won()?0:-8);return;
    }
    clockBug(t.time,@"rush hour");
    objective(440,Finish,[NSString stringWithFormat:@"%d / 180 m",int(t.distance())],t.won());
    objective(642,Jump,[NSString stringWithFormat:@"%d / 3 jumps",t.cleared],t.cleared==3);
    objective(851,Chain,[NSString stringWithFormat:@"%d close calls",t.nearMiss]);
    objective(1105,Money,cash(t.score()));
    panel(1206,193,9,317,blackInk);panel(1208,193,5,315,paper);checkers(1193,165);
    double marker=502-304*t.distance()/Tow::finish;
    disc(1210,marker,14,blackInk);disc(1210,marker,10,redInk);
    headshot(-15,494,243,t.fall>0?-11:std::clamp(t.velocity.x*2.,-7.,7.));
    if(t.phase==Tow::Spill){type(t.released?@"rope released":@"wipeout",640,540,38,paper,.5);return;}
    if(t.phase==Tow::Ready)type(@"jump at the gold lines",640,161,28,paper,.5);
    for(double d:hurdles)if(d>t.distance()&&d-t.distance()<16){
        cut(535,161,210,56,redInk);
        type(d-t.distance()<8.6?@"JUMP!":@"get ready",640,166,34,paper,.5);break;
    }
    type(@"rope tension",226,617,20);meter(226,652,178,t.tension/38);
    prompt(@"steer",padUI?@"LS":@"A D",559);
    prompt(@"let go",padUI?@"RB":@"E",601);
    prompt(t.phase==Tow::Ready?@"start":@"jump",padUI?@"A":@"SPACE",643);
}

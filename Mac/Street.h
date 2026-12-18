#include "../Unreal/Source/Claims/Tow.h"
static bool street=false,helmet=false;
static Tow tow;
static std::vector<Tow> streetTape;
static Tow freshTow();
static int streetBest;
static SCNScene *avenue;
static SCNNode *onlookers[5];
static constexpr double crowdStops[]={12,38,68,105,143};
static SCNNode *handle,*chase,*tug,*skater,*boardNode,*cars[trafficCount],*cable[10],*gates[3],*roadLight,*skyline;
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
static SCNNode *deckShadow;
static void makeStreet(){
    avenue=[SCNScene scene];auto stage=avenue.rootNode;
    chase=node(stage,nil,{},0);chase.camera=showLens();chase.camera.zFar=176;
    skater=node(stage,nil,{},0);
    skyline=[sky clone];[stage addChildNode:skyline];
    avenue.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;
    avenue.fogColor=rgb(0xa3b1c4);avenue.fogStartDistance=28;avenue.fogEndDistance=116;
    roadLight=[keyLight clone];
    roadLight.light=[keyLight.light copy];
    roadLight.light.orthographicScale=23;
    roadLight.light.shadowBias=.55;
    roadLight.light.shadowColor=[NSColor colorWithWhite:0 alpha:.76];
    [stage addChildNode:roadLight];
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=530;fill.light.color=rgb(0xcddcf0);
    auto sidewalks=node(stage,nil,{},0);
    auto asphalt=skin(@"asphalt_02_diff_1k",@"asphalt_02_nor_gl_1k");
    repeatMap(asphalt.diffuse,surface(@"asphalt_02_diff_1k"),34,36);
    repeatMap(asphalt.normal,surface(@"asphalt_02_nor_gl_1k"),34,36);
    auto road=node(stage,[SCNPlane planeWithWidth:200 height:212],{36,0,-58},white);
    road.eulerAngles=xyz({-M_PI_2,0,0});road.geometry.firstMaterial=asphalt;
    auto markings=[&](V origin,double yaw,double length){
        auto stripe=node(sidewalks,nil,origin,0);stripe.eulerAngles=xyz({0,yaw,0});
        for(double sign:{-1.,1.}){
            box(stripe,{4.85*sign,.008,-length*.5},{.1,.01,length},white);
            for(double u=2;u<length-1;u+=4)
                box(stripe,{1.62*sign,.008,-u},{.09,.01,2.25},0xffdf90);
        }
    };
    for(double x:{0.,Route::east}){
        markings({x,0,43},0,90);
        markings({x,0,-61},0,100);
        for(double sign:{-1.,1.})for(int k=-5;k<=5;k++){
            box(sidewalks,{x+k*.85,.01,-54+sign*6.4},{.46,.01,2.18},0xe2dfd3);
            box(sidewalks,{x+sign*6.4,.01,-54+k*.85},{2.18,.01,.46},0xe2dfd3);
        }
    }
    markings({-63,0,-54},-M_PI_2,56);
    markings({7,0,-54},-M_PI_2,58);
    markings({79,0,-54},-M_PI_2,56);
    auto turf=vergeTexture();
    // Four-way junctions. Pavement and turf use the same offsets as the wheel model.
    for(auto span:{V{-64,0,-5},V{5,0,67},V{77,0,136}})for(int side:{-1,1}){
        double w=span.z-span.x,x=span.x+w/2,z=-54+side*48.;
        auto lot=box(sidewalks,{x,.054,z},{w,.108,86},white,.05);
        lot.geometry.firstMaterial=cement(w/3,28,0xd5d2c8);
        auto walk=node(sidewalks,[SCNPlane planeWithWidth:w height:86],{x,.109,z},white);
        walk.eulerAngles=xyz({-M_PI_2,0,0});
        walk.geometry.firstMaterial=cement(w/2.8,31,0xe1d9c9);
        for(int j=1;j<w/2;j++)
            box(sidewalks,{span.x+2*j,.111,-54+side*6.25},{.018,.004,2.47},0x716e66);
        auto lawn=box(sidewalks,{x,.06,z+side*1.25},{w-5,.12,83.5},white);
        repeatMap(lawn.geometry.firstMaterial.diffuse,turf,(w-5)/4,21);
        auto grass=node(sidewalks,[SCNPlane planeWithWidth:w-5 height:83.5],{x,.122,z+side*1.25},white);
        grass.eulerAngles=xyz({-M_PI_2,0,0});
        repeatMap(grass.geometry.firstMaterial.diffuse,turf,(w-5)/4,21);
        for(int k=1;k<43;k++){
            for(double edge:{span.x+1.25,span.z-1.25})
                box(sidewalks,{edge,.111,-54+side*(5.+2*k)},{2.47,.004,.018},0x716e66);
        }
    }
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
    // Local storefronts use the same lettering as the show's settlement slips.
    NSArray *shops=@[@"DENT & SON   AUTO BODY",@"LAST CHANCE   PHARMACY",@"PAIN FREE   DENTAL",@"NO FAULT   INSURANCE"];
    int paint[]={0x713931,0x25534d,0x33516a,0x863b2c};
    SCNMaterial *signs[4];
    for(int k=0;k<4;k++){
        NSString *label=shops[k];int color=paint[k];
        auto sign=[NSImage imageWithSize:NSMakeSize(768,96) flipped:YES drawingHandler:^BOOL(NSRect rect){
            panel(0,0,768,96,color);
            panel(0,5,768,3,0xd1bc92);panel(0,88,768,3,0xd1bc92);
            type(label,384,11,57,0xf5eccf,.5,@"HelveticaNeue-CondensedBold",false,718);
            return YES;
        }];
        signs[k]=[SCNMaterial material];signs[k].diffuse.contents=sign;
        signs[k].diffuse.mipFilter=SCNFilterModeLinear;
    }
    int streetIndex=0;
    auto block=[&](V origin,double yaw,int count){
        int streetID=streetIndex++;
        auto row=node(stage,nil,origin,0);row.eulerAngles=xyz({0,yaw,0});
        auto batch=node(stage,nil,{},0);
        for(double s:{-1.,1.})for(int j=0;j<count;j++){
            double z=-18.*j,top=5.+(j*7+(s>0?3:0))%11;
            if((j+streetID)%3!=0){
                auto house=node(row,nil,{s*16.4,.12,z},0);
                bungalow(house,{},-s*M_PI_2,j+streetID);
                box(house,{-s*6.8,.02,0},{5.9,.05,1.56},0xc2bcac);
                for(double q:{-1.,1.}){
                    auto oak=[tree clone];[house addChildNode:oak];
                    oak.position=xyz({-s*5.14,0,q*6.52});
                    double sz=1.08+.21*cos(j*5+q);
                    oak.scale=xyz({sz,sz,sz});
                    oak.eulerAngles=xyz({0,j+q,0});
                }
                continue;
            }
            auto facade=node(batch,nil,{},0);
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
            // Give exposed end walls depth at intersections and in the gaps between lots.
            int shop=(streetID+j+(s>0?2:0))%4;
            box(facade,{s*4,top,0},{8.32,.28,16.33},0xaaa396);
            box(facade,{s*4,top+.65,2},{2.1,1.25,3.8},0x868580);
            box(facade,{s*4,top+1.3,2},{2.18,.09,3.88},0x454a49);
            for(double end:{-1.,1.}){
                for(int floor=0;floor*3.2<top-2;floor++){
                    double y=1.53+3.2*floor;
                    for(int col=0;col<3;col++){
                        double x=s*(1.43+2.54*col);
                        box(facade,{x,y,end*8.03},{1.54,2.04,.12},0x403935);
                        box(facade,{x,y,end*8.10},{1.36,1.83,.03},white).geometry.firstMaterial=glazing[(col+floor+shop)%4];
                        box(facade,{x,y+.31,end*8.13},{1.4,.075,.045},0xa59a84);
                        box(facade,{x,y-1,end*8.12},{1.78,.13,.32},0xc0b8a4);
                    }
                }
                pipe3(facade,{s*.34,.1,end*8.14},{s*.34,top,end*8.14},.075,0x564e42);
            }
            // A recessed glass door, a shallow canopy and a folded fascia.
            box(facade,{-s*.19,1.31,1.3},{.13,2.42,1.85},0x252620);
            box(facade,{-s*.27,1.43,1.3},{.05,1.94,1.58},0x414f51);
            box(facade,{-s*.31,1.23,1.3},{.045,2.25,.065},0xc0b696);
            box(facade,{-s*.52,2.96,0},{1.12,.14,8.26},paint[shop]);
            auto fascia=node(facade,[SCNPlane planeWithWidth:8.26 height:1.03],{-s*1.09,2.93,0},white);
            fascia.eulerAngles=xyz({0,-s*M_PI_2,0});fascia.geometry.firstMaterial=signs[shop];
            for(double zEdge:{-4.1,4.1})box(facade,{-s*.535,2.93,zEdge},{1.1,1.03,.06},paint[shop]);
            facade.position=[row convertPosition:xyz({s*12.6,0,z}) toNode:batch];
            facade.eulerAngles=xyz({0,yaw,0});
            pipe3(row,{s*10.95,0,z},{s*10.95,5.6,z},.07,0x4e5457);
            pipe3(row,{s*10.95,5.6,z},{s*8,5.6,z},.06,0x4e5457);
            box(row,{s*8,5.56,z},{.9,.15,.29},white,.05);
            auto sapling=[tree clone];[row addChildNode:sapling];
            sapling.position=xyz({s*11.44,.11,z-6});
            sapling.eulerAngles=xyz({0,j*2.39+s,0});
            double h=1.23+.29*sin(j*7+s);
            sapling.scale=xyz({h,h,h});
        }
        [stage addChildNode:batch.flattenedClone];[batch removeFromParentNode];
    };
    for(double x:{0.,72.}){
        block({x,0,27},0,4);block({x,0,-81},0,4);
    }
    block({27,0,-54},-M_PI_2,2);
    block({-27,0,-54},M_PI_2,2);
    block({99,0,-54},-M_PI_2,2);
    // Suspended junction lights leave the rideable pavement unobstructed.
    for(double x:{0.,72.}){
        auto junction=node(sidewalks,nil,{x,0,-54},0);
        for(double side:{-1.,1.}){
            V pole={side*11,0,side*11};
            pipe3(junction,pole,pole+V{0,7.5,0},.105,0x606260);
            V last=pole+V{0,7.38,0};
            for(int i=1;i<=12;i++){
                double t=i/12.;
                V end=pole*(1-t)+V{0,6.35+1.03*(1-t)*(1-t),0};
                pipe3(junction,last,end,.026,0x252725);last=end;
            }
            auto head=node(junction,nil,{side*1.8,5.76,side*1.8},0);
            head.eulerAngles=xyz({0,side>0?0:-M_PI_2,0});
            box(head,{0,0,0},{.53,1.37,.34},0xc2892d,.045);
            box(head,{0,0,.175},{.46,1.30,.04},0x222424);
            for(int k=0;k<3;k++){
                double y=.414*(1-k);
                auto lamp=pipe3(head,{0,y,.18},{0,y,.24},.159,0x272924);
                if(k==(side>0?2:0))lamp.geometry.firstMaterial.emission.contents=rgb(k?0x22f3a1:0xff3823);
                box(head,{0,y+.16,.28},{.33,.028,.2},0x242823);
            }
        }
    }
    for(double d:planters)for(double side:{-1.,1.}){
        V p=planterCenter(d,side);
        box(sidewalks,p,{4,1.04,4},0xc7beb0,.07);
        box(sidewalks,p+V{0,.46,0},{4.06,.14,4.06},0xe3d4bd);
        box(sidewalks,p+V{0,.54,0},{3.72,.03,3.72},0x433124);
        auto sapling=[tree clone];[stage addChildNode:sapling];sapling.position=xyz(p+V{0,.55,0});
        sapling.scale=xyz({.86,.86,.86});
    }
    // A plywood kicker beside the flat route, with visible bracing and a painted lip.
    auto ramp=node(stage,nil,Route(Route::rampStart).p,0);
    ramp.eulerAngles=xyz({0,-M_PI_2,0});
    double run=Route::rampEnd-Route::rampStart,rise=run*Route::rampSlope;
    auto surfaceNode=node(ramp,nil,{1.65,rise*.5,-run*.5},0);
    surfaceNode.eulerAngles=xyz({atan(Route::rampSlope),0,0});
    double length=hypot(run,rise);
    box(surfaceNode,{0,-.054,0},{2.10,.108,length},0xba9260);
    for(double sign:{-1.,1.}){
        box(surfaceNode,{sign*.98,.007,0},{.095,.015,length},0xffcc35);
        for(int j=1;j<=5;j++){
            double f=j*.2;
            box(ramp,{1.65+sign*.93,rise*f*.5,-run*f+.06},{.12,rise*f,.12},0x58412d);
        }
        for(double z:{-.9,.15,1.2})
            box(surfaceNode,{sign*.32,.013,z},{.12,.018,.86},paper).eulerAngles=xyz({0,-sign*.83,0});
    }
    for(int i=0;i<12;i++)box(surfaceNode,{0,.006,(i-5.5)*length/12},{2,.008,.013},0x553f31);
    // Trackside fabric banners on railings, outside the playable verge.
    auto banner=[NSImage imageWithSize:NSMakeSize(640,144) flipped:YES drawingHandler:^BOOL(NSRect rect){
        panel(0,0,640,144,paper);cut(0,0,139,144,redInk);
        type(@"27",23,7,101,paper,0,@"Impact",false);
        type(@"CLAIM DENIED",160,12,88,blackInk,0,@"Impact",false,460);
        return YES;
    }];
    for(double station:{7.,68.,132.})for(double side:{-1.,1.})for(int i=0;i<6;i++){
        Route r(station+i*4.6);
        if(i!=1&&i!=4){
            auto fence=node(sidewalks,nil,r.p+r.right*(side*10.74),0);
            fence.eulerAngles=xyz({0,-r.angle-side*M_PI_2,0});
            for(int j=-8;j<=8;j++)box(fence,{j*.26,.58,0},{.20,.94,.065},0xe3dbc4);
            for(double y:{.4,.85})box(fence,{0,y,0},{4.6,.09,.13},0xb5ae9b);
            continue;
        }
        auto rail=node(sidewalks,nil,r.p+r.right*(side*10.74),0);
        rail.eulerAngles=xyz({0,-r.angle-side*M_PI_2,0});
        for(double x:{-2.22,2.22})pipe3(rail,{x,.12,0},{x,1.47,0},.04,0xa6a59d);
        pipe3(rail,{-2.22,1.47,0},{2.22,1.47,0},.042,0xafada5);
        auto ad=node(rail,[SCNPlane planeWithWidth:4.4 height:.99],{0,.89,.02},white);
        ad.geometry.firstMaterial.diffuse.contents=banner;
    }
    // Flush iron storm drains on the straight sections, clear of the crosswalks.
    for(double s:{9.,29.,71.,96.,140.,160.})for(double side:{-1.,1.}){
        Route r(s);
        auto grate=node(sidewalks,nil,r.p+r.right*(side*4.58),0);
        grate.eulerAngles=xyz({0,-r.angle,0});
        box(grate,{0,.006,0},{.66,.012,1.03},0x514d48);
        box(grate,{0,.013,0},{.57,.004,.94},0x211f1b);
        for(int j=-5;j<=5;j++)box(grate,{0,.017,j*.085},{.57,.006,.034},0x67645e);
        box(grate,{0,.019,0},{.046,.006,.94},0x57544f);
    }
    Route end(Tow::finish);
    for(int i=0;i<20;i++)for(int j=0;j<2;j++)
        box(sidewalks,end.p+end.world({-4.75+.5*i,.012,j*.5}),{.50,.02,.5},(i+j)%2?white:dark);
    [stage addChildNode:sidewalks.flattenedClone];[sidewalks removeFromParentNode];
    for(auto &person:onlookers)person=node(stage,nil,{},0);
    tug=sedan(stage,0xb6321b);
    for(int i=0;i<trafficCount;i++){
        cars[i]=sedan(stage,i%3?0x2d697b:0xe2e1d2);
        cars[i].eulerAngles=xyz({0,(traffic[i].speed?M_PI:0)-Route(traffic[i].start).angle,0});
    }
    deckShadow=node(stage,nil,{},0);
    for(int i=0;i<4;i++){
        auto contact=oval(deckShadow,{0,.004*i,0},{.155+i*.056,.002,.48+i*.072},0x151117);
        contact.castsShadow=NO;contact.opacity=.29-.053*i;
        contact.geometry.firstMaterial.writesToDepthBuffer=NO;
    }
    boardNode=node(stage,nil,{},0);
    box(boardNode,{0,.105,0},{.27,.065,.96},0x232428,.03);
    box(boardNode,{0,.079,0},{.26,.035,.94},0xda472c,.015);
    for(double s:{-1.,1.})for(double z:{-.34,.34})
        pipe3(boardNode,{s*.095,.049,z},{s*.157,.049,z},.049,white);
    for(double z:{-.34,.34})pipe3(boardNode,{-.11,.047,z},{.11,.047,z},.017,0xbfc2ca);
    handle=pipe3(stage,{-.255,0,0},{.255,0,0},.021,0x1b2024);
    for(double s:{-1.,1.}){
        pipe3(handle,{0,s*.07,0},{0,s*.24,0},.029,0x313940);
        for(double a:{.067,.236})pipe3(handle,{0,s*a,0},{0,s*(a+.016),0},.032,0xf6b92c);
    }
    for(auto& n:cable)n=pipe3(stage,{0,0,0},{0,1,0},.024,0xffb12b);
    for(int i=0;i<3;i++){
        gates[i]=node(stage,nil,{},0);
        box(gates[i],{0,.26,0},{3.6,.52,.38},0xb92a1e,.045);
        for(int j=-5;j<=5;j++)box(gates[i],{j*.31,.26,.2},{.14,.48,.02},white).eulerAngles=xyz({0,0,-.32});
        Route at(hurdles[i]);
        gates[i].eulerAngles=xyz({0,-at.angle,0});
        for(double s:{-1.,1.})box(stage,at.p+at.world({1.7*s,.013,5.5}),{.12,.01,3.5},0xffbc30).eulerAngles=xyz({0,-at.angle,0});
    }
}
static void syncTow(){
    const auto &t=currentTow();[SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    for(int i=0;i<5;i++){
        double s=crowdStops[i],side=i%2?-1:1;
        Route sidewalk(s);
        V verge=sidewalk.p+sidewalk.right*(side*6.32);
        double pass=std::clamp((8.-(t.board-verge).len())/4.,0.,1.);
        // The crew steps clear of the tow line before the skater reaches the curb.
        double retreat=std::clamp((t.station-s+11.)/7.,0.,1.);
        auto person=onlookers[i];
        person.position=xyz(verge+sidewalk.right*(side*retreat*2.6)+V{0,.12,0});
        person.eulerAngles=xyz({0,side*1.96-sidewalk.angle,0});
        person.geometry=crewPose[1][int(pass*12)];
    }
    Route route(t.station),tractor(t.towStation());
    Game local=t.man;
    for(auto &part:local.body){
        V v=part-t.board;part={dot(v,route.right),v.y,-dot(v,route.forward)};
    }
    local.side={dot(t.man.side,route.right),t.man.side.y,-dot(t.man.side,route.forward)};
    skater.position=xyz(t.board);skater.eulerAngles=xyz({0,-route.angle,0});
    V foot=t.deckPoint({0,-.115,-.1})-t.board;
    V shoe={dot(foot,route.right),foot.y,-dot(foot,route.forward)};
    local.time=t.time;
    animateRunner(local,skater,fabric,t.phase<=Tow::Ride?&shoe:nullptr,
        t.phase==Tow::Spill?1.:std::min(.83,t.tension/35.+t.compression));
    tug.position=xyz(t.hitch+tractor.world({0,-.78,-2.07}));
    tug.eulerAngles=xyz({0,-tractor.angle,0});
    double groundY=Route::height(t.deck);
    deckShadow.position=xyz({t.deck.x,groundY+.024,t.deck.z});
    deckShadow.opacity=std::clamp(1.-(t.deck.y-groundY)*1.45,0.,1.);
    deckShadow.simdOrientation=simd_mul(simd_quaternion(float(-route.angle),F3{0,1,0}),simd_mul(
        simd_quaternion(float(Route::ramp(t.deck)>0?atan(Route::rampSlope):0),F3{1,0,0}),
        simd_quaternion(float(t.deckYaw()),F3{0,1,0})));
    boardNode.position=xyz(t.deck);
    boardNode.simdOrientation=simd_mul(simd_quaternion(float(-route.angle),F3{0,1,0}),simd_mul(
        simd_quaternion(float(t.deckPitch()),F3{1,0,0}),
        simd_quaternion(float(t.deckYaw()),F3{0,1,0})));
    for(int i=0;i<trafficCount;i++)cars[i].position=xyz(t.vehicle(i));
    for(int i=-1;i<trafficCount;i++){
        SCNNode *car=i<0?tug:cars[i];
        for(SCNNode *child in car.childNodes)if([child.name isEqualToString:@"wheel"])
            child.eulerAngles=xyz({-t.time*(i<0?11.5:traffic[i].speed)/.30,0,0});
    }
    for(int i=0;i<3;i++)gates[i].position=xyz(Route(hurdles[i]).p+V{0,-.56*std::clamp((hurdles[i]+1.5-t.towStation())/1.35,0.,1.),0});
    V wrist=(t.man.body[4]+t.man.body[6])*.5,prev=wrist;
    // The bar follows the hands, which turn with the shoulders toward the hitch.
    V across=unit(t.man.body[6]-t.man.body[4]),ahead=unit({across.z,0,-across.x});
    V hold=ahead*.055+V{0,-.034,0};
    aim(handle,wrist-across*.255,wrist+across*.255);
    handle.position=xyz(wrist+hold);handle.hidden=t.fall>0||t.phase==Tow::Spill;
    prev=wrist=wrist+hold;
    for(int i=0;i<10;i++){
        double u=(i+1)*.1;
        V next=wrist+(t.hitch-wrist)*u;
        next.y-=std::clamp(Tow::slack-(t.hitch-wrist).len()+.075,0.,.55)*4*u*(1-u);
        aim(cable[i],prev,next);cable[i].scale=xyz({1,(next-prev).len(),1});
        cable[i].hidden=t.fall>0||t.phase==Tow::Spill;prev=next;
    }
    V subject=t.man.body[0];
    V right={cos(t.cameraAngle),0,sin(t.cameraAngle)};
    V back={-sin(t.cameraAngle),0,cos(t.cameraAngle)};
    V eye=subject+right*((replay?2.5:.5)-t.lateral()*.24)+back*5.6;
    eye.y=3.2+t.board.y*.35;
    V focus=subject-right*(t.lateral()*.18)-back*4.7;
    focus.y=.56+subject.y*.25;
    bool pov=helmet&&!replay&&(t.phase==Tow::Ready||t.phase==Tow::Ride);
    if(pov){
        // Ride with the head: its offset turns with the spine, so the lens never sees the face from inside.
        V spine=unit(t.man.body[2]-subject),side=t.man.side;
        V face=unit({spine.y*side.z-spine.z*side.y,spine.z*side.x-spine.x*side.z,spine.x*side.y-spine.y*side.x});
        eye=t.man.body[2]-spine*(.15*t.man.stature)+face*(.02*t.man.stature);
        focus=eye-back*5.+V{0,-1.03+std::clamp(t.velocity.y*.13,-.65,.48),0};
    }
    chase.camera.zNear=pov?.205:.5;
    chase.position=xyz(eye);chase.camera.fieldOfView=pov?73:51;
    [chase lookAt:xyz(focus) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    if(pov)chase.simdOrientation=simd_mul(chase.simdOrientation,simd_quaternion(float(t.bank),F3{0,0,1}));
    roadLight.position=xyz(subject+V{-12,12,-7});skyline.position=chase.position;
    [SCNTransaction commit];
}
static void drawTow(){
    const auto &t=currentTow();
    if(t.phase==Tow::Done&&!replay){
        bill(t.won()?@"clocked in":t.released?@"early checkout":@"sick leave",
            t.won()?@"Your commute is no longer reimbursable.":@"The board made it. HR has questions.",
            @[@[@"mileage",cash(t.mileage())],@[[NSString stringWithFormat:@"jumps   × %d",t.cleared],cash(t.cleared*Tow::jumpFee)],
              @[[NSString stringWithFormat:@"close calls   × %d",t.nearMiss],cash(t.nearMiss*Tow::closeFee)],@[@"finish bonus",cash(t.won()?Tow::finishFee:0)]],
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
    if(!helmet||replay)headshot(-15,494,243,t.fall>0?-11:std::clamp(t.sideways()*2.,-7.,7.),t.fall>0?1.:std::min(.83,t.tension/35.+t.compression),t.time);
    if(t.phase==Tow::Spill){type(t.released?@"rope released":@"wipeout",640,540,38,paper,.5);return;}
    if(!replay)prompt(helmet?@"chase cam":@"ride cam",padUI?@"LT":@"C",515);
    if(t.station>61&&t.station<76)type(@"ramp on right",640,156,27,paper,.5);
    if(t.phase==Tow::Ready)type(@"jump at the gold lines",640,161,28,paper,.5);
    for(double start:{Route::first,Route::second})if(t.station>start-13&&t.station<start+Route::arc){
        cut(496,146,288,48,blackInk);
        type(start==Route::first?@"RIGHT   →":@"←   LEFT",640,150,31,0xffdc48,.5);
    }
    for(double d:hurdles)if(d>t.distance()&&d-t.distance()<16&&!(d==hurdles[1]&&t.station<76)&&!((t.launched||Route::ramp(t.board)>0)&&d==hurdles[1])){
        cut(535,161,210,56,redInk);
        type(d-t.distance()<8.6?@"JUMP!":@"get ready",640,166,34,paper,.5);break;
    }
    type(@"rope tension",226,617,20);meter(226,652,178,t.tension/26);
    prompt(@"steer",padUI?@"LS":@"A D",559);
    prompt(@"let go",padUI?@"RB":@"E",601);
    prompt(t.phase==Tow::Ready?@"start":@"jump",padUI?@"A":@"SPACE",643);
}

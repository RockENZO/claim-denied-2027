#include "../Unreal/Source/Claims/TowTape.h"
#include "Elder.h"
#include "KerbScene.h"
static bool street=false,helmet=false;
static Tow tow;
static TowTape streetTape;
static Tow freshTow();
static SCNScene *avenue;
static SCNNode *handle,*chase,*tug,*skater,*boardNode,*cars[trafficCount],*cable[10],*gates[hurdleCount],*roadLight,*skyline;
static const Tow& currentTow(){return replay?streetTape.shown:tow;}
static SCNNode *deckShadow,*hills;
// Green hills behind the houses at the ends of the streets, as in the original. A ring that rides with the
// lens and is drawn before anything else, so every house and tree in front covers it.
static SCNNode *rollingHills(SCNNode *stage){
    constexpr int around=240;constexpr double radius=46;
    auto height=[](double a){
        // Tallest down the north-south avenues, lower east and west, with a dip where the city shows through.
        double ridge=.95*(1.6+2.4*std::pow(std::abs(std::cos(a)),.7)+.9*std::sin(3*a+1.3)+.55*std::sin(7*a+.4)+.25*std::sin(17*a));
        double gap=std::exp(-std::pow(std::remainder(a-1.95,2*M_PI)/.32,2))*2.6;
        return std::max(-.5,ridge-gap);
    };
    // Haze at the foot where the far fields fade out, dark woods, sunlit grass with patches, a paler crest.
    static NSImage *paint=drawn(512,64,^{
        for(int x=0;x<512;x++){
            double patch=.5+.5*std::sin(x*.21+std::sin(x*.05)*2),wood=.5+.5*std::sin(x*1.7)*std::sin(x*.37);
            for(int y=0;y<64;y++){
                double v=y/63.;   // 0 at the foot, 1 at the crest
                double r,g,b;
                if(v<.25){double u=v/.25;r=.64-.30*u;g=.69-.22*u;b=.76-.50*u;}
                else if(v<.42){r=.24+.05*wood;g=.36+.06*wood;b=.20;}
                else{double u=(v-.42)/.58;r=.36+.08*patch+.12*u;g=.54+.07*patch+.08*u;b=.24+.10*u;}
                // Far away: a third of the haze is already in the paint.
                r=r*.58+.64*.42;g=g*.58+.69*.42;b=b*.58+.77*.42;
                wash(x,63-y,1,1,(int(r*255)<<16)|(int(g*255)<<8)|int(b*255));
            }
        }
    });
    std::vector<SCNVector3> p;std::vector<CGPoint> uv;std::vector<unsigned> tri;
    for(int k=0;k<=around;k++){
        double a=k*2*M_PI/around,h=height(a),trees=.35+.3*std::abs(std::sin(a*47));
        double ys[]={-9,-.6,std::min(h,.2+trees),h*.55,h},vs[]={0,.22,.4,.7,1};
        for(int r=0;r<5;r++){
            p.push_back(xyz({radius*std::sin(a),ys[r],-radius*std::cos(a)}));uv.push_back({k/double(around),1-vs[r]});
            if(k&&r){unsigned w=5,j=k*w+r;tri.insert(tri.end(),{j-w-1,j-1,j,j-w-1,j,j-w});}
        }
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
    // Painted, not lit: emission only, with the scene's haze over it.
    auto m=[SCNMaterial material];m.lightingModelName=SCNLightingModelLambert;m.diffuse.contents=NSColor.blackColor;
    m.emission.contents=paint;m.emission.wrapS=SCNWrapModeRepeat;m.emission.contentsTransform=SCNMatrix4MakeScale(6,1,1);
    m.doubleSided=YES;m.writesToDepthBuffer=NO;m.readsFromDepthBuffer=NO;g.firstMaterial=m;
    auto n=node(stage,g,{},0);g.firstMaterial=m;n.renderingOrder=-99;n.castsShadow=NO;
    return n;
}
static int streetDents[trafficCount];
// Shop buildings are merged row by row. The night crew needs to know where each one stands.
struct Shopfront {simd_float4x4 at;double side,top;};
static std::vector<Shopfront> shopfronts;
static void makeStreet(){
    shopfronts.clear();avenue=[SCNScene scene];auto stage=avenue.rootNode;
    chase=node(stage,nil,{},0);chase.camera=showLens();chase.camera.zFar=176;
    skater=node(stage,nil,{},0);
    skyline=[sky clone];[stage addChildNode:skyline];
    hills=rollingHills(stage);
    avenue.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;
    avenue.fogColor=rgb(0xa3b1c4);avenue.fogStartDistance=28;avenue.fogEndDistance=116;
    roadLight=[keyLight clone];
    roadLight.light=[keyLight.light copy];
    roadLight.light.orthographicScale=23;
    roadLight.light.shadowBias=.55;
    roadLight.light.shadowColor=[NSColor colorWithWhite:0 alpha:.76];
    [stage addChildNode:roadLight];
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=530;fill.light.color=rgb(0xcddcf0);
    // Fixed scenery is merged block by block, so only the streets in view are drawn.
    std::map<std::pair<int,int>,SCNNode*> plots;
    auto plot=[&](V at){
        auto &n=plots[{int(std::floor((at.x+12)/48)),int(std::floor((at.z+12)/50))}];
        if(!n)n=node(stage,nil,{},0);
        return n;
    };
    auto merge=[&](SCNNode *n){[stage addChildNode:fused(n)];[n removeFromParentNode];};
    auto asphalt=skin(@"asphalt_02_diff_1k",@"asphalt_02_nor_gl_1k");
    repeatMap(asphalt.diffuse,surface(@"asphalt_02_diff_1k"),88,56);
    repeatMap(asphalt.normal,surface(@"asphalt_02_nor_gl_1k"),88,56);
    auto road=node(stage,[SCNPlane planeWithWidth:520 height:330],{180,0,-115},white);
    road.eulerAngles=xyz({-M_PI_2,0,0});road.geometry.firstMaterial=asphalt;
    // Lane paint between two points on a road's centre line.
    auto markings=[&](V from,V to){
        double length=(to-from).len();V way=(to-from)*(1/length);
        auto paint=node(stage,nil,{},0);
        auto stripe=node(paint,nil,from,0);stripe.eulerAngles=xyz({0,atan2(-way.x,-way.z),0});
        for(double sign:{-1.,1.}){
            box(stripe,{4.85*sign,.008,-length*.5},{.1,.01,length},white);
            for(double u=2;u<length-1;u+=4)
                box(stripe,{1.62*sign,.008,-u},{.09,.01,2.25},0xffdf90);
        }
        merge(paint);
    };
    for(double x:avenues){
        markings({x,0,43},{x,0,-47});markings({x,0,-61},{x,0,-197});markings({x,0,-211},{x,0,-267});
        for(double z:crossings)for(double sign:{-1.,1.})for(int k=-5;k<=5;k++){
            box(plot({x,0,z}),{x+k*.85,.01,z+sign*6.4},{.46,.01,2.18},0xe2dfd3);
            box(plot({x,0,z}),{x+sign*6.4,.01,z+k*.85},{2.18,.01,.46},0xe2dfd3);
        }
    }
    for(double z:crossings){
        markings({-63,0,z},{-7,0,z});markings({367,0,z},{423,0,z});
        for(int i=0;i<4;i++)markings({avenues[i]+7,0,z},{avenues[i+1]-7,0,z});
    }
    auto turf=vergeTexture();
    // Four-way junctions. Pavement and turf use the same offsets as the wheel model.
    const double west[]={-64,5,77,173,269,365},easternEdge[]={-5,67,163,259,355,424};
    const double north[]={-49,-199,-262},south[]={42,-59,-209};
    for(int i=0;i<6;i++)for(int k=0;k<3;k++){
        auto block=node(stage,nil,{},0);
        double w=easternEdge[i]-west[i],h=south[k]-north[k],x=west[i]+w/2,z=north[k]+h/2;
        auto lot=box(block,{x,.054,z},{w,.108,h},white,.05);
        lot.geometry.firstMaterial=cement(w/3,h/3,0xd5d2c8);
        auto walk=node(block,[SCNPlane planeWithWidth:w height:h],{x,.109,z},white);
        walk.eulerAngles=xyz({-M_PI_2,0,0});
        walk.geometry.firstMaterial=pavement(w/2.8,h/2.8);
        auto lawn=box(block,{x,.06,z},{w-5,.12,h-5},white);
        repeatMap(lawn.geometry.firstMaterial.diffuse,turf,(w-5)/4,(h-5)/4);
        auto grass=node(block,[SCNPlane planeWithWidth:w-5 height:h-5],{x,.122,z},white);
        grass.eulerAngles=xyz({-M_PI_2,0,0});
        repeatMap(grass.geometry.firstMaterial.diffuse,turf,(w-5)/4,(h-5)/4);
        for(double edge:{south[k]-1.25,north[k]+1.25})for(int j=1;j<w/2;j++)box(block,{west[i]+2*j,.111,edge},{.018,.004,2.47},0x716e66);
        for(double edge:{west[i]+1.25,easternEdge[i]-1.25})for(int j=1;j<h/2;j++)box(block,{edge,.111,north[k]+2*j},{2.47,.004,.018},0x716e66);
        merge(block);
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
                // Every fifth lot or so is a brick walk-up with its stair on the front, as in the original.
                bool flats=(j*7+streetID*5+(s>0?2:0))%5==0;
                if(flats)walkup(house,{s*.6,0,0},-s*M_PI_2,j+streetID);
                else bungalow(house,{},-s*M_PI_2,j+streetID);
                box(house,{-s*6.8,.02,0},{5.9,.05,1.56},0xc2bcac);
                // A concrete driveway from a dropped kerb across the pavement to the side of the house,
                // where the gap to the next lot allows. Some keep a pickup on it and a shed behind.
                bool room=j+1<count&&(j+1+streetID)%3!=0;
                if(room&&(j+streetID+(s>0?1:0))%2==0){
                    double dz=-9;
                    auto drive=node(house,nil,{0,0,dz},0);
                    box(drive,{-s*3.6,.006,0},{15.6,.012,3.1},0xbcb6a8);
                    for(double x=-11;x<=4;x+=2.6)box(drive,{s*x,.0125,0},{.03,.002,3.1},0x8d877b);
                    auto lip=box(drive,{-s*11.62,-.06,0},{.5,.012,3.1},0xb2ac9e);lip.eulerAngles=xyz({0,0,s*.24});
                    for(double e:{-1.,1.})box(drive,{-s*11.4,-.05,e*1.62},{.5,.13,.14},0xc8c2b4);   // splayed kerb ends
                    int kept=(j*3+streetID+(s>0?1:0))%3;
                    if(kept!=1){
                        constexpr int coats[]={0x7b2a22,0x2f4b6a,0xd9d1bc,0x4b5a3a};
                        auto truck=motor(drive,Pickup,coats[(j+streetID)%4]);
                        truck.position=xyz({s*1.2,.012,0});truck.eulerAngles=xyz({0,-s*M_PI_2,0});
                    }
                    if(kept!=2)shed(house,{s*8.6,0,dz+.4},-s*M_PI_2,j+streetID);
                }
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
            facade.eulerAngles=xyz({0,yaw,0});shopfronts.push_back({facade.simdTransform,s,top});
            pipe3(row,{s*10.95,0,z},{s*10.95,5.6,z},.07,0x4e5457);
            pipe3(row,{s*10.95,5.6,z},{s*8,5.6,z},.06,0x4e5457);
            box(row,{s*8,5.56,z},{.9,.15,.29},white,.05).name=@"streetlamp";
            auto sapling=[tree clone];[row addChildNode:sapling];
            sapling.position=xyz({s*11.44,.11,z-6});
            sapling.eulerAngles=xyz({0,j*2.39+s,0});
            double h=1.23+.29*sin(j*7+s);
            sapling.scale=xyz({h,h,h});
        }
        [stage addChildNode:fused(batch)];[batch removeFromParentNode];
    };
    // Houses wherever the tow can see them.
    for(int i=0;i<5;i++){
        double x=avenues[i];bool ahead=i%2==0;   // ridden southward, or the start
        if(ahead)block({x,0,27},0,4);else block({x,0,i==1?27.:-9.},0,i==1?4:2);
        block({x,0,-81},0,i?6:4);
        if(i)block({x,0,-231},0,2);
    }
    block({27,0,-54},-M_PI_2,2);block({-27,0,-54},M_PI_2,2);block({27,0,-204},-M_PI_2,2);
    for(double z:crossings){
        for(double x:{99.,195.,291.})block({x,0,z},-M_PI_2,3);
        block({387,0,z},-M_PI_2,2);
    }
    // Suspended junction lights leave the rideable pavement unobstructed.
    for(double z:crossings)for(double x:avenues){
        auto junction=node(plot({x,0,z}),nil,{x,0,z},0);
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
        V p=planterCenter(d,side);auto sidewalks=plot(p);
        box(sidewalks,p,{4,1.04,4},0xc7beb0,.07);
        box(sidewalks,p+V{0,.46,0},{4.06,.14,4.06},0xe3d4bd);
        box(sidewalks,p+V{0,.54,0},{3.72,.03,3.72},0x433124);
        auto sapling=[tree clone];[stage addChildNode:sapling];sapling.position=xyz(p+V{0,.55,0});
        sapling.scale=xyz({.86,.86,.86});
    }
    // A plywood kicker beside the flat route, with visible bracing and a painted lip.
    for(double start:Route::ramps){
    auto kicker=node(stage,nil,{},0);
    auto ramp=node(kicker,nil,Route(start).p,0);
    ramp.eulerAngles=xyz({0,-Route(start).angle,0});
    double run=Route::rampRun,rise=run*Route::rampSlope;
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
    merge(kicker);
    }
    // Trackside fabric banners on railings, outside the playable verge.
    auto banner=[NSImage imageWithSize:NSMakeSize(640,144) flipped:YES drawingHandler:^BOOL(NSRect rect){
        panel(0,0,640,144,paper);cut(0,0,139,144,redInk);
        type(@"27",23,7,101,paper,0,@"Impact",false);
        type(@"CLAIM DENIED",160,12,88,blackInk,0,@"Impact",false,460);
        return YES;
    }];
    for(double station:{7.,68.,132.,188.,284.,376.,438.,522.,612.,672.,758.,850.,906.})for(double side:{-1.,1.})for(int i=0;i<6;i++){
        Route r(station+i*4.6);auto sidewalks=plot(r.p);
        if(i!=1&&i!=4){
            auto fence=node(sidewalks,nil,r.p+r.right*(side*10.74),0);
            fence.eulerAngles=xyz({0,-r.angle-side*M_PI_2,0});
            // Chain link, as in the original. One garden keeps its pickets.
            if((station!=68&&station!=522)||side>0){wireFence(fence);continue;}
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
    // A motorhome and a trailer between the houses, shrubs on the lawns.
    struct Van2 {V at;double yaw;bool towed;};
    for(auto &v:{Van2{{-15.2,.12,.4},-M_PI_2,false},Van2{{36,.12,-54+15.4},0,true},Van2{{72+15.6,.12,-108},M_PI_2,false},Van2{{36.6,.12,-54-16.2},M_PI,false},
        Van2{{72-15.4,.12,-144},-M_PI_2,true},Van2{{108,.12,-204+15.4},0,false},Van2{{168-15.6,.12,-126},-M_PI_2,false},Van2{{168+15.4,.12,-90},M_PI_2,true},
        Van2{{204,.12,-54-16},M_PI,false},Van2{{264+15.6,.12,-144},M_PI_2,false},Van2{{264-15.4,.12,-108},-M_PI_2,true},Van2{{300,.12,-204+15.6},0,false},Van2{{360+15.6,.12,-162},M_PI_2,false}})
        camper(plot(v.at),v.at,v.yaw,v.towed);
    for(int i=0;i<110;i++){double s=i<34?2+5.4*i:184+(i-34)*10.,side=i%2?-1:1;Route r(s);V at=r.p+r.right*(side*(11.7+.35*sin(i*2.)));at.y=.1;
        if(Route::roadOffset(at)>11)shrub(plot(at),at,.72+.22*sin(i*3.1),i);}
    // Flush iron storm drains on the straight sections, clear of the crosswalks.
    for(double s:{9.,29.,71.,96.,140.,160.,192.,228.,280.,322.,372.,418.,466.,520.,562.,610.,648.,702.,756.,798.,846.,882.,930.})for(double side:{-1.,1.}){
        Route r(s);auto sidewalks=plot(r.p);
        auto grate=node(sidewalks,nil,r.p+r.right*(side*4.58),0);
        grate.eulerAngles=xyz({0,-r.angle,0});
        box(grate,{0,.006,0},{.66,.012,1.03},0x514d48);
        box(grate,{0,.013,0},{.57,.004,.94},0x211f1b);
        for(int j=-5;j<=5;j++)box(grate,{0,.017,j*.085},{.57,.006,.034},0x67645e);
        box(grate,{0,.019,0},{.046,.006,.94},0x57544f);
    }
    Route end(Tow::finish);
    for(int i=0;i<20;i++)for(int j=0;j<2;j++)
        box(plot(end.p),end.p+end.world({-4.75+.5*i,.012,j*.5}),{.50,.02,.5},(i+j)%2?white:dark);
    for(auto &q:plots)merge(q.second);
    makeKerb(stage);
    // The original's red and white pickup does the towing.
    tug=motor(stage,Pickup,0xa3201a,true,0xeeebe0);
    constexpr int coats[]={0xd9d0b4,0xeeece4,0x8fb0c4,0xe0a81c,0xd8d6cc,0x24362c,0x17181b,0xb8c6cc,0x6d2a26};
    std::fill(std::begin(streetDents),std::end(streetDents),0);
    for(int i=0;i<trafficCount;i++){
        // The first street has its own cars. Later ones repeat a model, its paint and its driver.
        cars[i]=nil;
        if(i>=24){
            int same=0;for(int j=0;j<24;j++)same+=traffic[j].model==traffic[i].model&&(traffic[j].speed>0)==(traffic[i].speed>0);
            int pick=same?i%same:-1;
            for(int j=0;j<24&&pick>=0;j++)if(traffic[j].model==traffic[i].model&&(traffic[j].speed>0)==(traffic[i].speed>0)&&!pick--){cars[i]=[cars[j] clone];[stage addChildNode:cars[i]];}
        }
        if(!cars[i])cars[i]=motor(stage,traffic[i].model,coats[i%9],traffic[i].speed>0);
        cars[i].eulerAngles=xyz({0,(traffic[i].speed?M_PI:0)-Route(traffic[i].start).angle,0});
    }
    deckShadow=node(stage,nil,{},0);
    for(int i=0;i<4;i++){
        auto contact=oval(deckShadow,{0,.004*i,0},{.43+i*.05,.002,.43+i*.05},0x151117);
        contact.castsShadow=NO;contact.opacity=.29-.053*i;
        contact.geometry.firstMaterial.writesToDepthBuffer=NO;
    }
    boardNode=node(stage,nil,{},0);
    steelLid(boardNode);
    handle=pipe3(stage,{-.255,0,0},{.255,0,0},.021,0x1b2024);
    for(double s:{-1.,1.}){
        pipe3(handle,{0,s*.07,0},{0,s*.24,0},.029,0x313940);
        for(double a:{.067,.236})pipe3(handle,{0,s*a,0},{0,s*(a+.016),0},.032,0xf6b92c);
    }
    for(auto& n:cable)n=pipe3(stage,{0,0,0},{0,1,0},.017,0xe8e3d4);
    for(int i=0;i<hurdleCount;i++){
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
    syncKerb(t);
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
    // Attitude of the lid against the road; the round lid digs in one edge through a turn.
    auto attitude=simd_mul(simd_mul(simd_quaternion(float(-t.deckRoll()),F3{0,0,1}),simd_quaternion(float(t.deckPitch()),F3{1,0,0})),
        simd_quaternion(float(t.deckYaw()),F3{0,1,0}));
    // Drawn feet stand inside the rim and tip with the lid. The physics keeps its own ankles, so a
    // spill crosses back to them over its first moments.
    double planted=t.phase<=Tow::Ride?1:1-Game::ease(t.fall/.16);
    if(planted>0)for(int s=0;s<2;s++){
        F3 q=simd_act(attitude,F3{s?.10f:-.10f,.115f+.15f*float(local.stature),s?.235f:-.17f});
        V &ankle=local.body[8+2*s];ankle=ankle*(1-planted)+V{q.x,q.y,q.z}*planted;
    }
    const double keep=t.phase==Tow::Spill?1-Game::ease(t.fall/.28):0;
    if(t.phase<=Tow::Ride||keep>0){
        F3 q=simd_act(attitude,F3{0,-.115f,-.1f});shoe={q.x,q.y,q.z};
        auto level=simd_inverse(attitude);
        held.on=true;held.up=simd_act(attitude,F3{0,1,0});
        held.under=[level](F3 p){F3 q=simd_act(level,p);double r=std::hypot(q.x,q.z);return r>.485?-1.:Tow::lidTop(r)-q.y;};
    }
    // Both hands close round the grips of the tow bar, which lies square to the cable. The bar goes where the arms hold it.
    F3 middle={},along={1,0,0};
    {
        F3 w[2],o[2];V pull=t.hitch-t.board;F3 back=-F3{float(dot(pull,route.right)),float(pull.y),-float(dot(pull,route.forward))};
        for(int s=0;s<2;s++)w[s]=point(local.body[4+2*s]);
        back+=(w[0]+w[1])*.5f;along=simd_normalize(w[1]-w[0]);back=simd_normalize(back-along*simd_dot(back,along));
        auto frame=simd_quaternion(simd_matrix(along,simd_cross(back,along),back));
        for(int s=0;s<2;s++)o[s]=w[s]-simd_act(frame,railWrist(palmOf(independent(look)?look:-1,s),s,local.stature,.029f));
        middle=(o[0]+o[1])*.5f;
        auto take=[&]{for(int s=0;s<2;s++){auto &h=extra.hold[s];h=Clasp{};h.turn=h.close=1;h.radius=.029f;h.frame=frame;h.placed=true;h.at=middle+along*(s?.155f:-.155f);}};
        take();
        if(t.phase<=Tow::Ride||keep>0){
            // Arms at full stretch pull the bar in until both hands reach it.
            const float size=local.stature;extra.still=true;animateRunner(local,skater,fabric,&shoe);extra.still=false;
            for(int pass=0;pass<2;pass++)for(int s=0;s<2;s++){
                int b=13+8*s;auto &h=extra.hold[s];F3 arm=h.at+simd_act(frame,railWrist(palmOf(independent(look)?look:-1,s),s,size,.029f))-Stance::joint(b,size);
                float far=simd_length(arm),full=(simd_distance(restPos[b],restPos[b+1])+simd_distance(restPos[b+1],restPos[b+2]))*size*.985f;
                if(far>full){F3 d=arm*((far-full)/far);middle-=d-along*simd_dot(d,along);take();}
            }
        }
        if(t.phase>Tow::Ride&&keep<=0)extra.grab(0,0);
    }
    static Stance stood;
    if(keep>0){
        // Off the lid with the same ankles, elbows and palms that were riding it.
        stood=Stance::between(float(local.stature),[&]{animateRunner(local,skater,fabric,&shoe);},[&]{held={};extra.limp=0;extra.grab(0,0);animateRunner(local,skater,fabric);});
        held={};extra.from=&stood;extra.keep=float(keep);extra.grab(0,float(std::max(0.,keep*2-1)));
    }
    extra.limp=float(1-planted);wounds=t.startInjury+Career::damage(t.damage,0,life.performer().damageScale());
    if(t.phase>Tow::Ride)extra.ground=[&](F3 p){V at=t.board+route.world({p.x,0,p.z});return float(Route::height(at)-t.board.y)-p.y;};
    animateRunner(local,skater,fabric,t.phase<=Tow::Ride?&shoe:nullptr,
        t.phase==Tow::Spill?1.:std::min(.83,t.tension/35.+t.compression));
    held={};extra.limp=-1;extra.from=nullptr;extra.keep=0;extra.ground=nullptr;extra.grab(0,0);wounds=-1;
    V palms[2];
    for(int s=0;s<2;s++){F3 p=middle+along*(s?.255f:-.255f);palms[s]=t.board+route.world({p.x,p.y,p.z});}
    tug.position=xyz(t.hitch+tractor.world({0,-.78,-2.52}));
    tug.eulerAngles=xyz({0,-tractor.angle,0});
    double groundY=Route::height(t.deck);
    deckShadow.position=xyz({t.deck.x,groundY+.024,t.deck.z});
    deckShadow.opacity=std::clamp(1.-(t.deck.y-groundY)*1.45,0.,1.);
    deckShadow.simdOrientation=simd_mul(simd_quaternion(float(-route.angle),F3{0,1,0}),simd_mul(
        simd_quaternion(float(Route::ramp(t.deck)>0?atan(Route::rampSlope):0),F3{1,0,0}),
        simd_quaternion(float(t.deckYaw()),F3{0,1,0})));
    boardNode.position=xyz(t.deck);
    boardNode.simdOrientation=simd_mul(simd_quaternion(float(-route.angle),F3{0,1,0}),attitude);
    for(int i=0;i<trafficCount;i++){
        auto &c=t.cars[i];V f=t.heading(i),spot=t.vehicle(i);
        // Nothing beyond the haze, and nobody waiting for their cue.
        cars[i].hidden=(spot-t.board).len()>130||t.time<traffic[i].wake;
        if(cars[i].hidden&&!c.dents)continue;
        cars[i].position=xyz(spot+V{0,c.heave,0});
        // Nose toward the heading, then rock on the springs: pitch about the axle line, roll about the length.
        cars[i].simdOrientation=simd_mul(simd_quaternion(float(atan2(-f.x,-f.z)),F3{0,1,0}),
            simd_mul(simd_quaternion(float(c.pitch),F3{1,0,0}),simd_quaternion(float(-c.roll),F3{0,0,1})));
        spinWheels(cars[i],(t.road(i)*traffic[i].speed+(traffic[i].speed?-1:1)*t.lost[i])/trim(traffic[i].model).radius);
        int mark=c.dents*1000;for(int k=0;k<c.dents;k++)mark+=int(c.dent[k].deep*400);
        if(mark!=streetDents[i]){streetDents[i]=mark;crumple(cars[i],c.dent.data(),c.dents);smashLamps(cars[i],c.dent.data(),c.dents);}
    }
    spinWheels(tug,t.time*11.5/trim(Pickup).radius);
    for(int i=0;i<hurdleCount;i++)gates[i].position=xyz(Route(hurdles[i]).p+V{0,-.56*std::clamp((hurdles[i]+1.5-t.towStation())/1.35,0.,1.),0});
    V wrist=(palms[0]+palms[1])*.5,prev=wrist;
    aim(handle,palms[0],palms[1]);handle.hidden=t.fall>0||t.phase==Tow::Spill;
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
    Cutaway::film(chase,avenue.rootNode,skater);
    roadLight.position=xyz(subject+V{-12,12,-7});skyline.position=chase.position;
    hills.position=xyz({eye.x,0,eye.z});nightFollow(subject,back*-1);
    [SCNTransaction commit];
}
static NSArray *receipt(const Tow &t){
    NSMutableArray *rows=[NSMutableArray arrayWithObject:@[@"mileage",cash(t.mileage())]];
    [rows addObject:@[[NSString stringWithFormat:@"jumps   × %d     close calls   × %d",t.cleared,t.nearMiss],cash(t.cleared*Tow::jumpFee+t.nearMiss*Tow::closeFee)]];
    [rows addObject:@[[NSString stringWithFormat:@"bins × %d   mail × %d   slid %d yd%@",t.kerb.bins(),t.kerb.mail(),t.yards(),t.strikes?@"   car":@""],cash(t.extras())]];
    if(t.claims())[rows addObject:@[[NSString stringWithFormat:@"third-party claims   × %d",t.kerb.bystanders()],cash(-t.claims())]];
    [rows addObject:@[@"finish bonus",cash(t.won()?Tow::finishFee:0)]];
    return rows;
}
static Booth::Script::Moment ending(const Tow &t){
    using S=Booth::Script;
    return t.strikes?S::TowCar:t.kerb.bystanders()?S::Public:t.won()?S::TowWon:t.released?S::TowReleased:S::TowLost;
}
static void drawTow(){
    const auto &t=currentTow();
    if(t.phase==Tow::Done&&!replay){
        settlement(t.man.worst,t.man.impact,t.won()?@"clocked in":t.released?@"early checkout":@"sick leave",
            Booth::caption(ending(t)),
            receipt(t),
            cash(t.score()));
        Sheet::standing(Sheet::RushHour);
        resultPortrait(t.won()?0:1);return;
    }
    clockBug(std::max(0.,Tow::clockLimit-t.time),@"rush hour");
    NSArray *counts=@[@"",[NSString stringWithFormat:@"%d yd",t.yards()],[NSString stringWithFormat:@"%d/1",std::min(1,t.strikes)],
        [NSString stringWithFormat:@"%d/%d",t.kerb.bins(),Tow::binGoal],[NSString stringWithFormat:@"%d/%d",t.kerb.mail(),Tow::mailGoal]];
    for(int k=0;k<5;k++)streetIcon(k,tileX(k,5),t.goal(k),counts[k]);
    earnings(t.score(),[NSString stringWithFormat:@"%d/%d jumps   %d close calls",t.cleared,hurdleCount,t.nearMiss]);
    panel(1206,193,9,317,blackInk);panel(1208,193,5,315,paper);checkers(1193,165);
    double marker=502-304*t.distance()/Tow::finish;
    disc(1210,marker,14,blackInk);disc(1210,marker,10,redInk);
    if(!helmet||replay)headshot(-15,494,243,t.fall>0?-11:std::clamp(t.sideways()*2.,-7.,7.),t.fall>0?1.:std::min(.83,t.tension/35.+t.compression),t.time,t.startInjury+Career::damage(t.damage,0,life.performer().damageScale()));
    if(t.phase==Tow::Spill){banner(t.released?@"rope released":@"wipeout");return;}
    // The nearest thing that can hurt wins the one message slot.
    double jump=0;int turn=0;bool up=false;
    for(double d:hurdles)if(d>t.distance()&&d-t.distance()<16&&std::abs(t.lateral())<2.9&&(Route::rampBefore(d)<0||(t.station>d-11&&Route::ramp(t.board)==0&&t.board.y<.9))){jump=d-t.distance();break;}
    for(auto &leg:Route::plan.leg)if(leg.turn&&t.station>leg.to-13&&t.station<leg.to+Route::arc)turn=leg.turn;
    for(double start:Route::ramps)up|=t.station>start-16&&t.station<start-1;
    if(jump)banner(jump<8.6?@"JUMP!":@"get ready",nil,redInk);
    else if(turn)banner(turn>0?@"RIGHT   →":@"←   LEFT",nil,blackInk,0xffdc48);
    else if(up)banner(@"ramp on the right");
    else if(t.phase==Tow::Ready)banner(@"hold on for 940 m",@"jump at the gold lines");
    type(@"rope tension",226,617,20);meter(226,652,178,t.tension/26);
    if(!replay)controls({{helmet?@"chase cam":@"ride cam",padUI?@"LT":@"C"},{@"steer",padUI?@"LS":@"A D"},{@"bail out",padUI?@"RB":@"E"},
                         {t.phase==Tow::Ready?@"start":@"jump",padUI?@"A":@"SPACE"}});
}

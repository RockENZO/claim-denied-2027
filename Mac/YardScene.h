// The block behind the launch garden, after the 2007 backyard level: garden with a dog, sunflowers and
// picket fence; patio, swings and trampoline; court and greenhouse; pool; repair shop; live road; building site.
static SCNNode *sedan(SCNNode *parent,int paint);
static SCNNode *looseNodes[Yard::looseCount],*vehicles[Yard::vehicleCount],*panes[Yard::paneCount],*shards[Yard::paneCount];
static SCNNode *liftCar,*liftArms,*parkedCar,*redWreck,*bedNode,*waters[2],*rings3[6],*spray[26],*pouch,*strands[2][10],*dogTail,*dogLeg,*dogHead,*bather,*worker,*walker,*swings[2],*crowns[2];
static SCNScene *yardStage;
static double easeIn(double t){t=std::clamp(t,0.,1.);return t*t*(3-2*t);}
static int dentsShown[Yard::vehicleCount+1];
static NSImage *drawn(double w,double h,void(^ink)(void)){
    return [NSImage imageWithSize:NSMakeSize(w,h) flipped:YES drawingHandler:^BOOL(NSRect){ink();return YES;}];
}
static void wash(double x,double y,double w,double h,int col,double alpha=1){
    [[rgb(col) colorWithAlphaComponent:alpha] setFill];NSRectFillUsingOperation(NSMakeRect(x,y,w,h),NSCompositingOperationSourceOver);
}
static void print(NSString *s,double x,double y,double size,int color,NSString *face=@"Impact"){
    auto look=@{NSFontAttributeName:[NSFont fontWithName:face size:size]?:[NSFont boldSystemFontOfSize:size],NSForegroundColorAttributeName:rgb(color)};
    NSSize box=[s sizeWithAttributes:look];[s drawAtPoint:NSMakePoint(x-box.width/2,y) withAttributes:look];
}
static SCNNode *slab(SCNNode *parent,V p,double w,double d,SCNMaterial *m){
    auto n=node(parent,[SCNPlane planeWithWidth:w height:d],p,white);n.eulerAngles=xyz({-M_PI_2,0,0});n.geometry.firstMaterial=m;n.castsShadow=NO;return n;
}
static SCNMaterial *tiled(NSImage *im,double x,double y,int tint=0xffffff){
    auto m=[SCNMaterial material];repeatMap(m.diffuse,im,x,y);m.multiply.contents=rgb(tint);m.doubleSided=YES;return m;
}
static SCNGeometry *lawn(double from,double to,bool dirt){
    std::vector<SCNVector3> pts,normals;std::vector<CGPoint> uv;std::vector<unsigned> tri;
    constexpr double cell=.25;unsigned across=136,rows=unsigned(std::lround((to-from)/cell));
    for(unsigned j=0;j<=rows;j++)for(unsigned i=0;i<=across;i++){
        double x=(double(i)-68)*cell,z=-from-j*cell,h=Yard::inPool(x,z)?0:Yard::ground(x,z);
        auto at=[&](double u,double v){return Yard::inPool(u,v)?0:Yard::ground(u,v);};
        pts.push_back(xyz({x,h,z}));normals.push_back(xyz(unit({(h-at(x+.05,z))*20,1,(h-at(x,z+.05))*20})));
        uv.push_back(CGPointMake(x/5,z/5));
        if(i&&j){
            unsigned w=across+1,k=j*w+i;bool hole=false;
            for(double u:{x-cell,x})for(double v:{z,z+cell})hole|=Yard::oval(u,v,Yard::pool,Yard::poolA,Yard::poolB)<1.02;
            if(!hole)tri.insert(tri.end(),{k-w-1,k-w,k,k-w-1,k,k-1});
        }
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:pts.data() count:pts.size()],[SCNGeometrySource geometrySourceWithNormals:normals.data() count:pts.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
    if(dirt){repeatMap(geo.firstMaterial.diffuse,surface(@"dry_ground_rocksDiffuse"),1,1);repeatMap(geo.firstMaterial.normal,surface(@"dry_ground_rocksnor_gl"),1,1);}
    else{repeatMap(geo.firstMaterial.diffuse,vergeTexture(),1.25,1.25);geo.firstMaterial.multiply.contents=rgb(0xa8e39a);}
    geo.firstMaterial.doubleSided=YES;return geo;
}
// Both trucks are flatbeds like the original's; the load decides how the landing goes.
static void flatbed(SCNNode *car,bool soft){
    int paint=soft?0x2d5f8a:0x6fa7ad;
    box(car,{2.45,1.02,0},{1.62,.92,2.02},paint,.07);box(car,{2.28,1.86,0},{1.3,.92,1.92},paint,.12);
    auto glass=[SCNMaterial material];glass.lightingModelName=SCNLightingModelPhysicallyBased;glass.diffuse.contents=rgb(0x22303a);glass.metalness.contents=@.6;glass.roughness.contents=@.12;
    auto pane=[&](V p,V s){auto n=box(car,p,s,white,.02);n.geometry.firstMaterial=glass;};
    pane({2.94,1.92,0},{.03,.62,1.66});for(double z:{-.965,.965})pane({2.36,1.92,z},{.82,.56,.03});
    box(car,{3.28,.78,0},{.06,.42,1.5},0x1c1f22,.02);for(int i=0;i<5;i++)box(car,{3.32,.64+.07*i,0},{.02,.025,1.44},0x8e9599);
    box(car,{3.33,.46,0},{.16,.2,2.06},0xb9bec0,.04);
    for(double z:{-.82,.82}){oval(car,{3.3,.84,z},{.05,.13,.13},0xfff6d8);box(car,{2.75,1.62,z*1.42},{.06,.34,.2},0x23272a,.02);}
    box(car,{-.3,.62,0},{5.6,.18,.86},0x24272b);box(car,{-.95,.95,0},{4.9,.14,2.24},0x7a6248);
    for(int i=0;i<11;i++)box(car,{-3.2+.45*i,1.03,0},{.41,.03,2.2},i%2?0x8d7356:0x7d6549);
    for(double z:{-1.12,1.12})box(car,{-.95,.93,z},{4.92,.2,.05},0x3c4145);
    for(double z:{-.9,.9})box(car,{-3.42,.74,z},{.05,.14,.28},0xb3221b);
    for(double x:{2.35,-1.5,-2.55})for(double s:{-1.,1.}){
        auto wheel=node(car,nil,{x,.42,s*.92},0);wheel.name=@"wheel";
        auto tire=pipe3(wheel,{0,0,-.14},{0,0,.14},.42,0x17191b);((SCNCylinder*)tire.geometry).radialSegmentCount=26;
        pipe3(wheel,{0,0,0},{0,0,s*.15},.25,0xa9adb0);for(int i=0;i<6;i++)oval(wheel,{.16*cos(i*1.047),.16*sin(i*1.047),s*.15},{.026,.026,.02},0x50565a);
    }
    if(soft){
        for(int i=0;i<3;i++)for(int k=0;k<2;k++)box(car,{-2.05+2.2*k,1.22+.235*i,.03*(i%2)},{2.12,.22,2.0},i%2?0xdfe6ee:0xf3efe4,.09);
        for(int k=0;k<2;k++)for(int j=0;j<5;j++)box(car,{-2.95+2.2*k+.45*j,1.806,0},{.02,.006,1.9},0x9fb3c8);
    }else for(int i=0;i<3;i++)for(int k=0;k<7;k++)box(car,{-.95+.07*((i*5+k*3)%4),1.2+.17*i,-.81+.27*k},{4.3,.15,.25},(i+k)%3?0xe1c48d:0xd2b074,.01);
    if(!soft)for(double x:{-2.4,.5})box(car,{x,1.44,0},{.07,.56,1.96},0x2e3236);
    auto shade=oval(car,{0,.03,0},{3.7,.002,1.25},0x0d1015);shade.opacity=.4;shade.castsShadow=NO;
}
static SCNNode *person(SCNNode *stage,int role,V p,double yaw){
    auto n=node(stage,nil,p,0);n.eulerAngles=xyz({0,yaw,0});n.geometry=crewPose[role][0];return n;
}
static void crumple(SCNNode *car,const Yard::Dent *dents,int count,bool parked);
static SCNNode *looseModel(SCNNode *stage,int kind,int index){
    auto n=node(stage,nil,{},0);V h=Yard::spec(kind).h;
    auto legs=[&](double w,double d,double y0,double y1,int col,double r=.025){for(double x:{-w,w})for(double z:{-d,d})pipe3(n,{x,y0,z},{x,y1,z},r,col);};
    switch(kind){
        case Yard::Carton:{auto c=[cargo[index%30] clone];c.opacity=1;[n addChildNode:c];break;}
        case Yard::Block:for(double x:{-.3,0.,.3})box(n,{x,0,0},{.1,.4,.4},0x9b9d9c);for(double z:{-.165,.165})box(n,{0,0,z},{.8,.4,.07},0xa9abaa);break;
        case Yard::Chair:for(int i=0;i<5;i++)box(n,{-.24+.12*i,.14,.24+.0},{.1,.66,.03},0xb9702f).eulerAngles=xyz({.28,0,0});
            for(int i=0;i<5;i++)box(n,{0,-.1,-.26+.12*i},{.6,.03,.1},0xc27a36);for(double x:{-.31,.31})box(n,{x,.1,-.04},{.08,.03,.6},0xa9642a);legs(.28,.27,-.45,.1,0xa05e27,.03);break;
        case Yard::Table:{auto top=pipe3(n,{0,.34,0},{0,.38,0},.6,0xb46f33);((SCNCylinder*)top.geometry).radialSegmentCount=28;legs(.32,.32,-.38,.34,0x9a5c28,.035);
            pipe3(n,{0,-.38,0},{0,2.0,0},.025,0xe9e6dc);auto shade=node(n,[SCNCone coneWithTopRadius:.03 bottomRadius:1.45 height:.5],{0,1.98,0},0x4f8ae6);((SCNCone*)shade.geometry).radialSegmentCount=8;shade.geometry.firstMaterial.doubleSided=YES;shade.geometry.firstMaterial.selfIllumination.contents=rgb(0x2c55a0);break;}
        case Yard::Trike:pipe3(n,{0,-.02,-.22},{0,.0,.28},.035,0xd2232a);pipe3(n,{0,-.1,-.3},{0,.26,-.24},.026,0xf2c81c);pipe3(n,{-.2,.25,-.23},{.2,.25,-.23},.02,0xf2c81c);box(n,{0,.06,.14},{.2,.05,.2},0x1d2d6e,.02);
            for(V w:{V{0,-.11,-.3},V{-.22,-.17,.3},V{.22,-.17,.3}}){double r=w.x?.11:.17;pipe3(n,w-V{.03,0,0},w+V{.03,0,0},r,0x15171a);pipe3(n,w-V{.035,0,0},w+V{.035,0,0},r*.55,0xf2c81c);}break;
        case Yard::Pot:node(n,[SCNCone coneWithTopRadius:.2 bottomRadius:.14 height:.26],{0,-.11,0},0xa9552f);for(int i=0;i<7;i++)oval(n,{.11*cos(i*.9),.08+.03*(i%3),.11*sin(i*.9)},{.1,.12,.07},i%2?0x4f7c2c:0x6b9a3a);oval(n,{0,.06,.05},{.15,.1,.11},0xe08a25);break;
        case Yard::Float:if(index%2){auto r=node(n,[SCNTorus torusWithRingRadius:.45 pipeRadius:.16],{},0xf2f2ee);for(int i=0;i<4;i++)oval(r,{.45*cos(i*1.57),0,.45*sin(i*1.57)},{.165,.168,.165},0xd8232a);}
            else{auto r=node(n,[SCNTorus torusWithRingRadius:.42 pipeRadius:.17],{},0xff6fae);(void)r;pipe3(n,{0,.05,-.42},{0,.62,-.5},.07,0xff6fae);oval(n,{0,.66,-.56},{.09,.09,.14},0xff6fae);oval(n,{0,.63,-.7},{.04,.05,.07},0x202020);}break;
        case Yard::Lounger:for(int i=0;i<9;i++)box(n,{0,.05+(i>6?.07*(i-6):0),-.8+.2*i},{.62,.05,.16},i%2?0xffffff:0x3aa3c9,.01);legs(.28,.7,-.2,.04,0xdfe3e4);break;
        case Yard::Tyre:{auto t=node(n,[SCNTorus torusWithRingRadius:.23 pipeRadius:.105],{},0x1a1b1d);t.scale=xyz({1,1.1,1});break;}
        case Yard::Cabinet:box(n,{0,0,0},{.84,1.4,.56},0xb5211e,.02);for(int i=0;i<6;i++){box(n,{0,-.55+.22*i,.285},{.76,.19,.02},0xcf2d27,.01);box(n,{0,-.5+.22*i,.3},{.5,.025,.03},0xd7dadb);}break;
        case Yard::Bike:for(double z:{-.66,.62}){auto w=node(n,[SCNTorus torusWithRingRadius:.26 pipeRadius:.055],{0,-.2,z},0x141517);w.eulerAngles=xyz({0,0,M_PI_2});pipe3(n,{-.05,-.2,z},{.05,-.2,z},.1,0xb7bcbf);}
            box(n,{0,-.06,0},{.22,.3,.42},0x7b8083,.05);oval(n,{0,.22,-.14},{.15,.14,.28},index%2?0x1b2a52:0x9c1f1b);oval(n,{0,.2,.34},{.13,.07,.3},0x17181a);
            pipe3(n,{0,-.2,-.66},{0,.4,-.42},.03,0xc9cdd0);pipe3(n,{-.32,.42,-.36},{.32,.42,-.36},.018,0x2a2d30);oval(n,{0,.27,-.6},{.09,.1,.07},0xfff3cf);pipe3(n,{.14,-.22,-.05},{.14,-.18,.62},.035,0xd0d4d6);break;
        case Yard::Drum:{auto d=pipe3(n,{0,-h.y,0},{0,h.y,0},h.x,index%2?0x2b5c8c:0xb0521d);((SCNCylinder*)d.geometry).radialSegmentCount=22;for(double y:{-.43,-.14,.14,.43})node(n,[SCNTorus torusWithRingRadius:h.x pipeRadius:.014],{0,y,0},0x777a7c);break;}
        case Yard::Cone:box(n,{0,-.33,0},{.34,.04,.34},0x1c1c1e,.01);node(n,[SCNCone coneWithTopRadius:.025 bottomRadius:.125 height:.66],{0,0,0},0xff5a1a);node(n,[SCNCone coneWithTopRadius:.061 bottomRadius:.084 height:.14],{0,.06,0},0xf4f4f0);break;
        case Yard::Mixer:{legs(.34,.4,-.65,.0,0xd9b21c,.03);auto drum=node(n,[SCNCone coneWithTopRadius:.2 bottomRadius:.42 height:.74],{0,.2,-.06},0xe4bd22);drum.eulerAngles=xyz({-.75,0,0});oval(n,{0,.02,.14},{.41,.38,.36},0xd9b21c);
            for(double x:{-.42,.42})pipe3(n,{x-.04,-.48,.4},{x+.04,-.48,.4},.17,0x1b1c1e);box(n,{.36,-.02,.1},{.2,.34,.34},0x3b3f42,.03);break;}
        case Yard::Toolbox:box(n,{0,-.02,0},{.6,.2,.3},0xf0c21b,.02);box(n,{0,.06,0},{.61,.05,.31},0x1d1d1f,.01);pipe3(n,{-.14,.13,0},{.14,.13,0},.016,0x1d1d1f);break;
        case Yard::Loo:{box(n,{0,-.05,0},{1.06,2.1,1.06},0x2c6fb3,.03);box(n,{0,1.06,0},{1.14,.1,1.14},0xe9eef0,.04);box(n,{0,-.07,.535},{.78,1.84,.03},0x3f87ce,.02);
            auto plate=box(n,{0,.55,.556},{.56,.3,.01},white);plate.geometry.firstMaterial.diffuse.contents=drawn(224,120,^{wash(0,0,224,120,0xf4f2e8);print(@"CLAIMS",112,2,52,0x1d3c66);print(@"OFFICE",112,56,52,0x1d3c66);});
            pipe3(n,{.3,-.1,.55},{.3,.06,.55},.016,0x202326);break;}
    }
    return n;
}
static void makeYard(SCNNode *stage){
    yardStage=valley;
    std::fill(std::begin(dentsShown),std::end(dentsShown),0);
    [stage addChildNode:[SCNNode nodeWithGeometry:lawn(-8,71.75,false)]];
    [stage addChildNode:[SCNNode nodeWithGeometry:lawn(71.75,94.25,true)]];
    auto still=node(stage,nil,{},0);
    auto grass=tiled(vergeTexture(),18,24,0xa8e39a);
    for(double s:{-1.,1.}){slab(stage,{s*57,-.01,-26},80,68.5,grass);slab(stage,{s*57,-.01,-121},80,98,grass);}
    slab(stage,{0,-.02,-130},40,72,grass);slab(stage,{0,-.02,28},200,40,grass);
    auto planks=drawn(256,256,^{
        wash(0,0,256,256,0x8d8579);[surface(@"Slab") drawInRect:NSMakeRect(0,0,256,256) fromRect:NSZeroRect operation:NSCompositingOperationMultiply fraction:.5];
        for(int i=0;i<8;i++){wash(i*32,0,3,256,0x2f2a25,.75);wash(i*32+3,0,29,256,i%3?0x6d6257:0xa1978a,.14);for(int y:{40,206})wash(i*32+15,y,3,3,0x2d2a28,.8);}});
    auto fence=[&](double z,double height,double half,int tint,NSImage *art,double tile){
        auto n=box(still,{0,height*.5,z},{half*2,height,.12},white);n.geometry.firstMaterial=tiled(art,half*2/tile,1,tint);
        for(double x=-half;x<=half+.01;x+=2.4)box(still,{x,height*.5,z+.09},{.11,height+.1,.1},0x6f675c);
        box(still,{0,height+.02,z},{half*2,.05,.18},0x7c7468);
    };
    auto barbed=[&](double z,double y,double half){
        for(double x=-half;x<=half;x+=2.4)pipe3(still,{x,y,z},{x,y+.42,z+.12},.02,0x2f3133);
        for(double k:{.16,.38})pipe3(still,{-half,y+k,z+.3*k},{half,y+k,z+.3*k},.009,0x3a3c3e);
        for(double x=-half;x<half;x+=.3)box(still,{x,y+.38,z+.11},{.012,.09,.05},0x3a3c3e).eulerAngles=xyz({x,0,.7});
    };
    // Launch garden: raised sunflower bed, picket fence.
    box(still,{0,.2,-8.5},{13.2,.42,1},0x6b5a49,.02);box(still,{0,.42,-8.5},{13,.03,.84},0x2d2118);
    for(int i=0;i<64;i++){
        double x=-6.3+.2*i+.05*sin(i*5.),z=-8.5+.24*sin(i*2.3),h=.5+.17*sin(i*3.7);V b={x,.42,z};
        pipe3(still,b,b+V{0,h,0},.013,0x4d6a2a);
        V face=b+V{0,h,.03};for(int k=0;k<9;k++)oval(still,face+V{.085*cos(k*.698),.085*sin(k*.698),0},{.05,.05,.012},k%2?0xfcc21e:0xf7ae12);
        oval(still,face+V{0,0,.012},{.058,.058,.02},0x4b2b10);
        for(int k=0;k<3;k++)oval(still,b+V{.09*cos(k*2.1+i),.12+.12*k,.07*sin(k*2.1+i)},{.1,.035,.07},k%2?0x47692a:0x5a7f34);
    }
    for(int i=0;i<150;i++)box(still,{-14.9+.2*i,.5,-9.3},{.13,.92,.03},0xf1ede2);
    for(int i=0;i<150;i++)box(still,{-14.9+.2*i,.98,-9.3},{.092,.092,.028},0xf1ede2).eulerAngles=xyz({0,0,M_PI_4});
    for(double y:{.3,.76})box(still,{0,y,-9.34},{30,.09,.04},0xe2dccd);
    // Dog, forever scratching.
    auto dog=node(stage,nil,{-3.4,0,-4.6},0);dog.eulerAngles=xyz({0,.9,0});constexpr int coat=0x7b4522;
    oval(dog,{0,.33,.04},{.14,.24,.16},coat).eulerAngles=xyz({.35,0,0});oval(dog,{0,.17,.15},{.16,.15,.2},coat);
    for(double s:{-1.,1.})pipe3(dog,{s*.07,.3,-.1},{s*.07,.02,-.15},.034,coat);
    dogLeg=node(dog,nil,{.12,.17,.12},0);pipe3(dogLeg,{0,0,0},{.07,.17,-.1},.034,coat);pipe3(dogLeg,{.07,.17,-.1},{.05,.28,-.2},.026,coat);
    pipe3(dog,{-.12,.12,.16},{-.13,.03,-.04},.038,coat);
    dogHead=node(dog,nil,{0,.56,-.1},0);oval(dogHead,{0,.04,0},{.1,.1,.12},coat);oval(dogHead,{0,0,-.14},{.052,.048,.09},0x8d5730);oval(dogHead,{0,.02,-.23},{.02,.018,.014},0x15100d);
    for(double s:{-1.,1.}){oval(dogHead,{s*.095,.05,.02},{.022,.09,.05},0x532d15);oval(dogHead,{s*.045,.07,-.095},{.014,.014,.01},0x0d0b0a);}
    dogTail=node(dog,nil,{0,.08,.32},0);pipe3(dogTail,{0,0,0},{0,.05,.28},.026,coat);
    // Patio, swings, slide, trampoline.
    auto bricks=drawn(256,256,^{wash(0,0,256,256,0x9a8577);for(int y=0;y<8;y++)for(int x=-1;x<5;x++)wash(x*64+(y%2)*32+2,y*32+2,60,28,(x*7+y*3)%3?0xb57a62:(x+y)%2?0xa86b56:0xc08a70);});
    auto patio=node(still,[SCNCylinder cylinderWithRadius:4.1 height:.04],{-8.6,.0,-14.4},white);((SCNCylinder*)patio.geometry).radialSegmentCount=40;
    patio.geometry.firstMaterial=tiled(bricks,5,5);auto edging=node(still,[SCNTorus torusWithRingRadius:4.12 pipeRadius:.07],{-8.6,.0,-14.4},0xded6c6);edging.scale=xyz({1,.6,1});
    for(double x:{-.9,2.5}){for(double s:{-1.,1.})pipe3(still,{x,0,-17.6+s*.95},{x,2.35,-17.6},.045,0x3a74b8);}
    pipe3(still,{-1,2.35,-17.6},{2.6,2.35,-17.6},.05,0x3a74b8);
    for(int k=0;k<2;k++){swings[k]=node(stage,nil,{.1+1.35*k,2.35,-17.6},0);for(double s:{-.2,.2})pipe3(swings[k],{s,0,0},{s,-1.75,0},.01,0x8d9092);box(swings[k],{0,-1.77,0},{.5,.035,.2},0x23272b,.01);}
    auto chute=box(still,{3.3,.92,-16.75},{.55,.04,2.3},0xd83a66,.01);chute.eulerAngles=xyz({.72,0,0});
    for(double s:{-.28,.28}){auto rail=box(still,{3.3+s,1.0,-16.75},{.04,.2,2.3},0xd83a66,.01);rail.eulerAngles=xyz({.72,0,0});pipe3(still,{3.3+s,0,-17.7},{3.3+s,2.1,-17.7},.035,0x3a74b8);}
    for(int i=0;i<6;i++)pipe3(still,{3.02,.28*i+.2,-17.72},{3.58,.28*i+.2,-17.72},.022,0x3a74b8);
    V m=Yard::mat;double q=Yard::matHalf;
    for(double s:{-1.,1.}){
        box(still,{m.x+s*(q+.12),m.y+.02,m.z},{.34,.07,2*q+.6},0x2c4fae,.03);box(still,{m.x,m.y+.02,m.z+s*(q+.12)},{2*q+.6,.07,.34},0x2c4fae,.03);
        for(double t:{-1.5,1.5})pipe3(still,{m.x+s*(q+.1),0,m.z+t},{m.x+s*(q+.1),m.y,m.z+t},.035,0x9aa0a4);
    }
    bedNode=node(stage,nil,{},0);
    // Flowering hedge, then court and greenhouse.
    for(int i=0;i<110;i++){double x=-14.8+.272*i;oval(still,{x,.55+.12*sin(i*2.1),-22.6+.1*sin(i*4.7)},{.34,.62,.42},i%3?0x33562a:0x3f6831);}
    for(int i=0;i<170;i++){double x=-14.8+.175*i;oval(still,{x,.75+.35*sin(i*1.9),-22.2+.1*sin(i*3.1)},{.055,.055,.05},i%4?0xd2432e:0xf08a6a);}
    auto court=drawn(512,512,^{wash(0,0,512,512,0x9b93a5);[surface(@"Slab") drawInRect:NSMakeRect(0,0,512,512) fromRect:NSZeroRect operation:NSCompositingOperationMultiply fraction:.35];
        [rgb(0xf3f1ea) setStroke];auto p=[NSBezierPath bezierPathWithRect:NSMakeRect(14,14,484,484)];p.lineWidth=9;[p stroke];
        p=[NSBezierPath bezierPathWithRect:NSMakeRect(176,14,160,210)];p.lineWidth=8;[p stroke];p=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(186,154,140,140)];p.lineWidth=8;[p stroke];});
    slab(still,{-.5,.02,-28.2},9.4,8.8,tiled(court,1,1));
    pipe3(still,{-.5,0,-32.7},{-.5,3.3,-32.7},.07,0x5e6468);auto board=oval(still,{-.5,3.15,-32.45},{.72,.5,.03},0xe9e9e6);(void)board;oval(still,{-.5,3.05,-32.41},{.26,.2,.02},0xb33b2c);
    auto rim=node(still,[SCNTorus torusWithRingRadius:.23 pipeRadius:.016],{-.5,2.85,-32.16},0xe0561f);(void)rim;
    for(int i=0;i<10;i++)pipe3(still,{-.5+.23*cos(i*.628),2.85,-32.16+.23*sin(i*.628)},{-.5+.12*cos(i*.628+.3),2.45,-32.16+.12*sin(i*.628+.3)},.006,white);
    auto stones=cement(5,.4,0xd9d0c2);
    for(int k=11;k<15;k++){auto &s=Yard::solids[k];auto n=box(still,s.c,s.h*2,white);n.geometry.firstMaterial=stones;}
    constexpr int frame=0xe6ebe8;
    for(double x:{6.1,12.9})for(int i=0;i<5;i++)pipe3(still,{x,.6,-24.2-1.75*i},{x,2.5,-24.2-1.75*i},.035,frame);
    for(double z:{-24.2,-31.2})for(int i=0;i<5;i++)pipe3(still,{6.1+1.7*i,.6,z},{6.1+1.7*i,2.5+(1.15*(1-std::abs(i-2)*.5)),z},.035,frame);
    for(double x:{6.1,12.9})pipe3(still,{x,2.5,-24.2},{x,2.5,-31.2},.04,frame);pipe3(still,{9.5,3.65,-24.2},{9.5,3.65,-31.2},.045,frame);
    for(int i=0;i<5;i++)for(double s:{-1.,1.})pipe3(still,{9.5+s*3.4,2.5,-24.2-1.75*i},{9.5,3.65,-24.2-1.75*i},.032,frame);
    for(double s:{-1.,1.}){box(still,{9.5+s*2.45,.74,-27.7},{.96,.06,6.2},0x8c6f4d);for(double z:{-25.,-27.7,-30.4})box(still,{9.5+s*2.45,.37,z},{.86,.7,.07},0x735a3d);}
    auto glaze=[SCNMaterial material];glaze.lightingModelName=SCNLightingModelBlinn;glaze.diffuse.contents=rgb(0xa9cfca);glaze.transparency=.26;glaze.specular.contents=[NSColor whiteColor];glaze.shininess=.9;glaze.doubleSided=YES;glaze.writesToDepthBuffer=NO;
    for(int i=0;i<Yard::paneCount;i++){
        auto s=Yard::pane(i);auto n=panes[i]=node(stage,nil,s.c,0);n.castsShadow=NO;
        n.geometry=i<8?[SCNBox boxWithWidth:1.62 height:1.84 length:.02 chamferRadius:0]:i<16?[SCNBox boxWithWidth:.02 height:1.84 length:1.66 chamferRadius:0]:[SCNBox boxWithWidth:3.5 height:.02 length:1.66 chamferRadius:0];
        if(i>=16){n.position=xyz({i<20?7.8:11.2,3.075,s.c.z});n.eulerAngles=xyz({0,0,i<20?.326:-.326});}
        n.geometry.firstMaterial=glaze;
        shards[i]=node(stage,nil,{},0);shards[i].hidden=YES;
        for(int k=0;k<9;k++){auto c=box(shards[i],{},{.12+.05*(k%3),.012,.1+.06*(k%2)},0xd7f1ee);c.castsShadow=NO;c.opacity=.75;}
    }
    fence(-33.8,1.6,15,0xd8d2c8,planks,2.4);barbed(-33.8,1.6,15);
    // Pool yard.
    V w=Yard::pool;double a=Yard::poolA,b=Yard::poolB;
    auto terrace=node(still,[SCNTube tubeWithInnerRadius:1 outerRadius:1.42 height:.05],{w.x,.0,w.z},white);terrace.scale=xyz({a,1,b*1.12});((SCNTube*)terrace.geometry).radialSegmentCount=64;
    for(SCNMaterial *unused in terrace.geometry.materials)(void)unused;terrace.geometry.materials=@[tiled(bricks,9,9,0xf0d8c8)];
    auto coping=node(still,[SCNTube tubeWithInnerRadius:.985 outerRadius:1.07 height:.12],{w.x,.0,w.z},0xf2efe8);coping.scale=xyz({a,1,b});((SCNTube*)coping.geometry).radialSegmentCount=64;
    auto tiles=drawn(128,128,^{wash(0,0,128,128,0x7fd3e0);for(int i=0;i<4;i++){wash(i*32,0,2,128,0xe9fbff,.7);wash(0,i*32,128,2,0xe9fbff,.7);}});
    auto shell=node(stage,[SCNCylinder cylinderWithRadius:1 height:Yard::poolDeep],{w.x,-Yard::poolDeep*.5,w.z},white);shell.scale=xyz({a,1,b});shell.castsShadow=NO;((SCNCylinder*)shell.geometry).radialSegmentCount=64;
    auto lining=tiled(tiles,26,5);lining.cullMode=SCNCullModeFront;lining.doubleSided=NO;auto base=tiled(tiles,16,16);base.cullMode=SCNCullModeFront;base.doubleSided=NO;auto none=[SCNMaterial material];none.transparency=0;none.writesToDepthBuffer=NO;
    shell.geometry.materials=@[lining,none,base];
    for(int k=0;k<2;k++){
        V c=k?Yard::pond:Yard::pool;auto n=waters[k]=node(stage,[SCNCylinder cylinderWithRadius:1 height:.004],c,white);((SCNCylinder*)n.geometry).radialSegmentCount=64;
        n.scale=xyz({(k?Yard::pondA:a)*.99,1,(k?Yard::pondB:b)*.99});n.castsShadow=NO;auto sheet=n.geometry.firstMaterial;
        sheet.lightingModelName=SCNLightingModelBlinn;sheet.diffuse.contents=rgb(k?0x52634a:0x2a93b4);sheet.specular.contents=[NSColor colorWithWhite:k?.25:.9 alpha:1];sheet.shininess=.85;sheet.transparency=k?.86:.38;sheet.writesToDepthBuffer=NO;
        repeatMap(sheet.normal,surface(@"Normal"),k?3:4,k?3:3);sheet.normal.intensity=k?.15:.3;
    }
    for(auto &r:rings3){r=node(stage,[SCNTorus torusWithRingRadius:1 pipeRadius:.03],{},0xf0fbff);r.castsShadow=NO;r.hidden=YES;r.geometry.firstMaterial.writesToDepthBuffer=NO;}
    for(auto &s:spray){s=oval(stage,{},{.06,.09,.06},0xe9f8fc);s.castsShadow=NO;s.hidden=YES;s.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;}
    box(still,{-6.1,.55,-39.5},{3,.09,.56},0xe8f0f2,.02);box(still,{-7.1,.26,-39.5},{.5,.52,.5},0xcfd5d6,.02);
    for(double z:{-39.9,-39.3})pipe3(still,{4.7,-.5,z+.1},{5.2,.75,z+.1},.025,0xd5dadc);
    box(still,{11.4,1.1,-40},{3.2,2.2,3.2},0xf0ece0);auto cap=box(still,{11.4,2.35,-40},{3.6,.22,3.6},0xc57f78);(void)cap;box(still,{9.78,.95,-40},{.04,1.8,.9},0x7c9aa8);
    bather=person(stage,1,{7.2,0,-41.4},-M_PI_2);
    fence(-45.4,1.6,15,0xd8d2c8,planks,2.4);barbed(-45.4,1.6,15);
    // Repair shop. The door is up and the bay faces the sling.
    slab(still,{-3.9,.016,-52.2},22,13,tiled(surface(@"asphalt_02_diff_1k"),8,5,0x9d9c9a));slab(still,{8,.026,-52.4},10.2,9,cement(4,4,0xb9b6ae));
    auto blockwork=cement(3,1.4,0xd8c9a8);
    for(int k=17;k<22;k++){auto &s=Yard::solids[k];auto n=box(still,s.c,s.h*2,white);n.geometry.firstMaterial=k==21?cement(4,4,0x8f8d88):blockwork;}
    for(double x:{2.9,13.1})box(still,{x,.5,-52.5},{.43,1,9.02},0x9c2f27);box(still,{8,.5,-57.1},{10.62,1,.43},0x9c2f27);
    auto sign=box(still,{8,4.5,-47.9},{8.6,1.05,.1},white);sign.geometry.firstMaterial.diffuse.contents=drawn(1024,125,^{
        wash(0,0,1024,125,0x9c2f27);wash(0,6,1024,4,0xf3e6c8);wash(0,115,1024,4,0xf3e6c8);print(@"DENT & SON   REPAIRS WHILE YOU BLEED",512,26,56,0xf7efd9,@"HelveticaNeue-CondensedBold");});
    for(int i=0;i<7;i++)box(still,{8,3.22-.02*i,-48.3-.16*i},{9.9,.12,.04},0xb9bfc2);
    for(int i=0;i<3;i++){auto lamp=box(still,{5.2+2.8*i,3.7,-52},{.2,.06,3},white);lamp.geometry.firstMaterial.emission.contents=rgb(0xf6fbff);}
    auto bay=node(stage,nil,{8,3.3,-51.5},0);bay.light=[SCNLight light];bay.light.type=SCNLightTypeOmni;bay.light.intensity=120;bay.light.color=rgb(0xeaf3ff);bay.light.attenuationStartDistance=2;bay.light.attenuationEndDistance=8;
    box(still,{8,1.5,-56.86},{6.5,1.1,.05},0x6d4d33);for(int i=0;i<17;i++)box(still,{5+.37*i,1.45+.22*sin(i*2.7),-56.8},{.05+.03*(i%3),.5,.03},i%3?0xb9bec1:0xc4342b);
    box(still,{5.2,.45,-56.5},{3.4,.9,.7},0x5a5f63,.02);
    for(double x:{Yard::hoist.x-1.25,Yard::hoist.x+1.25})box(still,{x,1.4,Yard::hoist.z},{.24,2.8,.4},0xd6a51b,.02);
    liftArms=node(stage,nil,{Yard::hoist.x,0,Yard::hoist.z},0);for(double z:{-.9,.9})box(liftArms,{0,0,z},{2.5,.09,.16},0x2d3134);
    liftCar=node(stage,nil,{Yard::hoist.x,0,Yard::hoist.z},0);sedan(liftCar,0xc9a227);
    for(SCNNode *n in liftCar.childNodes.firstObject.childNodes)if(n.opacity<.5)n.hidden=YES;
    // The white car that never gets fixed.
    auto wreck=node(stage,nil,{-2.6,0,-50.6},0);wreck.eulerAngles=xyz({0,M_PI,0});parkedCar=sedan(wreck,0xf0f0ec);
    auto lid=box(wreck,{0,1.28,-1.16},{1.4,.04,1.02},0xe9e9e4,.02);lid.eulerAngles=xyz({.95,0,0});box(wreck,{0,.94,-1.5},{1.22,.05,.95},0x1c1e20);
    box(wreck,{0,1.0,-1.45},{.5,.2,.5},0x55595c,.04);for(double x:{-.42,.42})box(wreck,{x,1.0,-1.5},{.2,.14,.3},0x2b2e31,.03);pipe3(wreck,{.6,.95,-1.9},{.6,1.5,-1.2},.012,0xc9cdd0);
    auto red=node(stage,nil,{-6.6,-.16,-55.6},0);red.eulerAngles=xyz({.04,M_PI_2,-.07});redWreck=sedan(red,0x8c2f22);
    box(still,{-12.3,1.05,-55.8},{2.6,2.1,2.2},0xd9dde0);box(still,{-12.3,2.22,-55.8},{3,.2,2.6},0xb3a0a2);box(still,{-12.3,.9,-54.68},{.8,1.7,.04},0x67808f);
    fence(-58.8,1.3,34,0xbdb5a8,planks,2.4);barbed(-58.8,1.3,34);
    // Road.
    auto tar=skin(@"asphalt_02_diff_1k",@"asphalt_02_nor_gl_1k");repeatMap(tar.diffuse,surface(@"asphalt_02_diff_1k"),40,3);repeatMap(tar.normal,surface(@"asphalt_02_nor_gl_1k"),40,3);
    slab(still,{0,.02,-65},124,8.8,tar);
    for(double z:{-60.05,-69.95}){auto walk=slab(still,{0,.03,z},124,1.1,cement(60,.6,0xd8d3c8));(void)walk;}
    for(double z:{-60.6,-69.4})box(still,{0,.03,z},{124,.07,.1},0xbab5aa);
    for(int i=-30;i<30;i++)box(still,{i*2.05,.03,-65},{1.1,.008,.1},0xf3e9c9);for(double z:{-61,-69})box(still,{0,.03,z},{124,.008,.09},0xe8e4d8);
    for(int i=0;i<Yard::vehicleCount;i++){
        auto n=vehicles[i]=node(stage,nil,{},0);int kind=Yard().traffic[i].kind;
        if(kind)flatbed(n,kind==2);else{constexpr int coats[]={0x2d697b,0x7d2420,0xd8d4c6,0x45524a};auto s=sedan(n,coats[i/2]);s.eulerAngles=xyz({0,-M_PI_2,0});}
    }
    walker=person(stage,0,{-7,0,-70.1},-M_PI_2);
    // Corrugated fence, gate in the middle.
    auto corrugated=drawn(256,256,^{for(int i=0;i<16;i++){int x=i*16;wash(x,0,16,256,0xa8485c);wash(x,0,5,256,0x7a2f40);wash(x+8,0,4,256,0xc87687);}
        [surface(@"Slab") drawInRect:NSMakeRect(0,0,256,256) fromRect:NSZeroRect operation:NSCompositingOperationMultiply fraction:.45];wash(0,214,256,42,0x5a3325,.25);});
    for(double s:{-1.,1.})for(int i=0;i<12;i++){auto n=box(still,{s*(3.5+2.65*i),1.05+.05*sin(i*3+s),-71.6},{2.62,2.1+.1*sin(i*3+s),.05},white);n.geometry.firstMaterial=tiled(corrugated,1.4,1,i%4==2?0xd2b8bd:0xffffff);}
    // Building site.
    auto concrete=cement(3,3,0xe6e3db);box(still,{-9.8,.0,-80.6},{6.4,.08,11},white).geometry.firstMaterial=concrete;box(still,{-3.6,.0,-82.4},{5.6,.08,7.4},white).geometry.firstMaterial=concrete;
    constexpr int timber=0x9b7650;
    for(double x:{-6.,-4.8,-3.6,-2.4,-1.2})box(still,{x,1.3,-85.6},{.12,2.6,.12},timber);for(double z:{-81.,-82.2,-83.4,-84.5})box(still,{-1.2,1.3,z},{.12,2.6,.12},timber);
    for(double y:{.1,2.6}){box(still,{-3.6,y,-85.6},{4.9,.12,.14},timber);box(still,{-1.2,y,-83.3},{.14,.12,4.6},timber);}box(still,{-3.6,1.35,-85.6},{4.8,.1,.1},timber);
    for(double x:{-12.4,-11.2,-10.,-8.8})box(still,{x,1.2,-84.6},{.11,2.4,.11},timber);for(double y:{.1,2.4})box(still,{-10.6,y,-84.6},{3.8,.11,.12},timber);
    for(int i=0;i<4;i++)for(int k=0;k<6;k++)box(still,{-10.55+.38*k,.12+.18*i,-79+.06*((i+k)%3)},{.34,.16,4},(i+k)%3?0xc7a26b:0xb78f58);
    box(still,{12.2,.2,-79},{2.4,.34,1.7},0x2c3431,.12);box(still,{11.6,.42,-78.7},{1.4,.24,1.1},0x39433e,.1);
    for(int i=0;i<46;i++){double x=-14+.62*i,z=i%3?-92.6:-72.5;for(int k=0;k<4;k++){V r={x+.1*k,.02,z+.07*k};pipe3(still,r,r+V{.14*sin(k*2.+i),.34+.1*sin(i*2.),.06},.016,0xa8a63c);}}
    worker=person(stage,1,{-6.9,0,-76.5},M_PI*.8);
    {auto hat=oval(worker,{0,1.66,0},{.14,.1,.15},0xf2c21a);(void)hat;}
    auto high=box(still,{0,2.2,-93.3},{32,4.4,.2},white);high.geometry.firstMaterial=tiled(planks,13,1.6,0xb7ab9b);
    for(double s:{-1.,1.}){
        auto n=box(still,{s*14.75,1.0,-83},{.15,2,22.6},white);n.geometry.firstMaterial=tiled(planks,9,1,0xb7ab9b);
        for(double z:{-16.,-28.,-40.,-52.}){auto f=box(still,{s*14.75,.8,z},{.14,1.6,12.2},white);f.geometry.firstMaterial=tiled(planks,5,1,0xcfc6b8);}
    }
    [stage addChildNode:still.flattenedClone];[still removeFromParentNode];
    // Houses and trees round the block; a wood and rooftops behind it.
    auto tree=[SCNNode node];prop(tree,@"Tree0",skin(@"tree_small_02_branch_diff_1k"));
    auto leaves=skin(@"tree_small_02_leaves_diff_1k",nil,@"tree_small_02_opacity");leaves.multiply.contents=rgb(0xf2ffdc);leaves.selfIllumination.contents=rgb(0x7d8f68);prop(tree,@"Tree1",leaves);prop(tree,@"Tree2",skin(@"tree_small_02_diff_1k"));
    auto plant=[&](V p,double size,double turn){auto t=[tree clone];[stage addChildNode:t];t.position=xyz(p);t.scale=xyz({size,size*.95,size});t.eulerAngles=xyz({0,turn,0});};
    for(int i=0;i<5;i++)for(double s:{-1.,1.})bungalow(stage,{s*(20.6+(i%2)),0,-7.-12.4*i+(s>0?3:0)},-s*M_PI_2,i+(s>0?2:0));
    for(int i=0;i<4;i++)for(double s:{-1.,1.})bungalow(stage,{s*(24.+11.5*i),0,-79},0,i+1);
    for(int i=0;i<5;i++)for(double s:{-1.,1.}){
        bungalow(stage,{s*(41.+(i%2)),0,-9.-12.2*i},s*M_PI_2,i+(s>0?1:3));
        slab(stage,{s*31,.0,-9.-12.2*i},2.6,12.3,tiled(surface(@"asphalt_02_diff_1k"),1,4,0xd0cdc6));
        for(int k=0;k<2;k++){auto t=[tree clone];[stage addChildNode:t];t.position=xyz({s*(28.5+6.5*k),0,-4.-12.2*i-3*k});t.scale=xyz({1.5,1.4,1.5});t.eulerAngles=xyz({0,i*1.9+k,0});}
    }
    for(int i=0;i<5;i++)for(double s:{-1.,1.})plant({s*(12.9-.9*(i%2)),0,-11.5-11.2*i},1.15+.2*sin(i*3+s),i*2.1+s);
    plant({-10.4,0,-27.5},1.35,.4);plant({-7.2,0,-30.8},1.1,2);plant({-12.2,0,-38},1.4,3);plant({13.6,0,-74.5},1.2,1);plant({-13.4,0,-74.3},1.1,4);
    for(int i=0;i<3;i++)for(int k=0;k<19;k++)plant({-54.+6.*k+2*sin(k*3+i),-1.,-98.-6.5*i},1.9+.35*sin(k*2.3+i)+.25*i,k*1.7+i);
    for(int k=0;k<7;k++)bungalow(stage,{-45.+15.*k,2.6+.8*sin(k*2.),-124.-3*(k%2)},0,k);
    // Sling: rope wound round two trees, pad with its own print.
    for(int i=0;i<2;i++){
        double x=i?3.1:-3.1;pipe3(stage,{x,-.2,-1},{x*.985,4.4,-1.05},.27,0x4f3d2f);
        for(int k=0;k<6;k++)pipe3(stage,{x-.0,2.28+.055*k,-1},{x,2.325+.055*k,-1},.292,k%2?0xcfc39c:0xb8aa80);
        auto crown=crowns[i]=[tree clone];[stage addChildNode:crown];crown.position=xyz({x,1.1,-1.1});crown.scale=xyz({1.35,1.25,1.35});crown.eulerAngles=xyz({0,i*2.2+.6,0});
        for(auto &s:strands[i]){s=pipe3(stage,{},{0,1,0},.034,0xd3c8a2);}
    }
    pouch=node(stage,nil,{},0);
    auto shape=[NSBezierPath bezierPath];[shape moveToPoint:NSMakePoint(-.5,.16)];
    [shape curveToPoint:NSMakePoint(0,.2) controlPoint1:NSMakePoint(-.36,.3) controlPoint2:NSMakePoint(-.12,.2)];[shape curveToPoint:NSMakePoint(.5,.16) controlPoint1:NSMakePoint(.12,.2) controlPoint2:NSMakePoint(.36,.3)];
    [shape curveToPoint:NSMakePoint(0,-.27) controlPoint1:NSMakePoint(.6,-.1) controlPoint2:NSMakePoint(.28,-.27)];[shape curveToPoint:NSMakePoint(-.5,.16) controlPoint1:NSMakePoint(-.28,-.27) controlPoint2:NSMakePoint(-.6,-.1)];shape.flatness=.004;
    auto pad=node(pouch,[SCNShape shapeWithPath:shape extrusionDepth:.11],{},0xb3171c);(void)pad;
    auto face=node(pouch,[SCNShape shapeWithPath:shape extrusionDepth:.02],{0,0,.06},0xf6f1e4);face.scale=xyz({.86,.82,1});
    auto label=node(pouch,[SCNPlane planeWithWidth:.66 height:.25],{0,-.01,.085},white);label.castsShadow=NO;
    label.geometry.firstMaterial.diffuse.contents=drawn(528,200,^{print(@"RETURN TO SENDER",264,14,64,0xb3171c,@"HelveticaNeue-CondensedBlack");print(@"2027",356,88,76,0x1c1a1a,@"HelveticaNeue-CondensedBlack");});
    label.geometry.firstMaterial.blendMode=SCNBlendModeAlpha;
    for(double s:{-1.,1.})pipe3(pouch,{s*.46,.08,0},{s*.64,.14,0},.05,0x1b1b1d);
    for(int i=0;i<Yard::looseCount;i++)looseNodes[i]=looseModel(stage,Yard().loose[i].kind,i);
    const Yard::Dent beaten[]={{{1.9,.8,.5},.2},{{1.2,1.0,-.6},.2},{{-.1,1.4,.2},.22},{{-1.1,1.35,-.3},.16},{{-2.1,.8,-.2},.2},{{.3,.7,.9},.18}};
    crumple(redWreck,beaten,6,false);
    for(SCNNode *w in redWreck.childNodes)if([w.name isEqualToString:@"wheel"]&&w.position.z<0)w.hidden=YES;
}
// Afternoon over the suburbs: blue above, broken cumulus, pale haze on the horizon.
static NSImage *suburbSky(){
    static NSImage *made=nil;if(made)return made;
    constexpr int w=1536,h=768;auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:4*w bitsPerPixel:32];
    auto hash=[](int x,int y){unsigned n=unsigned(x)*374761393u+unsigned(y)*668265263u;n=(n^(n>>13))*1274126177u;return float((n^(n>>16))&65535)/65535.f;};
    auto noise=[&](float x,float y,int wrap){int i=int(floorf(x)),j=int(floorf(y));float u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);auto at=[&](int a,int b){return hash(((a%wrap)+wrap)%wrap,b);};
        return (at(i,j)*(1-u)+at(i+1,j)*u)*(1-v)+(at(i,j+1)*(1-u)+at(i+1,j+1)*u)*v;};
    for(int y=0;y<h;y++){
        float up=1-float(y)/(h*.5f);float e=std::max(0.f,up);
        for(int x=0;x<w;x++){
            float c=0,amp=.5f;int wrap=14;float fx=float(x)/w*wrap,fy=2.2f/(e+.16f);
            for(int o=0;o<5;o++){c+=amp*noise(fx,fy*(1<<o)*.9f+o*17,wrap);fx*=2;wrap*=2;amp*=.5f;}
            float cover=std::clamp((c-.47f)*5.5f,0.f,1.f)*std::clamp(e*6,0.f,1.f),shade=std::clamp((c-.55f)*2.4f,0.f,1.f);
            float base[3]={.80f-.52f*powf(e,.55f),.87f-.36f*powf(e,.6f),.93f-.14f*e},white3[3]={.97f-.16f*shade,.97f-.14f*shade,.98f-.11f*shade};
            auto px=rep.bitmapData+4*(y*w+x);for(int k=0;k<3;k++){float v=base[k]*(1-cover*.9f)+white3[k]*cover*.9f;if(up<0)v=base[k]*.9f+(k==1?.02f:0)+up*.35f;px[k]=uint8_t(std::clamp(v,0.f,1.f)*255);}px[3]=255;
        }
    }
    made=[[NSImage alloc]initWithSize:NSMakeSize(w,h)];[made addRepresentation:rep];return made;
}
// Push the body panels in where somebody landed, from the untouched mesh every time.
static void crumple(SCNNode *car,const Yard::Dent *dents,int count,bool parked){
    SCNNode *body=nil;for(SCNNode *n in car.childNodes)if(n.geometry.geometryElements.firstObject.primitiveCount>5000)body=n;
    if(!body)return;
    auto whole=geometry(@"Sedan");auto source=[whole geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject,normals=[whole geometrySourcesForSemantic:SCNGeometrySourceSemanticNormal].firstObject;
    NSInteger n=source.vectorCount;std::vector<F3> p(n),q(n);
    auto read=[&](SCNGeometrySource *s,std::vector<F3> &out){auto base=(const char*)s.data.bytes+s.dataOffset;for(NSInteger i=0;i<n;i++){float f[3];memcpy(f,base+i*s.dataStride,12);out[i]={f[0],f[1],f[2]};}};
    read(source,p);read(normals,q);
    for(int k=0;k<count;k++){
        // Physics frame: u along travel, v across. The mesh faces -z under a half turn.
        V d=dents[k].at;F3 at=parked?F3{float(-(d.x+2.6)/1.04),float(d.y),float(-(d.z+50.6)/.89)}:F3{float(d.z/1.04),float(d.y),float(d.x/.89)};
        at.x=std::clamp(at.x,-.89f,.89f);at.z=std::clamp(at.z,-2.3f,2.25f);at.y=std::min(at.y,1.4f);
        float deep=float(dents[k].deep)*1.9f;
        for(NSInteger i=0;i<n;i++){
            float r=simd_length(p[i]-at)/.62f;if(r>=1)continue;
            float w=(1-r*r)*(1-r*r)*(1+.35f*sinf(p[i].x*31+p[i].z*23));
            F3 in=simd_normalize(F3{0,.45f,0}-F3{p[i].x,p[i].y,0});p[i]+=in*(deep*w);
            q[i]=simd_normalize(q[i]+F3{.5f*sinf(p[i].z*40),0,.5f*cosf(p[i].x*37)}*w);
        }
    }
    auto skinned=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:p.data() length:n*sizeof(F3)] semantic:SCNGeometrySourceSemanticVertex vectorCount:n floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:0 dataStride:sizeof(F3)],
        [SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:q.data() length:n*sizeof(F3)] semantic:SCNGeometrySourceSemanticNormal vectorCount:n floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:0 dataStride:sizeof(F3)],
        [whole geometrySourcesForSemantic:SCNGeometrySourceSemanticTexcoord].firstObject] elements:whole.geometryElements];
    skinned.firstMaterial=body.geometry.firstMaterial;body.geometry=skinned;
}
static void syncYard(const Canyon &c){
    const Yard &y=c.yard;V hip=c.man.body[0];double now=y.clock;
    for(int i=0;i<Yard::looseCount;i++){
        auto &o=y.loose[i];auto n=looseNodes[i];n.position=xyz(o.p);
        auto turn=simd_quaternion(float(o.spin),F3{0,1,0});
        n.simdOrientation=o.tip>0?simd_mul(simd_quaternion(float(o.tip),F3{float(cos(o.toward)),0,float(-sin(o.toward))}),turn):turn;
        n.opacity=o.p.z>hip.z+.5&&(o.p-hip).len()<1.6?.3:1;
    }
    for(int i=0;i<Yard::vehicleCount;i++){
        auto &v=y.traffic[i];auto n=vehicles[i];n.position=xyz({v.x,v.heave,v.z()});
        n.simdOrientation=simd_mul(simd_quaternion(float(v.roll),F3{1,0,0}),simd_quaternion(float(v.dir()>0?0:M_PI),F3{0,1,0}));
        // Fade whatever has come between the camera and the body.
        bool hiding=c.state==Canyon::Flying&&v.z()>hip.z+.4&&v.z()<hip.z+7&&std::abs(v.x-hip.x)<4.2&&hip.y<2.2&&c.touchdown>=0;
        n.opacity=std::clamp((Yard::loop-std::abs(v.x))/5,0.,1.)*(hiding?.3:1);
        double turn=v.x*v.dir()/(v.kind?.42:.30);
        for(SCNNode *w in [n childNodesPassingTest:^BOOL(SCNNode *k,BOOL*){return [k.name isEqualToString:@"wheel"];}])w.eulerAngles=v.kind?xyz({0,0,-turn}):xyz({-turn,0,0});
        int mark=v.dents*1000;for(int k=0;k<v.dents;k++)mark+=int(v.dent[k].deep*400);
        if(!v.kind&&mark!=dentsShown[i]){dentsShown[i]=mark;crumple(n.childNodes.firstObject,v.dent.data(),v.dents,false);}
    }
    int mark=y.parkedDents;if(mark!=dentsShown[Yard::vehicleCount]){dentsShown[Yard::vehicleCount]=mark;crumple(parkedCar,y.parkedDent.data(),mark,true);}
    liftCar.position=xyz({Yard::hoist.x+.03*y.liftShake*sin(now*31),y.lift,Yard::hoist.z});liftCar.eulerAngles=xyz({.03*y.liftShake*sin(now*23),0,.05*y.liftShake*sin(now*27)});
    liftArms.position=xyz({Yard::hoist.x,y.lift+.12,Yard::hoist.z});
    for(int i=0;i<Yard::paneCount;i++){
        double broke=y.shattered[i],age=now-broke;bool gone=broke>0;panes[i].hidden=gone;shards[i].hidden=!gone;
        if(!gone)continue;
        V at=Yard::pane(i).c;int k=0;
        for(SCNNode *s in shards[i].childNodes){
            double u=sin(i*7.+k*2.4),w=cos(i*3.+k*5.1),t=std::min(age,1.4);
            V p=at+V{u*.6+u*t*.9,w*.55+(1.2+w)*t-gravity*.5*t*t,-.4*u*w-t*(1.6+w)};double floor=Yard::ground(p.x,p.z)+.02+.004*k;
            bool down=p.y<floor;p.y=std::max(p.y,floor);s.position=xyz(p);s.eulerAngles=down?xyz({0,k*1.3,0}):xyz({t*9*u,k*1.3,t*8*w});k++;
        }
    }
    // Trampoline bed sinks under the body.
    static SCNGeometryElement *weave;static double shown=-1;constexpr int cells=22;
    if(std::abs(y.sag-shown)>.004||!bedNode.geometry){
        shown=y.sag;V low[11];double give=c.state>=Canyon::Flying?1:0;for(int k=0;k<11;k++)low[k]=c.man.body[k]-V{0,c.man.stature*(k<3?.16:.08),0};
        SCNVector3 pts[(cells+1)*(cells+1)];std::vector<unsigned> tri;double q=Yard::matHalf;
        double cx=std::clamp(hip.x-Yard::mat.x,-q*.8,q*.8),cz=std::clamp(hip.z-Yard::mat.z,-q*.8,q*.8);
        for(int j=0;j<=cells;j++)for(int i=0;i<=cells;i++){
            double u=(2.*i/cells-1)*q,v=(2.*j/cells-1)*q,edge=(1-std::pow(std::abs(u)/q,3))*(1-std::pow(std::abs(v)/q,3));
            // The bed hangs from its frame and drapes under whichever joints press into it.
            double r=std::hypot(u-cx,v-cz),level=-y.sag*.5*edge*exp(-r*r*.5);
            if(give>0)for(V q:low)level=std::min(level,q.y-Yard::mat.y+1.1*(std::pow(Yard::mat.x+u-q.x,2)+std::pow(Yard::mat.z+v-q.z,2)));
            pts[j*(cells+1)+i]=xyz(Yard::mat+V{u,std::max(level*std::min(1.,edge*1.6),-.9),v});
            if(i&&j){unsigned k=j*(cells+1)+i;tri.insert(tri.end(),{k-cells-2,k-cells-1,k,k-cells-2,k,k-1});}
        }
        if(!weave)weave=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        std::vector<SCNVector3> up((cells+1)*(cells+1),xyz({0,1,0}));
        auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:pts count:up.size()],[SCNGeometrySource geometrySourceWithNormals:up.data() count:up.size()]] elements:@[weave]];
        geo.firstMaterial.diffuse.contents=rgb(0x3b4048);geo.firstMaterial.doubleSided=YES;bedNode.geometry=geo;
    }
    // Water: the last splash throws the spray, every splash leaves rings.
    auto &big=y.splash[std::max(0,y.splashes-1)%y.splash.size()];
    const Yard::Splash *hardest=&big;for(auto &s:y.splash)if(now-s.time<1.3&&(now-hardest->time>1.3||s.size>hardest->size))hardest=&s;
    for(int i=0;i<26;i++){
        double age=now-hardest->time,lift=hardest->size*(.22+.16*sin(i*3.3));auto n=spray[i];
        V p=hardest->at+V{cos(i*2.4)*(.15+age*(.5+.06*hardest->size*(i%4))),lift*age-gravity*.5*age*age,sin(i*2.4)*(.15+age*(.5+.06*hardest->size*(i%4)))};
        n.hidden=age<0||age>1.4||p.y<hardest->at.y-.05;if(n.hidden)continue;
        double r=(.012+.011*(i%3))*(1+.04*hardest->size)*(1-age*.4);n.position=xyz(p);n.scale=xyz({r,r*1.7,r});n.opacity=.85;
        n.geometry.firstMaterial.diffuse.contents=rgb(Yard::inPond(hardest->at.x,hardest->at.z)?0x66705a:0xe9f8fc);
    }
    for(int i=0;i<6;i++){
        auto &s=y.splash[i%4];double age=now-s.time-.25*(i/4);auto n=rings3[i];n.hidden=s.time<0||age<.02||age>2.2;if(n.hidden)continue;
        double limit=Yard::inPond(s.at.x,s.at.z)?1.9:1.6,r=std::min(limit,.2+age*1.3);n.position=xyz(s.at+V{0,.012,0});n.scale=xyz({r,.35,r});n.opacity=.5*(1-age/2.2);
    }
    waters[0].position=xyz(Yard::pool+V{0,.012*sin(now*1.6),0});
    waters[0].geometry.firstMaterial.normal.contentsTransform=SCNMatrix4Translate(SCNMatrix4MakeScale(4,3,1),now*.035,now*.02,0);
    // Life in the block.
    dogLeg.eulerAngles=xyz({.35*sin(now*26)*(sin(now*.7)>-.3?1:0),0,0});dogTail.eulerAngles=xyz({0,.5*sin(now*7),0});
    dogHead.eulerAngles=xyz({-.1,c.state>=Canyon::Flying?.0:.45+.1*sin(now*13),c.state>=Canyon::Flying?0:.35});
    for(int k=0;k<2;k++)swings[k].eulerAngles=xyz({.13*sin(now*2.3+k*1.4),0,0});
    auto startle=[&](SCNNode *n,int role){double d=std::hypot(n.position.x-hip.x,n.position.z-hip.z);n.geometry=crewPose[role][c.state>=Canyon::Flying?int(12*std::clamp((9-d)/5,0.,1.)):0];};
    startle(bather,1);startle(worker,1);walker.position=xyz({-9+fmod(now*1.1,18),0,-70.1});startle(walker,0);
    // Sling. Rope sags a little under load and falls slack after the release.
    double size=c.man.stature,free=c.state>=Canyon::Flying&&!c.cradled()?c.time-c.throwTime:-1;
    V pocket=hip+V{0,-.03,.17}*size,rest={0,1.0,-.75};
    if(c.state==Canyon::Done&&free<0)pocket=rest;
    if(free>=0){
        V from=c.muzzle+V{0,-.03,.17}*size,v=c.exitSpeed*.16;double fade=exp(-3.2*free),w=11.;
        pocket=rest+((from-rest)*cos(w*free)+v*(sin(w*free)/w))*fade;pocket.y=std::max(pocket.y,.4);
    }
    pouch.position=xyz(pocket);pouch.eulerAngles=xyz({free>=0?-.7*exp(-2*free)*sin(11*free):.10-.42*c.power,free>=0?.4*exp(-3*free)*sin(9*free):0,0});
    for(int i=0;i<2;i++){
        V start={i?2.92:-2.92,2.42,-.95},end=pocket+V{i?.64:-.64,.12,0};double slack=free>=0?.75*(1-exp(-5*free)):.06+.05*(1-c.power);
        auto along=[&](double t){return start+(end-start)*t-V{0,slack*4*t*(1-t),0};};
        for(int k=0;k<10;k++){V a=along(k*.1),b=along((k+1)*.1);a.y=std::max(a.y,.04);b.y=std::max(b.y,.04);aim(strands[i][k],a,b);strands[i][k].scale=xyz({1,(b-a).len()*1.04,1});}
    }
}
static void filmYard(const Canyon &c){
    const Yard &y=c.yard;V p=c.man.body[0];double size=c.man.stature;
    bool waiting=c.state<Canyon::Flying||(c.state==Canyon::Done&&c.time==0);
    // Low and behind at the sling, above and behind in the air, then down beside whatever happened.
    double away=waiting?0:easeIn(c.time/1.1),down=c.touchdown>=0||c.wet?easeIn((c.time-std::max(c.touchdown,0.)-.1)/.9):0;
    double side=replay?2.6:.0;
    V eye=V{0,1.95*size,6.1}*(1-away)+(p+V{side+.9*away,2.5-.1*down,5.2-.7*down})*away;
    V look=V{0,1.35*size,-2}*(1-away)+(p+V{0,-.25-.1*down,-3.4+2.9*down})*away;
    eye.y=std::max(eye.y,std::max(0.,Yard::surfaceAt(eye.x,eye.z))+1.35);
    if(Yard::inBay(p+V{0,0,-.4})){
        // Stay under the lintel and out of the walls.
        eye={std::clamp(p.x+(p.x>Yard::hoist.x?1.2:-1.2),4.2,11.9),2.15,std::max(p.z+3.6,-50.2)};look=p+V{0,.1,-.4};
    }
    if(c.aboard)eye=p+V{2.8,2.4,5.6};
    // Fences are no taller than this, so clear them when the body rests against one.
    for(double z:{-9.3,-22.6,-33.8,-45.4,-58.8,-71.6})if(p.z<z&&eye.z>z&&p.z>z-5)eye.y=std::max(eye.y,p.y+(z==-71.6?3.1:2.7));
    (void)y;
    for(auto &n:crowns)n.opacity=std::clamp(1-(eye.y-2.6)*1.2,0.,1.);
    lens.position=xyz(eye);lens.camera.fieldOfView=waiting?52:50;
    [lens lookAt:xyz(look) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
}

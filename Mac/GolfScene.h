#include "../Unreal/Source/Claims/Golf.h"
static bool golf=false;
static Golf roundGolf;
static GolfTape golfTape;
namespace Links {
static SCNScene *scene;
static SCNNode *grove[std::size(Golf::trees)],*markers[std::size(Golf::stamps)];
static SCNNode *patches[4],*lake;
static SCNNode *splinters[9][6],*balls[3],*shellNodes[3][8],*rings[6],*spray[6][10],*keepers[Golf::crowd],*caps[Golf::crowd];
static SCNMaterial *keeperCloth[Golf::crowd];
static SCNNode *setNodes[Golf::setCount],*blockNodes[Golf::setCount][Golf::blockCount],*dustNodes[8][9];
static WalkerShade keeperShade[Golf::crowd];
static SCNNode *lens,*dome,*sun,*horizon,*car,*driver,*wheels[4],*boards[9],*pins[5],*shadow,*splash[16];
// Offline captures can hold the lens on a spot instead of chasing the cart.
static bool fixedLens=false;static V fixedEye,fixedAt;
static const Golf &current(){return replay?golfTape.shown:roundGolf;}
static V surfaceAt(V p){p.y=Golf::height(p);return p;}
static void landscape(SCNNode *root){
    constexpr int cells=360;
    std::vector<SCNVector3> pts,normals;
    std::vector<CGPoint> uv;std::vector<float> rgba;
    std::vector<unsigned> faces;
    for(int j=0;j<=cells;j++)for(int i=0;i<=cells;i++){
        V p=surfaceAt({(i-cells/2)*.44,0,(j-cells/2)*.44});
        pts.push_back(xyz(p));normals.push_back(xyz(Golf::normal(p)));
        uv.push_back(CGPointMake(p.x/5,p.z/5));
        bool green=false;
        for(auto at:Golf::holes)if(std::hypot(at.x-p.x,at.z-p.z)<5.7)green=true;
        double path=std::abs(p.x-16*sin(p.z*.081)-12);
        float stripe=.79+.115*tanh(4*sin(p.x*.89+p.z*.19));
        float rough=.58+.12*sin(.15*p.x)*cos(.24*p.z);
        double lane=Golf::smooth((15-std::abs(p.x-5*cos(.13*p.z)))/4);
        double t=green?1.:rough+(stripe-rough)*lane;
        double track=green?0:Golf::smooth((1.67-path)/.84);
        double sand=std::max(Golf::sand(p),Golf::smooth((.39-p.y)/.35));
        auto tint=[&](double grass,double road,double beach){
            return float((grass*t*(1-track)+road*track)*(1-sand)+beach*sand);
        };
        rgba.insert(rgba.end(),{tint(.75,1.63,2.1),tint(1.18,1.29,1.63),tint(.72,1.89,2.3),1.f});
        if(i&&j){
            unsigned a=j*(cells+1)+i,b=a-cells-1;
            faces.insert(faces.end(),{b-1,a-1,a,b-1,a,b});
        }
    }
    auto parts=@[[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:faces.data() length:faces.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:faces.size()/3 bytesPerIndex:4]];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:pts.data() count:pts.size()],[SCNGeometrySource geometrySourceWithNormals:normals.data() count:pts.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],groundTint(rgba)] elements:parts];
    auto field=node(root,g,{},white);field.geometry.firstMaterial=tiled(vergeTexture(),1,1,0xd6f5ce);
    auto pond=lake=box(root,{0,-.051,-4},{150,.1,17},0x498e8d);
    auto water=pond.geometry.firstMaterial;
    water.lightingModelName=SCNLightingModelPhysicallyBased;water.roughness.contents=@.19;water.metalness.contents=@.24;
    repeatMap(water.normal,surface(@"Normal"),16,3);water.normal.intensity=.42;
    water.diffuse.contents=drawn(512,256,^{
        wash(0,0,512,256,0x367878);
        unsigned seed=225;
        for(int i=0;i<2800;i++){
            seed=seed*1664525u+1013904223u;
            wash(seed%512,(seed>>12)%256,2+(seed>>21)%17,1,seed%3?0x407f80:0x699d9c);
        }
    });
    water.diffuse.wrapS=water.diffuse.wrapT=SCNWrapModeRepeat;
    water.diffuse.contentsTransform=SCNMatrix4MakeScale(16,3,1);water.diffuse.mipFilter=SCNFilterModeLinear;
    int index=0;
    for(auto at:Golf::stamps){
        auto mark=node(root,nil,surfaceAt(at),0);markers[index++]=mark;
        node(mark,[SCNCylinder cylinderWithRadius:2.57 height:1.42],{0,.39,0},0xa91c2e);
        node(mark,[SCNCylinder cylinderWithRadius:2.76 height:.41],{0,1.25,0},0x252127);
        node(mark,[SCNCone coneWithTopRadius:.49 bottomRadius:1.94 height:1.18],{0,2.04,0},0x943b23);
        pipe3(mark,{0,2.58,0},{0,4.89,0},.495,0x9d3924);
        oval(mark,{0,5.36,0},{1.48,1.58,1.48},0xab3322);
        auto plate=box(mark,{0,1.35,2.79},{4.74,1.3,.17},0x981529,.065);
        auto text=node(plate,[SCNPlane planeWithWidth:4.55 height:1.16],{0,0,.089},white);
        text.geometry.firstMaterial.diffuse.contents=drawn(640,164,^{wash(0,0,640,164,0xb42232);print(@"DENIED",320,2,125,paper);});
    }
    auto tree=[SCNNode node];prop(tree,@"Tree0",skin(@"tree_small_02_branch_diff_1k"));
    auto leaves=skin(@"tree_small_02_leaves_diff_1k",nil,@"tree_small_02_opacity");
    leaves.multiply.contents=rgb(0xe3f6ca);leaves.selfIllumination.contents=rgb(0x485e34);
    prop(tree,@"Tree1",leaves);prop(tree,@"Tree2",skin(@"tree_small_02_diff_1k"));
    for(int i=0;i<64;i++){
        auto t=[tree clone];[root addChildNode:t];double a=i*2.4,h=1.2+.55*sin(i*4.1);
        V p={cos(a),0,sin(a)};p=p*((70+2*sin(i))/std::max(std::abs(p.x),std::abs(p.z)));
        t.position=xyz(surfaceAt(p));t.scale=xyz({h,h,h});t.eulerAngles=xyz({0,a,0});
    }
    int number=0;
    for(auto p:Golf::trees){
        auto t=[tree clone];grove[number]=t;[root addChildNode:t];
        double size=1.6+.49*sin(number*4.2);
        t.position=xyz(surfaceAt(p));t.scale=xyz({size,size,size});t.eulerAngles=xyz({0,number++*2.39,0});
    }
    for(int i=0;i<44;i++){
        double x=-63+i*2.9;
        if(std::abs(x)<7)continue;
        V p=surfaceAt({x,0,Golf::creek(x)+(i%2?1:-1)*4.7});
        for(int k=-3;k<4;k++)pipe3(root,p+V{k*.068,0,0},p+V{k*.098,.52+.21*sin(k+i),.04},.023,0x899547);
    }
}
static void buggy(){
    int red=0xb41c32,trim=0x202024,ivory=0xeee4c6;
    box(car,{0,.39,0},{1.41,.16,2.42},trim,.055);
    box(car,{0,.63,.69},{1.52,.53,1.19},red,.106);
    box(car,{0,.71,-.94},{1.53,.53,.68},red,.12);
    box(car,{0,.789,.08},{1.37,.16,.58},ivory,.075);
    box(car,{0,1.04,.375},{1.35,.42,.135},ivory,.066);
    box(car,{0,.46,1.29},{1.58,.108,.15},trim,.05);
    box(car,{0,.48,-1.28},{1.58,.14,.16},trim,.06);
    box(car,{0,2.01,0},{1.78,.125,2.52},0xf8f1e3,.061);
    for(int side:{-1,1}){
        double x=side*.66;
        pipe3(car,{x,.86,.72},{x,1.975,.72},.023,trim);
        pipe3(car,{x,.74,-1.07},{x,1.975,-.77},.024,trim);
        box(car,{x*.81,.71,1.274},{.26,.11,.042},0xff5043,.019);
        box(car,{x*.81,.76,-1.273},{.31,.135,.041},paper,.018);
        for(int j=0;j<2;j++){
            auto mount=wheels[2*j+(side>0)]=node(car,nil,{x,.278,j?.81:-.84},0);
            for(int k=0;k<3;k++){
                auto disc=node(mount,[SCNCylinder cylinderWithRadius:k==0?.277:k==1?.166:.084 height:k==0?.221:k==1?.226:.24],{},k==0?0x1b1b1e:k==1?0xbebcb2:trim);
                disc.eulerAngles=xyz({0,0,M_PI_2});
            }
            for(int k=0;k<6;k++)oval(mount,{side*.117,.12*cos(k*M_PI/3),.12*sin(k*M_PI/3)},{.012,.025,.025},trim);
        }
    }
    pipe3(car,{-.29,.64,-.73},{-.29,1.155,-.46},.035,trim);
    node(car,[SCNTorus torusWithRingRadius:.18 pipeRadius:.019],{-.29,1.155,-.46},trim).eulerAngles=xyz({.82,0,0});
    auto plate=node(car,[SCNPlane planeWithWidth:.65 height:.205],{0,.67,1.295},white);
    plate.geometry.firstMaterial.diffuse.contents=drawn(390,123,^{wash(0,0,390,123,0xfaf2ce);print(@"NO COVER",195,8,63,0x30212b);});
}
static void make(){
    scene=[SCNScene scene];auto root=scene.rootNode;
    scene.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;scene.lightingEnvironment.intensity=.6;
    scene.fogColor=rgb(0xd4dfda);scene.fogStartDistance=72;scene.fogEndDistance=182;
    lens=node(root,nil,{},0);lens.camera=showLens();lens.camera.zFar=190;
    dome=node(root,[SCNSphere sphereWithRadius:168],{},white);
    dome.scale=xyz({-1,1,1});dome.castsShadow=NO;dome.renderingOrder=-100;
    auto skyMat=dome.geometry.firstMaterial;skyMat.lightingModelName=SCNLightingModelConstant;
    skyMat.doubleSided=YES;skyMat.diffuse.contents=suburbSky();skyMat.writesToDepthBuffer=NO;
    horizon=rollingHills(root);horizon.scale=xyz({1,1.64,1});
    sun=[keyLight clone];sun.light=[keyLight.light copy];sun.light.orthographicScale=19;sun.light.intensity=1450;[root addChildNode:sun];
    auto fill=node(root,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=660;
    landscape(root);car=node(root,nil,{},0);driver=node(root,nil,{},0);buggy();
    static NSImage *shade=drawn(64,64,^{
        auto stop=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.015 alpha:.83] endingColor:[NSColor colorWithWhite:.015 alpha:0]];
        [stop drawFromCenter:NSMakePoint(32,32) radius:4 toCenter:NSMakePoint(32,32) radius:32 options:0];
    });
    for(auto &patch:patches){
        auto m=[SCNMaterial material];m.diffuse.contents=shade;m.lightingModelName=SCNLightingModelConstant;m.writesToDepthBuffer=NO;
        patch=slab(root,{},.85,1.02,m);
    }
    shadow=oval(root,{}, {1.07,.014,1.58},blackInk);shadow.opacity=.32;shadow.castsShadow=NO;
    for(auto &n:splash)n=oval(root,{},{.048,.09,.05},0xb5e0e3);
    int i=0;
    for(auto at:Golf::signs){
        for(int j=0;j<6;j++)splinters[i][j]=box(root,{}, {.34,1.09,.065},j%3?0xfce5bd:0xb12639);
        auto n=boards[i++]=node(root,nil,surfaceAt(at),0);
        for(int k:{-1,1})box(n,{k*.81,.74,0},{.094,1.48,.102},0x875535);
        box(n,{0,1.45,0},{2.23,1.18,.12},0xb12639,.045);
        auto sign=node(n,[SCNPlane planeWithWidth:2.13 height:1.08],{0,1.45,.064},white);
        sign.geometry.firstMaterial.diffuse.contents=drawn(640,320,^{wash(0,0,640,320,0xffefcc);print(@"PLEASE",320,23,98,0x231e1d);print(@"DRIVE SAFELY",320,147,81,0xbe1c30);});
    }
    // Giant fibreglass balls on red tees. The shell pieces are curved plates of the same white.
    for(int k=0;k<3;k++){
        V base=surfaceAt(Golf::statues[k]);
        pipe3(root,base+V{0,-.4,0},base+V{0,Golf::teeHeight-.05,0},.3,0xc22b33);
        node(root,[SCNCone coneWithTopRadius:.62 bottomRadius:.3 height:.26],base+V{0,Golf::teeHeight-.08,0},0xc22b33);
        auto ball=balls[k]=node(root,[SCNSphere sphereWithRadius:Golf::ballRadius],Golf::ballCentre(k),0xf4f1ea);
        auto m=ball.geometry.firstMaterial;m.lightingModelName=SCNLightingModelPhysicallyBased;m.roughness.contents=@.32;
        m.normal.contents=drawn(256,128,^{wash(0,0,256,128,0x8080ff);for(int y=0;y<8;y++)for(int x=0;x<16;x++){double cx=x*16+8+(y%2)*8,cy=y*16+8;
            [[NSColor colorWithRed:.42 green:.42 blue:1 alpha:.8] setFill];[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(cx-5,cy-5,10,10)] fill];}});
        m.diffuse.contents=drawn(1024,512,^{wash(0,0,1024,512,0xf4f1ea);print(@"NOT COVERED",256,206,64,0xb41c32);print(@"NOT COVERED",768,206,64,0xb41c32);});
        for(int j=0;j<8;j++){
            auto piece=shellNodes[k][j]=node(root,[SCNSphere sphereWithRadius:.5],{},0xf4f1ea);
            piece.scale=xyz({.95+.25*sin(j*2.1),.16,.75+.2*cos(j*1.3)});piece.hidden=YES;
        }
    }
    // The toy fort: sandstone walls, four turrets with red caps, battlements and a dark gate facing the fairway.
    {
        int stone=0xd9c39a,cap=0xb8323a,dark=0x2a2224;
        auto &b=Golf::sets[0];auto n=setNodes[0]=node(root,nil,Golf::setBase(0),0);n.eulerAngles=xyz({0,-b.yaw,0});
        box(n,{0,b.hy*.8,0},{b.hx*1.7,b.hy*1.6,b.hz*1.7},stone,.04);
        for(int x:{-1,1})for(int z:{-1,1}){
            V c={x*b.hx*.86,0,z*b.hz*.86};
            node(n,[SCNCylinder cylinderWithRadius:.55 height:b.hy*2.05],c+V{0,b.hy*1.02,0},stone);
            node(n,[SCNCone coneWithTopRadius:0 bottomRadius:.72 height:1.1],c+V{0,b.hy*2.05+.55,0},cap);
        }
        for(int i=-3;i<=3;i++)for(int side=0;side<4;side++){
            double a=side*M_PI_2,u=i*.5;V q={std::cos(a)*u-std::sin(a)*b.hz*.85,b.hy*1.6+.16,std::sin(a)*u+std::cos(a)*b.hz*.85};
            if(i%2==0)box(n,q,{.3,.32,.3},stone,.02);
        }
        box(n,{0,.75,-b.hz*.86},{1.3,1.5,.06},dark,.3);
        auto board=node(n,[SCNPlane planeWithWidth:2.6 height:.62],{0,2.05,-b.hz*.86-.04},white);board.eulerAngles=xyz({0,M_PI,0});
        board.geometry.firstMaterial.diffuse.contents=drawn(520,124,^{wash(0,0,520,124,0xf4e6c4);print(@"FORT NO-FAULT",260,14,80,0x8d1f2b);});
        for(int j=0;j<Golf::blockCount;j++){
            auto blk=blockNodes[0][j]=box(root,{},{.78+.2*std::sin(j*1.3),.5+.12*std::cos(j*2.1),.62},j%4?stone:cap,.03);blk.hidden=YES;
        }
    }
    // A fibreglass shark breaching the creek, mouth open at the fairway.
    {
        int grey=0x6f7f8a,belly=0xe8e6df,dark=0x1f1a1c;
        auto &b=Golf::sets[1];auto n=setNodes[1]=node(root,nil,Golf::setBase(1),0);n.eulerAngles=xyz({0,-b.yaw,0});
        // Nose up out of the water: a long body, a pointed snout, the jaw hanging open under it.
        auto fish=node(n,nil,{0,b.hy*.75,.2},0);fish.eulerAngles=xyz({.32,0,0});
        oval(fish,{0,0,.25},{b.hx,b.hy*.78,b.hz*.9},grey);
        auto snout=node(fish,[SCNCone coneWithTopRadius:.08 bottomRadius:b.hx*.86 height:1.25],{0,.12,-b.hz*.95},grey);snout.eulerAngles=xyz({-M_PI_2,0,0});snout.scale=xyz({1,1,.78});
        oval(fish,{0,-.32,-.35},{b.hx*.8,b.hy*.42,b.hz*.75},belly);
        auto jaw=node(fish,nil,{0,-.25,-b.hz*.72},0);jaw.eulerAngles=xyz({.45,0,0});
        oval(jaw,{0,-.12,-.45},{b.hx*.6,.13,.5},belly);
        oval(fish,{0,-.12,-b.hz*.85},{b.hx*.6,.26,.45},dark);
        for(int i=-3;i<=3;i++){
            node(fish,[SCNCone coneWithTopRadius:0 bottomRadius:.045 height:.14],{i*.11,.05,-b.hz*.98+std::abs(i)*.06},belly).eulerAngles=xyz({M_PI,0,0});
            node(jaw,[SCNCone coneWithTopRadius:0 bottomRadius:.04 height:.12],{i*.1,.0,-.8+std::abs(i)*.06},belly);
        }
        for(int x:{-1,1}){
            oval(fish,{x*b.hx*.72,.32,-b.hz*.58},{.06,.09,.09},dark);
            auto pec=node(fish,[SCNCone coneWithTopRadius:.02 bottomRadius:.32 height:1.0],{x*(b.hx+.25),-.3,-.3},grey);pec.scale=xyz({1,.22,1});pec.eulerAngles=xyz({0,0,x*1.25});
            for(int g=0;g<3;g++)box(fish,{x*b.hx*.93,.05,-b.hz*.38+g*.2},{.02,.4,.04},dark,0);
        }
        auto fin=node(fish,[SCNCone coneWithTopRadius:.03 bottomRadius:.62 height:1.25],{0,b.hy*.78+.5,.45},grey);fin.scale=xyz({.22,1,1});fin.eulerAngles=xyz({.42,0,0});
        auto tail=node(fish,[SCNCone coneWithTopRadius:.03 bottomRadius:.5 height:1.2],{0,.45,b.hz*1.05},grey);tail.scale=xyz({.2,1,1});tail.eulerAngles=xyz({-.35,0,0});
        for(int j=0;j<Golf::blockCount;j++){
            auto blk=blockNodes[1][j]=box(root,{},{.72,.42+.1*std::sin(j*1.7),.66},j%3?grey:belly,.12);blk.hidden=YES;
        }
    }
    // Dust: soft sprites facing the lens that swell, drift up and thin out.
    static NSImage *haze=drawn(128,128,^{
        CGFloat at[]={0,.45,1};
        auto fade=[[NSGradient alloc]initWithColors:@[[NSColor colorWithSRGBRed:.84 green:.77 blue:.63 alpha:.9],[NSColor colorWithSRGBRed:.80 green:.73 blue:.6 alpha:.45],[NSColor colorWithSRGBRed:.78 green:.72 blue:.6 alpha:0]]
            atLocations:at colorSpace:NSColorSpace.sRGBColorSpace];
        [fade drawFromCenter:NSMakePoint(64,64) radius:0 toCenter:NSMakePoint(64,64) radius:64 options:0];
    });
    auto facing=[SCNBillboardConstraint billboardConstraint];
    for(auto &cloud:dustNodes)for(auto &puff:cloud){
        auto m=[SCNMaterial material];m.diffuse.contents=haze;m.lightingModelName=SCNLightingModelConstant;m.writesToDepthBuffer=NO;m.doubleSided=YES;
        auto plane=[SCNPlane planeWithWidth:2 height:2];plane.firstMaterial=m;
        puff=[SCNNode nodeWithGeometry:plane];[root addChildNode:puff];puff.constraints=@[facing];puff.hidden=YES;puff.castsShadow=NO;puff.renderingOrder=10;
    }
    for(int k=0;k<6;k++){
        rings[k]=node(root,[SCNTorus torusWithRingRadius:1 pipeRadius:.035],{},0xe6f6f6);rings[k].hidden=YES;rings[k].castsShadow=NO;
        for(int j=0;j<10;j++){spray[k][j]=oval(root,{},{.05,.09,.05},0xd8eeef);spray[k][j].hidden=YES;spray[k][j].castsShadow=NO;}
    }
    // Groundskeepers in blue with caps, members in polo shirts.
    static const float shirts[Golf::crowd][3]={{.15f,.27f,.62f},{.15f,.27f,.62f},{.15f,.27f,.62f},{.15f,.27f,.62f},{.15f,.27f,.62f},{.93f,.80f,.30f},{.80f,.27f,.33f}};
    static constexpr int pants[]={0,0,0,0,0,2,3};
    static constexpr float grey[]={.6f,.59f,.57f},dark[]={.16f,.12f,.1f},fair[]={.62f,.46f,.25f};
    for(int k=0;k<Golf::crowd;k++){
        auto m=keeperCloth[k]=[fabric copy];m.shaderModifiers=nil;m.multiply.contents=NSColor.whiteColor;
        m.diffuse.contents=dyed(shirts[k],pants[k],k%2,k==5?grey:k==2?fair:dark);
        keeperShade[k].build(root);keepers[k]=node(root,nil,{},0);caps[k]=nil;
        if(!Golf::posts[k].staff)continue;
        auto hat=caps[k]=node(keepers[k],nil,{},0);int tone=0x1d3470;
        auto crown=node(hat,[SCNSphere sphereWithRadius:.114],{.004,.700,.030},tone);crown.scale=xyz({1,1.05,1.18});((SCNSphere*)crown.geometry).geodesic=NO;
        crown.geometry.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma body\n_geometry.position.y=max(_geometry.position.y,0.0);"};
        node(hat,[SCNCylinder cylinderWithRadius:.10 height:.011],{.004,.706,.136},tone).scale=xyz({.94,1,1.1});
    }
    i=0;
    for(auto at:Golf::holes){
        auto n=pins[i++]=node(root,nil,surfaceAt(at),0);
        pipe3(n,{},{0,3,0},.026,white);
        auto flag=box(n,{.54,2.67,0},{1.1,.68,.046},0xf04427,.02);
        auto label=node(flag,[SCNPlane planeWithWidth:1.02 height:.61],{0,0,.025},paper);
        int number=i;
        label.geometry.firstMaterial.diffuse.contents=drawn(240,144,^{wash(0,0,240,144,0xeb4127);print([NSString stringWithFormat:@"%02d",number],120,5,111,paper);});
        node(n,[SCNCylinder cylinderWithRadius:.22 height:.04],{},blackInk);
    }
}
static void sync(){
    auto &g=current();
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    V p=g.pos;
    car.position=xyz(g.world({}));car.eulerAngles=xyz({g.pitch,-g.yaw,g.bank+g.roll});
    lake.geometry.firstMaterial.diffuse.contentsTransform=SCNMatrix4Translate(SCNMatrix4MakeScale(16,3,1),.003*g.clock,0,0);
    for(int i=0;i<4;i++){
        double x=i%2?.66:-.66,z=i<2?-.84:.81;
        V centre=g.world({x,.278,z}),foot=surfaceAt(centre);
        double gap=centre.y-foot.y-.278;
        wheels[i].position=xyz({x,.278-std::clamp(gap,-.135,.095),z});
        wheels[i].eulerAngles=xyz({-g.spin,i<2?-g.steer*.41:0,0});
        patches[i].position=xyz(foot+V{0,.024,0});
        V normal=Golf::normal(foot);
        patches[i].simdOrientation=simd_quaternion(F3{0,0,1},point(normal));
        patches[i].opacity=std::clamp(1.-gap*1.4,0.,1.);
    }
    shadow.position=xyz(surfaceAt(p)+V{0,.028,0});shadow.eulerAngles=xyz({0,-g.yaw,0});
    shadow.opacity=.31/(1+2*std::max(0.,p.y-Golf::height(p)));
    for(int i=0;i<9;i++){
        bool broken=g.broken&(1<<i);boards[i].hidden=broken;
        for(int j=0;j<6;j++){
            auto chip=splinters[i][j];chip.hidden=!broken;
            if(!broken)continue;
            auto &c=g.chips[i][j];chip.position=xyz(c.p);chip.eulerAngles=xyz(c.e);
        }
    }
    for(int k=0;k<3;k++){
        bool gone=g.smashed&(1u<<k);balls[k].hidden=gone;
        for(int j=0;j<8;j++){auto n=shellNodes[k][j];n.hidden=!gone;if(gone){auto &c=g.shells[k][j];n.position=xyz(c.p);n.eulerAngles=xyz(c.e);}}
    }
    for(int k=0;k<Golf::setCount;k++){
        bool gone=g.smashed&(1u<<(3+k));setNodes[k].hidden=gone;
        for(int j=0;j<Golf::blockCount;j++){auto n=blockNodes[k][j];n.hidden=!gone;if(gone){auto &c=g.blocks[k][j];n.position=xyz(c.p);n.eulerAngles=xyz(c.e);}}
    }
    for(int k=0;k<8;k++){
        auto &d=g.puffs[k];double age=g.clock-d.time;bool on=d.time>0&&age>=0&&age<2.6;
        for(int j=0;j<9;j++){
            auto n=dustNodes[k][j];n.hidden=!on;if(!on)continue;
            double a=j*.7+k,spread=(.35+.45*d.size)*(1-std::exp(-age*2.4))*(.6+.4*std::sin(j*2.3)),grow=.35+.28*d.size*std::sqrt(age/2.6+.05);
            n.position=xyz(d.at+V{std::cos(a)*spread,(.25+.12*d.size)*age+.3*std::sin(j*1.9)*grow,std::sin(a)*spread});
            n.scale=xyz({grow,grow*.85,grow});n.opacity=.8*(1-age/2.6)*std::min(1.,age*8);
        }
    }
    // Each splash: a ring that spreads and fades, and a crown of drops thrown up and falling back.
    for(int k=0;k<6;k++){
        auto &s=g.splashes[k];double age=g.clock-s.time;bool on=s.time>0&&age>=0&&age<1.6;
        rings[k].hidden=!on;
        if(on){double r=.25+age*(.9+.05*s.size);rings[k].position=xyz({s.at.x,.015,s.at.z});rings[k].scale=xyz({r,1,r});rings[k].opacity=.65*(1-age/1.6);}
        for(int j=0;j<10;j++){
            auto n=spray[k][j];double a=j*.628+k,out=(.2+.07*s.size)*(.7+.3*sin(j*3.1)),lift=1.2+.32*s.size*(.6+.4*cos(j*2.3));
            V q={s.at.x+cos(a)*out*age*2.2,lift*age-4.9*age*age,s.at.z+sin(a)*out*age*2.2};
            n.hidden=!on||q.y<-.02;if(!n.hidden){n.position=xyz(q);double z=.8+.05*s.size;n.scale=xyz(V{.05,.09,.05}*z);}
        }
    }
    for(int i=0;i<5;i++){
        pins[i].hidden=g.flags&(1<<i)?YES:NO;
        pins[i].eulerAngles=xyz({0,.23*sin(3*g.clock+i)+.12*sin(7*g.clock),0});
    }
    for(int i=0;i<16;i++){
        auto n=splash[i];double t=fmod(i*.183+g.clock*2.7,1.);
        n.hidden=p.y>=0||g.vel.len()<1;
        n.position=xyz(p+g.right()*((i%2?1:-1)*(.77+t*.54))-g.vel*(t*.22)+V{0,.38+2.3*t*(1-t),0});
    }
    static Game cameo;
    for(int k=0;k<Golf::crowd;k++){
        auto &w=g.people[k];auto n=keepers[k];bool down=w.state==Golf::Person::Down,rising=w.state==Golf::Person::Rise;
        double away=(w.body[0]-p).len();
        keeperShade[k].sync(w,away,[](V q){return std::max(0.,Golf::height(q));});
        n.position=xyz(w.p);
        // Skinning is the cost: every frame up close, every third further off, never once they lie still or are lost in the fog.
        static double posed[Golf::crowd]={-9,-9,-9,-9,-9,-9,-9};static unsigned beat=0;if(!k)beat++;
        bool jumped=std::abs(g.clock-posed[k])>.2;
        if(!jumped&&(away>70||(down&&w.still>.7)||(away>14&&(beat+k)%3)))continue;
        posed[k]=g.clock;
        cameo.phase=Game::Fall;cameo.released=false;cameo.stature=1;cameo.side=w.side;cameo.time=g.clock+k*.7;cameo.fall=cameo.impact=0;
        for(int j=0;j<11;j++)cameo.body[j]=w.body[j]-w.p;
        extra={-1,k%3,keeperCloth[k]};
        double risen=w.up.time/w.up.slow;for(int j=0;j<2;j++)extra.flat[j]=down?0:rising?float(easeIn((risen-(!j?2.4:w.up.prone?1.8:.3))/.45)):1;
        animateRunner(cameo,n,keeperCloth[k],nullptr,float(down?.9:rising?.45:std::max(w.alarm*.8,w.grudge>0?.5:0.)));extra={};
        if(auto hat=caps[k]){hat.simdOrientation=rig[17].simdOrientation;hat.simdPosition=rig[17].simdPosition+simd_act(hat.simdOrientation,restPos[0]);}
    }
    auto actor=g.man;actor.time=g.clock;animateRunner(actor,driver,fabric,nullptr,std::min(1.,g.age*3+std::max(0.,1-(g.clock-g.hit)*2)));
    double follow=Game::ease(g.age/.48);
    V front={sin(g.cam),0,-cos(g.cam)};
    V target=(p+V{0,1,0})*(1-follow)+g.man.body[0]*follow;
    double distance=7.3-2.3*follow;
    V eye=target-front*distance+V{0,2.68-.72*follow,0};
    eye.y=std::max(eye.y,Golf::height(eye)+1.56);
    lens.position=xyz(eye);lens.camera.fieldOfView=53;
    // Keep the tracking distance steady as a trunk sweeps across the sight line.
    // Fade only the part of the course between the subject and the lens.
    auto visibility=[&](V at,double radius){
        if(fixedLens)return 1.;
        double behind=dot(target-at,front);
        double along=std::clamp(behind,0.,distance);
        V d=target-front*along-at;
        return 1.-.90*Golf::smooth((behind+.3)/1.25)*(1-Golf::smooth((std::hypot(d.x,d.z)-radius)/1.15));
    };
    for(size_t k=0;k<std::size(grove);k++)grove[k].opacity=visibility(Golf::trees[k],1.08);
    for(size_t k=0;k<std::size(markers);k++)markers[k].opacity=visibility(Golf::stamps[k],2.94);
    for(int k=0;k<3;k++)balls[k].opacity=visibility(Golf::statues[k],Golf::ballRadius+.35);
    for(int k=0;k<Golf::setCount;k++)setNodes[k].opacity=visibility(Golf::setBase(k),std::max(Golf::sets[k].hx,Golf::sets[k].hz)+.4);
    // Loose shells can cross the near plane even after their parent statue is gone.
    auto debris=[&](V q){return fixedLens?1.:Golf::smooth(((q-eye).len()-.75)/1.85);};
    for(int k=0;k<3;k++)if(g.smashed&(1u<<k))
        for(int j=0;j<8;j++)shellNodes[k][j].opacity=debris(g.shells[k][j].p);
    for(int k=0;k<9;k++)if(g.broken&(1u<<k))
        for(int j=0;j<6;j++)splinters[k][j].opacity=debris(g.chips[k][j].p);
    for(int k=0;k<Golf::setCount;k++)if(g.smashed&(1u<<(3+k)))
        for(int j=0;j<Golf::blockCount;j++)blockNodes[k][j].opacity=debris(g.blocks[k][j].p);
    [lens lookAt:xyz(target+front*(1-follow)*4.42) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    if(fixedLens){eye=fixedEye;lens.position=xyz(eye);[lens lookAt:xyz(fixedAt) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];target=fixedAt;}
    dome.position=xyz(eye);horizon.position=xyz({eye.x,0,eye.z});
    sun.position=xyz(target+V{-12,12,-7});[sun lookAt:xyz(target)];
    [SCNTransaction commit];
}
static Booth::Script::Moment ending(const Golf &g){
    return g.ejected?Booth::Script::GolfRoll:g.age>0?Booth::Script::GolfBail:Booth::Script::GolfTime;
}
static void hud(){
    auto &g=current();
    if(g.phase==Golf::Done){
        settlement(g.man.worst,g.man.impact,g.age?@"early checkout":@"club closed",
            Booth::caption(ending(g)),
            g.members()?@[@[@"signs & statues",cash(350*g.props()+600*g.statuesBroken())],@[@"flags",cash(550*g.pins())],@[@"groundskeepers",cash(300*g.staff())],@[@"air & water",cash(g.stunts())],@[@"members' complaints",cash(-120*g.members())]]:
                @[@[@"signs & statues",cash(350*g.props()+600*g.statuesBroken())],@[@"flags",cash(550*g.pins())],@[@"groundskeepers",cash(300*g.staff())],@[@"air & water",cash(g.stunts())]],cash(g.score()));
        resultPortrait(g.age?.82:.3);return;
    }
    clockBug(90-g.time,@"parole in one");
    objective(tileX(0,5),Chain,[NSString stringWithFormat:@"%d/9 signs",g.props()],g.props()==9);
    objective(tileX(1,5),Finish,[NSString stringWithFormat:@"%d/5 pins",g.pins()],g.pins()==5);
    objective(tileX(2,5),Staff,[NSString stringWithFormat:@"%d/5 staff",g.staff()],g.staff()==5);
    objective(tileX(3,5),Jump,@"air",g.longest>.24);
    objective(tileX(4,5),Ring,@"creek",g.wet>.12);
    earnings(g.score());
    if(g.phase==Golf::Ready)banner(@"break the signs. take the flags.");
    if(g.phase==Golf::Count)type([NSString stringWithFormat:@"%d",std::max(1,3-int(g.clock))],640,224,154,paper,.5,@"Impact");
    if(g.phase==Golf::Bail)banner(@"driver not included");
    headshot(-9,491,215,-4,std::min(1.,g.age*3+g.air*2+std::max(0.,1-(g.clock-g.hit)*2)),g.clock);
    if(g.phase!=Golf::Bail)controls({{@"bail & finish",padUI?@"RB":@"E"},{@"brake / reverse",padUI?@"LT":@"S"},{@"steer",padUI?@"LS":@"A D"},
        {g.phase==Golf::Ready?@"start":@"accelerate",padUI?@"A":g.phase==Golf::Ready?@"SPACE":@"W"}});
}
}

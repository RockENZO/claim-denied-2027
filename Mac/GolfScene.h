#include "../Unreal/Source/Claims/Golf.h"
static bool golf=false;
static Golf roundGolf;
static std::vector<Golf> golfTape;
namespace Links {
static SCNScene *scene;
static SCNNode *patches[4],*lake;
static SCNNode *splinters[9][6];
static SCNNode *lens,*dome,*sun,*horizon,*car,*driver,*wheels[4],*boards[9],*pins[5],*shadow,*splash[16];
static const Golf &current(){return replay?golfTape[cursor]:roundGolf;}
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
    for(auto at:Golf::stamps){
        auto mark=node(root,nil,surfaceAt(at),0);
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
        auto t=[tree clone];[root addChildNode:t];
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
    car.position=xyz(p);car.eulerAngles=xyz({g.pitch,-g.yaw,g.bank});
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
        double age=g.clock-g.struck[i];
        for(int j=0;j<6;j++){
            auto chip=splinters[i][j];chip.hidden=!broken;
            if(!broken)continue;
            double t=std::min(1.3,age);
            V pos=surfaceAt(Golf::signs[i])+V{(j-2.5)*(.35+.84*t),1.49+(2.4+.52*j)*t-4.905*t*t,-(2+3*std::abs(sin(j)))*t};
            double floor=Golf::height(pos)+.06;
            chip.eulerAngles=xyz({pos.y<floor?M_PI_2:t*(j+3),t*j,0});
            pos.y=std::max(floor,pos.y);chip.position=xyz(pos);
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
    auto actor=g.man;actor.time=g.clock;animateRunner(actor,driver,fabric,nullptr,std::min(1.,g.age*3+std::max(0.,1-(g.clock-g.hit)*2)));
    double follow=Game::ease(g.age/.48);
    V front={sin(g.cam),0,-cos(g.cam)};
    V target=(p+V{0,1,0})*(1-follow)+g.man.body[0]*follow;
    double distance=7.3-2.3*follow;
    auto avoid=[&](V tree,double radius){
        V d=target-tree;double along=dot(d,front);
        if(along>0&&along<distance+radius&&std::abs(dot(d,V{-front.z,0,front.x}))<radius)
            distance=std::min(distance,std::max(2.1,along-radius));
    };
    for(auto at:Golf::trees)avoid(at,1.08);
    for(auto at:Golf::stamps)avoid(at,2.94);
    V eye=target-front*distance+V{0,2.68-.72*follow,0};
    eye.y=std::max(eye.y,Golf::height(eye)+1.56);
    lens.position=xyz(eye);lens.camera.fieldOfView=53;
    [lens lookAt:xyz(target+front*(1-follow)*4.42) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    dome.position=xyz(eye);horizon.position=xyz({eye.x,0,eye.z});
    sun.position=xyz(target+V{-12,12,-7});[sun lookAt:xyz(target)];
    [SCNTransaction commit];
}
static void hud(){
    auto &g=current();
    if(g.phase==Golf::Done){
        settlement(g.man.worst,g.man.impact,g.age?@"early checkout":@"club closed",
            g.age?@"The cart kept your deposit.":@"Your membership lasted ninety seconds.",
            @[@[@"safety signs",cash(350*g.props())],@[@"flags",cash(550*g.pins())],@[@"air & water",cash(g.stunts())]],cash(g.score()));
        resultPortrait(g.age?.82:.3);return;
    }
    clockBug(90-g.time,@"parole in one");
    objective(tileX(0,4),Chain,[NSString stringWithFormat:@"%d/9 signs",g.props()],g.props()==9);
    objective(tileX(1,4),Finish,[NSString stringWithFormat:@"%d/5 pins",g.pins()],g.pins()==5);
    objective(tileX(2,4),Jump,@"air",g.longest>.24);
    objective(tileX(3,4),Ring,@"creek",g.wet>.12);
    earnings(g.score());
    if(g.phase==Golf::Ready)banner(@"break the signs. take the flags.");
    if(g.phase==Golf::Count)type([NSString stringWithFormat:@"%d",std::max(1,3-int(g.clock))],640,224,154,paper,.5,@"Impact");
    if(g.phase==Golf::Bail)banner(@"driver not included");
    headshot(-9,491,215,-4,std::min(1.,g.age*3+g.air*2+std::max(0.,1-(g.clock-g.hit)*2)),g.clock);
    if(g.phase!=Golf::Bail)controls({{@"bail & finish",padUI?@"RB":@"E"},{@"brake / reverse",padUI?@"LT":@"S"},{@"steer",padUI?@"LS":@"A D"},
        {g.phase==Golf::Ready?@"start":@"accelerate",padUI?@"A":g.phase==Golf::Ready?@"SPACE":@"W"}});
}
}

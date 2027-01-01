#include "../Unreal/Source/Claims/Golf.h"
#include "GolfCart.h"
#include "Spray.h"
static bool golf=false;
static Golf roundGolf;
static GolfTape golfTape;
namespace Links {
static SCNScene *scene;
static SCNNode *grove[std::size(Golf::trees)],*markers[std::size(Golf::stamps)];
static SCNNode *patches[4],*lake;
static SCNNode *splinters[9][6],*balls[3],*shellNodes[3][8],*rings[6],*spray[6],*keepers[Golf::crowd],*caps[Golf::crowd],*ladySkirt,*ladyStick,*ladyShade;
static SCNMaterial *keeperCloth[Golf::crowd];
static SCNNode *setNodes[Golf::setCount],*blockNodes[Golf::setCount][Golf::blockCount],*dustNodes[8][9];
static WalkerShade keeperShade[Golf::crowd];
// Whatever comes between the lens and the driver, or right up to the glass, breaks up pixel by pixel.
// A screen-door pattern keeps depth and draws no inner layers, unlike fading the whole object.
static SCNVector3 sight;
static NSMutableOrderedSet<SCNMaterial*> *veiled=[NSMutableOrderedSet orderedSet];
static void veil(SCNNode *n){
    static NSString *body=@"#pragma arguments\nfloat3 sight;\n#pragma body\n"
        "if(sight.z<0.0){float3 q=_surface.position;float along=clamp(dot(q,sight)/dot(sight,sight),0.0,1.0);"
        "float side=length(q-sight*along);float ahead=smoothstep(-0.2,1.3,q.z-sight.z);"
        "float keep=min(1.0-ahead*(1.0-smoothstep(0.85,1.75,side)),smoothstep(0.7,2.3,length(q)));"
        "int2 c=int2(in.fragmentPosition.xy)&3;int m=((c.x^c.y)&1)*8+(c.y&1)*4+(((c.x^c.y)>>1)&1)*2+((c.y>>1)&1);"
        "if(keep<(float(m)+0.5)/16.0)discard_fragment();}\n";
    [n enumerateHierarchyUsingBlock:^(SCNNode *k,BOOL*){for(SCNMaterial *m in k.geometry.materials){
        if([veiled containsObject:m])continue;[veiled addObject:m];
        NSMutableDictionary *all=[NSMutableDictionary dictionaryWithDictionary:m.shaderModifiers];
        NSString *old=all[SCNShaderModifierEntryPointFragment];
        if(old){old=[old stringByReplacingOccurrencesOfString:@"#pragma body\n" withString:@""];all[SCNShaderModifierEntryPointFragment]=[[body stringByReplacingOccurrencesOfString:@"#pragma arguments" withString:@"#pragma transparent\n#pragma arguments"] stringByAppendingString:[old stringByReplacingOccurrencesOfString:@"#pragma transparent\n" withString:@""]];}
        else all[SCNShaderModifierEntryPointFragment]=body;
        m.shaderModifiers=all;
    }}];
}
static SCNNode *lens,*dome,*sun,*horizon,*car,*driver,*boards[9],*pins[Golf::pinCount],*shadow,*wake;
// Offline captures can hold the lens on a spot instead of chasing the cart.
static bool fixedLens=false;static V fixedEye,fixedAt;
static const Golf &current(){return replay?golfTape.shown:roundGolf;}
static V surfaceAt(V p){p.y=Golf::height(p);return p;}
}
#include "Course.h"
namespace Links {
static void landscape(SCNNode *root){
    constexpr int cells=360;
    std::vector<SCNVector3> pts,normals;
    std::vector<CGPoint> uv;std::vector<float> rgba;
    std::vector<unsigned> faces;
    for(int j=0;j<=cells;j++)for(int i=0;i<=cells;i++){
        V p=surfaceAt({(i-cells/2)*.44,0,(j-cells/2)*.44});
        pts.push_back(xyz(p));normals.push_back(xyz(Golf::normal(p)));
        uv.push_back(CGPointMake(p.x/5,p.z/5));
        double green=0;
        for(auto at:Golf::holes){
            double d=std::hypot((at.x-p.x)*.86,at.z-p.z);
            // A short-cut putting surface with a narrow, darker collar.
            green=std::max(green,Golf::smooth((6.1-d)/1.2)*(.89+.11*Golf::smooth((4.95-d)/.52)));
        }
        double path=std::abs(p.x-16*sin(p.z*.081)-12);
        float stripe=.79+.115*tanh(4*sin(p.x*.89+p.z*.19));
        float rough=.58+.12*sin(.15*p.x)*cos(.24*p.z);
        double lane=Golf::smooth((15-std::abs(p.x-5*cos(.13*p.z)))/4);
        double t=rough+(stripe-rough)*lane;
        t+=(1.06+.035*sin(3.6*p.x-1.4*p.z)-t)*green;
        double track=(1-green)*Golf::smooth((1.67-path)/.84);
        double sand=std::max(Golf::sand(p),Golf::smooth((.39-p.y)/.35));
        auto tint=[&](double grass,double road,double beach){
            return float((grass*t*(1-track)+road*track)*(1-sand)+beach*sand);
        };
        // Putting greens are lime, as in the original, against the darker rough.
        rgba.insert(rgba.end(),{tint(.75+.40*green,1.63,2.1),tint(1.18+.36*green,1.29,1.63),tint(.72-.14*green,1.89,2.3),1.f});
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
    // The trees behind the fence never change: a mesh for each eighth of the way round instead of three draws a tree.
    SCNNode *copse[8];for(auto &c:copse)c=[SCNNode node];
    for(int i=0;i<Golf::beltCount;i++){
        V p=Golf::belt(i);if(!Golf::beltStands(i))continue;double a=i*2.4,h=1.2+.55*sin(i*4.1);
        auto t=[tree clone];[copse[int(std::floor((std::atan2(p.z,p.x)+M_PI)/M_PI_4))&7] addChildNode:t];
        t.position=xyz(surfaceAt(p));t.scale=xyz({h,h,h});t.eulerAngles=xyz({0,a,0});
    }
    for(auto c:copse)[root addChildNode:c.flattenedClone];
    int number=0;
    for(auto p:Golf::trees){
        auto t=[tree clone];grove[number]=t;[root addChildNode:t];
        double size=1.6+.49*sin(number*4.2);
        t.position=xyz(surfaceAt(p));t.scale=xyz({size,size,size});t.eulerAngles=xyz({0,number++*2.39,0});
    }
}
// The skin of a giant golf ball: 300 dimples laid out on a spiral, as a normal map and as paint with the hollows shaded in.
// The paint is an off-white, so sun on the crown still leaves room for the dimples to show.
static std::pair<NSImage*,NSImage*> dimples(){
    static std::pair<NSImage*,NSImage*> made;if(made.first)return made;
    constexpr int W=1024,H=512,N=300;const double turn=M_PI*(3-std::sqrt(5.)),size=.98*std::sqrt(4./N);   // angular radius
    auto image=[&](auto colour){
        auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:W pixelsHigh:H bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:4*W bitsPerPixel:32];
        for(int y=0;y<H;y++){
            const double polar=M_PI*(y+.5)/H,ring=std::sin(polar),up=std::cos(polar);
            // Dimple k sits at height 1-(2k+1)/N, so only a few of them can reach this row.
            const int from=std::max(0,int((1-std::cos(std::max(0.,polar-size)))*N/2-1)),to=std::min(N-1,int((1-std::cos(std::min(M_PI,polar+size)))*N/2+1));
            for(int x=0;x<W;x++){
                const double a=2*M_PI*(x+.5)/W;V q={ring*std::cos(a),up,ring*std::sin(a)};double best=9;V mid{};
                for(int k=from;k<=to;k++){double h=1-(2*k+1.)/N,r=std::sqrt(1-h*h);V c={r*std::cos(turn*k),h,r*std::sin(turn*k)};double d=(c-q).len();if(d<best){best=d;mid=c;}}
                // A shallow bowl with a rolled edge. slope: how steeply the skin climbs away from the middle.
                const double u=best/size,slope=u<.86?.62*std::sin(M_PI*u/1.72):.62*std::max(0.,(1-u)/.14),floor=u<1?std::pow(1-u*u,.7):0;
                V out=q-mid,east={-std::sin(a),0,std::cos(a)},north={-up*std::cos(a),ring,-up*std::sin(a)};if(best>1e-6)out=out*(1/best);
                colour(rep.bitmapData+y*rep.bytesPerRow+4*x,-slope*dot(out,east),-slope*dot(out,north),floor);
            }
        }
        auto n=[[NSImage alloc]initWithSize:NSMakeSize(W,H)];[n addRepresentation:rep];return n;
    };
    made.first=image([](unsigned char *p,double e,double n,double){
        double l=1/std::sqrt(1+e*e+n*n);p[0]=(unsigned char)std::lround(127.5+127*e*l);p[1]=(unsigned char)std::lround(127.5+127*n*l);p[2]=(unsigned char)std::lround(127.5+127*l);p[3]=255;});
    auto skin=image([](unsigned char *p,double,double,double deep){double k=1-.20*deep;p[0]=(unsigned char)(0xd4*k);p[1]=(unsigned char)(0xd0*k);p[2]=(unsigned char)(0xc6*k);p[3]=255;});
    made.second=drawn(W,H,^{[skin drawInRect:NSMakeRect(0,0,W,H) fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1 respectFlipped:YES hints:nil];
        print(@"NOT COVERED",256,206,64,0xa3182b);print(@"NOT COVERED",768,206,64,0xa3182b);});
    return made;
}
// The parts of a thing that never move against each other, drawn in one go per kind of paint. Whatever is hung on it by name stays.
static void settled(SCNNode *thing){
    auto lot=[SCNNode node];
    for(SCNNode *n in [thing.childNodes copy]){
        __block bool plain=true;
        [n enumerateHierarchyUsingBlock:^(SCNNode *k,BOOL*){plain&=k.castsShadow&&!k.hidden&&k.opacity==1&&!k.light&&!k.constraints.count;}];
        if(plain)[lot addChildNode:n];
    }
    if(lot.childNodes.count)[thing addChildNode:baked(lot)];
}
// Fifty-odd parts of the cart's body, the same way. Its roof has to stay out: with that baked in, the ambient occlusion loses
// the whole cart, and the tray and the ground behind it turn pale.
static void welded(){
    auto lot=[SCNNode node];
    for(SCNNode *n in [car.childNodes copy]){
        bool stays=!n.geometry||n.childNodes.count||!n.castsShadow||n.hidden;
        for(SCNMaterial *m in n.geometry.materials)stays|=m==Buggy::canopy||m==Buggy::liner;
        if(!stays)[lot addChildNode:n];
    }
    [car addChildNode:baked(lot)];
}
static void make(){
    scene=[SCNScene scene];auto root=scene.rootNode;
    scene.lightingEnvironment.contents=roofScene.lightingEnvironment.contents;scene.lightingEnvironment.intensity=.6;
    scene.fogColor=rgb(0xd4dfda);scene.fogStartDistance=96;scene.fogEndDistance=300;   // clear air, as in the original: the wood has to read as dark
    lens=node(root,nil,{},0);lens.camera=showLens();lens.camera.zFar=190;
    // At the default the far hills break up into black dots.
    lens.camera.screenSpaceAmbientOcclusionDepthThreshold=1;
    dome=node(root,[SCNSphere sphereWithRadius:168],{},white);
    dome.scale=xyz({-1,1,1});dome.castsShadow=NO;dome.renderingOrder=-100;
    auto skyMat=dome.geometry.firstMaterial;skyMat.lightingModelName=SCNLightingModelConstant;
    skyMat.doubleSided=YES;skyMat.diffuse.contents=suburbSky();skyMat.writesToDepthBuffer=NO;
    horizon=rollingHills(root);horizon.scale=xyz({1,1.64,1});
    // Painted hills are exempt from the fog, so the haze every real hill in front of them stands in goes into the paint.
    auto far=horizon.geometry.firstMaterial.emission;NSImage *clear=far.contents;
    far.contents=drawn(512,64,^{[clear drawInRect:NSMakeRect(0,0,512,64) fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1 respectFlipped:YES hints:nil];[[rgb(0xd4dfda) colorWithAlphaComponent:.66] setFill];NSRectFillUsingOperation(NSMakeRect(0,0,512,64),NSCompositingOperationSourceOver);});
    sun=[keyLight clone];sun.light=[keyLight.light copy];sun.light.orthographicScale=19;sun.light.intensity=1450;[root addChildNode:sun];
    auto fill=node(root,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=660;
    landscape(root);car=node(root,nil,{},0);driver=node(root,nil,{},0);Buggy::build(car);
    static NSImage *shade=drawn(64,64,^{
        auto stop=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.015 alpha:.83] endingColor:[NSColor colorWithWhite:.015 alpha:0]];
        [stop drawFromCenter:NSMakePoint(32,32) radius:4 toCenter:NSMakePoint(32,32) radius:32 options:0];
    });
    for(auto &patch:patches){
        auto m=[SCNMaterial material];m.diffuse.contents=shade;m.lightingModelName=SCNLightingModelConstant;m.writesToDepthBuffer=NO;
        patch=slab(root,{},.85,1.02,m);
    }
    shadow=oval(root,{}, {1.07,.014,1.58},blackInk);shadow.opacity=.32;shadow.castsShadow=NO;
    wake=Spray::wake(root);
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
        auto ball=balls[k]=node(root,[SCNSphere sphereWithRadius:Golf::ballRadius],Golf::ballCentre(k),0xffffff);
        auto m=ball.geometry.firstMaterial;m.lightingModelName=SCNLightingModelPhysicallyBased;m.roughness.contents=@.32;
        m.normal.contents=dimples().first;m.diffuse.contents=dimples().second;
        for(int j=0;j<8;j++){
            auto piece=shellNodes[k][j]=node(root,[SCNSphere sphereWithRadius:.5],{},0xc9c5bb);
            piece.scale=xyz({.95+.25*sin(j*2.1),.16,.75+.2*cos(j*1.3)});piece.hidden=YES;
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
    landmarks(root);firstTee(root);backdrop(root);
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
        rings[k]=Spray::ripple(root);spray[k]=Spray::crown(root);
    }
    // Groundskeepers in blue with caps, members in polo shirts.
    static const float shirts[Golf::crowd][3]={{.15f,.27f,.62f},{.15f,.27f,.62f},{.15f,.27f,.62f},{.15f,.27f,.62f},{.15f,.27f,.62f},{.93f,.80f,.30f},{.80f,.27f,.33f},{0,0,0},{.17f,.24f,.22f}};
    static constexpr int pants[]={0,0,0,0,0,2,3,0,1};
    static constexpr float grey[]={.6f,.59f,.57f},dark[]={.16f,.12f,.1f},fair[]={.62f,.46f,.25f};
    for(int k=0;k<Golf::crowd;k++){
        auto m=keeperCloth[k]=[fabric copy];m.shaderModifiers=nil;m.multiply.contents=NSColor.whiteColor;
        m.diffuse.contents=dyed(shirts[k],pants[k],k%2,k==5||k==Golf::gent?grey:k==2?fair:dark);
        if(k==Golf::lady){m.diffuse.contents=Lady::figure().paint;m.normal.intensity=.14;}   // the scan's tight shirt folds would show under the night lamp
        if(k==Golf::gent)m.diffuse.contents=sleeved(m.diffuse.contents,shirts[k]);
        if(Golf::posts[k].staff)m.diffuse.contents=stencilled(m.diffuse.contents,@"STAFF");
        keeperShade[k].build(root);keepers[k]=node(root,nil,{},0);caps[k]=nil;
        if(!Golf::posts[k].staff&&k!=Golf::gent)continue;
        auto hat=caps[k]=node(keepers[k],nil,{},0);int tone=k==Golf::gent?0x59605c:0x1d3470;
        auto crown=node(hat,[SCNSphere sphereWithRadius:.114],{.004,.700,.030},tone);crown.scale=xyz({1,1.05,1.18});((SCNSphere*)crown.geometry).geodesic=NO;
        crown.geometry.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma body\n_geometry.position.y=max(_geometry.position.y,0.0);"};
        node(hat,[SCNCylinder cylinderWithRadius:.10 height:.011],{.004,.706,.136},tone).scale=xyz({.94,1,1.1});
    }
    ladySkirt=skirtFor(keepers[Golf::lady],true);ladyStick=walkingStick(root);ladyShade=stickPatch(root);
    i=0;
    for(auto at:Golf::holes){
        auto n=pins[i++]=node(root,nil,surfaceAt(at),0);
        for(int j=0;j<6;j++)pipe3(n,{0,.5*j,0},{0,.5*j+.5,0},.026,j%2?white:blackInk);
        node(n,[SCNSphere sphereWithRadius:.047],{0,3.02,0},0xdaad58);
        auto flag=box(n,{.54,2.67,0},{1.1,.68,.046},0xf04427,.02);
        auto label=node(flag,[SCNPlane planeWithWidth:1.02 height:.61],{0,0,.025},paper);
        int number=i;
        label.geometry.firstMaterial.diffuse.contents=drawn(240,144,^{wash(0,0,240,144,0xeb4127);print([NSString stringWithFormat:@"%02d",number],120,5,111,paper);});
        auto cup=node(root,[SCNCylinder cylinderWithRadius:.087 height:.025],surfaceAt(at),blackInk);
        V up=Golf::normal(at);cup.rotation=SCNVector4Make(up.z,0,-up.x,acos(std::clamp(up.y,-1.,1.)));
    }
    welded();
    for(auto w:Buggy::wheels)settled(w);settled(Buggy::steering);
    for(auto n:pins)settled(n);for(auto n:markers)settled(n);for(auto n:boards)settled(n);settled(setNodes[Golf::Keep]);settled(setNodes[Golf::Cousin]);settled(setNodes[Golf::Annex]);
    for(auto n:grove)veil(n);for(auto n:markers)veil(n);for(auto n:boards)veil(n);for(auto n:pins)veil(n);for(auto n:balls)veil(n);for(auto n:setNodes)veil(n);
    for(auto &set:splinters)for(auto n:set)veil(n);for(auto &set:shellNodes)for(auto n:set)veil(n);for(auto &set:blockNodes)for(auto n:set)veil(n);
}
static void sync(){
    auto &g=current();
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    V p=g.pos;
    V base=g.world({}),axes[]={g.world({1,0,0})-base,g.world({0,1,0})-base,g.world({0,0,1})-base};
    car.simdOrientation=simd_quaternion(simd_matrix(point(axes[0]),point(axes[1]),point(axes[2])));car.position=xyz(base);
    Buggy::steering.eulerAngles=xyz({0,-Buggy::wind*g.steer,0});
    lake.geometry.firstMaterial.diffuse.contentsTransform=SCNMatrix4Translate(SCNMatrix4MakeScale(16,3,1),.003*g.clock,0,0);
    for(int i=0;i<4;i++){
        double x=i%2?.66:-.66,z=i<2?-.84:.81;
        V centre=g.world({x,.278,z}),foot=surfaceAt(centre);foot.y=centre.y>.45?std::max(foot.y,Golf::ground(foot)):foot.y;foot.y+=Golf::kerb(foot,.28);   // a tyre climbs a planter before its middle is over it
        double gap=centre.y-foot.y-.278;
        Buggy::wheels[i].position=xyz({x,.278-std::clamp(gap,-.135,.095),z});
        Buggy::wheels[i].eulerAngles=xyz({-g.spin,i<2?-g.steer*.41:0,0});
        patches[i].position=xyz(foot+V{0,.024,0});
        V normal=Golf::spans(foot)&&foot.y>.35?V{0,1,0}:Golf::normal(foot);
        patches[i].simdOrientation=simd_quaternion(F3{0,0,1},point(normal));
        patches[i].opacity=std::clamp(1.-gap*1.4,0.,1.);
    }
    const double floor=g.under(p);shadow.position=xyz(V{p.x,floor+.028,p.z});shadow.eulerAngles=xyz({0,-g.yaw,0});
    shadow.opacity=.31/(1+2*std::max(0.,p.y-floor));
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
        spray[k].hidden=!on;
        if(on){spray[k].position=xyz({s.at.x,0,s.at.z});spray[k].opacity=std::min(1.,age*25)*(1-Game::ease((age-1)/.6));Spray::set(spray[k],age,s.size,0,0);}
    }
    for(int i=0;i<Golf::pinCount;i++){
        bool struck=g.flags&(1u<<i);
        double t=struck?std::clamp((g.clock-g.collected[i])/.38,0.,1.):0;
        pins[i].hidden=t>=1;
        double lean=1.41*(1-(1-t)*(1-t));
        double wind=.23*sin(3*g.clock+i)+.12*sin(7*g.clock);
        double a=g.direction[i];
        pins[i].orientation=SCNVector4Make(cos(a)*sin(lean/2)*cos(wind/2)+sin(a)*sin(lean/2)*sin(wind/2),
            cos(lean/2)*sin(wind/2),-sin(a)*sin(lean/2)*cos(wind/2)+cos(a)*sin(lean/2)*sin(wind/2),cos(lean/2)*cos(wind/2));
        double scale=1-Golf::smooth((t-.62)/.38);
        pins[i].scale=xyz({scale,scale,scale});
    }
    wake.hidden=p.y>=0||g.vel.len()<1;
    if(!wake.hidden){wake.position=xyz({p.x,0,p.z});wake.eulerAngles=xyz({0,-g.yaw,0});Spray::set(wake,std::fmod(g.clock,64),dot(g.vel,g.right()),dot(g.vel,g.forward()),0);}
    static Game cameo;
    for(int k=0;k<Golf::crowd;k++){
        auto &w=g.people[k];auto n=keepers[k];bool down=w.state==Golf::Person::Down,rising=w.state==Golf::Person::Rise;
        double away=(w.body[0]-p).len();
        keeperShade[k].sync(w,away,[](V q){return std::max(0.,Golf::ground(q));});
        n.position=xyz(w.p);
        // Skinning is the cost: every frame up close, every third further off, never once they lie still or are lost in the fog.
        static double posed[Golf::crowd];static unsigned beat=0;if(!k)beat++;
        bool jumped=!n.geometry||std::abs(g.clock-posed[k])>.2;
        if(!jumped&&(away>70||(down&&w.still>.7)||(away>14&&(beat+k)%3)))continue;
        posed[k]=g.clock;
        cameo.phase=Game::Fall;cameo.released=false;cameo.stature=1;cameo.side=w.side;cameo.time=g.clock+k*.7;cameo.fall=cameo.impact=0;
        for(int j=0;j<11;j++)cameo.body[j]=w.body[j]-w.p;
        extra={-1,k%3,keeperCloth[k]};
        double risen=w.up.time/w.up.slow;for(int j=0;j<2;j++)extra.flat[j]=down?0:rising?float(easeIn((risen-(!j?2.4:w.up.prone?1.8:.3))/.45)):float(People::level(w,j));
        extra.limp=down?1:rising?float(1-Game::ease(risen/.6)):0;
        if(down||rising){
            // The course is dear to ask about for every vertex: take the turf round them once and read between the points.
            constexpr int side=15;constexpr float step=.2f,half=step*(side-1)/2;struct Turf {float y[side][side];F3 middle;};
            Turf t;t.middle=point(w.body[0]-w.p);
            for(int i=0;i<side;i++)for(int j=0;j<side;j++)t.y[i][j]=float(Golf::lie({w.p.x+t.middle.x+i*step-half,w.body[0].y,w.p.z+t.middle.z+j*step-half})-w.p.y);
            onGround([t=std::make_shared<Turf>(t)](F3 q){
                float a=std::clamp((q.x-t->middle.x+half)/step,0.f,side-1.001f),b=std::clamp((q.z-t->middle.z+half)/step,0.f,side-1.001f);int i=int(a),j=int(b);a-=i;b-=j;
                return simd_mix(simd_mix(t->y[i][j],t->y[i+1][j],a),simd_mix(t->y[i][j+1],t->y[i+1][j+1],a),b)-q.y;
            },down?-1:risen);
        }
        const bool lady=k==Golf::lady;auto turf=[](V p){return Golf::ground(p);};
        if(lady){extra.shape=Lady::figure().mesh;extra.skirt=true;holdStick(w,g.stick.tip,w.grudge);}
        animateRunner(cameo,n,keeperCloth[k],nullptr,float(down?.9:rising?.45:std::max(w.alarm*.8,w.grudge>0?.5:0.)));extra={};
        if(lady){
            Elder::portrait(n,2,false,w,w.grudge,g.clock,away<14);
            drape(ladySkirt,cameo,true);
            // The grip sits in the drawn fist, the ferrule where the physics has it.
            F3 q=inHand(1,stickRadius),fore=simd_act(simd_mul(rig[23].simdOrientation,simd_conjugate(railHand(palmOf(-1,1),1))),F3{-1,0,0});
            V grip=w.p+V{q.x,q.y,q.z},tip=grip+unit(g.stick.tip-grip)*People::Stick::length;People::Stick::rest(grip,tip,::facing(w),turf);
            ladyStick.simdPosition=point(grip);ladyStick.simdOrientation=alongShaft(fore,point(grip-tip));stickShadow(ladyShade,grip,tip,away,turf);
        }
        if(auto hat=caps[k]){hat.simdOrientation=rig[17].simdOrientation;hat.simdPosition=rig[17].simdPosition+simd_act(hat.simdOrientation,restPos[0]);}
    }
    courseMoves(g);
    float strain=std::min(1.,g.age*3+g.air*2+std::max(0.,1-(g.clock-g.hit)*2));
    Buggy::settle(driver,g.man.stature);
    auto seat=Buggy::pose(g.man.stature,g.sway,g.steer,Buggy::brow(g),g.clock);
    if(g.phase!=Golf::Bail&&!(g.phase==Golf::Done&&g.age>0)){
        driver.simdTransform=car.simdTransform;Buggy::dress(driver,seat,strain,g.steer,Buggy::brow(g));
    }else{
        // Out of the seat: start from the pose that was drawn and let the tumbling body take over.
        auto actor=g.man;actor.time=g.clock;double keep=1-Game::ease(g.age/.28);extra.limp=float(1-keep);extra.seated=float(keep);
        if(keep>0){auto from=g.seated();for(int i=0;i<11;i++)actor.body[i]=actor.body[i]+(g.world(seat.body[i])-g.world(from[i]))*keep;}
        static Stance sat;
        if(keep>0){
            float limp=extra.limp;extra.limp=-1;
            sat=Stance::between(float(g.man.stature),[&]{Buggy::dress(driver,seat,strain,g.steer,Buggy::brow(g));},[&]{extra.limp=0;extra.seated=1;extra.whole=true;animateRunner(seat,driver,fabric);});
            extra.from=&sat;extra.keep=float(keep);extra.limp=limp;extra.seated=float(keep);extra.grab(0,float(std::max(0.,keep*2-1)));
        }
        extra.ground=[](F3 p){return float(Golf::depth({p.x,p.y,p.z}));};
        // Once free of the wheel, keep the forearms from whipping around
        // a folded elbow on contact. The shoulders still travel with the torso.
        extra.armStep=.267f; // about 15 degrees per drawing
        extra.whole=true;
        const double near=std::abs(g.roll)<=.5?1-Game::ease((g.age-.45)/.15):0;
        if(near>0)extra.berth=[&g,near](F3 p){V d=Buggy::berth(g.local({p.x,p.y,p.z}));return d.len()>0?point(g.world(d)-g.world({}))*float(near):F3{};};
        driver.simdTransform=matrix_identity_float4x4;animateRunner(actor,driver,fabric,nullptr,strain);extra.berth=nullptr;extra.armStep=0;extra.ground=nullptr;extra.whole=false;extra.grab(0,0);extra.limp=-1;extra.seated=0;extra.from=nullptr;extra.keep=0;
    }
    double follow=Game::ease(g.age/.48);
    V front={sin(g.cam),0,-cos(g.cam)};
    V target=(p+V{0,1,0})*(1-follow)+g.man.body[0]*follow;
    double distance=7.3-2.3*follow;
    V eye=target-front*distance+V{0,2.68-.72*follow,0};
    eye.y=std::max(eye.y,Golf::height(eye)+1.56);
    lens.position=xyz(eye);lens.camera.fieldOfView=53;
    [lens lookAt:xyz(target+front*(1-follow)*4.42) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    F3 aimed=simd_act(simd_inverse(lens.simdOrientation),point(target)-point(eye));
    sight=fixedLens?SCNVector3Make(0,0,1):SCNVector3Make(aimed.x,aimed.y,aimed.z);
    // Setting it is slow through all the scenery, and riding along it hardly moves.
    static SCNVector3 told{9,9,9};
    if(std::abs(sight.x-told.x)+std::abs(sight.y-told.y)+std::abs(sight.z-told.z)>.004){told=sight;for(SCNMaterial *m in veiled)[m setValue:[NSValue valueWithSCNVector3:sight] forKey:@"sight"];}
    if(fixedLens){eye=fixedEye;lens.position=xyz(eye);[lens lookAt:xyz(fixedAt) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];target=fixedAt;}
    Cutaway::film(lens,scene.rootNode,driver);
    dome.position=xyz(eye);horizon.position=xyz({eye.x,0,eye.z});
    sun.position=xyz(target+V{-12,12,-7});[sun lookAt:xyz(target)];nightFollow(p*(1-follow)+g.man.body[0]*follow,front);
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
        Sheet::standing(Sheet::Parole);
        resultPortrait(g.age?.82:.3);return;
    }
    clockBug(90-g.time,@"parole in one");
    objective(tileX(0,5),Chain,[NSString stringWithFormat:@"%d/9 signs",g.props()],g.props()==9);
    objective(tileX(1,5),Finish,[NSString stringWithFormat:@"%d/%d pins",g.pins(),Golf::pinCount],g.pins()==Golf::pinCount);
    objective(tileX(2,5),Staff,[NSString stringWithFormat:@"%d/5 staff",g.staff()],g.staff()==5);
    // As in the original, the clock on the cart runs down while every wheel is off the ground and springs back on landing.
    double hung=g.longest>=Golf::hang?0:Golf::hang-std::min(Golf::hang,g.phase==Golf::Drive?g.air:0);
    objective(tileX(3,5),Airborne,[NSString stringWithFormat:@"%d.%02d s air",int(hung),int(hung*100+.5)%100],g.longest>=Golf::hang,true);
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

#include "../Unreal/Source/Claims/Canyon.h"
static Canyon hill;
static bool outdoors=false,menu=true,padUI=false;
static int selection=1,hillHigh=0;
static std::vector<Canyon> hillTape;
static const Canyon& runNow(){return replay?hillTape[cursor]:hill;}
static SCNScene *roofScene,*valley;
static SCNNode *lens,*distant,*hero,*sunlight,*hoops[3],*bands[2];
static SCNNode *packets[Canyon::parcelCount],*pennants[3][2];
static SCNNode *obstacles[19],*pouch,*dust[18],*contactShade,*shades[Canyon::parcelCount];
static SCNGeometry *landscape(bool flat){
    std::vector<SCNVector3> pts,normals;
    std::vector<CGPoint> uv;
    std::vector<unsigned> tri;
    for(unsigned j=0;j<=620;j++)for(unsigned i=0;i<=144;i++){
        double x=(double(i)-72)*.25,z=8.-j*.25;
        double h=Canyon::ground(x,z,flat);
        pts.push_back(xyz({x,h,z}));
        normals.push_back(xyz(unit({(h-Canyon::ground(x+.02,z,flat))*50,1,(h-Canyon::ground(x,z+.02,flat))*50})));
        uv.push_back(CGPointMake(x/5,z/5));
        if(i&&j){unsigned k=j*145+i;tri.insert(tri.end(),{k-146,k-145,k,k-146,k,k-1});}
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:pts.data() count:pts.size()],[SCNGeometrySource geometrySourceWithNormals:normals.data() count:pts.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
    repeatMap(geo.firstMaterial.diffuse,surface(@"dry_ground_rocksDiffuse"),1,1);
    repeatMap(geo.firstMaterial.normal,surface(@"dry_ground_rocksnor_gl"),1,1);
    return geo;
}
static void makeValley(bool flat){
    valley=[SCNScene scene];auto stage=valley.rootNode;
    valley.fogColor=rgb(0xe7c5a4);valley.fogStartDistance=26;valley.fogEndDistance=208;
    lens=node(stage,nil,{},0);lens.camera=[SCNCamera camera];lens.camera.zFar=175;
    hero=node(stage,nil,{},0);
    distant=node(stage,[SCNSphere sphereWithRadius:96],{},white);
    distant.scale=xyz({-1,1,1});distant.castsShadow=NO;
    auto skyMat=distant.geometry.firstMaterial;skyMat.doubleSided=YES;
    skyMat.lightingModelName=SCNLightingModelConstant;skyMat.diffuse.contents=surface(@"Desert");
    sunlight=node(stage,nil,{-9,12,4},0);[sunlight lookAt:xyz({0,0,0})];
    auto sun=[SCNLight light];sunlight.light=sun;sun.type=SCNLightTypeDirectional;
    sun.color=rgb(0xffe7ca);sun.intensity=1360;sun.castsShadow=YES;
    sun.shadowColor=[NSColor colorWithWhite:0 alpha:.62];sun.shadowRadius=3;sun.shadowSampleCount=6;
    sun.orthographicScale=13;sun.shadowMapSize=CGSizeMake(2048,2048);
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;
    fill.light.intensity=610;fill.light.color=rgb(0xc6dafa);
    auto terrain=landscape(flat);
    auto floor=[SCNNode nodeWithGeometry:terrain];[stage addChildNode:floor];
    auto face=skin(@"rock_face_01_diff_1k",@"rock_face_01_nor_gl_1k");
    auto granite=skin(@"namaqualand_boulder_03_diff_1k",@"namaqualand_boulder_03_nor_gl_1k");
    face.doubleSided=YES;granite.doubleSided=YES;
    auto scrub=[SCNNode node];
    for(int j=0;j<3;j++)
        prop(scrub,[NSString stringWithFormat:@"Shrub%d",j],skin(@"wild_rooibos_bush_diff_1k",nil,j==2?nil:@"wild_rooibos_bush_opacity"));
    for(int i=0;i<(flat?32:56);i++){
        double side=i%2?1:-1,z=5.-i*2.65,x=side*(13+i*11%4);
        double h=Canyon::ground(side*9,z,flat);
        if(flat){
            // Irregular low outcrops along the airfield leave an open horizon.
            double ridge=2.9+1.6*sin(.41*i)+1.1*cos(i*1.75);
            auto outcrop=prop(stage,@"Boulder",granite,{x,h-.7,z+sin(3.7*i)});
            outcrop.scale=xyz({3.6+cos(i*3.),ridge,4.8+sin(i)});
            outcrop.eulerAngles=xyz({.21*sin(i),i*2.39,.18*cos(i)});
        }else{
        auto wall=prop(stage,@"Cliff",face,{x,h+.32,z});
        wall.scale=xyz({5.4,3.6+(i*7)%6,3.4});
        wall.eulerAngles=xyz({0,-side*M_PI_2+.15*sin(i),.45*side});
        }
        for(int k=0;k<3;k++){
            double px=side*(8.7+.61*k),pz=z+.83*k;
            double scale=.15+.14*((i+2*k)%5);
            V loc={px,Canyon::ground(px,pz,flat),pz};
            auto rock=prop(stage,@"Boulder",granite,loc);
            rock.scale=xyz({scale,scale*.68,scale*1.3});rock.eulerAngles=xyz({0,i+k*.65,0});
            if(k==0){
                auto plant=[scrub clone];[stage addChildNode:plant];
                double sz=1.1+.85*cos(i*19);
                double lateral=side*(7.8+.53*sin(i));
                plant.position=xyz({lateral,Canyon::ground(lateral,pz-1,flat)-.04,pz-1});
                plant.eulerAngles=xyz({0,i*2.39,0});plant.scale=xyz({sz,sz,sz});
            }
        }
    }
    auto falloff=[NSImage imageWithSize:NSMakeSize(96,96) flipped:NO drawingHandler:^BOOL(NSRect rect){
        auto gradient=[[NSGradient alloc] initWithStartingColor:[NSColor blackColor] endingColor:[NSColor colorWithWhite:0 alpha:0]];
        [gradient drawInBezierPath:[NSBezierPath bezierPathWithOvalInRect:rect] relativeCenterPosition:NSZeroPoint];
        return YES;
    }];
    contactShade=node(stage,nil,{},0);
    auto patch=node(contactShade,[SCNPlane planeWithWidth:2 height:2],{},white);
    patch.eulerAngles=xyz({-M_PI_2,0,0});patch.castsShadow=NO;
    auto ink=patch.geometry.firstMaterial;
    ink.lightingModelName=SCNLightingModelConstant;ink.diffuse.contents=falloff;ink.writesToDepthBuffer=NO;
    for(auto &n:dust){n=oval(stage,{}, {.1,.1,.1},0xd7b389);n.castsShadow=NO;n.geometry.firstMaterial.writesToDepthBuffer=NO;}
    if(flat){
        for(int i=0;i<Canyon::parcelCount;i++){
            shades[i]=[contactShade clone];[stage addChildNode:shades[i]];
            packets[i]=[cargo[i] clone];packets[i].opacity=1;[stage addChildNode:packets[i]];
            box(packets[i],{0,.511,0},{.12,.014,1.01},i/5==0?flame:0x376898);
        }
        // The receiving yard sits beyond the hoops. Keep fixed props outside the flight corridor.
        for(double side:{-1.,1.})for(int i=0;i<3;i++){
            double z=-26.-7*i;
            auto shed=node(stage,nil,{side*9.4,-1.35,z},0);
            int paint=(i+(side>0))%2?0x953b24:0x395970;
            box(shed,{0,1.34,0},{2.55,2.68,6.1},paint,.035);
            for(int k=0;k<24;k++)box(shed,{-side*1.28,1.34,-2.87+.25*k},{.08,2.42,.086},paint);
            for(double x:{-.59,.59}){
                box(shed,{x,1.35,3.08},{1.12,2.38,.08},paint);
                pipe3(shed,{x,.18,3.15},{x,2.52,3.15},.039,0x9e9a8c);
            }
        }
        pouch=box(stage,{}, {.71,.36,.17},0x653524,.065);
        for(double x:{-.28,.28})box(pouch,{x,0,.085},{.039,.35,.017},0xcfad77);
        for(int i=0;i<3;i++){
            auto ring=node(stage,[SCNTorus torusWithRingRadius:1.85 pipeRadius:.083],Canyon::ring(i),flame);
            for(double side:{-1.,1.}){
                V p=Canyon::ring(i)+V{side*1.85,0,0};
                pipe3(stage,{p.x,-.3,p.z},p,.045,0x6a6a63);
                pipe3(stage,{p.x,-.3,p.z},{p.x,.65,p.z},.11,0x252829);
                box(stage,{p.x,.04,p.z},{.74,.26,.81},0x686258,.045);
            }
            ring.eulerAngles=xyz({M_PI_2,0,0});hoops[i]=ring;
        }
        for(int i=0;i<2;i++){
            double x=i?1.4:-1.4;
            pipe3(stage,{x,-.2,-1},{x,2.1,-1},.13,0x68422e);
            pipe3(stage,{x,-.2,.5},{x,1.55,-1},.09,0x805634);
            for(double y:{.3,1.56,2.06})pipe3(stage,{x,y-.08,-1},{x,y+.08,-1},.145,0x34312c);
            box(stage,{x,0,-.34},{.51,.23,2.43},0x6c6458,.03);
            bands[i]=pipe3(stage,{0,0,0},{0,1,0},.048,0x392b27);
        }
    }else{
        int i=0;
        for(auto b:rocks){
            auto n=obstacles[i++]=prop(stage,@"Boulder",granite,Canyon::center(b));
            for(int j=0;j<7;j++){
                double a=i*1.39+j*2.4,d=b.r+.14+.12*(j%4),size=.055+.023*(j%5);
                V site={b.x+d*cos(a),0,-b.d+d*sin(a)};
                site.y=Canyon::ground(site.x,site.z);
                auto chip=[n clone];[stage addChildNode:chip];chip.position=xyz(site);
                chip.scale=xyz({size,.42*size,1.35*size});chip.eulerAngles=xyz({0,a,0});
            }
            n.scale=xyz({b.r,b.r,b.r});n.eulerAngles=xyz({0,i*2.39,0});
        }
        for(int gate=0;gate<3;gate++)for(int side=0;side<2;side++){
            double x=Canyon::lane(gate)+(side?2.1:-2.1),z=-Canyon::splits[gate];
            V p={x,Canyon::ground(x,z),z};
            pipe3(stage,p,p+V{0,3.,0},.05,0x42372d);
            auto banner=pennants[gate][side]=box(stage,p+V{side?.37:-.37,2.15,0},{.76,1.64,.055},0xfeb719);
            for(double dy:{-.32,.32})for(double sign:{-1.,1.})
                box(banner,{sign*.13,dy,.04},{.10,.4,.02},0x28201a).eulerAngles=xyz({0,0,sign*.82});
        }
        for(double x:{-6.,6.}){
            V p={x,Canyon::ground(x,-Canyon::finish),-Canyon::finish};
            pipe3(stage,p,p+V{0,5,0},.09,white);
            for(int j=0;j<6;j++)for(int k=0;k<3;k++)
                box(stage,p+V{(j+.5)*(x>0?-1:1)*.29,4.+.29*k,0},{.29,.29,.04},(j+k)%2?dark:white);
        }
    }
}
static void syncHill(){
    const auto& c=runNow();
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    animateRunner(c.man,hero,fabric);
    V hip=c.man.body[0],p=hip;
    if(c.sling){
        for(int i=0;i<3;i++){
            hoops[i].geometry.firstMaterial.diffuse.contents=rgb(c.targets&(1<<i)?lime:flame);
            double past=Canyon::ring(i).z-p.z;
            hoops[i].opacity=std::clamp(1.-past*1.5,.08,1.);
        }
        for(int i=0;i<Canyon::parcelCount;i++){
            const auto &crate=c.freight[i];
            V base=crate.p;base.y=Canyon::ground(base.x,base.z,true);
            auto shade=shades[i];
            shade.position=xyz(base+V{0,.035,0});
            shade.simdOrientation=simd_quaternion(F3{0,1,0},simd_normalize(point({.024*base.x,1,-.0264*cos(.24*base.z)})));
            shade.scale=xyz({.94,1,.94});shade.opacity=std::clamp(.85-(crate.p.y-base.y)*.61,0.,.55);
            packets[i].position=xyz(crate.p);
            packets[i].eulerAngles=xyz({0,crate.spin,0});
            packets[i].opacity=crate.p.z>hip.z+.4&&std::abs(crate.p.x-hip.x)<1.2?.16:1;
        }
        double release=c.state>=Canyon::Flying?c.time:0;
        V pocket=hip+V{0,-.055,.145};
        if(c.state>=Canyon::Flying){
            double snap=std::min(1.,release/.14);
            pocket={0,1.98-(.755+.18*c.power)*(1-snap),-.95+(1.095+1.15*c.power)*(1-snap)+.33*exp(-6*release)*sin(35*release)};
        }
        pouch.position=xyz(pocket);
        for(int i=0;i<2;i++){
            V start={i?1.4:-1.4,2.1,-1};
            V end=pocket+V{i?.32:-.32,0,0};
            aim(bands[i],start,end);bands[i].scale=xyz({1,(end-start).len(),1});
        }
    }
    double h=Canyon::ground(p.x,p.z,c.sling);
    auto ground=[&](double x,double z){return Canyon::ground(x,z,c.sling);};
    double sx=(ground(p.x+.05,p.z)-h)*20,sz=(ground(p.x,p.z+.05)-h)*20;
    contactShade.position=xyz({p.x,h+.032,p.z});
    contactShade.simdOrientation=simd_quaternion(F3{0,1,0},simd_normalize(point({-sx,1,-sz})));
    contactShade.scale=xyz({.62,1,.8});contactShade.opacity=std::clamp(.39-(p.y-h)*.24,0.,.36);
    for(int i=0;i<18;i++){
        auto n=dust[i];double age=c.time-c.last-.008*i;
        n.hidden=age<0||age>.51||c.zone<0;
        if(n.hidden)continue;
        double strength=std::clamp(c.hitSpeed/8.,.25,1.4);
        V q=c.hitLocation+c.hitVelocity*(.09*age)+V{sin(i*12.)*age*1.7,age*(1.+.4*sin(i)),cos(i*4.)*age*1.6}*strength;
        q.y=std::max(q.y,ground(q.x,q.z)+.035);
        double r=(.038+age*.49)*strength;
        n.position=xyz(q);n.scale=xyz({r*1.4,r,r});n.opacity=.18*(1-age/.51);
    }
    double side=replay?3.2:.85;
    V eye={p.x+side,std::max(h+(c.sling?2.6:4.6),p.y+2.15),p.z+(c.sling?4.4+2.2*std::max(0.,1.-(c.state==Canyon::Flying||c.state==Canyon::Done?c.time:0.)*2):5.6)};
    if(!c.sling){
        for(int i=0;i<3;i++)for(auto &flag:pennants[i])
            flag.geometry.firstMaterial.diffuse.contents=rgb(c.gateMask&(1<<i)?lime:0xfeb719);
        eye.x=std::clamp(p.x*.75+side,-6.8,6.8);
        eye.y=std::max(eye.y,Canyon::ground(eye.x,eye.z)+2.45);
        for(int i=1;i<9;i++){
            double t=i*.1;
            V ray=p+(eye-p)*t;
            double extra=Canyon::ground(ray.x,ray.z)+.12-ray.y;
            if(extra>0)eye.y+=std::min(.7,extra/t);
        }
    }
    lens.position=xyz(eye);lens.camera.fieldOfView=c.sling?49:44;
    [lens lookAt:xyz({p.x,p.y+(c.sling?(.54+.8*std::max(0.,1.-(c.state>=Canyon::Flying?c.time:0.)*2)):-.55),p.z-1.65}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    distant.position=lens.position;sunlight.position=xyz(p+V{-9,12,4});
    if(!c.sling)for(int i=0;i<19;i++){
        V d=Canyon::center(rocks[i])-eye,line=p-eye;
        double t=dot(d,line)/dot(line,line);
        obstacles[i].opacity=t>0&&t<1.09&&(d-line*t).len()<rocks[i].r+.65?.12:1;
    }
    [SCNTransaction commit];
}

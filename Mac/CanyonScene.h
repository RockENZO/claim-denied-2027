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
    if(flat){
        repeatMap(geo.firstMaterial.diffuse,vergeTexture(),1.25,1.25);
        geo.firstMaterial.multiply.contents=rgb(0xb1ffb4);
        return geo;
    }
    repeatMap(geo.firstMaterial.diffuse,surface(@"dry_ground_rocksDiffuse"),1,1);
    repeatMap(geo.firstMaterial.normal,surface(@"dry_ground_rocksnor_gl"),1,1);
    return geo;
}
static void makeValley(bool flat){
    valley=[SCNScene scene];auto stage=valley.rootNode;
    valley.fogColor=rgb(flat?0xbccfdf:0xe7c5a4);valley.fogStartDistance=26;valley.fogEndDistance=208;
    lens=node(stage,nil,{},0);lens.camera=showLens();lens.camera.zFar=175;
    hero=node(stage,nil,{},0);
    distant=node(stage,[SCNSphere sphereWithRadius:96],{},white);
    distant.scale=xyz({-1,1,1});distant.castsShadow=NO;
    auto skyMat=distant.geometry.firstMaterial;skyMat.doubleSided=YES;
    skyMat.lightingModelName=SCNLightingModelConstant;skyMat.diffuse.contents=flat?roofScene.lightingEnvironment.contents:surface(@"Desert");
    valley.lightingEnvironment.contents=skyMat.diffuse.contents;valley.lightingEnvironment.intensity=.48;
    sunlight=node(stage,nil,{-9,12,4},0);[sunlight lookAt:xyz({0,0,0})];
    auto sun=[SCNLight light];sunlight.light=sun;sun.type=SCNLightTypeDirectional;
    sun.color=rgb(0xffe7ca);sun.intensity=1360;sun.castsShadow=YES;
    sun.shadowColor=[NSColor colorWithWhite:0 alpha:.62];sun.shadowRadius=3;sun.shadowSampleCount=6;
    sun.orthographicScale=13;sun.shadowMapSize=CGSizeMake(2048,2048);
    auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;
    fill.light.intensity=610;fill.light.color=rgb(0xc6dafa);
    auto terrain=landscape(flat);
    auto floor=[SCNNode nodeWithGeometry:terrain];[stage addChildNode:floor];
    SCNMaterial *granite=nil;
    if(flat)launchGardens(stage);
    else{
        auto face=skin(@"rock_face_01_diff_1k",@"rock_face_01_nor_gl_1k");
        granite=skin(@"namaqualand_boulder_03_diff_1k",@"namaqualand_boulder_03_nor_gl_1k");
        face.doubleSided=YES;granite.doubleSided=YES;
        auto scrub=[SCNNode node];
        for(int j=0;j<3;j++)
            prop(scrub,[NSString stringWithFormat:@"Shrub%d",j],skin(@"wild_rooibos_bush_diff_1k",nil,j==2?nil:@"wild_rooibos_bush_opacity"));
        for(int i=0;i<56;i++){
            double side=i%2?1:-1,z=5.-i*2.65,x=side*(13+i*11%4);
            double h=Canyon::ground(side*9,z,false);
            auto wall=prop(stage,@"Cliff",face,{x,h+.32,z});
            wall.scale=xyz({5.4,3.6+(i*7)%6,3.4});
            wall.eulerAngles=xyz({0,-side*M_PI_2+.15*sin(i),.45*side});
            if(i%3==0){
                double cx=side*7.68;
                V base={cx,Canyon::ground(cx,z)-.12,z};
                auto cactus=node(stage,nil,base,0);
                double tall=1.4+.56*cos(i*2.5);
                pipe3(cactus,{0,0,0},{0,tall,0},.133,0x476238);
                oval(cactus,{0,tall,0},{.133,.165,.133},0x476238);
                for(double arm:{-1.,1.}){
                    double y=tall*(arm>0?.37:.56);
                    pipe3(cactus,{0,y,0},{arm*.34,y+.09,0},.088,0x557341);
                    pipe3(cactus,{arm*.34,y+.045,0},{arm*.34,y+.48,0},.086,0x557341);
                    oval(cactus,{arm*.34,y+.48,0},{.086,.105,.086},0x557341);
                }
                cactus.eulerAngles=xyz({0,i*1.35,.07*sin(i)});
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
    }
    auto falloff=[NSImage imageWithSize:NSMakeSize(96,96) flipped:NO drawingHandler:^BOOL(NSRect rect){
        auto gradient=[[NSGradient alloc] initWithStartingColor:[NSColor colorWithWhite:0 alpha:0] endingColor:[NSColor blackColor]];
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
        pouch=box(stage,{}, {.71,.36,.17},0xb32a2a,.065);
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
// The slope bends inside the shadow's width, so a flat disc cuts into it. Lay a small grid on the ground instead.
static void drapeShade(V p,bool flat,double opacity){
    static SCNNode *cloth;static SCNGeometryElement *faces;static SCNGeometrySource *coords;
    constexpr int n=14;
    if(flat||opacity<=.001){cloth.hidden=YES;return;}
    if(!faces){
        std::vector<unsigned> tri;std::vector<CGPoint> uv;
        for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
            uv.push_back(CGPointMake(double(i)/n,double(j)/n));
            if(i&&j){unsigned k=j*(n+1)+i;tri.insert(tri.end(),{k-n-2,k-n-1,k,k-n-2,k,k-1});}
        }
        coords=[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()];
        faces=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        cloth=[SCNNode node];cloth.castsShadow=NO;
    }
    if(cloth.parentNode!=contactShade.parentNode)[contactShade.parentNode addChildNode:cloth];
    SCNVector3 points[(n+1)*(n+1)];
    for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
        double x=p.x+(2.*i/n-1)*.62,z=p.z+(2.*j/n-1)*.8;
        points[j*(n+1)+i]=xyz({x,Canyon::ground(x,z)+.03,z});
    }
    auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:points count:(n+1)*(n+1)],coords] elements:@[faces]];
    geo.firstMaterial=contactShade.childNodes.firstObject.geometry.firstMaterial;geo.firstMaterial.doubleSided=YES;
    cloth.geometry=geo;cloth.opacity=opacity;cloth.hidden=NO;
}
static void syncHill(){
    const auto& c=runNow();
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    Game pose=c.man;pose.time=c.time;
    float strain=c.state==Canyon::Charging?c.power*.72:c.state==Canyon::Flying?
        std::max(.18,std::min(1.,c.hitSpeed*.16)*std::max(0.,1.-(c.time-c.last)*2.4)):0.;
    animateRunner(pose,hero,fabric,nullptr,strain);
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
        // The pouch carries the hips to the release point, overshoots the posts and swings back to rest.
        double size=c.man.stature,free=c.state>=Canyon::Flying&&!c.cradled()?c.time-c.throwTime:-1;
        V pocket=hip+V{0,-.05,.15}*size;
        V rest={0,1.35,-.62};
        double yaw=0;
        if(free>=0){
            V from=c.muzzle+V{0,-.05,.15}*size,v=c.exitSpeed*.34;
            double fade=exp(-4.2*free),w=15.;
            V swing=from-rest;
            pocket=rest+(swing*cos(w*free)+v*(sin(w*free)/w))*fade;
            pocket.y=std::max(pocket.y,.3);
            yaw=.5*fade*sin(11*free);
        }
        pouch.position=xyz(pocket);pouch.eulerAngles=xyz({free>=0?-.8*exp(-2*free)*sin(13*free):-.35*c.power,yaw,0});
        for(int i=0;i<2;i++){
            V start={i?1.4:-1.4,2.1,-1};
            V end=pocket+V{i?.32:-.32,0,0};
            aim(bands[i],start,end);
            // Rubber keeps its volume: a longer band is a thinner band.
            double length=(end-start).len(),thin=std::clamp(std::sqrt(1.35/length),.55,1.25);
            bands[i].scale=xyz({thin,length,thin});
        }
    }
    double h=Canyon::ground(p.x,p.z,c.sling);
    auto ground=[&](double x,double z){return Canyon::ground(x,z,c.sling);};
    drapeShade(p,c.sling,std::clamp(.39-(p.y-h)*.24,0.,.36));
    double sx=(ground(p.x+.05,p.z)-h)*20,sz=(ground(p.x,p.z+.05)-h)*20;
    contactShade.position=xyz({p.x,h+.032,p.z});
    contactShade.simdOrientation=simd_quaternion(F3{0,1,0},simd_normalize(point({-sx,1,-sz})));
    contactShade.scale=xyz({.62,1,.8});contactShade.opacity=c.sling?std::clamp(.39-(p.y-h)*.24,0.,.36):0;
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
    // Let the performer be drawn toward the lens instead of moving the lens with them.
    double trail=c.sling?.62*std::max(0.,p.z)*(c.state==Canyon::Flying?std::max(0.,1.-c.time*3.):1.):0;
    V eye={p.x+side,std::max(h+(c.sling?2.6:4.6),p.y+2.15),p.z-trail+(c.sling?4.4+2.2*std::max(0.,1.-(c.state==Canyon::Flying||c.state==Canyon::Done?c.time:0.)*2):5.6)};
    if(!c.sling){
        for(int i=0;i<3;i++)for(auto &flag:pennants[i])
            flag.geometry.firstMaterial.diffuse.contents=rgb(c.gateMask&(1<<i)?lime:0xfeb719);
        eye.y+=1.2;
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
        // Fade a boulder only where it really covers the hips, head or a foot, and keep it readable.
        bool covers=false;
        for(int k:{0,2,8,10}){
            V line=c.man.body[k]-eye,d=Canyon::center(rocks[i])-eye;
            double length=line.len(),along=dot(d,line)/length,off=(d-line*(along/length)).len(),r=rocks[i].r*.97;
            if(off<r&&along-std::sqrt(r*r-off*off)<length-.15&&along>0)covers=true;
        }
        obstacles[i].opacity=covers?.34:1;
    }
    [SCNTransaction commit];
}

// The pavement of the 2007 street: wheelie bins, mailboxes, people, campers, chain link and the metal lid.
static WalkerShade streetShade[Kerb::crowd];
static SCNNode *kerbShade[Kerb::count];
static SCNNode *kerbProps[Kerb::count],*kerbPosts[Kerb::count],*binLids[Kerb::count],*folk[Kerb::crowd],*folkGear[Kerb::crowd],*folkHair[Kerb::crowd],*folkSkirt[Kerb::crowd],*glints[14];
static SCNMaterial *folkCloth[Kerb::crowd];static SCNNode *stickShade[Kerb::crowd];
constexpr float stickRadius=.0125f,broomRadius=.0145f;
static SCNNode *wheelieBin(SCNNode *parent,SCNNode *__strong &lid){
    auto n=node(parent,nil,{},0);constexpr int green=0x2d4a33,deep=0x22392a;
    // Tapered tub: four leaning panels round a dark core.
    box(n,{0,-.03,-.02},{.44,.86,.52},deep,.03);
    for(double s:{-1.,1.}){
        auto side=box(n,{s*.245,-.02,-.02},{.03,.90,.58},green,.012);side.eulerAngles=xyz({0,0,-s*.045});
        auto end=box(n,{0,-.02,-.02+s*.285},{.50,.90,.03},green,.012);end.eulerAngles=xyz({s*.045,0,0});
        auto tyre=pipe3(n,{s*.21,-.43,.27},{s*.27,-.43,.27},.10,0x17181a);((SCNCylinder*)tyre.geometry).radialSegmentCount=18;
        pipe3(n,{s*.265,-.43,.27},{s*.275,-.43,.27},.05,0x6c7072);
        for(double z:{-.14,.10})box(n,{s*.262,.05,z},{.014,.62,.05},deep);
    }
    box(n,{0,.425,-.02},{.58,.05,.66},green,.015);
    pipe3(n,{-.22,.46,.35},{.22,.46,.35},.018,deep);
    auto tag=node(n,[SCNPlane planeWithWidth:.26 height:.17],{0,.12,-.318},white);tag.eulerAngles=xyz({-.045,M_PI,0});
    tag.geometry.firstMaterial.diffuse.contents=drawn(208,136,^{wash(0,0,208,136,0xe9e2cc);print(@"BILLS",104,6,62,0x2d4a33);print(@"ONLY",104,72,48,0xb3171c);});
    lid=node(n,nil,{0,.46,.30},0);
    box(lid,{0,.025,-.325},{.59,.05,.69},green,.02);box(lid,{0,.055,-.325},{.40,.03,.46},deep,.015);
    return n;
}
static SCNNode *letterbox(SCNNode *parent,bool tin,int number){
    auto n=node(parent,nil,{},0);
    if(tin){
        // Long axis across the street, door toward the road, red flag up.
        constexpr int steel=0xb7bdc0;
        box(n,{0,-.05,0},{.50,.15,.24},steel,.01);auto roof=pipe3(n,{-.25,.02,0},{.25,.02,0},.12,steel);((SCNCylinder*)roof.geometry).radialSegmentCount=24;
        for(double s:{-1.,1.}){auto cap=pipe3(n,{s*.25,.02,0},{s*.256,.02,0},.105,0x8e9598);((SCNCylinder*)cap.geometry).radialSegmentCount=24;box(n,{s*.253,-.055,0},{.008,.12,.21},0x8e9598);}
        box(n,{.10,.12,.128},{.02,.20,.012},0xd0202a);box(n,{.15,.19,.128},{.10,.065,.012},0xd0202a);
    }else{
        constexpr int timber=0x9c5527;
        box(n,{0,-.02,0},{.44,.22,.24},timber,.01);
        for(double s:{-1.,1.}){auto slope=box(n,{0,.125,s*.075},{.50,.022,.19},0x7a3f1c);slope.eulerAngles=xyz({s*.55,0,0});box(n,{s*.224,-.01,0},{.008,.15,.16},0x6d3516);}
        for(double y:{-.08,.0})box(n,{0,y,.123},{.44,.008,.006},0x6d3516);
    }
    auto plate=node(n,[SCNPlane planeWithWidth:.20 height:.10],{-.08,-.02,.131},white);
    plate.geometry.firstMaterial.diffuse.contents=drawn(128,64,^{wash(0,0,128,64,tin?0xb7bdc0:0xe7dcc0);print([NSString stringWithFormat:@"%d",number],64,2,50,0x1b1c1e);});
    plate.castsShadow=NO;return n;
}
static void camper(SCNNode *parent,V at,double yaw,bool towed){
    auto n=node(parent,nil,at,0);n.eulerAngles=xyz({0,yaw,0});constexpr int shell=0xe6e2d6,trim3=0x8d5b3a,tint=0x2b363c;
    // Faces -z. The motorhome carries its bedroom over the cab, the trailer has a drawbar.
    double z=towed?0:.7,length=towed?4.4:4.9;
    box(n,{0,1.62,z},{2.2,2.1,length},shell,.14);box(n,{0,2.72,z},{1.9,.12,length-.5},0xcfcabd,.05);box(n,{.3,2.86,z+.5},{.7,.2,.8},0xbab5a8,.04);
    for(double s:{-1.,1.}){
        box(n,{s*1.102,1.22,z},{.02,.16,length-.3},trim3);box(n,{s*1.103,1.03,z},{.02,.06,length-.3},0xc98a3c);
        for(double w:{-1.35,.2,1.5}){box(n,{s*1.105,1.95,z+w},{.02,.62,.92},0xb5b2a8,.02);box(n,{s*1.115,1.95,z+w},{.02,.52,.82},tint,.02);}
        box(n,{s*1.02,.62,z},{.12,.3,length-.2},0x9c978a);
        // Weather under every window.
        for(double w:{-1.6,-.1,1.2}){auto streak=box(n,{s*1.107,1.5,z+w},{.004,.42,.10},0x9a8d74);streak.opacity=.5;}
    }
    box(n,{1.106,1.45,z+.95},{.02,1.75,.64},0xd4cfc1,.01);box(n,{1.12,1.75,z+.95},{.02,.44,.4},tint);box(n,{1.12,1.35,z+.72},{.03,.04,.1},0x55585a);
    box(n,{0,1.9,z+length*.5+.01},{1.2,.6,.02},tint,.02);
    for(double s:{-1.,1.})box(n,{s*.9,.95,z+length*.5+.01},{.16,.26,.02},0xb3221b);
    auto wheel=[&](double x,double w){auto t=pipe3(n,{x-.11,.36,w},{x+.11,.36,w},.36,0x191a1c);((SCNCylinder*)t.geometry).radialSegmentCount=22;pipe3(n,{x-.12,.36,w},{x+.12,.36,w},.18,0xb9bdbf);};
    if(towed){
        for(double s:{-1.,1.})for(double w:{-.4,.42})wheel(s*1.0,w);
        box(n,{0,1.9,-length*.5-.01},{1.4,.66,.02},tint,.02);for(double s:{-1.,1.})pipe3(n,{s*.5,.52,-2.2},{0,.5,-3.3},.04,0x3a3d40);
        pipe3(n,{0,0,-3.2},{0,.55,-3.2},.03,0x777a7c);auto gas=pipe3(n,{0,.55,-2.55},{0,1.05,-2.55},.15,0xd9dcdc);(void)gas;
    }else{
        box(n,{0,2.18,-2.3},{2.1,.95,1.5},shell,.16);box(n,{0,2.2,-3.06},{1.5,.45,.03},tint,.02);
        box(n,{0,1.0,-2.45},{1.86,.85,1.5},shell,.08);box(n,{0,.86,-3.45},{1.8,.6,.9},shell,.1);
        auto screen=box(n,{0,1.5,-3.0},{1.6,.62,.04},tint,.02);screen.eulerAngles=xyz({.42,0,0});
        box(n,{0,.86,-3.91},{1.2,.24,.02},0x2a2c2e);for(double s:{-1.,1.}){box(n,{s*.75,.9,-3.91},{.22,.2,.03},0xf4efd8,.02);wheel(s*.92,-2.95);wheel(s*.98,1.75);}
        box(n,{0,.52,-3.95},{1.9,.14,.12},0xc4c8ca,.03);
    }
}
static SCNMaterial *chainLink(double wide){
    static NSImage *mesh=drawn(128,128,^{
        for(int pass=0;pass<2;pass++){[rgb(pass?0xc3c8c8:0x4d5353) setStroke];
            for(int k=-5;k<6;k++)for(int s:{-1,1}){auto p=[NSBezierPath bezierPath];double x=k*32+(pass?0:1.6);
                [p moveToPoint:NSMakePoint(s>0?x:x+128,-1)];[p lineToPoint:NSMakePoint(s>0?x+130:x-2,129)];p.lineWidth=pass?2.6:4;[p stroke];}}});
    auto m=[SCNMaterial material];m.lightingModelName=SCNLightingModelBlinn;repeatMap(m.diffuse,mesh,wide/.36,3.4);m.diffuse.mipFilter=SCNFilterModeLinear;
    m.doubleSided=YES;m.blendMode=SCNBlendModeAlpha;m.writesToDepthBuffer=NO;return m;
}
static void wireFence(SCNNode *fence){
    auto net=node(fence,[SCNPlane planeWithWidth:4.6 height:1.22],{0,.74,0},white);net.geometry.firstMaterial=chainLink(4.6);net.castsShadow=NO;
    for(double x:{-2.28,0.,2.28})pipe3(fence,{x,.1,.02},{x,1.40,.02},.027,0x8b9192);
    pipe3(fence,{-2.3,1.36,.02},{2.3,1.36,.02},.02,0x9ba1a2);
}
// Round clipped shrubs, as on every lawn in the original.
static void shrub(SCNNode *parent,V at,double size,int seed){
    for(int i=0;i<34;i++){
        double a=i*2.39996,h=(i+.5)/34,r=std::sqrt(std::max(0.,1-h*h));
        auto leaf=oval(parent,at+V{size*r*cos(a)*.78,size*(.12+h*.86),size*r*sin(a)*.78},{size*.30,size*.24,size*.30},(i*7+seed)%3==0?0x93a24c:(i+seed)%2?0x788c3e:0x657835);
        ((SCNSphere*)leaf.geometry).segmentCount=10;
    }
    auto core=oval(parent,at+V{0,size*.46,0},{size*.84,size*.56,size*.84},0x56682f);((SCNSphere*)core.geometry).segmentCount=14;
}
static SCNMaterial *pavement(double x,double y){
    static NSImage *slabs=drawn(512,512,^{wash(0,0,512,512,0xbdbab2);
        [surface(@"Slab") drawInRect:NSMakeRect(0,0,512,512) fromRect:NSZeroRect operation:NSCompositingOperationMultiply fraction:.42];});
    auto m=tiled(slabs,x,y);m.lightingModelName=SCNLightingModelBlinn;repeatMap(m.normal,surface(@"Normal"),x,y);m.normal.intensity=.5;return m;
}
#include "../Unreal/Source/Claims/Drape.h"
static void drape(SCNNode *skirt,const Game &g,bool brief){
    // The shoe solver bends each knee relative to the scan's actual leg
    // length. Wrap the cloth around those joints, not the uncorrected targets.
    auto joints=g.body;
    for(int k=0;k<4;k++){
        int bone=2+4*(k/2)+k%2;
        F3 q=rig[bone].simdPosition+simd_act(rig[bone].simdOrientation,restPos[bone]);
        joints[7+k]={q.x,q.y,q.z};
    }
    // The waistband belongs to the drawn pelvis, which bends less than the line from hip to neck.
    F3 hips=rig[0].simdPosition+simd_act(rig[0].simdOrientation,restPos[0]),up=simd_act(rig[0].simdOrientation,F3{0,1,0}),right=simd_act(rig[0].simdOrientation,F3{-1,0,0});
    joints[0]={hips.x,hips.y,hips.z};joints[1]=joints[0]+V{up.x,up.y,up.z}*.4;
    Drape cloth(joints.data(),{right.x,right.y,right.z},brief);
    constexpr int cols=Drape::cols,rows=Drape::rows;
    // A slip closes a short skirt a little way inside the hem, sagging between the legs, so sitting up shows no more than that.
    constexpr int inner=3,lined=8,total=std::max(rows*cols+inner*cols+1,Drape::finer*cols);
    SCNVector3 p[total],n[total];
    const int rings=brief?rows:Drape::finer;const V (*at)[cols]=brief?cloth.point:cloth.fine;
    for(int r=0;r<rings;r++)for(int k=0;k<cols;k++){
        V tangent=at[r][(k+1)%cols]-at[r][(k+cols-1)%cols];
        V seam=at[std::min(rings-1,r+1)][k]-at[std::max(0,r-1)][k];
        V normal=Drape::perpendicular(tangent,seam);
        p[r*cols+k]=xyz(at[r][k]);
        n[r*cols+k]=xyz(normal.len()>1e-7?unit(normal):V{0,1,0});
    }
    constexpr int tip=rows*cols+inner*cols;
    if(brief){
        auto &ring=cloth.point[lined];V middle{};for(auto &q:ring)middle=middle+q*(1./cols);
        const V in=unit(joints[0]-middle);const V deep=middle+in*.10;
        for(int r=0;r<inner;r++)for(int k=0;k<cols;k++){
            const double t=r/double(inner);V q=ring[k]*(1-t)+middle*t+in*(.10*(1-(1-t)*(1-t)));if(!r)q=q+unit(middle-ring[k])*.004;
            q.y=std::max(.013,q.y);p[(rows+r)*cols+k]=xyz(q);n[(rows+r)*cols+k]=xyz(unit(in*(-1)+unit(middle-ring[k])*(.5*(1-t))));
        }
        p[tip]=xyz({deep.x,std::max(.013,deep.y),deep.z});n[tip]=xyz(in*(-1));
    }
    auto weave=[](int from,int to,int tip){
        std::vector<uint16_t> indices;
        for(int r=from+1;r<to;r++)for(int k=0;k<cols;k++){
            uint16_t a=(r-1)*cols+k,b=(r-1)*cols+(k+1)%cols,c=a+cols,d=b+cols;
            indices.insert(indices.end(),{a,b,c,b,d,c});
        }
        if(tip)for(int k=0;k<cols;k++)indices.insert(indices.end(),{uint16_t((to-1)*cols+k),uint16_t((to-1)*cols+(k+1)%cols),uint16_t(tip)});
        return [SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:indices.data() length:indices.size()*2]
            primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:indices.size()/3 bytesPerIndex:2];
    };
    static SCNGeometryElement *shorter=weave(0,rows,0),*slip=weave(rows,rows+inner,tip),*longer=weave(0,Drape::finer,0);
    NSArray *material=skirt.geometry.materials;const int used=brief?tip+1:rings*cols;
    skirt.geometry=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p count:used],
        [SCNGeometrySource geometrySourceWithNormals:n count:used]] elements:brief?@[shorter,slip]:@[longer]];
    skirt.geometry.materials=material;
}
// Spun steel: a shallow bowl with a rolled rim. The flat middle is where the soles go.
static SCNGeometry *lathe(const std::vector<CGPoint> &profile,int around){
    std::vector<SCNVector3> p,q;std::vector<unsigned> tri;unsigned rows=unsigned(profile.size());
    for(unsigned i=0;i<rows;i++)for(int k=0;k<=around;k++){
        double a=k*2*M_PI/around;auto b=profile[i?i-1:0],c=profile[std::min(i+1,rows-1)];double dx=c.x-b.x,dy=c.y-b.y,l=hypot(dx,dy);
        p.push_back(xyz({profile[i].x*cos(a),profile[i].y,profile[i].x*sin(a)}));q.push_back(xyz({-dy/l*cos(a),dx/l,-dy/l*sin(a)}));
        if(i&&k){unsigned w=around+1,j=i*w+k;tri.insert(tri.end(),{j-w-1,j-1,j,j-w-1,j,j-w});}
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    return [SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()]] elements:@[el]];
}
static void steelLid(SCNNode *parent){
    auto metal=[&](SCNGeometry *g,int col,double rough){auto n=node(parent,g,{},col);auto m=g.firstMaterial;m.lightingModelName=SCNLightingModelPhysicallyBased;m.metalness.contents=@.85;m.roughness.contents=@(rough);m.doubleSided=YES;return n;};
    metal(lathe({{.002,.100},{.16,.100},{.30,.102},{.38,.118},{.445,.150},{.47,.158}},40),0x6a6d70,.42);
    metal(lathe({{.47,.150},{.43,.118},{.36,.070},{.24,.034},{.002,.026}},40),0x4b4e51,.5);
    auto rim=node(parent,[SCNTorus torusWithRingRadius:.47 pipeRadius:.011],{0,.155,0},0xc9cdd0);rim.geometry.firstMaterial.lightingModelName=SCNLightingModelPhysicallyBased;rim.geometry.firstMaterial.metalness.contents=@.9;rim.geometry.firstMaterial.roughness.contents=@.3;
    for(double r:{.12,.23}){auto ring=node(parent,[SCNTorus torusWithRingRadius:r pipeRadius:.004],{0,.101,0},0x8d9194);ring.castsShadow=NO;}
}
static SCNNode *skirtFor(SCNNode *body,bool brief){
    auto skirt=node(body,nil,{},0);skirt.geometry=[SCNBox boxWithWidth:.01 height:.01 length:.01 chamferRadius:0];
    auto cloth=[SCNMaterial material];cloth.diffuse.contents=rgb(brief?0x3b1f1a:0x592b36);cloth.doubleSided=YES;cloth.lightingModelName=SCNLightingModelPhysicallyBased;cloth.roughness.contents=@.92;
    SCNMaterial *slip=[cloth copy];slip.diffuse.contents=rgb(0x24130f);skirt.geometry.materials=brief?@[cloth,slip]:@[cloth];return skirt;
}
// Origin in the middle of the grip. The shaft meets it ahead of the index finger, clear of the fist.
static SCNNode *walkingStick(SCNNode *stage){
    auto gear=node(stage,nil,{},0);
    constexpr double tall=People::Stick::length,fore=-.056;constexpr int wood=0x2a1a14,brass=0xac8c52;
    pipe3(gear,{0,-tall,0},{0,-.012,fore},.0105,wood);pipe3(gear,{0,-tall+.015,-.001},{0,-tall+.055,-.004},.0125,brass);
    pipe3(gear,{0,-.075,fore+.004},{0,-.05,fore+.003},.0128,brass);
    pipe3(gear,{0,0,.058},{0,0,fore-.004},stickRadius,wood);oval(gear,{0,0,.058},{.0145,.0145,.012},wood);oval(gear,{0,0,fore-.004},{.0135,.0135,.0135},wood);
    oval(gear,{0,-tall,0},{.0165,.018,.0165},0x1b1b1d);return gear;
}
static SCNNode *stickPatch(SCNNode *stage){
    static NSImage *shadow=drawn(64,64,^{
        auto g=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.025 alpha:.76] endingColor:[NSColor colorWithWhite:.025 alpha:0]];
        [g drawFromCenter:NSMakePoint(32,32) radius:0 toCenter:NSMakePoint(32,32) radius:32 options:0];
    });
    auto shade=node(stage,[SCNPlane planeWithWidth:1 height:1],{},0);shade.castsShadow=NO;
    auto dark=shade.geometry.firstMaterial;dark.diffuse.contents=shadow;dark.writesToDepthBuffer=NO;dark.lightingModelName=SCNLightingModelConstant;return shade;
}
static void makeKerb(SCNNode *stage){
    // One merged tub, one lid and sixteen numbered boxes, shared by a couple of hundred props.
    SCNNode *lid=nil,*tub=wheelieBin(nil,lid),*boxes[2][8];
    [lid removeFromParentNode];lid.position=xyz({});lid=fused(lid);tub=fused(tub);
    static NSImage *shadow=drawn(64,64,^{
        auto g=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.025 alpha:.76]
                                             endingColor:[NSColor colorWithWhite:.025 alpha:0]];
        [g drawFromCenter:NSMakePoint(32,32) radius:0 toCenter:NSMakePoint(32,32) radius:32 options:0];
    });
    static constexpr int numbers[]={1207,1211,14,1219,902,906,27,914};
    for(int tin=0;tin<2;tin++)for(int k=0;k<8;k++)boxes[tin][k]=letterbox(nil,tin,numbers[k]).flattenedClone;
    for(int i=0;i<Kerb::count;i++){
        auto &q=Kerb::sites[i];Route r(q.s);V at=r.p+r.right*q.x;at.y=Route::height(at);kerbPosts[i]=nil;binLids[i]=nil;
        auto shade=kerbShade[i]=node(stage,[SCNPlane planeWithWidth:1 height:1],at,0);
        shade.castsShadow=NO;
        auto material=shade.geometry.firstMaterial;
        material.diffuse.contents=shadow;material.writesToDepthBuffer=NO;
        material.lightingModelName=SCNLightingModelConstant;
        if(q.kind==Kerb::Bin){
            kerbProps[i]=[tub clone];binLids[i]=[lid clone];binLids[i].position=xyz({0,.46,.30});
            [kerbProps[i] addChildNode:binLids[i]];[stage addChildNode:kerbProps[i]];continue;
        }
        kerbProps[i]=[boxes[q.kind==Kerb::Tin][i%8] clone];[stage addChildNode:kerbProps[i]];
        auto post=kerbPosts[i]=node(stage,nil,at,0);post.eulerAngles=xyz({0,-r.angle,0});
        box(post,{0,.45,0},{q.kind==Kerb::Tin?.09:.05,.94,q.kind==Kerb::Tin?.09:.05},q.kind==Kerb::Tin?0x7d6247:0xdcd8cc,.008);
    }
    // Magenta sweater, red shirt under a cyan cap, sweeper in overalls. The woman with the cane is in Lady.h.
    static const float tees[4][3]={{.16f,.24f,.36f},{.82f,.74f,.42f},{.50f,.05f,.30f},{.66f,.06f,.05f}};
    static constexpr int denim[]={0,1,1,2};static NSImage *cloth[4];cloth[Kerb::Cane]=Lady::figure().paint;
    for(int i=0;i<Kerb::crowd;i++){
        int role=Kerb::beats[i].role;if(!cloth[role])cloth[role]=dyed(tees[role],denim[role]);
        auto m=folkCloth[i]=[fabric copy];m.shaderModifiers=nil;m.multiply.contents=NSColor.whiteColor;m.diffuse.contents=cloth[role];
        if(role==Kerb::Cane){
            // A different dye lot along each stretch of the route.
            m.normal.intensity=.14;
            m.multiply.contents=rgb(i==16?0xf2d6af:i==21?0xe3f2c8:i==25?0xffdbca:i==18?0xd1ebe9:0xffffff);
        }
        streetShade[i].build(stage);
        auto n=folk[i]=node(stage,nil,{},0);folkHair[i]=folkGear[i]=folkSkirt[i]=nil;
        if(role==Kerb::Cap){
            auto hair=folkHair[i]=node(n,nil,{},0);int tone=role==Kerb::Cap?0x2fb4c4:0xc9c6bf;
            auto crown=node(hair,[SCNSphere sphereWithRadius:role==Kerb::Cap?.110:.103],{.004,role==Kerb::Cap?.700:.694,role==Kerb::Cap?.034:.012},tone);crown.scale=xyz({1,1.02,1.16});((SCNSphere*)crown.geometry).geodesic=NO;
            crown.geometry.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:role==Kerb::Cap?@"#pragma body\n_geometry.position.y=max(_geometry.position.y,0.0);":@"#pragma body\n_geometry.position.y=max(_geometry.position.y,-.02-.07*smoothstep(.03,-.03,_geometry.position.z));"};
            if(role==Kerb::Cap)node(hair,[SCNCylinder cylinderWithRadius:.10 height:.011],{.004,.706,.136},tone).scale=xyz({.94,1,1.1});
        }
        if(role==Kerb::Cane){
            folkSkirt[i]=skirtFor(n,!Kerb::scarfed(i));folkGear[i]=walkingStick(stage);stickShade[i]=stickPatch(stage);
        }else if(role==Kerb::Sweeper){
            auto gear=folkGear[i]=node(stage,nil,{},0);pipe3(gear,{0,-.62,0},{0,.72,0},.015,0xc79a58);box(gear,{0,-.64,0},{.34,.07,.07},0x9b2d22,.01);
            for(int k=0;k<9;k++)box(gear,{-.15+.0375*k,-.73,0},{.03,.13,.05},k%2?0xd9b869:0xc7a352);
        }
    }
    for(auto &g:glints){g=box(stage,{},{.007,.16,.007},0xfff1a8);g.castsShadow=NO;g.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;g.geometry.firstMaterial.writesToDepthBuffer=NO;}
}
static int folkDrawn=0;
static V palmed[Kerb::crowd];   // where each drawn fist holds its stick
static F3 palmedFore[Kerb::crowd];   // and which way the grip points in it
static simd_quatf palmedTurn[Kerb::crowd],palmedArm[Kerb::crowd];   // for the checks: the drawn hand and forearm
// Upright along the shaft, with the grip turned as near to `fore` as that allows.
static simd_quatf alongShaft(F3 fore,F3 up){
    up=simd_normalize(up);fore-=up*simd_dot(fore,up);fore=simd_length(fore)>1e-4f?simd_normalize(fore):simd_normalize(simd_cross(up,F3{1,0,.01f}));
    return simd_quaternion(simd_matrix(simd_cross(fore,up),up,-fore));
}
static V facing(const People::Walker &w){return unit({w.side.z,0,-w.side.x});}
// The stick turns with its shaft the short way from upright, its grip pointing ahead.
static simd_quatf stickFrame(const People::Walker &w,V grip,V tip){
    F3 front=point(facing(w)),up={0,1,0},right=simd_cross(front,up);
    return simd_mul(simd_quaternion(up,simd_normalize(point(grip-tip))),simd_quaternion(simd_matrix(right,up,-front)));
}
static void holdStick(const People::Walker &w,V tip,double fury){
    // The heel of the hand rests on top of the grip and the fingers go round its outer side.
    V grip=Kerb::Stick::handle(w);constexpr float over=.62f;
    F3 x={0,0,1},y={std::cos(over),std::sin(over),0};auto frame=simd_mul(stickFrame(w,grip,tip),simd_quaternion(simd_matrix(x,y,simd_cross(x,y))));
    auto &c=extra.hold[1];c.radius=stickRadius;c.close=1;c.placed=true;c.at=point(grip-w.p);c.shafted=true;c.foot=point(tip-w.p);
    // A wrist only goes so far. Past that the hand stays with the arm and the stick lies in it askew.
    auto &h=palmOf(-1,1);F3 arm=point(unit(w.body[6]-w.body[5])),fingers=simd_act(simd_mul(frame,railHand(h,1)),h.finger);
    float bent=std::acos(std::clamp(simd_dot(arm,fingers),-1.f,1.f));
    c.turn=std::min(1.f,1.15f/std::max(.01f,bent));c.frame=frame;
    // The other hand makes a fist.
    if(fury>0){auto &fist=extra.hold[0];fist.radius=.012f;fist.close=float(Game::ease(std::min(fury,2.4-fury)/.25));}
}
static void broomLine(const Kerb::Walker &w,V &top,V &foot){
    top=(w.body[4]+w.body[6])*.5+facing(w)*.075;foot=top+facing(w)*.36;foot.y=w.p.y+.08;
}
static float broomHeld[Kerb::crowd];   // hands open and close over a fifth of a second
static void holdBroom(const Kerb::Walker &w,int i,float hold,bool on){
    // Letting go, each hand eases off the grip it last had instead of chasing a broom that tumbles with the body.
    static Clasp last[Kerb::crowd][2];hold=float(Game::ease(hold));
    if(!on){for(int s=0;s<2;s++){extra.hold[s]=last[i][s];extra.hold[s].turn=extra.hold[s].close=hold;}return;}
    V top,foot;broomLine(w,top,foot);F3 up=point(unit(top-foot)),right=point(w.side);
    for(int s=0;s<2;s++){
        auto &c=extra.hold[s];V wrist=w.body[4+2*s];
        F3 x=s?-up:up,y=simd_normalize((s?right:-right)-up*simd_dot(s?right:-right,up));
        c.turn=c.close=hold;c.radius=broomRadius;c.placed=true;c.frame=simd_quaternion(simd_matrix(x,y,simd_cross(x,y)));
        c.at=point(top-w.p)+up*simd_dot(point(wrist-top),up);last[i][s]=c;
    }
}
// Dark where the ferrule and whatever else of the shaft is close to the ground.
template<class Floor> static void stickShadow(SCNNode *shade,V grip,V tip,double distance,Floor floor){
    V d=grip-tip;double low=tip.y-floor(tip),rise=(grip.y-floor(grip))-low;
    double reach=std::clamp(rise>1e-4?(.14-low)/rise:1.,0.,1.);V end=tip+d*reach,mid=(tip+end)*.5;
    double run=std::hypot(end.x-tip.x,end.z-tip.z),gap=std::max(0.,low-Kerb::Stick::rubber);
    shade.hidden=gap>.3;if(shade.hidden)return;
    shade.position=xyz({mid.x,floor(mid)+.0235,mid.z});shade.eulerAngles=xyz({-M_PI_2,std::atan2(d.x,d.z),0});
    shade.scale=xyz({.085+gap*.3,run*1.15+.095+gap*.3,1});shade.opacity=.95/(1+gap*22)*std::clamp((26-distance)/5,0.,1.);
}
static void syncKerb(const Tow &t){
    for(int i=0;i<Kerb::count;i++){
        auto &o=t.kerb.props[i];auto n=kerbProps[i];
        // Out in the haze there is nothing to see or to update.
        bool away=(o.p-t.board).len()>118;n.hidden=away;if(kerbPosts[i])kerbPosts[i].hidden=away;
        if(away){kerbShade[i].hidden=YES;continue;}
        n.position=xyz(o.p);
        n.simdOrientation=simd_mul(simd_quaternion(float(o.spin),F3{0,1,0}),simd_quaternion(float(o.tip),F3{float(cos(o.toward)),0,float(-sin(o.toward))}));
        auto shade=kerbShade[i];int kind=Kerb::sites[i].kind;
        shade.hidden=!o.loose&&kind!=Kerb::Bin;
        if(!shade.hidden){
            double floorY=Route::height(o.p);
            V h=Kerb::corner(o,kind);
            double gap=std::clamp(o.p.y-h.y-floorY,0.,1.6);
            shade.position=xyz({o.p.x,floorY+.024,o.p.z});
            shade.eulerAngles=xyz({-M_PI_2,o.spin,0});
            shade.scale=xyz({h.x*3+.18+gap*.27,h.z*3+.18+gap*.27,1});
            shade.opacity=.84/(1+gap*3.2);
        }
        if(binLids[i])binLids[i].eulerAngles=xyz({o.loose?std::min(2.2,std::abs(o.tip)*1.5+.12*std::abs(sin(o.spin*9))):0,0,0});
        if(kerbPosts[i]){auto yaw=simd_quaternion(float(-Route(Kerb::sites[i].s).angle),F3{0,1,0});
            kerbPosts[i].simdOrientation=simd_mul(yaw,simd_quaternion(o.postLean,F3{float(cos(o.postYaw)),0,float(-sin(o.postYaw))}));}
    }
    static Game shown;folkDrawn=0;static double clock=0;const double passed=t.time-clock;clock=t.time;
    for(int i=0;i<Kerb::crowd;i++){
        auto &w=t.kerb.people[i];auto n=folk[i];V hip=w.body[0];
        bool away=(hip-t.board).len()>118;n.hidden=away;if(folkGear[i])folkGear[i].hidden=away;if(stickShade[i])stickShade[i].hidden=YES;
        if(away&&n.geometry){streetShade[i].sync(w,1e3,[](V){return 0.;});continue;}
        n.position=xyz(w.p);
        int role=Kerb::beats[i].role;bool down=w.state==Kerb::Walker::Down;
        streetShade[i].sync(w,(hip-t.board).len(),[](V p){return Route::height(p);});
        // Far figures slide along in their last pose; only near ones pay for skinning.
        if((hip-t.board).len()<26||!n.geometry){
            shown.phase=Game::Fall;shown.released=false;shown.stature=1;shown.side=w.side;shown.time=t.time+i*.7;shown.fall=0;shown.impact=0;
            for(int k=0;k<11;k++)shown.body[k]=w.body[k]-w.p;
            bool rising=w.state==Kerb::Walker::Rise;auto &up=t.kerb.up[i];double risen=up.time/up.slow;
            // Getting up, the planted shoe settles first and the kneeling one last.
            for(int k=0;k<2;k++){double u=std::clamp((risen-(!k?2.4:up.prone?1.8:.3))/.45,0.,1.);extra.flat[k]=down?0:rising?float(u*u*(3-2*u)):float(People::level(w,k));}
            extra.turf=rising;extra.limp=down?1:rising?float(1-Game::ease(risen/.6)):0;
            // Ease the loaded shoe onto the actual kerb, leaving the trailing
            // shoe free until it has cleared the kneeling pose.
            if(!down){
                held.on=true;held.pavement=true;
                held.under=[at=w.p](F3 q){return Route::height(at+V{q.x,0,q.z})-at.y-q.y;};
            }
            if(down||rising)onGround([at=w.p](F3 q){return float(Route::height(at+V{q.x,0,q.z})-at.y)-q.y;},down?-1:risen);
            if(role==Kerb::Cane){extra.shape=Lady::figure().mesh;extra.skirt=true;holdStick(w,t.kerb.sticks[i].tip,t.kerb.grudge[i]);}
            else if(role==Kerb::Sweeper){
                auto &hold=broomHeld[i];const float goal=!down&&!rising;
                hold=passed<0||passed>.25?goal:hold+std::clamp(goal-hold,-float(passed*5),float(passed*5));
                if(hold>0)holdBroom(w,i,hold,goal>0);
            }
            animateRunner(shown,n,folkCloth[i],nullptr,float(down?.9:rising?.45:std::max(w.alarm*.8,t.kerb.grudge[i]>0?.5:0.)));extra={};held={};folkDrawn++;
            if(role==Kerb::Cane)Elder::portrait(n,i,Kerb::scarfed(i),w,t.kerb.grudge[i],t.time,(hip-t.board).len()<14);
            if(auto hair=folkHair[i]){hair.simdOrientation=rig[17].simdOrientation;hair.simdPosition=rig[17].simdPosition+simd_act(hair.simdOrientation,restPos[0]);}
            if(auto skirt=folkSkirt[i])drape(skirt,shown,!Kerb::scarfed(i));
            if(role==Kerb::Cane){F3 q=inHand(1,stickRadius);palmed[i]=w.p+V{q.x,q.y,q.z};palmedFore[i]=simd_act(simd_mul(rig[23].simdOrientation,simd_conjugate(railHand(palmOf(-1,1),1))),F3{-1,0,0});palmedTurn[i]=rig[23].simdOrientation;palmedArm[i]=rig[22].simdOrientation;}
        }
        if(auto gear=folkGear[i]){
            if(role==Kerb::Cane){
                // Near figures: the grip sits in the drawn fist, the ferrule where the physics has it.
                const bool drawn=(hip-t.board).len()<26;V tip=t.kerb.sticks[i].tip,grip=drawn?palmed[i]:Kerb::Stick::handle(w);
                V ahead=facing(w);if(drawn){tip=grip+unit(tip-grip)*Kerb::Stick::length;Kerb::Stick::rest(grip,tip,ahead,Route::height);}
                gear.simdPosition=point(grip);gear.simdOrientation=drawn?alongShaft(palmedFore[i],point(grip-tip)):stickFrame(w,grip,tip);
                if(drawn)stickShadow(stickShade[i],grip,tip,(hip-t.board).len(),Route::height);
            }else if(down||w.state==Kerb::Walker::Rise){
                Route r(w.s);V drop=r.p+r.right*w.x;
                gear.position=xyz({drop.x,Route::height(drop)+.03,drop.z});
                gear.simdOrientation=simd_mul(simd_quaternion(float(i*1.9),F3{0,1,0}),simd_quaternion(float(M_PI_2),F3{1,0,0}));
            }else{
                V top,foot;broomLine(w,top,foot);V d=unit(top-foot);aim(gear,foot+d*.70,foot+d*.90);
            }
        }
    }
    // Steel on asphalt: short streaks thrown back from the trailing edge. Grass only hides them.
    bool rubbing=t.phase==Tow::Ride&&t.board.y<=Route::height(t.board)+.004&&t.velocity.len()>3;
    bool lawn=Route::roadOffset(t.board)>7.5;int beat=int(t.time*40);V back=unit(V{-t.velocity.x,0,-t.velocity.z}),side={back.z,0,-back.x};
    for(int i=0;i<14;i++){
        unsigned k=unsigned(beat*31+i*17);double a=(k*7919u%1000)/1000.,b=(k%1000*729u%1000)/1000.,c=(k%1000*709u%1000)/1000.;
        bool on=rubbing&&!lawn&&a<.45+.5*t.slide+.2*std::min(1.,t.velocity.len()/12);glints[i].hidden=!on;if(!on)continue;
        V from=t.board+back*(.25+.35*b)+side*((c-.5)*.8+t.carve*.5)+V{0,.03+.14*a,0},to=from+back*(.10+.22*c)+side*((b-.5)*.22)+V{0,.04+.16*b,0};
        aim(glints[i],from,to);glints[i].scale=xyz({1,(to-from).len()/.16,1});
    }
}
// The original's five icons. Order and counters follow its street level; the skull's rule there is unknown.
static void streetIcon(int k,double x,bool done,NSString *count){
    tile(x,done,count,126,[&]{
    auto slider=[&]{stroke({{19,17},{22,32},{36,42}},0x7b8794,9);stroke({{24,36},{38,40},{48,36}},0x2b58b5,8);disc(19,12,6,0xd9a47c);stroke({{21,22},{33,20}},0xd9a47c,4);stroke({{6,49},{13,42},{16,50},{23,44}},0xffcf3a,3);};
    switch(k){
        case 0:disc(28,21,14,paper);panel(20,29,16,10,paper);disc(22,21,4,blackInk);disc(34,21,4,blackInk);stroke({{28,25},{25,30},{31,30}},blackInk,0,true);for(double u:{24.,28.,32.})panel(u-.5,34,1.5,6,blackInk);stroke({{8,44},{48,51}},paper,4);stroke({{8,51},{48,44}},paper,4);break;
        case 1:slider();break;
        case 2:stroke({{16,38},{20,24},{30,12},{44,12},{52,26},{52,38}},0xeeeeea,0,true);stroke({{32,15},{43,15},{48,25},{27,25}},0x53656d,0,true);slider();break;
        case 3:stroke({{16,20},{40,20},{37,51},{19,51}},0x3e6a48,0,true);stroke({{12,19},{43,10}},0x57895f,5);stroke({{19,20},{37,20}},0x111512,5);for(double u:{24.,32.})stroke({{u,26},{u,46}},0x2d4a33,2);break;
        case 4:stroke({{9,42},{9,27},{16,19},{42,14},{50,20},{50,35}},0xaab1b5,0,true);disc(16,31,8,0x6d7478);stroke({{30,28},{30,8}},redInk,3);panel(30,7,11,8,redInk);stroke({{30,38},{30,53}},0x8a6a48,5);break;
    }
    });
}

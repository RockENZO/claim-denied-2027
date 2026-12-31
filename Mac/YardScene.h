// The block behind the launch garden, after the 2007 backyard level: garden with a dog, sunflowers and
// picket fence; patio, swings and trampoline; court and greenhouse; pool; repair shop; live road; building site.
static SCNNode *looseNodes[Yard::looseCount],*vehicles[Yard::vehicleCount],*panes[Yard::paneCount],*shards[Yard::paneCount];
static SCNNode *liftCar,*liftArms,*parkedCar,*redWreck,*bedNode,*waters[2],*rings3[6],*spray[26],*pouch,*strands[2][10],*dogBody,*dogTail,*dogHead,*dogNeck,*dogLegs[4][2],*swings[2],*stems[Yard::flowerCount],*blooms[Yard::flowerCount],*rimNode,*netNode,*locals[Yard::crowd],*localHats[Yard::crowd],*crowns[2];
static SCNMaterial *localCloth[Yard::crowd],*localScan[Yard::crowd];
static SCNNode *hedges[Yard::shrubCount];
static SCNScene *yardStage;
static double easeIn(double t){t=std::clamp(t,0.,1.);return t*t*(3-2*t);}
static int dentsShown[Yard::vehicleCount+1];
static NSImage *drawn(double w,double h,void(^ink)(void)){
    return [NSImage imageWithSize:NSMakeSize(w,h) flipped:YES drawingHandler:^BOOL(NSRect){ink();return YES;}];
}
// Small, height-dependent contact shadows stay under the planted foot during a dodge.
struct WalkerShade {
    SCNNode *marks[3];
    void build(SCNNode *stage){
        static NSImage *soft=drawn(64,64,^{
            auto g=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.02 alpha:.78]
                                                endingColor:[NSColor colorWithWhite:.02 alpha:0]];
            [g drawFromCenter:NSMakePoint(32,32) radius:0 toCenter:NSMakePoint(32,32) radius:32 options:0];
        });
        for(auto &n:marks){
            n=node(stage,[SCNPlane planeWithWidth:1 height:1],{},0);
            n.castsShadow=NO;n.eulerAngles=xyz({-M_PI_2,0,0});
            auto m=n.geometry.firstMaterial;m.diffuse.contents=soft;
            m.writesToDepthBuffer=NO;m.lightingModelName=SCNLightingModelConstant;
        }
    }
    template<class Surface> void sync(const People::Walker &w,double distance,Surface floor){
        for(int k=0;k<3;k++){
            auto n=marks[k];V p=w.body[k?6+2*k:0];double h=floor(p);
            double gap=std::max(0.,p.y-h-(k?.15:.22));
            n.hidden=distance>26||gap>1.3||h<-.01;
            if(n.hidden)continue;
            n.position=xyz({p.x,h+.022,p.z});
            double size=k?.44+gap:.96+gap*.36;
            n.scale=xyz({size,size,1});
            n.opacity=(k?.86:.68)/(1+gap*(k?13.:1.5))*std::clamp((26-distance)/5,0.,1.);
        }
    }
};
static WalkerShade yardShade[Yard::crowd];
static void wash(double x,double y,double w,double h,int col,double alpha=1){
    [[rgb(col) colorWithAlphaComponent:alpha] setFill];NSRectFillUsingOperation(NSMakeRect(x,y,w,h),NSCompositingOperationSourceOver);
}
static void print(NSString *s,double x,double y,double size,int color,NSString *face=@"Impact"){
    auto look=@{NSFontAttributeName:[NSFont fontWithName:face size:size]?:[NSFont boldSystemFontOfSize:size],NSForegroundColorAttributeName:rgb(color)};
    NSSize box=[s sizeWithAttributes:look];[s drawAtPoint:NSMakePoint(x-box.width/2,y) withAttributes:look];
}
#include "Motor.h"
static SCNNode *slab(SCNNode *parent,V p,double w,double d,SCNMaterial *m){
    auto n=node(parent,[SCNPlane planeWithWidth:w height:d],p,white);n.eulerAngles=xyz({-M_PI_2,0,0});n.geometry.firstMaterial=m;n.castsShadow=NO;return n;
}
static SCNMaterial *tiled(NSImage *im,double x,double y,int tint=0xffffff){
    auto m=[SCNMaterial material];repeatMap(m.diffuse,im,x,y);m.multiply.contents=rgb(tint);m.doubleSided=YES;return m;
}
// Bake broad colour changes into the existing terrain grid, without a per-frame shader.
static SCNGeometrySource *groundTint(const std::vector<float> &rgba){
    return [SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:rgba.data() length:rgba.size()*sizeof(float)]
        semantic:SCNGeometrySourceSemanticColor vectorCount:rgba.size()/4 floatComponents:YES
        componentsPerVector:4 bytesPerComponent:sizeof(float) dataOffset:0 dataStride:4*sizeof(float)];
}
static SCNGeometry *lawn(double from,double to,bool dirt){
    std::vector<SCNVector3> pts,normals;std::vector<CGPoint> uv;std::vector<unsigned> tri;
    std::vector<float> rgba;
    constexpr double cell=.25;unsigned across=136,rows=unsigned(std::lround((to-from)/cell));
    for(unsigned j=0;j<=rows;j++)for(unsigned i=0;i<=across;i++){
        double x=(double(i)-68)*cell,z=-from-j*cell,h=Yard::inPool(x,z)?0:Yard::ground(x,z);
        auto at=[&](double u,double v){return Yard::inPool(u,v)?0:Yard::ground(u,v);};
        pts.push_back(xyz({x,h,z}));normals.push_back(xyz(unit({(h-at(x+.05,z))*20,1,(h-at(x,z+.05))*20})));
        double wear=dirt?0:.5+.24*sin(.41*x+.21*z)+.16*cos(.63*z-.1*x)+.1*sin(.82*x-.46*z);
        rgba.insert(rgba.end(),{float(1-.13*wear),float(1-.31*wear),float(1-.26*wear),1.f});
        uv.push_back(CGPointMake(x/5+(dirt?0:.09*sin(z*.63)),z/5+(dirt?0:.12*sin(x*.37))));
        if(i&&j){
            unsigned w=across+1,k=j*w+i;bool hole=false;
            for(double u:{x-cell,x})for(double v:{z,z+cell})hole|=Yard::oval(u,v,Yard::pool,Yard::poolA,Yard::poolB)<1.02;
            if(!hole)tri.insert(tri.end(),{k-w-1,k-w,k,k-w-1,k,k-1});
        }
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:pts.data() count:pts.size()],[SCNGeometrySource geometrySourceWithNormals:normals.data() count:pts.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],groundTint(rgba)] elements:@[el]];
    if(dirt){repeatMap(geo.firstMaterial.diffuse,surface(@"dry_ground_rocksDiffuse"),1,1);repeatMap(geo.firstMaterial.normal,surface(@"dry_ground_rocksnor_gl"),1,1);}
    else{repeatMap(geo.firstMaterial.diffuse,vergeTexture(),1.25,1.25);geo.firstMaterial.multiply.contents=rgb(0xa8e39a);}
    geo.firstMaterial.doubleSided=YES;return geo;
}
// Both trucks are flatbeds like the original's; the load decides how the landing goes.
static constexpr double cabAt=2.42,cabCore=1.;
static void flatbed(SCNNode *car,bool soft){
    int paint=soft?0x2d5f8a:0x6fa7ad;
    // A real cab on the box-built bed: it faces -z, the truck drives along +x.
    auto cab=node(car,nil,{cabAt,0,0},0);cab.name=@"cab";cab.eulerAngles=xyz({0,-M_PI_2,0});
    prop(cab,@"Cab",coat(@"Cab",paint)).name=@"Cab";auto pane=prop(cab,@"CabGlass",[carGlass() copy]);pane.name=@"CabGlass";pane.renderingOrder=2;
    auto rubber=coat(@"Cab",0);rubber.shaderModifiers=nil;rubber.emission.contents=NSColor.blackColor;rubber.clearCoat.contents=@0;
    oval(cab,{-.45,1.5,.15},{.24,.3,.15},0x39556e);oval(cab,{-.45,1.94,.13},{.09,.12,.105},0xc98f6b);oval(cab,{-.45,2.02,.13},{.11,.06,.13},0xb02a22);
    box(car,{-.3,.62,0},{5.6,.18,.86},0x24272b);box(car,{-.95,.95,0},{4.9,.14,2.24},0x7a6248);
    for(int i=0;i<11;i++)box(car,{-3.2+.45*i,1.03,0},{.41,.03,2.2},i%2?0x8d7356:0x7d6549);
    for(double z:{-1.12,1.12})box(car,{-.95,.93,z},{4.92,.2,.05},0x3c4145);
    for(double z:{-.9,.9})box(car,{-3.42,.74,z},{.05,.14,.28},0xb3221b);
    for(double x:{2.35,-1.5,-2.55})for(double s:{-1.,1.}){
        auto wheel=node(car,nil,{x,.42,s*.92},0);wheel.name=@"wheel";
        auto tyre=prop(wheel,@"CabWheel",rubber);tyre.eulerAngles=xyz({0,s>0?-M_PI_2:M_PI_2,0});
    }
    if(soft){
        for(int i=0;i<3;i++)for(int k=0;k<2;k++)box(car,{-2.05+2.2*k,1.22+.235*i,.03*(i%2)},{2.12,.22,2.0},i%2?0xdfe6ee:0xf3efe4,.09);
        for(int k=0;k<2;k++)for(int j=0;j<5;j++)box(car,{-2.95+2.2*k+.45*j,1.806,0},{.02,.006,1.9},0x9fb3c8);
    }else for(int i=0;i<3;i++)for(int k=0;k<7;k++)box(car,{-.95+.07*((i*5+k*3)%4),1.2+.17*i,-.81+.27*k},{4.3,.15,.25},(i+k)%3?0xe1c48d:0xd2b074,.01);
    if(!soft)for(double x:{-2.4,.5})box(car,{x,1.44,0},{.07,.56,1.96},0x2e3236);
    auto shade=oval(car,{0,.03,0},{3.7,.002,1.25},0x0d1015);shade.opacity=.4;shade.castsShadow=NO;
}
// Small painted meshes: one draw per object however many petals it has.
struct Painted {
    std::vector<SCNVector3> p,n;std::vector<float> c;std::vector<unsigned> tri;
    unsigned add(V at,V normal,int col){
        p.push_back(xyz(at));n.push_back(xyz(normal));
        for(int s:{16,8,0})c.push_back(std::pow(float(col>>s&255)/255.f,2.2f));c.push_back(1);return unsigned(p.size()-1);
    }
    void tube(V a,V b,double r0,double r1,int col,int around=6){
        V d=unit(b-a),u=unit(std::abs(d.y)>.9?V{d.y,-d.x,0}:V{d.z,0,-d.x}),w={d.y*u.z-d.z*u.y,d.z*u.x-d.x*u.z,d.x*u.y-d.y*u.x};unsigned first=unsigned(p.size());
        for(int k=0;k<=around;k++){double t=k*2*M_PI/around;V o=u*cos(t)+w*sin(t);add(a+o*r0,o,col);add(b+o*r1,o,col);}
        for(int k=0;k<around;k++){unsigned i=first+2*k;tri.insert(tri.end(),{i,i+1,i+3,i,i+3,i+2});}
    }
    // A pointed blade, slightly cupped along its length.
    void blade(V from,V along,V across,V up,int root,int tip){
        static constexpr double wide[]={.25,.85,1,.62,0};unsigned first=unsigned(p.size());
        for(int i=0;i<5;i++){double t=i/4.;V mid=from+along*t+up*(.22*along.len()*t*t);int col=i<2?root:tip;
            add(mid-across*wide[i]+up*.012,up,col);add(mid,up,root);add(mid+across*wide[i]+up*.012,up,col);}
        for(int i=0;i<4;i++)for(int k=0;k<2;k++){unsigned j=first+3*i+k;tri.insert(tri.end(),{j,j+1,j+4,j,j+4,j+3});}
    }
    void dome(V c,V axis,double r,double high,int col,int edge){
        V u=unit(std::abs(axis.y)>.9?V{1,0,0}:V{axis.z,0,-axis.x}),w={axis.y*u.z-axis.z*u.y,axis.z*u.x-axis.x*u.z,axis.x*u.y-axis.y*u.x};
        unsigned top=add(c+axis*high,axis,col),last=0;
        for(int ring=1;ring<3;ring++)for(int k=0;k<=12;k++){double t=k*M_PI/6,f=ring*.5;V o=u*cos(t)+w*sin(t);last=add(c+o*(r*f)+axis*(high*(1-f*f)),unit(axis+o*(f*.9)),ring==1?col:edge);
            if(!k)continue;if(ring==1)tri.insert(tri.end(),{top,last-1,last});else tri.insert(tri.end(),{last-14,last-1,last,last-14,last,last-13});}
    }
    SCNGeometry *made()const{
        auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        auto paint=[SCNGeometrySource geometrySourceWithData:[NSData dataWithBytes:c.data() length:c.size()*4] semantic:SCNGeometrySourceSemanticColor vectorCount:p.size() floatComponents:YES componentsPerVector:4 bytesPerComponent:4 dataOffset:0 dataStride:16];
        auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:n.data() count:n.size()],paint] elements:@[el]];
        g.firstMaterial.doubleSided=YES;g.firstMaterial.diffuse.contents=NSColor.whiteColor;return g;
    }
};
// Unit-height stalk with the broad leaves of the original's bed, and a head facing the sling.
static SCNGeometry *stalk(int seed){
    Painted m;m.tube({0,0,0},{0,1,0},.014,.011,0x55732d);
    for(int k=0;k<6;k++){double a=k*2.4+seed,h=.08+.15*k,l=.27-.018*k;V out={cos(a),0,sin(a)};
        m.blade({0,h,0},out*l+V{0,.10,0},V{-out.z,0,out.x}*(.092-.007*k),unit(V{0,1,0}-out*.35),k%2?0x4a7a2e:0x5a8c38,k%2?0x69993f:0x7cab4a);}
    auto g=m.made();g.firstMaterial.selfIllumination.contents=rgb(0x3c3c3c);return g;
}
static SCNGeometry *bloom(int seed){
    Painted m;V z={0,0,1};m.tube({0,-.03,-.035},{0,0,0},.012,.02,0x55732d);
    for(int ring=0;ring<2;ring++)for(int k=0;k<13;k++){double a=(k+.5*ring)*2*M_PI/13+seed*.2,l=ring?.088:.10;V out={cos(a),sin(a),0};
        m.blade(out*.05+z*(.004+.006*ring),out*l+z*.004,V{-out.y,out.x,0}*.026,z,0xfbb414,ring?0xffd42a:0xffc41c);}

    m.dome(z*.008,z,.060,.024,0x2c1708,0x7a4a16);
    auto g=m.made();g.firstMaterial.selfIllumination.contents=rgb(0xc8b4a0);return g;
}
// A round shrub: a dark core under overlapping leaves, lighter toward the top and the outside.
static SCNGeometry *shrub(const Yard::Shrub &s,int seed){
    Painted m;V mid={0,s.h*.45,0};
    auto out=[&](double a,double up){double c=std::sqrt(std::max(0.,1-up*up));return V{c*cos(a),up,c*sin(a)};};
    auto skinAt=[&](V d,double f){double lump=f*(1+.10*sin(d.x*7+seed)+.08*sin(d.y*9+d.z*6+seed*2.));return mid+V{d.x*s.r*lump,d.y*s.h*.55*lump,d.z*s.r*lump};};
    constexpr int rings=7,around=14;unsigned first=unsigned(m.p.size());
    for(int j=0;j<=rings;j++)for(int k=0;k<=around;k++){V d=out(k*2*M_PI/around,-1+2.*j/rings);m.add(skinAt(d,.80),d,0x1d3316);}
    for(int j=0;j<rings;j++)for(int k=0;k<around;k++){unsigned i=first+j*(around+1)+k;m.tri.insert(m.tri.end(),{i,i+1,i+around+2,i,i+around+2,i+around+1});}
    for(int i=0;i<640;i++){
        double up=-.85+1.85*(i+.5)/640;V d=out(i*2.39996+seed,up);double f=.80+.22*(.5+.5*sin(i*5.7));V at=skinAt(d,f);
        V tilt=unit(d+V{.5*sin(i*3.1),.35+.4*sin(i*1.9),.5*cos(i*4.3)}),across=unit(V{tilt.y*d.z-tilt.z*d.y,tilt.z*d.x-tilt.x*d.z,tilt.x*d.y-tilt.y*d.x}+V{1e-4,0,0});
        bool top=up>.2;m.blade(at,tilt*(.10+.035*sin(i*2.3)),across*.034,unit(d+V{0,.5,0}),top?0x3d6527:0x2c4c20,i%4==0?0x7da24c:top?0x5f8a3a:0x416a2c);
    }
    auto g=m.made();g.firstMaterial.selfIllumination.contents=rgb(0x2c2c2c);return g;
}
// A dog in pieces: trunk, neck, head, tail and two bones per leg, posed from its state.
static constexpr int rust=0x7b4522;
static void makeDog(SCNNode *stage){
    dogBody=node(stage,nil,{},0);auto trunk=node(dogBody,nil,{},0);trunk.name=@"trunk";
    auto smooth=[](SCNNode *n){((SCNSphere*)n.geometry).segmentCount=28;return n;};
    smooth(oval(trunk,{0,.005,-.40},{.115,.150,.17},rust));smooth(oval(trunk,{0,.02,-.22},{.102,.115,.22},rust));smooth(oval(trunk,{0,0,-.02},{.108,.125,.145},rust));
    smooth(oval(trunk,{0,-.06,-.44},{.075,.085,.10},0x96592f));
    dogTail=node(trunk,nil,{0,.07,.10},0);pipe3(dogTail,{0,0,0},{0,.07,.16},.024,rust);pipe3(dogTail,{0,.07,.16},{0,.20,.25},.016,0x96592f);
    dogNeck=pipe3(dogBody,{},{0,1,0},.070,rust);
    dogHead=node(dogBody,nil,{},0);smooth(oval(dogHead,{0,.03,0},{.083,.085,.10},rust));smooth(oval(dogHead,{0,0,-.12},{.044,.042,.085},0x96592f));oval(dogHead,{0,.018,-.20},{.019,.016,.013},0x15100d);
    for(double s:{-1.,1.}){auto ear=oval(dogHead,{s*.082,.03,.025},{.017,.085,.048},0x532d15);ear.eulerAngles=xyz({.1,0,s*.22});oval(dogHead,{s*.038,.052,-.083},{.012,.012,.009},0x0d0b0a);}
    node(dogHead,[SCNTorus torusWithRingRadius:.078 pipeRadius:.011],{0,-.065,.035},0xb3171c).eulerAngles=xyz({.5,0,0});
    for(int k=0;k<4;k++)for(int j=0;j<2;j++){dogLegs[k][j]=pipe3(dogBody,{},{0,1,0},j?.024:.036,j?0x8d5530:rust);if(j)oval(dogLegs[k][1],{0,.48,0},{.034,.05,.034},0x96592f);}
}
static void stretch(SCNNode *n,V a,V b){aim(n,a,b);n.scale=xyz({1,(b-a).len(),1});}
static void syncDog(const Yard &y){
    auto &d=y.dog;double now=y.clock,sit=d.sit,pace=d.v.len(),hop=std::min(1.,d.p.y*6);bool scratching=d.mode==Yard::Dog::Scratch&&sin(now*.7)>-.3&&sit>.8;
    dogBody.position=xyz(d.p);dogBody.eulerAngles=xyz({0,-d.yaw,0});
    double run=std::clamp((pace-1.6)/2.5,0.,1.)*(1-sit),gait=d.phase,tilt=.88*sit+.10*run*sin(gait)+.25*hop;
    V hips={0,.40*(1-sit)+.145*sit+.03*run*cos(gait),.20};auto trunk=[dogBody childNodeWithName:@"trunk" recursively:NO];trunk.position=xyz(hips);trunk.eulerAngles=xyz({tilt,0,.10*(scratching?sin(now*26):0)});
    auto on=[&](V q){return hips+V{q.x,q.y*cos(tilt)-q.z*sin(tilt),q.y*sin(tilt)+q.z*cos(tilt)};};
    V withers=on({0,.07,-.46}),skull=withers+V{0,.15+.05*sit,-.13+.05*sit}*(1-.0*run);
    if(d.mode==Yard::Dog::Sniff)skull=withers+V{.02*sin(now*9),-.10,-.22};
    stretch(dogNeck,withers+V{0,-.05,.03},skull);dogHead.position=xyz(skull);
    dogHead.eulerAngles=xyz({d.mode==Yard::Dog::Sniff?-.7:scratching?.12+.05*sin(now*26):.05*sin(now*1.3),scratching?.35:.25*sit*sin(now*.9),scratching?-.45:0});
    dogTail.eulerAngles=xyz({-.5*run,.5*sin(now*(d.mode==Yard::Dog::Sniff?16:7))*(1-run),0});
    for(int k=0;k<4;k++){
        bool hind=k>1;double side=k%2?1:-1;V joint=on({side*.072,hind?-.02:-.05,hind?0.:-.43});
        double step=gait+(run>.5?(hind?2.4:0)+.35*(k%2):(k==0||k==3?0:M_PI)),reach=(.10+.13*run)*std::min(1.,pace/.6)*(1-sit);
        V foot={side*.075,.03+std::max(0.,cos(step))*reach*.6+hop*.14,(hind?.22:-.24)-sin(step)*reach};
        if(sit>0){V set=hind?V{side*.13,.03,-.02}:V{side*.07,.03,-.20};foot=foot*(1-sit)+set*sit;}
        V bend=hind?V{0,0,-1}:V{0,0,1};
        if(scratching&&hind&&side>0){foot=skull+V{.07,-.07+.035*sin(now*26),.03};bend={1,0,-.3};}
        double upper=hind?.20:.21,lower=hind?.23:.20;V leg=foot-joint;double l=std::min(leg.len(),(upper+lower)*.995);V along=unit(leg);foot=joint+along*l;
        double a=(upper*upper-lower*lower+l*l)/(2*l);V out=unit(bend-along*dot(bend,along)),knee=joint+along*a+out*std::sqrt(std::max(0.,upper*upper-a*a));
        stretch(dogLegs[k][0],joint,knee);stretch(dogLegs[k][1],knee,foot);
    }
}
static SCNGeometry *netting(const Yard &y){
    // Diamond mesh from the rim to a narrower mouth that trails the sway.
    Painted m;double arm=y.hoop.z+32.40;
    auto knot=[&](int level,double k){double a=k*2*M_PI/10,r=level==0?.23:level==1?.175:.125;V p={r*cos(a),-.2*level,r*sin(a)};
        double low=(arm+p.z)*sin(y.droop);return Yard::hoop+p+y.net*(level*.5)-V{0,level?arm*sin(y.droop):low,0};};
    for(int l=0;l<2;l++)for(int k=0;k<10;k++)for(double s:{-.5,.5})m.tube(knot(l,k+.5*l),knot(l+1,k+.5*l+s),.0065,.0065,0xf4f1e6,4);
    return m.made();
}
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
        case Yard::Picnic:{// Grey planks on two A-frames, a bench down each side, as in the original's shop yard.
            constexpr int plank[]={0xa39a88,0x968d7b,0xaca392};
            for(int i=0;i<5;i++)box(n,{0,.35,-.30+.15*i},{1.5,.045,.138},plank[(i+index)%3],.006);
            for(double s:{-1.,1.})for(int i=0;i<2;i++)box(n,{0,.05,s*(.56+.15*i)},{1.5,.04,.138},plank[(i+index+1)%3],.006);
            for(double x:{-.52,.52}){box(n,{x,.30,0},{.07,.07,.70},0x7f7665);box(n,{x,.0,0},{.07,.08,1.42},0x7f7665);
                for(double s:{-1.,1.})pipe3(n,{x+.05,.31,s*.24},{x+.05,-.38,s*.60},.034,0x7f7665);}
            if(index%2){box(n,{-.28,.385,.08},{.30,.02,.22},0xc9b48a,.004);oval(n,{-.28,.41,.08},{.06,.02,.05},0xd8a24a);pipe3(n,{.22,.37,-.12},{.22,.49,-.12},.032,0xb3221b);}
            else{box(n,{.25,.43,.05},{.34,.12,.2},0xb5211e,.02);pipe3(n,{.18,.50,.05},{.32,.50,.05},.01,0xd7dadb);}
            break;}
    }
    return n;
}
static constexpr int localBody[Yard::crowd]={1,3,0,0,0},localHead[Yard::crowd]={1,1,2,3,1};
static void makeYard(SCNNode *stage){
    yardStage=valley;
    std::fill(std::begin(dentsShown),std::end(dentsShown),0);
    [stage addChildNode:[SCNNode nodeWithGeometry:lawn(-8,71.75,false)]];
    [stage addChildNode:[SCNNode nodeWithGeometry:lawn(71.75,94.25,true)]];
    auto still=node(stage,nil,{},0);
    auto grass=tiled(vergeTexture(),15,19,0x9fc38c);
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
    // Ground cover under the stems: overlapping leaves, painted as one mesh.
    Painted cover;for(int i=0;i<620;i++){double a=i*2.39996,x=-6.42+12.84*fmod(i*.61803,1.),z=-8.5+.36*sin(i*1.7);V out={cos(a),0,sin(a)};
        cover.blade({x,.43,z},out*(.16+.05*sin(i*3.1))+V{0,.10+.05*sin(i*1.3),0},V{-out.z,0,out.x}*.055,unit(V{0,1,0}-out*.4),i%3?0x3c6626:0x4b7a30,i%3?0x598a39:0x6d9c45);}
    auto leafage=cover.made();leafage.firstMaterial.selfIllumination.contents=rgb(0x343434);node(stage,nil,{},0).geometry=leafage;
    static SCNGeometry *stalks[4],*heads[3];
    for(int i=0;i<Yard::flowerCount;i++){
        auto &g=stalks[i%4],&f=heads[i%3];if(!g)g=stalk(i);if(!f)f=bloom(i);
        stems[i]=node(stage,nil,Yard::root(i),0);stems[i].geometry=g;blooms[i]=node(stage,nil,{},0);blooms[i].geometry=f;
    }
    for(int i=0;i<150;i++)box(still,{-14.9+.2*i,.5,-9.3},{.13,.92,.03},0xf1ede2);
    for(int i=0;i<150;i++)box(still,{-14.9+.2*i,.98,-9.3},{.092,.092,.028},0xf1ede2).eulerAngles=xyz({0,0,M_PI_4});
    for(double y:{.3,.76})box(still,{0,y,-9.34},{30,.09,.04},0xe2dccd);
    makeDog(stage);
    for(int i=0;i<Yard::shrubCount;i++){auto &s=Yard::shrubs[i];hedges[i]=node(stage,nil,{s.x,0,s.z},0);hedges[i].geometry=shrub(s,i);
        auto shade=oval(stage,{s.x,.012,s.z},{s.r*1.15,.002,s.r*1.15},0x0c140a);shade.opacity=.38;shade.castsShadow=NO;}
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
    rimNode=node(stage,nil,{-.5,2.85,-32.40},0);node(rimNode,[SCNTorus torusWithRingRadius:.23 pipeRadius:.016],{0,0,.24},0xe0561f);box(rimNode,{0,0,0},{.16,.08,.06},0xe0561f,.01);
    netNode=node(stage,nil,{},0);netNode.castsShadow=NO;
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
    shell.geometry.materials=@[lining,none,base];shell.name=@"lido";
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
    fence(-45.4,1.6,15,0xd8d2c8,planks,2.4);barbed(-45.4,1.6,15);
    // Repair shop. The door is up and the bay faces the sling.
    slab(still,{-3.9,.016,-52.2},22,13,tiled(surface(@"asphalt_02_diff_1k"),8,5,0x9d9c9a));
    // Strip lights reach every surface of the bay. The merged backdrop ignores small lamps, so the glow is in the paint.
    auto glow=[](SCNMaterial *m,int level){m.selfIllumination.contents=rgb(level);return m;};
    slab(still,{8,.026,-52.4},10.2,9,glow(cement(4,4,0xd9d6cd),0xd2d0c8));
    auto blockwork=glow(cement(3,1.4,0xe4d6b6),0xbcb6a4);
    for(int k=17;k<22;k++){auto &s=Yard::solids[k];auto n=box(still,s.c,s.h*2,white);n.geometry.firstMaterial=k==21?cement(4,4,0x8f8d88):blockwork;}
    for(double x:{2.9,13.1})glow(box(still,{x,.5,-52.5},{.43,1,9.02},0x9c2f27).geometry.firstMaterial,0x808080);glow(box(still,{8,.5,-57.1},{10.62,1,.43},0x9c2f27).geometry.firstMaterial,0x808080);
    auto sign=box(still,{8,4.5,-47.9},{8.6,1.05,.1},white);sign.geometry.firstMaterial.diffuse.contents=drawn(1024,125,^{
        wash(0,0,1024,125,0x9c2f27);wash(0,6,1024,4,0xf3e6c8);wash(0,115,1024,4,0xf3e6c8);print(@"DENT & SON   REPAIRS WHILE YOU BLEED",512,26,56,0xf7efd9,@"HelveticaNeue-CondensedBold");});
    for(int i=0;i<7;i++)box(still,{8,3.22-.02*i,-48.3-.16*i},{9.9,.12,.04},0xb9bfc2);
    for(int i=0;i<3;i++){auto lamp=box(still,{5.2+2.8*i,3.7,-52},{.2,.06,3},white);lamp.geometry.firstMaterial.emission.contents=rgb(0xf6fbff);}
    auto bay=node(stage,nil,{8,3.3,-51.5},0);bay.light=[SCNLight light];bay.light.type=SCNLightTypeOmni;bay.light.intensity=190;bay.light.color=rgb(0xeaf3ff);bay.light.attenuationStartDistance=2;bay.light.attenuationEndDistance=13;
    box(still,{8,1.5,-56.86},{6.5,1.1,.05},0x6d4d33);for(int i=0;i<17;i++)box(still,{5+.37*i,1.45+.22*sin(i*2.7),-56.8},{.05+.03*(i%3),.5,.03},i%3?0xb9bec1:0xc4342b);
    box(still,{5.2,.45,-56.5},{3.4,.82,.7},0x6d7478,.02);box(still,{5.2,.885,-56.5},{3.5,.05,.78},0xa98a5c,.01);
    for(int i=0;i<5;i++)box(still,{3.9+.62*i,.45,-56.14},{.56,.66,.02},i%2?0x8f2a22:0x7d858a,.01);for(int i=0;i<4;i++)pipe3(still,{4.1+.7*i,.91,-56.6},{4.1+.7*i,1.08+.05*(i%2),-56.6},.055,i%2?0x2f6ea0:0xc9a227);
    for(double x:{Yard::hoist.x-1.25,Yard::hoist.x+1.25})box(still,{x,1.4,Yard::hoist.z},{.24,2.8,.4},0xd6a51b,.02);
    liftArms=node(stage,nil,{Yard::hoist.x,0,Yard::hoist.z},0);for(double z:{-.9,.9})box(liftArms,{0,0,z},{2.5,.09,.16},0x2d3134);
    liftCar=node(stage,nil,{Yard::hoist.x,0,Yard::hoist.z},0);motor(liftCar,Hatch,0xc9a227);
    for(SCNNode *n in liftCar.childNodes.firstObject.childNodes)if(n.opacity<.5)n.hidden=YES;
    // The white car that never gets fixed.
    auto wreck=node(stage,nil,{-2.6,0,-50.6},0);wreck.eulerAngles=xyz({0,M_PI,0});parkedCar=motor(wreck,SedanB,0xf0f0ec);
    auto lid=box(wreck,{0,1.28,-1.16},{1.4,.04,1.02},0xe9e9e4,.02);lid.eulerAngles=xyz({.95,0,0});box(wreck,{0,.94,-1.5},{1.22,.05,.95},0x1c1e20);
    box(wreck,{0,1.0,-1.45},{.5,.2,.5},0x55595c,.04);for(double x:{-.42,.42})box(wreck,{x,1.0,-1.5},{.2,.14,.3},0x2b2e31,.03);pipe3(wreck,{.6,.95,-1.9},{.6,1.5,-1.2},.012,0xc9cdd0);
    auto red=node(stage,nil,{-6.6,-.16,-55.6},0);red.eulerAngles=xyz({.04,M_PI_2,-.07});redWreck=motor(red,SedanA,0x8c2f22);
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
        if(kind)flatbed(n,kind==2);else{constexpr int coats[]={0x2d697b,0x7d2420,0xd8d4c6,0x45524a};constexpr int bodies[]={SedanB,Wagon,Hatch,SedanA};auto s=motor(n,bodies[i/2],coats[i/2],true);s.eulerAngles=xyz({0,-M_PI_2,0});}
    }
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
    // Magenta by the trampoline, yellow at the pool, magenta among the bikes, red on the pavement, as in the original; ours wears the hard hat.
    static const float shirts[Yard::crowd][3]={{.52f,.05f,.28f},{.88f,.76f,.34f},{.44f,.06f,.22f},{.66f,.07f,.06f},{.86f,.36f,.05f}};static constexpr int trousers[]={1,2,3,0,2};static NSImage *worn[Yard::crowd];
    static constexpr float grey[]={.66f,.65f,.63f},sandy[]={.62f,.42f,.22f};
    for(int i=0;i<Yard::crowd;i++){
        if(!worn[i])worn[i]=dyed(shirts[i],trousers[i],false,i==Yard::Mechanic?grey:i==Yard::Courier?sandy:nullptr);
        // Two of them have a scan of their own: the hiker next door in a magenta jacket, the fisherman in his yellow raincoat by the pool.
        static SCNMaterial *scans[Yard::crowd];int own=localBody[i];
        if(own&&!scans[i]&&ownBody[own].data){scans[i]=[ownBody[own].material copy];scans[i].diffuse.contents=garment(own,shirts[i]);}
        localScan[i]=scans[i];
        auto m=localCloth[i]=[fabric copy];m.shaderModifiers=nil;m.multiply.contents=NSColor.whiteColor;m.diffuse.contents=worn[i];
        yardShade[i].build(stage);
        locals[i]=node(stage,nil,{},0);localHats[i]=nil;if(i!=Yard::Worker&&i!=Yard::Courier)continue;
        auto hat=localHats[i]=node(locals[i],nil,{},0);int tone=i==Yard::Worker?0xf2c21a:0x7a1714;
        auto crown=node(hat,[SCNSphere sphereWithRadius:.114],{.004,.700,.030},tone);crown.scale=xyz({1,1.05,1.18});((SCNSphere*)crown.geometry).geodesic=NO;
        crown.geometry.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma body\n_geometry.position.y=max(_geometry.position.y,0.0);"};
        node(hat,[SCNCylinder cylinderWithRadius:i==Yard::Worker?.135:.10 height:.011],{.004,.706,i==Yard::Worker?.045:.136},tone).scale=xyz({.94,1,1.1});
    }
    auto high=box(still,{0,2.2,-93.3},{32,4.4,.2},white);high.geometry.firstMaterial=tiled(planks,13,1.6,0xb7ab9b);
    for(double s:{-1.,1.}){
        auto n=box(still,{s*14.75,1.0,-83},{.15,2,22.6},white);n.geometry.firstMaterial=tiled(planks,9,1,0xb7ab9b);
        for(double z:{-16.,-28.,-40.,-52.}){auto f=box(still,{s*14.75,.8,z},{.14,1.6,12.2},white);f.geometry.firstMaterial=tiled(planks,5,1,0xcfc6b8);}
    }
    [stage addChildNode:fused(still)];[still removeFromParentNode];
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
    for(int i=0;i<5;i++)for(double s:{-1.,1.})if(i<4||s<0)plant({s*(12.9-.9*(i%2)),0,-11.5-11.2*i},1.15+.2*sin(i*3+s),i*2.1+s);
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
    crumple(redWreck,beaten,6);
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
        n.simdOrientation=simd_mul(simd_quaternion(float(-v.turn()),F3{0,1,0}),simd_mul(simd_quaternion(float(v.roll),F3{1,0,0}),simd_quaternion(float(v.dir()>0?0:M_PI),F3{0,1,0})));
        // Fade whatever has come between the camera and the body.
        bool hiding=c.state==Canyon::Flying&&v.z()>hip.z+.4&&v.z()<hip.z+7&&std::abs(v.x-hip.x)<4.2&&hip.y<2.2&&c.touchdown>=0;
        n.opacity=std::clamp((Yard::loop-std::abs(v.x))/5,0.,1.)*(hiding?.3:1);
        double turn=v.x*v.dir()/(v.kind?.42:.30);
        for(SCNNode *w in [n childNodesPassingTest:^BOOL(SCNNode *k,BOOL*){return [k.name isEqualToString:@"wheel"];}])w.eulerAngles=v.kind?xyz({0,0,-turn}):xyz({-turn,0,0});
        int mark=v.dents*1000;for(int k=0;k<v.dents;k++)mark+=int(v.dent[k].deep*400);
        if(mark!=dentsShown[i]){
            dentsShown[i]=mark;
            if(!v.kind){crumple(n.childNodes.firstObject,v.dent.data(),v.dents);smashLamps(n,v.dent.data(),v.dents);}
            else{
                // The bed and its load are timber and do not give. What lands on the cab leaves its mark there.
                Yard::Dent cab[5],own[5];int count=0;for(int k=0;k<v.dents;k++)if(v.dent[k].at.x>1.2){own[count]=cab[count]=v.dent[k];own[count++].at.x-=cabAt;}
                crumple([n childNodeWithName:@"cab" recursively:NO],own,count,cabCore);smashLamps(n,cab,count);
            }
        }
    }
    int mark=y.parkedDents;if(mark!=dentsShown[Yard::vehicleCount]){dentsShown[Yard::vehicleCount]=mark;crumple(parkedCar,y.parkedDent.data(),mark);}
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
    syncDog(y);
    for(int i=0;i<Yard::flowerCount;i++){
        auto &f=y.flowers[i];double h=Yard::stem(i),gust=f.broken?0:.035*sin(now*1.3+i*.37),x=f.x+gust,z=f.z+.6*gust,lean=std::max(1e-6,std::hypot(x,z));
        auto tip=simd_quaternion(float(lean),F3{float(z/lean),0,float(-x/lean)});auto n=stems[i],b=blooms[i];
        n.simdOrientation=simd_mul(tip,simd_quaternion(float(i*2.1),F3{0,1,0}));n.scale=xyz({1,h,1});
        if(f.off){b.position=SCNVector3Make(f.at[0],f.at[1],f.at[2]);double t=f.landed?1:std::min(1.,1.4-f.at[1]);b.simdOrientation=simd_quaternion(float(-M_PI_2*std::clamp(t,0.,1.)),F3{1,0,0});}
        else{b.simdPosition=n.simdPosition+simd_act(tip,F3{0,float(h),.03f});b.simdOrientation=simd_mul(tip,simd_quaternion(float(.22*sin(i*1.9)),F3{0,1,0}));}
    }
    for(int i=0;i<Yard::shrubCount;i++){
        auto &b=y.bushes[i];double x=b.x+.012*sin(now*1.1+i),z=b.z+.01*sin(now*.9+i*2),lean=std::max(1e-6,std::hypot(x,z));auto n=hedges[i];
        n.simdOrientation=simd_quaternion(float(lean),F3{float(z/lean),0,float(-x/lean)});n.scale=xyz({1+.14*b.press,1-.30*b.press,1+.14*b.press});
        V at={Yard::shrubs[i].x,.6,Yard::shrubs[i].z};n.opacity=at.z>hip.z+.4&&(at-hip).len()<1.8?.35:1;
    }
    rimNode.eulerAngles=xyz({y.droop,0,0});
    static V hung{9,9,9};static double tipped=9;
    if(!netNode.geometry||(hung-y.net).len()>.002||std::abs(tipped-y.droop)>.004){hung=y.net;tipped=y.droop;netNode.geometry=netting(y);}
    for(int k=0;k<2;k++)swings[k].eulerAngles=xyz({y.swing[k].angle,0,0});
    static Game cameo;static unsigned beat=0;beat++;
    for(int i=0;i<Yard::crowd;i++){
        auto &w=y.people[i];auto n=locals[i];double away=(w.body[0]-hip).len();bool down=w.state==Yard::Person::Down,rising=w.state==Yard::Person::Rise;
        yardShade[i].sync(w,away,[](V p){return Yard::ground(p.x,p.z);});
        // Skinning is the cost here: every frame up close, every third one further off, none once out of sight or lying still.
        static double posed[Yard::crowd];bool jumped=std::abs(now-posed[i])>.2;
        if(!n.geometry||jumped||(away<(down||rising?40:24)&&(away<9||(beat+i)%3==0)&&!(down&&w.still>.7)))posed[i]=now;
        else{if(!down)n.position=xyz(w.p);continue;}
        n.position=xyz(w.p);
        cameo.phase=Game::Fall;cameo.released=false;cameo.stature=1;cameo.side=w.side;cameo.time=now+i*.7;cameo.fall=cameo.impact=0;
        for(int k=0;k<11;k++)cameo.body[k]=w.body[k]-w.p;
        // Whoever the player is using stays out of the crowd.
        bool own=localScan[i]&&look!=localBody[i];extra={own?localBody[i]:-1,localHead[i],own?localScan[i]:localCloth[i]};
        // Soles on the ground while upright. Getting up, the planted shoe settles first and the kneeling one last.
        double risen=w.up.time/w.up.slow;for(int k=0;k<2;k++)extra.flat[k]=down?0:rising?float(easeIn((risen-(!k?2.4:w.up.prone?1.8:.3))/.45)):float(People::level(w,k));
        extra.turf=rising;extra.limp=down?1:rising?float(1-Game::ease(risen/.6)):0;
        if(down||rising)onGround([at=w.p](F3 q){return float(Yard::ground(at.x+q.x,at.z+q.z)-at.y)-q.y;},down?-1:risen);
        animateRunner(cameo,n,localCloth[i],nullptr,float(down?.9:rising?.45:std::max(w.alarm*.8,w.grudge>0?.5:0.)));extra={};
        if(auto hat=localHats[i]){hat.simdOrientation=rig[17].simdOrientation;hat.simdPosition=rig[17].simdPosition+simd_act(hat.simdOrientation,restPos[0]);}
    }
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
// Swing round a building that has come between the lens and the performer, by the smallest angle that clears it.
// The swing is eased over time, so a body sliding past a corner does not make the picture jump.
static V clearView(V eye,V p,double time){
    static double swing[3]={},seen=-1;double gone=time-seen;seen=time;bool cut=gone<0||gone>.25;
    struct House {V c,h;double turn;};
    static constexpr House houses[]={{{11.4,1.2,-40},{1.8,1.3,1.8},-1},{{8,2.1,-52.4},{5.35,2.15,4.75},-1},{{-12.3,1.1,-55.8},{1.5,1.3,1.3},1}};
    for(int n=0;n<3;n++){
        auto &k=houses[n];double want=0;
        // Standing on the roof or flying over it, there is nothing in the way.
        double w=k.h.x>4&&Yard::inBay(p)?0:std::clamp((k.h.y*2+1.5-p.y)/1.2,0.,1.);
        // Far enough out that the near plane does not slice the wall open, but never past the performer.
        double gap=std::max(std::abs(p.x-k.c.x)-k.h.x,std::abs(p.z-k.c.z)-k.h.z),room=std::clamp(gap-.05,.05,1.15);
        V half=k.h+V{room,.35,room},d=eye-p;
        auto blocked=[&](double a){
            V go={d.x*cos(a)-d.z*sin(a),d.y,d.x*sin(a)+d.z*cos(a)};double in=0,out=1;
            for(int i=0;i<3;i++){double o=i==0?p.x-k.c.x:i==1?p.y-k.c.y:p.z-k.c.z,v=i==0?go.x:i==1?go.y:go.z,h=i==0?half.x:i==1?half.y:half.z;
                if(std::abs(v)<1e-9){if(std::abs(o)>h)return false;continue;}
                double a0=(-h-o)/v,b0=(h-o)/v;in=std::max(in,std::min(a0,b0));out=std::min(out,std::max(a0,b0));}
            return in<out;
        };
        if(w>0&&blocked(0)){
            double a=0;for(;a<3&&blocked(k.turn*-a);)a+=.05;
            double low=std::max(0.,a-.05);for(int i=0;i<8;i++){double m=(low+a)*.5;(blocked(k.turn*-m)?low:a)=m;}
            want=-k.turn*w*a;
        }
        double a=swing[n]=cut?want:swing[n]+std::clamp(want-swing[n],-4.5*gone,4.5*gone);
        if(a!=0)eye=p+V{d.x*cos(a)-d.z*sin(a),d.y,d.x*sin(a)+d.z*cos(a)};
    }
    return eye;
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
    else eye=clearView(eye,p,c.time);
    // Fences are no taller than this, so clear them when the body rests against one.
    for(double z:{-9.3,-22.6,-33.8,-45.4,-58.8,-71.6})if(p.z<z&&eye.z>z&&p.z>z-5)eye.y=std::max(eye.y,p.y+(z==-71.6?3.1:2.7));
    (void)y;
    for(auto &n:crowns)n.opacity=std::clamp(1-(eye.y-2.6)*1.2,0.,1.);
    lens.position=xyz(eye);lens.camera.fieldOfView=waiting?52:50;
    [lens lookAt:xyz(look) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
}

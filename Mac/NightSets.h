// The seven sets after dark. A take is shot in the light of the hour it starts, and its replay keeps that light.
// By day nothing here is drawn and every value a set was built with is put back exactly.
// At night one lamp with a shadow takes over from the sun, so there is still a single shadow pass.
// Everything else that glows is paint: lit windows, bulbs, and additive pools lying on the ground.
namespace Dark {
struct Look {
    double key;int keyTint;double fill;int fillTint;double env;int fog;double near,far;
    double lamp;int lampTint;double inner,outer;
    V stand;double reach;   // where the lamp hangs from the performer (right, up, back) and how far ahead it points
};
enum Set {Checkout,Descent,Delivery,Avenue,Derby,Course};
static const Look looks[]={
    {230,0x9db4f2,270,0x93a6dc,.16,0x10151f,34,420, 1300,0xfff0da,40,80,{-5.5,9.5,5.5},5.5},
    {150,0xa3b8f4,170,0x8b9dd6,.10,0x0b1019,30,170, 1350,0xfff0dc,34,84,{-4.,11.,6.},9.},
    {260,0xa3b8f4,290,0x92a5dd,.14,0x0e1420,60,340, 1000,0xfff2e0,36,84,{-7.,15.,9.},5.},
    {170,0x9db4f2,205,0x8fa3dc,.12,0x0d131e,34,260, 1250,0xfff0da,34,82,{-5.,11.5,6.},9.},
    {210,0x9db4f2,270,0x93a6dc,.15,0x10151f,40,330, 1050,0xf4f6ff,56,104,{-6.,15.,5.},3.},
    {165,0xa3b8f4,185,0x8fa5d6,.10,0x0c131d,46,260, 1200,0xfff3e0,34,84,{-6.,13.,7.},10.},
};
struct Dimmer {SCNMaterialProperty *map;double day,night;};
struct Rig {
    SCNScene *scene=nil;SCNNode *key=nil,*fill=nil,*dome=nil,*lit=nil,*lamp=nil;
    double keyLevel=0,fillLevel=0,env=0,from=0,to=0;NSColor *keyTint=nil,*fillTint=nil,*haze=nil;SCNNode *day=nil;NSInteger order=0;BOOL deep=NO;
    NSMutableArray<SCNNode*> *carried=nil;std::vector<Dimmer> dimmers;
    double level=0;
};
static Rig rigs[5];
static int hourOverride=-1;             // captures pick an hour without touching the career
static double level=0;                  // of the take on screen
static V subject,heading={0,0,-1};
static Set current(){return golf?Course:bumper?Derby:street?Avenue:outdoors?(hill.sling?Delivery:Descent):Checkout;}
static Rig &rig(Set s){return rigs[s<=Descent?s:s-1];}   // both valleys share a slot, they are rebuilt in turn
static SCNScene *stageOf(Set s){return s==Course?Links::scene:s==Derby?arena:s==Avenue?avenue:s==Checkout?roofScene:valley;}

// ---- Skies ----
static NSImage *city(){static NSImage *made=nightCity();return made;}
static NSBitmapImageRep *canvas(int w,int h){
    return [[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES
        isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:4*w bitsPerPixel:32];
}
// Stars over whatever stood on the horizon by day. `glow` is the town below it.
static NSImage *starry(NSImage *day,bool land,int glow){
    constexpr int W=2048,H=1024;auto rep=canvas(W,H);
    [NSGraphicsContext saveGraphicsState];NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [day drawInRect:NSMakeRect(0,0,W,H)];[NSGraphicsContext restoreGraphicsState];
    auto px=rep.bitmapData;std::vector<int> ridge(W,H/2);
    double tint[]={(glow>>16)/255.,(glow>>8&255)/255.,(glow&255)/255.};
    auto lum=[&](int x,int y){auto p=px+4*(y*W+x);return (.3*p[0]+.59*p[1]+.11*p[2])/255.;};
    // Land starts where the picture stops being blue.
    if(land)for(int x=0;x<W;x++){int y=int(.40*H);while(y<int(.56*H)){auto p=px+4*(y*W+x);if(p[2]<p[0]+6&&lum(x,y)<.62)break;y++;}ridge[x]=y;}
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        auto p=px+4*(y*W+x);double v=double(y)/H,L=lum(x,y);
        if(!land||y<ridge[x]){
            double low=std::exp(-std::pow((v-.5)/.10,2)),cloud=land?0:std::max(0.,L-.72)*.10;
            double base[]={.016+.022*low,.026+.036*low,.060+.060*low};
            for(int c=0;c<3;c++)p[c]=(unsigned char)std::clamp(255*(base[c]+cloud+.16*tint[c]*std::exp(-std::pow((v-.5)/.045,2))),0.,255.);
        }else{double k[]={.085,.105,.165};for(int c=0;c<3;c++)p[c]=(unsigned char)(255*std::min(1.,L*k[c]));}
    }
    for(int k=0;k<2300;k++){
        int x=int(hash1(k*3+77)*W),y=int(std::pow(hash1(k*3+78),.8)*.48*H);if(x<1||x>W-2||y>=ridge[x]-4)continue;
        double b=(.14+.66*std::pow(hash1(k*3+79),5))*(1-.7*y/(.48*H));
        auto put=[&](int at,double s){auto p=px+4*(y*W+at);for(int c=0;c<3;c++)p[c]=(unsigned char)std::min(255.,p[c]+255*b*s);};
        put(x,1);if(b>.42){put(x-1,.4);put(x+1,.4);}
    }
    auto image=[[NSImage alloc]initWithSize:NSMakeSize(W,H)];[image addRepresentation:rep];return image;
}

// ---- Things that glow ----
// Haze is added to additive paint as well, which would outline every pool as a grey card. These skip it
// and thin out with distance instead. Alpha stays 0: ambient occlusion takes an opaque card for a step in the ground.
static SCNNode *glowPool(SCNNode *parent,V at,double w,double d,int color,double strength){
    static NSMutableDictionary *paints=[NSMutableDictionary dictionary];
    auto n=pool(parent,at,w,d,color,strength);
    NSString *key=[NSString stringWithFormat:@"%06x-%.2f",color,strength];SCNMaterial *m=paints[key];
    if(!m){
        m=[n.geometry.firstMaterial copy];
        m.shaderModifiers=@{SCNShaderModifierEntryPointFragment:@"#pragma body\n_output.color=float4(_surface.diffuse.rgb*exp(-length(_surface.position)*0.008),0.0);"};
        paints[key]=m;
    }
    n.geometry.firstMaterial=m;return n;
}
static SCNNode *bulb(SCNNode *to,V p,V s,int tint){auto n=box(to,p,s,0,std::min({s.x,s.y,s.z})*.3);n.geometry.firstMaterial=shining(tint);n.castsShadow=NO;return n;}
// Soft flare round a lamp. It turns to the lens, so it cannot be merged with the rest.
static SCNNode *halo(SCNNode *to,V p,double size,int tint,double strength=.5){
    auto n=glowPool(to,p,size,size,tint,strength);n.eulerAngles=xyz({0,0,0});n.constraints=@[[SCNBillboardConstraint billboardConstraint]];return n;
}
// Fixed light is collected in 48 m cells and each cell is merged.
struct Wiring {
    SCNNode *lit;std::map<std::pair<int,int>,SCNNode*> cells;int seed;
    Wiring(SCNNode *n,int s):lit(n),seed(s){}
    SCNNode *at(V p){auto &n=cells[{int(std::floor(p.x/48)),int(std::floor(p.z/48))}];if(!n)n=node(lit,nil,{},0);return n;}
    void window(V p,double w,double h,double yaw){litWindow(at(p),p,w,h,yaw,seed++);}
    void lamp(V p,V s,int tint){bulb(at(p),p,s,tint);}
    void spill(V p,double w,double d,int tint,double strength){glowPool(at(p),p,w,d,tint,strength);}
    void post(V foot,double tall,int tint=0x2c3034){pipe3(at(foot),foot,foot+V{0,tall,0},.055,tint);}
    // A crew work light: a mast with a bank of four, facing `toward`.
    void mast(V foot,double tall,V toward,int tint=0xf3f6ff){
        post(foot,tall);V top=foot+V{0,tall,0},f=unit(V{toward.x-foot.x,0,toward.z-foot.z}),r={-f.z,0,f.x};double yaw=std::atan2(f.x,f.z);
        auto bar=box(at(foot),top,{1.5,.07,.07},0x2c3034);bar.eulerAngles=xyz({0,yaw,0});
        for(int k=0;k<4;k++){V c=top+r*((k-1.5)*.36)+V{0,k%2?.17:-.17,0};
            auto shell=box(at(foot),c-f*.07,{.31,.27,.14},0x22262a);shell.eulerAngles=xyz({0,yaw,0});
            auto face=bulb(at(foot),c+f*.02,{.26,.22,.05},tint);face.eulerAngles=xyz({0,yaw,0});}
        halo(lit,top+f*.2,3.4,tint,.46);
    }
    void finish(){for(auto &c:cells){auto n=c.second.flattenedClone;n.castsShadow=NO;[lit addChildNode:n];[c.second removeFromParentNode];}}
};
// Head and tail lamps on anything with wheels, from its own outline. nose: which way it drives in its own space.
static void vehicleLamps(Rig &r,SCNNode *car,V nose,double throwLength=11,bool beam=true){
    SCNVector3 lo,hi;[car getBoundingBoxMin:&lo max:&hi];
    bool along=std::abs(nose.x)>.5;double wide=along?hi.z-lo.z:hi.x-lo.x,mid=along?(hi.z+lo.z)/2:(hi.x+lo.x)/2;
    double front=along?(nose.x>0?hi.x:-lo.x):(nose.z>0?hi.z:-lo.z),back=along?(nose.x>0?-lo.x:hi.x):(nose.z>0?-lo.z:hi.z);
    double high=lo.y+std::min(.70,(hi.y-lo.y)*.42);
    auto n=node(car,nil,{},0);n.hidden=YES;[r.carried addObject:n];
    auto put=[&](double forward,double side){return along?V{nose.x*forward,high,mid+side}:V{mid+side,high,nose.z*forward};};
    for(double s:{-1.,1.}){
        double x=s*wide*.34;V size=along?V{.05,.10,.17}:V{.17,.10,.05};
        bulb(n,put(front-.005,x),size,0xfff3d4);bulb(n,put(-back+.005,x),size,0xff2418);
        halo(n,put(front+.06,x),.95,0xffe9bd,.55);halo(n,put(-back-.06,x),.6,0xff2a1c,.42);
        if(beam){V p=put(front+throwLength*.47,x);p.y=lo.y+.035;glowPool(n,p,along?throwLength:3.1,along?3.1:throwLength,0xffedc4,.50);}
    }
}

// ---- Set by set ----
static void wireCheckout(Rig &r){
    Wiring w(r.lit,2000);
    for(double s:{-1.,1.})for(int i=0;i<8;i++){double z=6-10*i;
        w.lamp({s*7.655,.48,z},{.045,.09,.205},0xffb765);w.spill({s*6.7,.0125,z},3.0,5.4,0xff9d45,.50);}
    // Hazard lamps along the stop. This is the line that matters.
    for(int i=-7;i<=7;i+=2){w.lamp({i*1.,.46,-25.8},{.11,.09,.11},0xff3320);if(i%4==1||i%4==-3)halo(r.lit,{i*1.,.50,-25.72},.8,0xff3a22,.5);}
    w.spill({0,.0128,-25.0},18,3.0,0xff3a20,.42);
    // The crew's light stands are on the neighbour's side. The other side belongs to the camera.
    for(double z:{-12.,-30.,-47.}){w.mast({8.5,0,z},5.4,{0,0,z});w.spill({3.2,.0122,z},13,15,0xdfe8ff,.20);}
    auto loft=[&](double side,double z,double top,double distance){
        for(int i=0;i<10;i++)for(int j=0;j<6;j++)for(int face=0;face<3;face++){
            double y=top-2.3-i*3.45,o=-6.35+2.54*j;
            V p=face?V{side*distance+o,y,z+(face==1?8.146:-8.146)}:V{side*distance-side*7.646,y,z+o};
            w.window(p,1.7,2.09,face?(face==1?0:M_PI):-side*M_PI_2);
        }
    };
    loft(1,9,6,31);loft(1,-38,8,36);loft(-1,-13,3,31);
    for(int i=0;i<12;i++)for(int floor=0;floor<3;floor++)w.window({-8.093,-3.55-floor*3.4,-29-35.6+i*5.9+2.95},4.2,2.1,-M_PI_2);
    w.finish();
}
static void wireDescent(Rig &r){
    Wiring w(r.lit,3000);
    for(double d:{4.,34.,72.,112.})for(double s:{-1.,1.}){
        double x=s*7.9,z=-d-(s>0?7:0);V foot={x,Canyon::ground(x,z)-.1,z};
        w.mast(foot,4.6,{0,0,z+5},0xfff2dc);   // turned uphill, so they also mark the way down
    }
    // Yellow is the way through, red is rock.
    for(int gate=0;gate<3;gate++)for(int side=0;side<2;side++){
        double x=Canyon::lane(gate)+(side?2.1:-2.1),z=-Canyon::splits[gate];V p={x,Canyon::ground(x,z)+3.06,z};
        w.lamp(p,{.17,.17,.17},0xffd34a);halo(r.lit,p,1.5,0xffc23a,.55);
        auto flag=pennants[gate][side].geometry.firstMaterial;(void)flag;
    }
    for(int k=0;k<=16;k++){double u=k/16.,x=-6+12*u,sag=.55*4*u*(1-u);V p={x,Canyon::ground(6,-Canyon::finish)+4.95-sag,-Canyon::finish};
        w.lamp(p,{.10,.12,.10},k%2?0xfff0c8:0xffb84d);if(k%4==0)halo(r.lit,p,1.0,0xffdf9a,.4);}
    for(int i=0;i<19;i++){
        auto rock=obstacles[i];SCNVector3 lo,hi;[rock getBoundingBoxMin:&lo max:&hi];double k=1/rocks[i].r;
        auto n=node(rock,nil,{(lo.x+hi.x)/2,hi.y,(lo.z+hi.z)/2},0);n.scale=xyz({k,k,k});n.hidden=YES;[r.carried addObject:n];
        pipe3(n,{0,-.35,0},{0,.36,0},.018,0x2c3034);bulb(n,{0,.42,0},{.10,.17,.10},0xff4a26);halo(n,{0,.42,0},1.1,0xff4222,.55);
    }
    w.finish();
}
// Houses, flats and street lamps are found where the set builder put them.
static void wireHomes(Wiring &w,SCNNode *set){
    auto wires=&w;
    [set enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){
        if(!n.name)return;
        bool house=[n.name isEqualToString:@"bungalow"],flats=[n.name isEqualToString:@"walkup"],lamp=[n.name isEqualToString:@"streetlamp"];
        if(!house&&!flats&&!lamp)return;
        auto world=n.simdWorldTransform;double yaw=std::atan2(world.columns[2].x,world.columns[2].z);
        auto at=[&](V p){auto q=simd_mul(world,simd_make_float4(point(p),1));return V{q.x,q.y,q.z};};
        if(house){
            for(double x:{-3.81,-1.85,1.85,3.81})wires->window(at({x,1.65,3.662}),1.41,1.35,yaw);
            wires->lamp(at({0,2.62,3.9}),{.15,.12,.15},0xffe0a0);wires->spill(at({0,.235,4.5}),3.4,3.0,0xffa850,.42);
        }else if(flats){
            for(double y:{1.55,4.75})for(double x:{-4.2,4.2})wires->window(at({x,y,4.127}),1.3,1.35,yaw);
            for(double y:{2.55,5.62})for(double x:{-1.4,1.4})wires->lamp(at({x+.75,y,4.12}),{.14,.18,.10},0xffd896);
            wires->spill(at({0,.06,5.6}),10,3.4,0xffa850,.34);
        }else{
            V p=at({0,-.09,0});wires->lamp(p,{.62,.04,.24},0xffe3ac);wires->spill({p.x,.120,p.z},12.5,14,0xff9d45,.46);wires->spill({p.x,.123,p.z},5.6,6.2,0xffc884,.30);
        }
    }];
}
static void wireDelivery(Rig &r){
    Wiring w(r.lit,4000);wireHomes(w,valley.rootNode);
    constexpr int warm=0xffcf85;
    for(double x=-14.4;x<=14.5;x+=1.6)w.lamp({x,1.09,-9.3},{.08,.10,.08},warm);
    for(double z:{-33.8,-45.4})for(double x=-14;x<=14.1;x+=2)w.lamp({x,1.70,z},{.09,.11,.09},warm);
    w.spill({0,.05,2},17,17,0xffc27a,.26);w.mast({-13.6,0,-3},4.6,{0,0,-10},0xfff0d8);w.mast({13.6,0,-3},4.6,{0,0,-10},0xfff0d8);
    // The addresses on the docket each carry their own colour of light.
    V m=Yard::mat;double q=Yard::matHalf+.12;
    for(double a:{-1.,1.})for(double b:{-1.,1.}){V p={m.x+a*q,m.y+.10,m.z+b*q};w.lamp(p,{.12,.08,.12},0x59b8ff);halo(r.lit,p,.8,0x4aa8ff,.5);}
    w.spill({m.x,.05,m.z},9,9,0x3f8fe0,.55);
    w.mast({-6.6,0,-33.3},5.0,{-.5,0,-27});w.spill({-.5,.06,-28.6},11,10,0xe9f0ff,.30);halo(r.lit,{-.5,3.75,-32.5},1.1,0xfff2d2,.5);w.lamp({-.5,3.74,-32.5},{.5,.07,.1},0xfff6e0);
    w.lamp({9.5,3.44,-27.7},{.09,.05,6.2},0xffb0dc);w.spill({9.5,.80,-27.7},6.6,7.4,0xf06ab4,.60);w.spill({9.5,.06,-27.7},11,12,0xe066a8,.50);
    V c=Yard::pool;w.spill({c.x,-.105,c.z},Yard::poolA*2,Yard::poolB*2,0x35c8e8,.55);w.spill({c.x,.06,c.z},Yard::poolA*2.9,Yard::poolB*3.1,0x2f9fc4,.22);
    w.lamp({9.755,.95,-40},{.02,1.6,.74},0xffc879);w.spill({8.6,.06,-40},3.4,4.0,0xffa850,.36);
    w.spill({8,.06,-46.9},12.5,5.2,0xeaf3ff,.40);for(double x:{4.6,8.,11.4}){w.lamp({x,5.16,-47.72},{.5,.07,.16},0xfff2d6);halo(r.lit,{x,5.05,-47.6},1.4,0xffdca0,.4);}
    for(double x:{-52.,-34.,-17.,17.,34.,52.}){
        w.post({x,0,-59.4},5.7);w.lamp({x,5.62,-60.7},{.24,.05,.62},0xffe0a6);pipe3(w.at({x,0,-59.4}),{x,5.7,-59.4},{x,5.72,-60.9},.045,0x2c3034);
        halo(r.lit,{x,5.55,-60.7},1.7,0xffb866,.45);w.spill({x,.065,-63.4},15,10.5,0xff9d45,.42);
    }
    for(double s:{-1.,1.})w.mast({s*13.8,0,-91.4},5.2,{0,0,-80});w.spill({-5,.09,-81.5},17,15,0xe3ebff,.24);
    for(int i=0;i<Yard::vehicleCount;i++)vehicleLamps(r,vehicles[i],{1,0,0},10);
    w.finish();
}
static void wireAvenue(Rig &r){
    Wiring w(r.lit,5000);
    wireHomes(w,avenue.rootNode);
    for(auto &f:shopfronts){
        double yaw=std::atan2(f.at.columns[2].x,f.at.columns[2].z);
        auto at=[&](V p){auto q=simd_mul(f.at,simd_make_float4(point(p),1));return V{q.x,q.y,q.z};};
        for(int floor=0;floor*3.2<f.top-2;floor++)for(int i=0;i<6;i++)if(floor||i!=3)w.window(at({-f.side*.101,1.5+floor*3.2,-6.5+i*2.6}),1.8,1.9,yaw-f.side*M_PI_2);
        // Somebody left the shop light on.
        auto door=[SCNNode nodeWithGeometry:[SCNPlane planeWithWidth:1.58 height:1.94]];door.geometry.firstMaterial=evening(0);
        V p=at({-f.side*.279,1.43,1.3});door.position=xyz(p);door.eulerAngles=xyz({0,yaw-f.side*M_PI_2,0});[w.at(p) addChildNode:door];
        w.spill(at({-f.side*2.3,.122,1.3}),4.4,8.6,0xffc070,.42);
        for(double z:{-2.6,0.,2.6})w.lamp(at({-f.side*1.22,3.50,z}),{.10,.06,.42},0xfff0cc);
    }
    for(double start:Route::ramps){
        Route at(start);for(double s:{-1.,1.})for(int j=0;j<=4;j++){double u=j*.25;
            w.lamp(at.p+at.world({1.65+s*1.09,Route::rampRun*Route::rampSlope*u+.06,-Route::rampRun*u}),{.08,.08,.08},0x62ff8e);}
    }
    for(int i=0;i<hurdleCount;i++){
        auto n=node(gates[i],nil,{},0);n.hidden=YES;[r.carried addObject:n];
        for(double s:{-1.,1.}){bulb(n,{s*1.66,.60,0},{.16,.16,.16},0xffb01c);halo(n,{s*1.66,.62,0},1.15,0xffa012,.6);}
        glowPool(n,{0,.03,1.3},5.2,3.2,0xff8a1c,.44);
    }
    // Parked cars are dark. The pickup carries the camera crew's lamp, so its beam points up the road.
    for(int i=0;i<trafficCount;i++)if(traffic[i].speed>0)vehicleLamps(r,cars[i],{0,0,-1},10);
    vehicleLamps(r,tug,{0,0,-1},13);
    w.finish();
}
static void wireDerby(Rig &r){
    Wiring w(r.lit,6000);
    for(double x:{-1.,1.})for(double z:{-1.,1.}){w.mast({x*15.25,-.4,z*15.25},6.4,{0,0,0});w.spill({x*8.2,.018,z*8.2},16,16,0xdfe8ff,.24);}
    // A lit rim: past it there is no roof.
    for(double s:{-1.,1.}){
        w.lamp({0,.045,s*14.52},{29.1,.03,.07},0xff5a2a);w.lamp({s*14.52,.045,0},{.07,.03,29.1},0xff5a2a);
        w.spill({0,.021,s*14.2},30,2.0,0xff4a20,.40);w.spill({s*14.2,.021,0},2.0,30,0xff4a20,.40);
    }
    for(int j=0;j<4;j++)for(int k=-1;k<=1;k++){
        double top=5+((j+2)*(k+4)*7)%16,a=j*M_PI_2;
        for(int m=0;m<7;m++)for(int col=-3;col<=3;col++){
            V p={17.*k+col*2.1,top-1-3.33*(m+.5),46.+2*k-4.115};
            w.window({p.x*cos(a)+p.z*sin(a),p.y,-p.x*sin(a)+p.z*cos(a)},1.36,2.4,a+M_PI);
        }
    }
    for(auto car:dodgems){
        auto n=node(car,nil,{},0);n.hidden=YES;[r.carried addObject:n];
        for(double s:{-1.,1.}){
            V eye=Dodgem::skin(s*.44,.36),tail=Dodgem::skin(M_PI,.10)+V{s*.20,0,.045};
            auto lens=oval(n,eye,{.129,.075,.064},0);lens.geometry.firstMaterial=shining(0xfff3d4);lens.eulerAngles=xyz({0,-s*.44,0});
            bulb(n,tail,{.14,.066,.03},0xff2a1c);halo(n,eye+V{s*.05,.02,-.12},.7,0xffe9bd,.5);
            glowPool(n,{s*.42,.032,-3.7},2.2,5.4,0xffedc4,.46);
        }
    }
    w.finish();
}
static void wireCourse(Rig &r){
    Wiring w(r.lit,7000);
    auto lie=[](SCNNode *n,V p){V up=Golf::normal(p);n.simdOrientation=simd_mul(simd_quaternion(F3{0,1,0},point(up)),simd_quaternion(float(-M_PI_2),F3{1,0,0}));};
    auto turf=[&](V p,double size,int tint,double strength){p=Links::surfaceAt(p);lie(glowPool(w.at(p),p+Golf::normal(p)*.06,size,size,tint,strength),p);};
    for(int i=0;i<Golf::pinCount;i++){
        auto n=node(Links::pins[i],nil,{},0);n.hidden=YES;[r.carried addObject:n];
        bulb(n,{0,3.12,0},{.15,.15,.15},0xffd873);halo(n,{0,3.12,0},1.5,0xffc24a,.55);
        bulb(n,{0,1.5,0},{.075,2.2,.075},0xffe6ae);
        turf(Golf::holes[i],8.4,0xffc878,.40);
    }
    for(auto board:Links::boards){
        auto n=node(board,nil,{},0);n.hidden=YES;[r.carried addObject:n];
        for(double s:{-1.,1.}){auto wash=glowPool(n,{0,1.45,s*.085},2.9,1.7,0xffdca8,.42);wash.eulerAngles=xyz({0,s>0?0:M_PI,0});}
        for(double x:{-.7,.7})bulb(n,{x,2.11,.16},{.22,.06,.14},0xfff0cc);
    }
    // The ground staff work the night shift in head torches, so a target on foot can be picked out from the far side of the green.
    for(int i=0;i<Golf::crowd;i++)if(auto hat=Golf::posts[i].staff?Links::caps[i]:nil){
        auto n=node(hat,nil,{},0);n.hidden=YES;[r.carried addObject:n];
        bulb(n,{.004,.735,.158},{.075,.05,.04},0xf2fbff);halo(n,{.004,.735,.20},1.15,0xcfeaff,.62);
        for(double x:{-.105,.105})bulb(n,{x,.72,.03},{.018,.022,.12},0xffc23a);
    }
    for(auto at:Golf::statues)turf(at,9,0xffb0a0,.34);
    static constexpr int washes[Golf::setCount]={0xffc27a,0x63c8e8,0xffd08a,0xff6a2a,0xff8ad0,0xffd796,0xffd796};
    for(int k=0;k<Golf::setCount;k++)turf(Golf::setBase(k),k<Golf::paidSets?13:5,washes[k],.40);
    // Flush studs: down both banks of the creek and along the path. Nothing here can be driven into.
    for(double x=-64;x<=64;x+=4)for(double s:{-1.,1.}){V p=Links::surfaceAt({x,0,Golf::creek(x)+s*5.4});w.lamp(p+V{0,.03,0},{.17,.05,.17},0x53d6ff);turf(p,1.7,0x38b4e4,.42);}
    for(double z=-62;z<=62;z+=6){double x=16*sin(z*.081)+12;for(double s:{-1.,1.}){V p=Links::surfaceAt({x+s*2.0,0,z});if(std::abs(p.z-Golf::creek(p.x))<6)continue;
        w.lamp(p+V{0,.03,0},{.15,.05,.15},0xffd796);turf(p,1.9,0xffb45c,.36);}}
    for(int i=0;i<8;i++){double a=i*M_PI_4+.39;V p={64*cos(a),0,64*sin(a)};p=Links::surfaceAt(p);w.mast(p,9.5,{0,0,0});}
    auto n=node(Links::car,nil,{},0);n.hidden=YES;[r.carried addObject:n];
    for(double s:{-1.,1.}){V eye={s*.42,.77,-1.225};auto lens=oval(n,eye,{.088,.063,.037},0);lens.geometry.firstMaterial=shining(0xfff3d4);lens.eulerAngles=xyz({.25,0,0});
        halo(n,eye+V{0,0,-.08},.8,0xffe9bd,.5);glowPool(n,{s*.42,.09,-5.6},3.0,8.2,0xffedc4,.46);
        bulb(n,{s*.40,.55,1.30},{.13,.07,.04},0xff2a1c);}
    w.finish();
}
static Rig &wired(Set s){
    auto &r=rig(s);auto scene=stageOf(s);if(r.scene==scene)return r;
    r=Rig{};r.scene=scene;auto stage=scene.rootNode;
    for(SCNNode *n in stage.childNodes)if(n.light){
        if(!r.key&&n.light.type==SCNLightTypeDirectional)r.key=n;
        if(!r.fill&&n.light.type==SCNLightTypeAmbient)r.fill=n;
    }
    assert(r.key&&r.fill);
    r.keyLevel=r.key.light.intensity;r.fillLevel=r.fill.light.intensity;r.keyTint=r.key.light.color;r.fillTint=r.fill.light.color;
    r.env=scene.lightingEnvironment.intensity;r.haze=scene.fogColor;r.from=scene.fogStartDistance;r.to=scene.fogEndDistance;
    r.carried=[NSMutableArray array];r.lit=node(stage,nil,{},0);r.lit.hidden=YES;
    auto day=s==Course?Links::dome:s==Derby?arenaSky:s==Avenue?skyline:s==Checkout?sky:distant;
    r.day=day;r.order=day.renderingOrder;r.deep=day.geometry.firstMaterial.writesToDepthBuffer;
    auto ball=[SCNSphere sphereWithRadius:((SCNSphere*)day.geometry).radius-1.5];auto paint=ball.firstMaterial;
    paint.lightingModelName=SCNLightingModelConstant;paint.doubleSided=YES;paint.writesToDepthBuffer=NO;
    static NSImage *desert,*suburb;
    if(s==Descent&&!desert)desert=starry(surface(@"Desert"),true,0xb07a4c);
    if((s==Delivery||s==Course)&&!suburb)suburb=starry(suburbSky(),false,0xd89a5c);
    paint.diffuse.contents=s==Descent?desert:s==Delivery||s==Course?suburb:city();
    r.dome=node(day,nil,{},0);r.dome.geometry=ball;r.dome.castsShadow=NO;r.dome.renderingOrder=-99;r.dome.hidden=YES;
    r.lamp=node(stage,nil,{},0);auto l=r.lamp.light=[SCNLight light];l.type=SCNLightTypeSpot;l.intensity=0;
    l.shadowMapSize=r.key.light.shadowMapSize;l.shadowRadius=3;l.shadowSampleCount=r.key.light.shadowSampleCount;l.shadowColor=[NSColor colorWithWhite:0 alpha:.72];
    l.zNear=1;l.zFar=s==Delivery?100:70;l.attenuationStartDistance=s==Delivery?34:16;l.attenuationEndDistance=s==Delivery?100:58;l.attenuationFalloffExponent=1;r.lamp.hidden=YES;
    // Painted scenery does not know the sun has gone.
    auto dim=[&](SCNMaterialProperty *p,double night){for(auto &d:r.dimmers)if(d.map==p)return;r.dimmers.push_back({p,p.intensity,night});};
    if(s==Avenue)dim(hills.geometry.firstMaterial.emission,.075);
    if(s==Course)dim(Links::horizon.geometry.firstMaterial.emission,.075);
    [stage enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){for(SCNMaterial *m in n.geometry.materials){
        if([m.emission.contents isKindOfClass:NSColor.class]&&[m.emission.contents isEqual:rgb(0x565451)])dim(m.emission,.12);
        if([m.selfIllumination.contents isKindOfClass:NSColor.class]&&([m.selfIllumination.contents isEqual:rgb(0x485e34)]||[m.selfIllumination.contents isEqual:rgb(0x343434)]))dim(m.selfIllumination,.16);
    }}];
    if(s==Checkout)wireCheckout(r);else if(s==Descent)wireDescent(r);else if(s==Delivery)wireDelivery(r);
    else if(s==Avenue)wireAvenue(r);else if(s==Derby)wireDerby(r);else wireCourse(r);
    return r;
}
static void apply(Rig &r,const Look &k,double n){
    if(!r.scene||r.level==n)return;
    r.level=n;auto mix=[&](double a,double b){return n<=0?a:a+(b-a)*n;};double low=4*n*(1-n);
    auto tint=[&](NSColor *a,int b,int dusk,double much){return n<=0?a:[[a blendedColorWithFraction:n ofColor:rgb(b)] blendedColorWithFraction:much*low ofColor:rgb(dusk)];};
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    auto key=r.key.light,fill=r.fill.light;bool after=n>=.5;
    key.intensity=mix(r.keyLevel,k.key);key.color=tint(r.keyTint,k.keyTint,0xff8a4a,.7);
    fill.intensity=mix(r.fillLevel,k.fill);fill.color=tint(r.fillTint,k.fillTint,0xb08a90,.3);
    if(key.castsShadow==after)key.castsShadow=!after;
    r.scene.lightingEnvironment.intensity=mix(r.env,k.env);
    r.scene.fogColor=tint(r.haze,k.fog,0x9a6a58,.45);r.scene.fogStartDistance=mix(r.from,k.near);r.scene.fogEndDistance=mix(r.to,k.far);
    // The night sky goes over the day one, so that one has to be laid down first in every set.
    r.day.renderingOrder=n>0?-100:r.order;r.day.geometry.firstMaterial.writesToDepthBuffer=n>0?NO:r.deep;
    r.dome.hidden=n<=0;r.dome.opacity=Game::ease(n);
    double glow=Game::ease((n-.1)/.6);
    r.lit.hidden=glow<=0;r.lit.opacity=glow;for(SCNNode *c in r.carried){c.hidden=glow<=0;c.opacity=glow;}
    r.lamp.hidden=glow<=0;auto l=r.lamp.light;l.intensity=k.lamp*glow;l.color=rgb(k.lampTint);l.spotInnerAngle=k.inner;l.spotOuterAngle=k.outer;
    if(l.castsShadow!=after)l.castsShadow=after;
    for(auto &d:r.dimmers)d.map.intensity=mix(d.day,d.night);
    [SCNTransaction commit];
}
static void follow(){
    if(level<=0)return;
    auto s=current();auto &r=rig(s);if(r.scene!=stageOf(s)||r.lamp.hidden)return;
    auto &k=looks[s];V f=unit(V{heading.x,0,heading.z}),side={-f.z,0,f.x};
    V at=subject,up={0,k.stand.y,0};
    // In flight the addresses below matter as much as the performer, so the lamp stays on the ground they cover.
    if(s==Delivery){at.y=std::min(at.y,1.);up.y=std::max(k.stand.y,subject.y+7-at.y);}
    r.lamp.position=xyz(at+side*k.stand.x+up-f*k.stand.z);
    [r.lamp lookAt:xyz(at+f*k.reach-V{0,.8,0})];
    // The banners glow in whatever colour they are flying.
    if(s==Descent)for(auto &gate:pennants)for(auto flag:gate){auto m=flag.geometry.firstMaterial;m.emission.contents=m.diffuse.contents;m.emission.intensity=.62*r.lit.opacity;}
}
// Builders copy the rooftop's sun and sky, so those have to be in daylight first.
static void rest(){apply(rigs[0],looks[Checkout],0);}
// Set the light for a new take from the clock on the call sheet.
static void shoot(){
    Schedule at;at.clock=life.plan.clock;level=Schedule::darkness(hourOverride>=0?hourOverride:at.hour());
    auto s=current();if(level<=0&&rig(s).scene!=stageOf(s))return;   // never wired, still as built
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    apply(wired(s),looks[s],level);follow();
    [SCNTransaction commit];
}
}
static void nightFollow(V at,V toward){
    Dark::subject=at;if(std::hypot(toward.x,toward.z)>.3)Dark::heading=toward;
    Dark::follow();
}
// The menu shows the sets as they look at this hour.
static bool lateCovers(){return Schedule::darkness(Dark::hourOverride>=0?Dark::hourOverride:life.plan.hour())>=.5;}
static double onAir(){return menu||town?0:Dark::level;}

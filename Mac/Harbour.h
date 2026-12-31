// The plank bridge over the creek, the boulders and the black ship under the cliffs, all from the original's course.
// What a cart or a body meets there is in Golf.h: spans, rocks, ship.
namespace Links {
// Sawn timber in one mesh: grain along the length, a colour for every piece.
struct Joiner {
    std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<float> c;std::vector<unsigned> tri;double seed=0;
    void quad(V a,V b,V d,V e,V n,int colour,double u0,double u1,double v0,double v1){
        unsigned f=unsigned(p.size());const V at[]={a,b,d,e};const double u[]={u0,u1,u1,u0},v[]={v0,v0,v1,v1};
        for(int i=0;i<4;i++){p.push_back(xyz(at[i]));q.push_back(xyz(n));uv.push_back(CGPointMake(u[i],v[i]));for(int s:{16,8,0})c.push_back(std::pow(float(colour>>s&255)/255.f,2.2f));c.push_back(1);}
        tri.insert(tri.end(),{f,f+1,f+2,f,f+2,f+3});
    }
    // From a to b, `wide` across and `high` along up.
    void beam(V a,V b,double wide,double high,V up,int colour){
        V d=unit(b-a);up=unit(up-d*dot(up,d));V side{d.y*up.z-d.z*up.y,d.z*up.x-d.x*up.z,d.x*up.y-d.y*up.x};side=side*(wide/2);V top=up*(high/2);
        seed+=.37;const double l=(b-a).len()/1.7,u=std::fmod(seed,1.);
        for(double s:{-1.,1.}){
            quad(a+side*s-top,b+side*s-top,b+side*s+top,a+side*s+top,unit(side)*s,colour,u,u+l,seed,seed+high/.5);
            quad(a+top*s-side,b+top*s-side,b+top*s+side,a+top*s+side,up*s,colour,u,u+l,seed,seed+wide/.5);
            V e=s<0?a:b;quad(e-side-top,e+side-top,e+side+top,e-side+top,d*s,colour,u,u+.1,seed,seed+.1);
        }
    }
    SCNNode *built(SCNNode *root){
        auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],groundTint(c)] elements:@[el]];
        // Pale grain, so that the colour of each piece decides.
        static NSImage *grain=drawn(512,128,^{wash(0,0,512,128,0xe4e0da);unsigned s=17;for(int i=0;i<420;i++){s=s*1664525u+1013904223u;wash((s>>8)%512,(s>>18)%128,40+(s>>4)%150,1,i%4==0?0x8f877d:i%3?0xc3bbb0:0xf6f3ee);}});
        auto m=tiled(grain,1,1);m.lightingModelName=SCNLightingModelLambert;m.diffuse.maxAnisotropy=8;g.firstMaterial=m;auto n=[SCNNode nodeWithGeometry:g];[root addChildNode:n];return n;
    }
};
// Where the paths meet the planks.
static V landing(int way){return Golf::bridgeWorld({0,0,way*Golf::bridgeLong});}
static void footbridge(SCNNode *root){
    Joiner w;const double top=Golf::bridgeTop,half=Golf::bridgeLong;auto at=[](double x,double y,double z){return Golf::bridgeWorld({x,y,z});};
    static constexpr int tones[]={0x927868,0x755f54,0xa08a7a,0x64503f,0x8a7468,0xa99684,0x6e5a50};constexpr int boards=49;
    for(int i=0;i<boards;i++){
        double z=-half+(i+.5)*2*half/boards,sag=.012*std::abs(std::sin(i*7.3)),out=.05*std::sin(i*3.1),skew=.012*std::sin(i*5.7);
        w.beam(at(-Golf::bridgeWide+out,top-.03-sag,z-skew),at(Golf::bridgeWide+out*.6,top-.03-sag*.4,z+skew),2*half/boards-.016,.06,{0,1,0},tones[(i*5+i/3)%7]);
    }
    for(double x:{-1.42,0.,1.42})w.beam(at(x,top-.19,-half-.15),at(x,top-.19,half+.15),.15,.25,{0,1,0},x==0?0x4a3b32:0x6a564a);
    for(double z:{-2.7,0.,2.7}){
        for(double x:{-1.3,1.3})w.beam(at(x*1.08,-.55,z),at(x,top-.30,z),.19,.19,{0,0,1},0x57473c);
        w.beam(at(-1.62,top-.38,z),at(1.62,top-.38,z),.14,.18,{0,1,0},0x5f4d41);w.beam(at(-1.3,-.12,z+.11),at(1.3,top-.46,z+.11),.05,.12,{0,1,0},0x6f5b4d);
    }
    w.built(root);
}
// A boulder within a few centimetres of the half ellipsoid the physics has, its top worn flat.
static void boulder(SCNNode *root,const Golf::Rock &k,SCNMaterial *m,double flat,double tile,int seed){
    constexpr int around=48,down=22;std::vector<V> at;std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<unsigned> tri;V base=Golf::rockBase(k);
    auto spot=[&](double a,double t){
        double f=t*2.75,n=.45*std::sin(3*a+4*t+seed)+.3*std::sin(5*a-7*t+seed*2)+.25*std::sin(9*a+11*t),r=1+.030*n*std::min(1.,t*4)-.025*std::max(0.,std::sin(f*7+.7*std::sin(2*a+seed)));
        double y=std::cos(f);if(y>flat)y=flat+(y-flat)*.22;
        // A square shoulder where the flat top ends.
        double s=std::pow(std::max(0.,std::sin(f)),.90);return base+V{k.hx*r*s*std::cos(a),k.hy*y*(1+.02*n),k.hz*r*s*std::sin(a)};
    };
    for(int j=0;j<=down;j++)for(int i=0;i<=around;i++){
        double a=i*2*M_PI/around,t=double(j)/down;V c=spot(a,t),x=spot(a+.03,t)-spot(a-.03,t),y=spot(a,std::min(1.,t+.02))-spot(a,std::max(.004,t-.02)),n{y.y*x.z-y.z*x.y,y.z*x.x-y.x*x.z,y.x*x.y-y.y*x.x};
        n=j?unit(n):V{0,1,0};if(dot(n,c-base)<0)n=n*-1;
        p.push_back(xyz(c));q.push_back(xyz(n));double round=std::max(1.,std::round(2*M_PI*std::max(k.hx,k.hz)/tile))*i/around,fall=t*2.75*std::max(k.hy,k.hx)/tile;uv.push_back(CGPointMake(round,fall));
        if(i&&j){unsigned e=unsigned(p.size()-1),b=e-around-1;tri.insert(tri.end(),{b-1,b,e,b-1,e,e-1});}
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
    g.firstMaterial=m;[root addChildNode:[SCNNode nodeWithGeometry:g]];
}
static void outcrops(SCNNode *root){
    // Weathered granite for the pair on the grass: grey, finely speckled, stained where the rain runs off.
    static NSImage *speckle=drawn(512,512,^{
        wash(0,0,512,512,0x918d8b);unsigned s=29;auto next=[&s](int n){s=s*1664525u+1013904223u;return int((s>>12)%unsigned(n));};
        for(int i=0;i<150;i++){double r=20+next(70),x=next(512),y=next(512);int c=i%3==0?0x6f6b69:i%3==1?0xa9a5a1:0x837c76;for(int a:{-512,0,512})for(int b:{-512,0,512})if(x+a>-90&&x+a<602&&y+b>-90&&y+b<602){[[rgb(c) colorWithAlphaComponent:.13] setFill];for(double q:{1.,.75,.5})[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x+a-r*q,y+b-r*q*.6,2*r*q,1.2*r*q)] fill];}}
        for(int i=0;i<9000;i++)overlay(next(512),next(512),1+next(3),1+next(2),i%3?0x4c4846:0xe0dcd6,.34);
    });
    auto grey=tiled(speckle,1,1);grey.lightingModelName=SCNLightingModelLambert;grey.diffuse.maxAnisotropy=8;
    boulder(root,Golf::rocks[0],grey,.66,2.6,1);boulder(root,Golf::rocks[1],grey,.70,2.6,4);
    // The two at the foot of the cliffs: worn sandstone, wide and sunk into the slope.
    auto tan=tiled(speckle,1,1);tan.multiply.contents=rgb(0xe0b27c);
    boulder(root,Golf::rocks[2],tan,.80,3.4,2);boulder(root,Golf::rocks[3],tan,.76,3.4,7);
}
static SCNNode *colours;
// A point of the ship: u from bow to stern, metres above the keel line, metres toward the course.
static V aboard(double u,double y,double z){return Golf::ship*1.+V{u*Golf::shipLong,Golf::shipBase()+y,z};}
static void blackShip(SCNNode *root){
    auto all=node(root,nil,{},0);Joiner w;constexpr int strakes=11;
    // Black oak in strakes, a worn band at the gun deck and another under the rail.
    static constexpr int tones[strakes]={0x2a211c,0x2f2620,0x261e1a,0x332822,0x2a211d,0x5a4030,0x2c231e,0x30261f,0x261d19,0x6a4c34,0x2b211b};
    auto side=[](double u,double t,double s){double h=Golf::rail(u)*t,rake=u<-.55?-.75*std::pow((-u-.55)/.45,2)*t:0;return aboard(u,h,s*Golf::shipBeam*Golf::hull(u)*(.50+.50*std::sin(std::min(1.,t*1.25)*M_PI_2)-.05*std::max(0.,t-.8)*5))+V{rake,0,0};};
    std::vector<double> at;for(int i=0;i<=30;i++)at.push_back(-1+1.52*i/30);at.push_back(.5201);for(int i=1;i<=9;i++)at.push_back(.52+.48*i/9);
    for(size_t i=1;i<at.size();i++){
        const double a=at[i-1],b=at[i];
        for(double s:{-1.,1.}){
            if(b-a>.001)for(int k=0;k<strakes;k++){
                double t=double(k)/strakes,e=double(k+1)/strakes;V x=side(b,t,s)-side(a,t,s),y=side(a,e,s)-side(a,t,s),n=unit({x.y*y.z-x.z*y.y,x.z*y.x-x.x*y.z,x.x*y.y-x.y*y.x});if(n.z*s<0)n=n*-1;
                w.quad(side(a,t,s),side(b,t,s),side(b,e,s),side(a,e,s),n,tones[k],a*4,b*4,k*.31,k*.31+.25);
            }
        }
        // Deck planks, and the bulkhead where the quarterdeck steps up.
        w.quad(side(a,1,-1),side(b,1,-1),side(b,1,1),side(a,1,1),b-a>.001?V{0,1,0}:V{-1,0,0},b-a>.001?0x6d5a48:0x3a2c22,a*4,b*4,0,7);
        for(double s:{-1.,1.})if(b-a>.001&&a>-.97){V up{0,.52,0};w.beam(side(a,1,s)+up,side(b,1,s)+up,.09,.07,{0,1,0},0x4b382a);if(i%2)w.beam(side(a,1,s),side(a,1,s)+up,.06,.06,{1,0,0},0x3a2b21);}
    }
    for(int k=0;k<strakes;k++){double t=double(k)/strakes,e=double(k+1)/strakes;w.quad(side(1,t,-1),side(1,t,1),side(1,e,1),side(1,e,-1),{1,0,0},tones[k],0,2,k*.31,k*.31+.25);}
    // Keel, stem and rudder post.
    w.beam(side(-1,0,1),side(-1,1,1)+V{-.05,.35,0},.20,.26,{1,0,0},0x211915);w.beam(aboard(1.01,0,0),aboard(1.01,4,0),.18,.22,{1,0,0},0x211915);
    // Gun ports, lids up, the insides painted red.
    for(int k=0;k<5;k++)for(double s:{-1.,1.}){
        V c=side(-.52+k*.23,.58,s);w.beam(c+V{-.24,0,s*.0},c+V{.24,0,0},.10,.46,{0,1,0},0x0c0908);
        w.beam(c+V{-.26,.33,s*.17},c+V{.26,.33,s*.17},.34,.045,{0,1,-s*.45},0x7c1f1a);
        w.beam(c+V{0,-.02,-s*.1},c+V{0,.02,s*.42},.17,.17,{0,1,0},0x1b1a1c);
    }
    // Lit windows down the side of the captain's cabin, in worn gilt frames.
    for(int k=0;k<3;k++)for(double s:{-1.,1.}){V c=side(.64+k*.12,.80,s);w.beam(c-V{.29,0,0},c+V{.29,0,0},.10,.66,{0,1,0},0x9a7434);w.beam(c-V{.21,0,0}+V{0,0,s*.02},c+V{.21,0,0}+V{0,0,s*.02},.10,.50,{0,1,0},0xe0b060);w.beam(c-V{.015,0,0}+V{0,0,s*.03},c+V{.015,0,0}+V{0,0,s*.03},.10,.50,{0,1,0},0x3a2a1c);}
    w.beam(side(.53,1,1)+V{0,.04,.05},side(1,1,1)+V{.25,.04,.05},.16,.16,{0,1,0},0xa9814e);
    Painted m;constexpr int tar=0x17120f,gold=0xd09a34,shade=0x9c6c1e;
    // The mast with its bare yards, a lookout's tub, the bowsprit, and what is left of the rigging.
    const double u=Golf::mastAt,H=Golf::mastHigh;V foot=aboard(u,2,0),head=aboard(u,H,0);
    m.tube(foot,aboard(u,7.4,0),.25,.20,tar,12);m.tube(aboard(u,7.2,0),head,.15,.075,tar,10);
    auto yard=[&](double y,double l,double yaw,double tilt){V d=unit(V{std::cos(yaw),tilt,std::sin(yaw)})*(l/2),c=aboard(u,y,0)+V{0,0,.22};m.tube(c,c+d,.115,.055,tar,8);m.tube(c,c-d,.115,.055,tar,8);
        // The sail furled along it, in rags.
        for(int k=-3;k<4;k++){V e=c+d*(k/3.6)-V{0,.15,0};m.dome(e,{0,-1,0},.17,.16+.05*std::sin(k*2.+y),0x4b463e,0x37332d);}};
    yard(8.3,7.0,.30,.05);yard(11.0,5.0,.36,.10);
    m.tube(aboard(u,7.05,0),aboard(u,7.85,0),.50,.62,0x2c221c,14);m.dome(aboard(u,7.05,0),{0,-1,0},.50,.06,0x221a16,0x2c221c);
    V nose=side(-.98,1,1);nose.z=Golf::ship.z;V tip=nose+V{-4.3,1.75,0};m.tube(nose+V{1.2,-.3,0},tip,.17,.07,tar,9);
    auto line=[&](V a,V b,double r=.018){m.tube(a,b,r,r,0x2a241e,4);};
    line(aboard(u,12.6,0),tip);line(aboard(u,8.0,0),nose+V{-1.4,.7,0});line(aboard(u,12.6,0),aboard(.97,4.6,0));
    for(double s:{-1.,1.}){
        V hold=aboard(u,7.1,s*.2);V feet[4];for(int k=0;k<4;k++){feet[k]=side(u-.02+.055*k,1,s)+V{0,.1,0};line(feet[k],hold,.02);}
        for(int j=1;j<11;j++){double t=j/12.;if(s>0&&(j==4||j==8))continue;line(feet[0]+(hold-feet[0])*t,feet[3]+(hold-feet[3])*t,.012);}   // two rungs gone on the side people see
    }
    // The gilded figure leaning out over the stern, as in the original.
    {
        V b=aboard(1.0,4.2,0);w.beam(b+V{-.5,.0,0},b+V{.95,.32,0},1.5,.16,{0,1,0},0xc09a78);
        V last=b+V{.25,.35,0};const V bend[]={{.62,.75,0},{.80,1.25,0},{.72,1.75,0},{.98,2.2,0},{1.35,2.3,0},{1.42,2.0,0}};double r=.27;
        for(V k:bend){V e=b+k;m.tube(last,e,r,r*.86,gold,10);m.dome(e,unit(e-last),r*.88,r*.5,gold,shade);last=e;r*=.84;}
        for(double s:{-1.,1.})for(int k=0;k<5;k++){V a=b+V{.72,1.15+.10*k,s*.12};m.blade(a,V{-.55-.12*k,.32+.14*k,s*(.55-.06*k)},V{0,.10,s*.05},{1,0,0},shade,gold);}
    }
    // Stern lantern.
    m.tube(aboard(.93,4.2,.9),aboard(.93,5.2,.9),.035,.03,tar,6);m.tube(aboard(.93,5.2,.9),aboard(.93,5.62,.9),.13,.17,0xe8c06a,8);m.dome(aboard(.93,5.62,.9),{0,1,0},.20,.18,gold,shade);
    w.built(all);auto rig=[SCNNode nodeWithGeometry:m.made()];[all addChildNode:rig];
    // The board lies along the quarter: turned with the taper, leant with the tumblehome.
    V plate=side(.76,.55,1),fore=side(.57,.55,1),aft=side(.95,.55,1),low=side(.76,.48,1),high=side(.76,.62,1);
    auto name=node(all,[SCNPlane planeWithWidth:3.1 height:.50],plate+V{0,0,.16},white);name.eulerAngles=xyz({std::atan2(high.z-low.z,high.y-low.y),-std::atan2(aft.z-fore.z,aft.x-fore.x),0});
    name.geometry.firstMaterial.diffuse.contents=drawn(744,120,^{wash(0,0,744,120,0x18110e);wash(0,0,744,9,0xb58a3c);wash(0,111,744,9,0xb58a3c);wash(0,0,9,120,0xb58a3c);wash(735,0,9,120,0xb58a3c);print(@"THE DEDUCTIBLE",372,14,82,0xd9ab4e);});
    colours=node(all,nil,head,0);auto cloth=node(colours,[SCNPlane planeWithWidth:1.7 height:1.05],{.87,-.62,0},white);auto f=cloth.geometry.firstMaterial;f.doubleSided=YES;f.lightingModelName=SCNLightingModelLambert;
    f.diffuse.contents=drawn(340,210,^{
        NSBezierPath *rag=[NSBezierPath bezierPath];[rag moveToPoint:{0,0}];const NSPoint edge[]={{318,6},{292,34},{338,58},{300,88},{326,120},{286,146},{316,176},{280,206},{0,210}};for(auto q:edge)[rag lineToPoint:q];[rag closePath];[rgb(0x14110f) setFill];[rag fill];
        [rgb(0xe9e2d0) setFill];[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(104,40,84,78)] fill];[[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(122,98,48,40) xRadius:9 yRadius:9] fill];
        [rgb(0x14110f) setFill];for(double x:{118.,152.})[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x,70,23,25)] fill];for(int k=0;k<3;k++)NSRectFill(NSMakeRect(132+k*12,118,3,20));
        [rgb(0xe9e2d0) setStroke];for(int s:{0,1}){auto bone=[NSBezierPath bezierPath];bone.lineWidth=13;bone.lineCapStyle=NSLineCapStyleRound;[bone moveToPoint:{76,double(s?148:182)}];[bone lineToPoint:{216,double(s?182:148)}];[bone stroke];}
    });
    veil(all);
}
}

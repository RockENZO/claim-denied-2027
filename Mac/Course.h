// What the original's course has besides grass: the paved first tee with its long-grass hedges, planters, bench and notice,
// a shingled pyramid, a volcano with a gorilla, a pink elephant, and cliffs, a windmill and huts behind the trees.
// Physics for whatever breaks is in Golf::sets. Pieces that come to rest lie with their z axis up.
namespace Links {
struct Clump {V at;double yaw,size;SCNNode *n;double flat=1.25;bool bent=false;};
static std::vector<Clump> clumps;
static SCNNode *sails,*lava;static NSArray<SCNMaterial*> *wire;static SCNMaterial *molten;
static std::vector<SCNNode*> smoke;
static SCNMaterial *plain(int colour,double rough=.8){
    auto m=[SCNMaterial material];m.lightingModelName=SCNLightingModelPhysicallyBased;m.diffuse.contents=rgb(colour);m.roughness.contents=@(rough);m.metalness.contents=@0;return m;
}
static SCNMaterial *shingles(double x,double y){
    static NSImage *sheet=drawn(512,512,^{
        wash(0,0,512,512,0x55575a);unsigned seed=7;
        for(int r=0;r<16;r++)for(int k=-1;k<8;k++){
            seed=seed*1664525u+1013904223u;int tone[]={0x9b9b98,0x8c8d8c,0xa8a7a2,0x7f8182,0x96938c};
            double at=k*64+(r%2)*32;wash(at+1.5,r*32+2,61,29,tone[(seed>>12)%5]);
            for(int s=0;s<5;s++){seed=seed*1664525u+1013904223u;wash(at+3+(seed>>9)%54,r*32+4+(seed>>20)%24,5,1,(seed>>3)%2?0x7d7e7e:0xb0aea8);}
            wash(at+1.5,r*32+28,61,3,0x6b6c6d);
        }
    });
    auto m=tiled(sheet,x,y);m.lightingModelName=SCNLightingModelBlinn;return m;
}
static SCNMaterial *timber(){
    static SCNMaterial *m;if(m)return m;
    static NSImage *grain=drawn(256,64,^{wash(0,0,256,64,0xa8998a);unsigned seed=3;for(int i=0;i<90;i++){seed=seed*1664525u+1013904223u;wash((seed>>8)%256,(seed>>18)%64,30+(seed>>4)%70,1,i%3?0x8d7e70:0xbdb0a2);}});
    m=[SCNMaterial material];m.diffuse.contents=grain;m.lightingModelName=SCNLightingModelBlinn;return m;
}
// A strip laid on the turf along a line, from `l` to `r` metres right of it. crown lifts the middle, for a kerb.
static SCNNode *strip(SCNNode *root,const std::vector<V> &line,double l,double r,double lift,double crown,SCNMaterial *m,double tile){
    std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<unsigned> tri;const int across=std::max(4,int((r-l)/.28));double run=0;
    for(size_t i=0;i<line.size();i++){
        V d=unit(line[std::min(i+1,line.size()-1)]-line[i?i-1:0]),right{-d.z,0,d.x};if(i)run+=(line[i]-line[i-1]).len();
        for(int k=0;k<=across;k++){
            double u=double(k)/across,x=l+(r-l)*u;V at=line[i]+right*x;at.y=Golf::height(at)+lift+crown*std::sqrt(std::max(0.,1-std::pow(2*u-1,4)));
            V up=Golf::normal(at);if(crown>0)up=unit(up+right*std::pow(2*u-1,3));p.push_back(xyz(at));q.push_back(xyz(up));uv.push_back(CGPointMake(x/tile,run/tile));
            if(i&&k){unsigned a=unsigned(p.size()-1),b=a-across-1;tri.insert(tri.end(),{b-1,b,a,b-1,a,a-1});}
        }
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
    g.firstMaterial=m;auto n=[SCNNode nodeWithGeometry:g];n.castsShadow=NO;[root addChildNode:n];return n;
}
static std::vector<V> curve(const std::vector<V> &pts,double step=.3){
    std::vector<V> out;auto at=[&](int i){return pts[std::clamp(i,0,int(pts.size())-1)];};
    for(int i=0;i+1<int(pts.size());i++){
        V a=at(i-1),b=at(i),c=at(i+1),d=at(i+2);int n=std::max(1,int((c-b).len()/step));
        for(int k=0;k<n;k++){double t=double(k)/n;out.push_back((b*2+(c-a)*t+(a*2-b*5+c*4-d)*(t*t)+(b*3-a-c*3+d)*(t*t*t))*.5);}
    }
    out.push_back(pts.back());return out;
}
// Long grass in a tuft: dark at the root, yellow-green at the tips.
static SCNGeometry *tuft(int seed,bool flowers=false){
    Painted m;
    for(int i=0;i<150;i++){
        double a=i*2.39996+seed,r=.34*std::sqrt((i+.5)/150),h=.52+.24*std::sin(i*5.3+seed)-.5*r;V out{std::cos(a),0,std::sin(a)};
        if(flowers)h*=.55;
        V along=V{out.x*(.12+r*.55),h,out.z*(.12+r*.55)},side{-out.z*.021,0,out.x*.021};
        m.blade(out*r,along,side,unit(out+V{0,.6,0}),0x46662a,i%4==0?0xb4c558:i%2?0x93b03f:0x7ea03a);
        if(flowers&&i%4==0)m.dome(out*r+along*1.02,V{0,1,0},.035,.02,0xf5f3e8,0xe9e6d4);
    }
    return m.made();
}
static void placard(SCNNode *parent,V at,double yaw,double w,NSString *big,NSString *small){
    auto n=node(parent,nil,at,0);n.eulerAngles=xyz({0,yaw,0});
    for(double s:{-1.,1.})box(n,{s*w*.38,-.45,-.03},{.07,1.1,.07},0x875535);
    auto board=box(n,{0,.2,0},{w,w*.36,.06},0x2b2325,.02);
    auto face=node(board,[SCNPlane planeWithWidth:w-.06 height:w*.36-.06],{0,0,.034},white);
    face.geometry.firstMaterial.diffuse.contents=drawn(560,200,^{wash(0,0,560,200,0xf4e6c4);print(big,280,small?14:44,78,0x231e1d);if(small)print(small,280,116,52,0xbe1c30);});
}
static SCNNode *gorilla(SCNNode *parent,V at){
    constexpr int fur=0x1d1a1a,skinTone=0x4b403c;auto n=node(parent,nil,at,0);
    oval(n,{0,.05,0},{.50,.56,.38},fur);oval(n,{0,.42,.02},{.58,.36,.40},fur);oval(n,{0,.30,.27},{.34,.30,.16},0x37302e);
    oval(n,{0,.86,.10},{.25,.29,.27},fur);oval(n,{0,.79,.30},{.17,.14,.13},skinTone);oval(n,{0,.96,.28},{.19,.055,.08},fur);
    for(double s:{-1.,1.}){
        oval(n,{s*.075,.90,.335},{.03,.028,.02},0xf2d23c);oval(n,{s*.04,.80,.425},{.02,.014,.01},0x0d0b0b);oval(n,{s*.24,.86,.08},{.05,.07,.04},skinTone);
        pipe3(n,{s*.50,.50,.02},{s*.92,.72,.08},.165,fur);oval(n,{s*.92,.72,.08},{.17,.17,.17},fur);pipe3(n,{s*.92,.72,.08},{s*.86,1.24,.12},.135,fur);oval(n,{s*.86,1.32,.13},{.15,.17,.14},skinTone);
        pipe3(n,{s*.24,-.25,.02},{s*.36,-.78,.10},.19,fur);oval(n,{s*.38,-.84,.18},{.17,.10,.27},skinTone);
    }
    box(n,{0,.725,.405},{.17,.05,.03},0xf3ead2,.01);
    return n;
}
constexpr int pink=0xc65f9f,pinkDeep=0x9c437c,ivory=0xe9dfbe;
// Head, ears, trunk and tusks, nose along +z.
static SCNNode *elephantHead(SCNNode *parent,V at,bool ears){
    auto n=node(parent,nil,at,0);auto skinned=[&](V p,V r,int c=pink){auto o=oval(n,p,r,c);o.geometry.firstMaterial=plain(c,.55);return o;};
    skinned({0,0,0},{.52,.62,.56});skinned({0,.30,-.05},{.42,.38,.42});skinned({0,-.12,.36},{.30,.38,.32});
    V last{0,-.20,.58};const V bend[]={{0,-.55,.80},{0,-.95,.86},{0,-1.32,.80},{0,-1.60,.86},{0,-1.72,1.02}};double r=.215;
    for(V p:bend){double next=r*.84;for(int k=0;k<4;k++){double t=k/4.;V c=last+(p-last)*t;double w=r+(next-r)*t;auto o=skinned(c,{w,w*.80,w},k%2?pink:0xb9558f);o.eulerAngles=xyz({std::atan2(p.z-last.z,last.y-p.y)*-1,0,0});}last=p;r=next;}
    skinned(last,{r,r,r},pinkDeep);
    for(double s:{-1.,1.}){
        auto tusk=[&](V a,V b,double q,double w){auto c=node(n,[SCNCone coneWithTopRadius:w bottomRadius:q height:(b-a).len()],{},ivory);aim(c,a,b);};
        tusk({s*.24,-.28,.52},{s*.33,-.68,.82},.085,.062);tusk({s*.33,-.68,.82},{s*.27,-.78,1.20},.062,.012);oval(n,{s*.33,-.68,.82},{.063,.063,.063},ivory);
        oval(n,{s*.415,.10,.37},{.05,.075,.06},0xf3ead8);oval(n,{s*.44,.10,.40},{.03,.045,.035},0x120d10);
        auto lid=skinned({s*.41,.175,.37},{.075,.04,.085},pinkDeep);lid.eulerAngles=xyz({0,0,-s*.35});
        if(ears){auto ear=skinned({s*.78,.05,-.12},{.46,.62,.055});ear.eulerAngles=xyz({0,s*.42,s*-.10});auto in=skinned({s*.79,.03,-.085},{.36,.50,.045},pinkDeep);in.eulerAngles=ear.eulerAngles;}
    }
    return n;
}
static void elephantLeg(SCNNode *n,V top,double length){
    auto leg=node(n,[SCNCone coneWithTopRadius:.32 bottomRadius:.25 height:length],top-V{0,length/2,0},pink);leg.geometry.firstMaterial=plain(pink,.55);
    for(int k=-1;k<2;k++)oval(n,top+V{k*.12,-length+.07,.21-.03*std::abs(k)},{.06,.06,.04},ivory);
}
// Noise that wraps round the cone, so the seam does not show.
static double rubble(double a,double t){return .55*std::sin(3*a+5*t)+.45*std::sin(7*a-9*t+1)+.35*std::sin(13*a+17*t+2);}
static V slope(double a,double t){
    auto &b=Golf::sets[Golf::Volcano];double high=2*b.hy,c=std::cos(a),s=std::sin(a);
    // Between a circle and a square, to sit close to the box the physics uses.
    double square=std::pow(std::pow(std::abs(c),4)+std::pow(std::abs(s),4),-.25),reach=b.hx*(1-b.taper*t)*(1-.18*std::sin(M_PI*t));
    reach*=square*(1+.045*rubble(a,t)*(1-.4*t));return {s*reach,high*t+.10*rubble(a+1,t)*t,c*reach};
}
static SCNNode *cone(SCNNode *parent,double from,double to,double a0,double a1,double off,int around,int rows,SCNMaterial *m,double u,double v){
    std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<unsigned> tri;
    for(int j=0;j<=rows;j++)for(int k=0;k<=around;k++){
        double t=from+(to-from)*j/rows,a=a0+(a1-a0)*k/around;V at=slope(a,t),x=slope(a+.02,t)-slope(a-.02,t),y=slope(a,t+.01)-slope(a,t-.01);
        V n=unit({y.y*x.z-y.z*x.y,y.z*x.x-y.x*x.z,y.x*x.y-y.y*x.x});if(dot(n,{at.x,0,at.z})<0)n=n*-1;
        p.push_back(xyz(at+n*off));q.push_back(xyz(n));uv.push_back(CGPointMake(u*k/around,v*(1-double(j)/rows)));
        if(j&&k){unsigned i=unsigned(p.size()-1),b=i-around-1;tri.insert(tri.end(),{b-1,b,i,b-1,i,i-1});}
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
    m.doubleSided=YES;g.firstMaterial=m;auto n=[SCNNode nodeWithGeometry:g];[parent addChildNode:n];return n;
}
static SCNShape *cutout(std::initializer_list<NSPoint> pts,double thick,SCNMaterial *m){
    auto path=[NSBezierPath bezierPath];bool first=true;for(auto q:pts){if(first)[path moveToPoint:q];else [path lineToPoint:q];first=false;}[path closePath];
    auto s=[SCNShape shapeWithPath:path extrusionDepth:thick];s.materials=@[m,m,plain(0x3b3734)];return s;
}
static SCNNode *standing(SCNNode *root,int k){auto n=setNodes[k]=node(root,nil,Golf::setBase(k),0);n.eulerAngles=xyz({0,-Golf::sets[k].yaw,0});return n;}
static SCNNode *piece(SCNNode *root,int k,int j){auto n=blockNodes[k][j]=node(root,nil,{},0);n.hidden=YES;return n;}
static void firstTee(SCNNode *root){
    static NSImage *slabs=drawn(512,512,^{wash(0,0,512,512,0xe2ddd0);[surface(@"Slab") drawInRect:NSMakeRect(0,0,512,512) fromRect:NSZeroRect operation:NSCompositingOperationMultiply fraction:.35];
        for(int k:{0,1}){wash(k*256,0,3,512,0xa39e92);wash(0,k*256,512,3,0xa39e92);}});
    auto stone=[&](int tint){auto m=tiled(slabs,1,1,tint);m.lightingModelName=SCNLightingModelBlinn;return m;};
    auto lawn=tiled(vergeTexture(),1,1,0xffffff);lawn.multiply.contents=rgb(0xe6ff9a);lawn.selfIllumination.contents=rgb(0x343434);
    // The pad, a bright mown path from it down to the first green, and a low kerb either side.
    std::vector<V> pad;for(double z=44;z>=37.4;z-=.3)pad.push_back({.3,0,z});
    strip(root,pad,-3.7,3.9,.010,0,stone(0xfffaf0),1.9);
    auto path=curve({{.3,0,42.6},{.3,0,39},{.2,0,36},{.9,0,33},{3.2,0,30.3},{6.2,0,28.3},{8.2,0,26.6}});
    strip(root,path,-1.45,1.45,.018,0,lawn,2.6);
    std::vector<V> lower(path.begin()+17,path.end());
    for(double s:{-1.,1.})strip(root,lower,s*1.62-.17,s*1.62+.17,.004,.05,stone(0xf6eee0),1.9);
    // Hedges of long grass down both sides, leaning away from a cart that brushes them.
    SCNGeometry *grass[3]={tuft(0),tuft(2),tuft(5)};clumps.clear();int seed=0;
    auto plant=[&](V at,double size){seed++;at=surfaceAt(at);double yaw=seed*2.1;auto n=node(root,nil,at,0);n.geometry=grass[seed%3];n.scale=xyz({size,size,size});n.eulerAngles=xyz({0,yaw,0});clumps.push_back({at,yaw,size,n});};
    for(double s:{-1.,1.})for(double z=37.2;z<44.2;z+=.38)plant({.3+s*4.15+.09*std::sin(z*7),0,z},(s>0?.66+.03*std::max(0.,z-40):1.0)+.13*std::sin(z*5+s));
    for(int i=0;i<26;i++){size_t k=24+i*2;if(k>=path.size())break;V d=unit(path[std::min(k+1,path.size()-1)]-path[k]);plant(path[k]+V{-d.z,0,d.x}*((i%2?1:-1)*(2.35+.2*std::sin(i*3.))),.62+.12*std::sin(i*2.));}
    // Stone planters with white flowers where the pad ends.
    auto bloom=tuft(9,true);
    for(double s:{-1.,1.}){
        auto n=node(root,nil,surfaceAt(Golf::planters[s>0]),0);
        for(double e:{-1.,1.}){box(n,{e*.50,.06,0},{.14,.22,1.5},0xc3bbae,.02);box(n,{0,.06,e*.72},{1.0,.22,.14},0xc3bbae,.02);}
        box(n,{0,.02,0},{.9,.16,1.35},0x4b3a2a);
        // The flowers go down under the wheels like the hedges, and further.
        for(int i=0;i<6;i++){V q{(i%2?.22:-.22),.09,-.45+.45*(i/2)};auto c=node(n,nil,q,0);c.geometry=bloom;c.eulerAngles=xyz({0,i*1.3,0});c.scale=xyz({.8,.95,.8});clumps.push_back({surfaceAt(Golf::planters[s>0])+q,i*1.3,1,c,1.42});}
    }
    // The bench: three weathered slats on two trestles.
    {
        auto wood=timber();auto n=standing(root,Golf::Bench);auto part=[&](SCNNode *to,V p,V s){auto b=box(to,p,s,0,.012);b.geometry.firstMaterial=wood;};
        for(int k=-1;k<2;k++)part(n,{0,.44,k*.135},{1.6,.045,.115});
        for(double s:{-1.,1.}){part(n,{s*.62,.395,0},{.07,.05,.40});for(double e:{-1.,1.})part(n,{s*.62,.18,e*.15},{.065,.44,.065});}
        for(int j=0;j<Golf::blockCount;j++){auto b=piece(root,Golf::Bench,j);if(j<3)part(b,{},{1.45-.3*j,.115,.045});else if(j<7)part(b,{},{.065,.44,.065});else part(b,{},{.30,.07,.03});}
        // The notice: a slanted lectern on one thick post.
        auto t=standing(root,Golf::Notice);pipe3(t,{0,0,0},{0,1.0,0},.055,0xa98263);
        auto top=node(t,nil,{0,1.06,0},0);top.eulerAngles=xyz({.62,0,0});auto lid=box(top,{},{.62,.05,.40},0,.01);lid.geometry.firstMaterial=wood;
        auto card=node(top,[SCNPlane planeWithWidth:.54 height:.33],{0,.027,0},white);card.eulerAngles=xyz({-M_PI_2,0,0});
        card.geometry.firstMaterial.diffuse.contents=drawn(432,264,^{wash(0,0,432,264,0xf4e6c4);print(@"HOLE 1",216,14,92,0x231e1d);print(@"SIGN THE WAIVER",216,138,44,0xbe1c30);});
        for(int j=0;j<Golf::blockCount;j++){auto b=piece(root,Golf::Notice,j);if(j<2)pipe3(b,{0,-.26,0},{0,.26,0},.055,0xa98263);else if(j<4)part(b,{},{.30,.40,.05});else part(b,{},{.18,.06,.03});}
    }
}
static void landmarks(SCNNode *root){
    {   // Pyramid.
        auto &b=Golf::sets[Golf::Pyramid];auto n=standing(root,Golf::Pyramid);double high=2*b.hy;
        auto body=[SCNPyramid pyramidWithWidth:2*b.hx height:high length:2*b.hz];auto solid=[SCNNode nodeWithGeometry:body];body.firstMaterial=shingles(3.4,3.2);[n addChildNode:solid];
        for(int x:{-1,1})for(int z:{-1,1})pipe3(n,{x*b.hx,0,z*b.hz},{0,high+.02,0},.05,0x6f6d69);
        placard(n,{0,1.35,b.hz+.55},0,2.5,@"PYRAMID SCHEME",@"ask us how");
        SCNNode *slab[4];auto tile=shingles(.55,.55);
        slab[0]=[SCNNode nodeWithGeometry:cutout({{-1.0,-.75},{1.0,-.75},{.35,.85},{-.35,.85}},.07,tile)];slab[1]=[SCNNode nodeWithGeometry:cutout({{-.95,-.6},{.95,-.6},{0,1.15}},.07,tile)];
        slab[2]=[SCNNode nodeWithGeometry:cutout({{-.8,-.8},{.9,-.6},{.5,.9},{-.6,.5}},.07,tile)];slab[3]=[SCNNode nodeWithGeometry:cutout({{-.7,-.9},{.6,-.7},{.75,.8},{-.15,.95}},.07,tile)];
        for(int j=0;j<Golf::blockCount;j++){auto p=piece(root,Golf::Pyramid,j);if(j<7)[p addChildNode:[slab[j%4] clone]];else box(p,{},{.11,2.3,.11},0x3f3a37,.01);}
    }
    {   // Volcano.
        auto n=standing(root,Golf::Volcano);auto rock=skin(@"rock_face_01_diff_1k",@"rock_face_01_nor_gl_1k");rock.multiply.contents=rgb(0xb5a493);
        for(auto map:{rock.diffuse,rock.normal})map.wrapS=map.wrapT=SCNWrapModeRepeat;
        cone(n,0,1,0,2*M_PI,0,72,26,rock,6,2);auto &b=Golf::sets[Golf::Volcano];
        // Lava: a crust that breaks over bright melt, creeping down the front.
        static NSImage *flow=drawn(256,512,^{wash(0,0,256,512,0xff5a12);unsigned seed=11;
            for(int i=0;i<230;i++){seed=seed*1664525u+1013904223u;double x=(seed>>8)%256,y=(seed>>17)%512;int c=i%5==0?0x5a130a:i%3==0?0xffc23a:i%2?0xe02a08:0xff8a1e;wash(x,y,5+(seed>>5)%20,26+(seed>>3)%60,c);}
            for(int k=0;k<40;k++){overlay(k*.7,0,.8,512,0x3a0d08,.9*(1-k/40.));overlay(256-k*.7,0,.8,512,0x3a0d08,.9*(1-k/40.));}});
        molten=[SCNMaterial material];molten.lightingModelName=SCNLightingModelConstant;molten.diffuse.contents=flow;molten.diffuse.wrapT=SCNWrapModeRepeat;molten.diffuse.wrapS=SCNWrapModeClamp;
        lava=cone(n,.30,1,-.17,.17,.05,8,18,molten,1,1.2);lava.castsShadow=NO;auto side=cone(n,.52,1,.62,.80,.045,5,12,molten,1,1);side.castsShadow=NO;
        auto pool=node(n,[SCNCylinder cylinderWithRadius:b.hx*(1-b.taper)*1.02 height:.1],{0,2*b.hy-.12,0},0xff7a1e);pool.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;
        for(int k=0;k<11;k++){double a=k*.571;V p=slope(a,1);auto r=prop(n,@"Boulder",rock,p*.98);double s=.26+.08*std::sin(k*3.);r.scale=xyz({s,s*.9,s});r.eulerAngles=xyz({k*1.,k*2.,0});}
        auto ape=gorilla(n,slope(0,.02)+V{0,.98,.25});ape.scale=xyz({1.05,1.05,1.05});
        placard(n,{2.35,1.3,b.hz+.55},.12,2.1,@"ACT OF GOD",@"not covered");
        auto vapour=drawn(128,128,^{auto g=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.42 alpha:.62] endingColor:[NSColor colorWithWhite:.5 alpha:0]];[g drawFromCenter:NSMakePoint(64,64) radius:0 toCenter:NSMakePoint(64,64) radius:64 options:0];});
        smoke.clear();for(int k=0;k<6;k++){auto s=node(n,[SCNPlane planeWithWidth:2 height:2],{},white);auto m=s.geometry.firstMaterial;m.diffuse.contents=vapour;m.lightingModelName=SCNLightingModelBlinn;m.writesToDepthBuffer=NO;s.constraints=@[[SCNBillboardConstraint billboardConstraint]];s.castsShadow=NO;s.renderingOrder=9;smoke.push_back(s);}
        for(int j=0;j<Golf::blockCount;j++){
            auto p=piece(root,Golf::Volcano,j);
            if(!j)gorilla(p,{0,-.1,0}).eulerAngles=xyz({0,0,0});
            else if(j<7){auto r=prop(p,@"Boulder",rock);r.scale=xyz({.52+.10*std::sin(j*2.),.44,.42+.08*std::cos(j*3.)});}
            else{auto r=prop(p,@"Boulder",rock);r.scale=xyz({.34,.32,.30});r.geometry=[r.geometry copy];SCNMaterial *hot=[molten copy];hot.diffuse.contentsTransform=SCNMatrix4Identity;r.geometry.firstMaterial=hot;}
        }
    }
    {   // Elephant.
        auto &b=Golf::sets[Golf::Elephant];auto n=standing(root,Golf::Elephant);auto hide=plain(pink,.55);
        auto part=[&](SCNNode *to,V p,V r){auto o=oval(to,p,r,pink);o.geometry.firstMaterial=hide;return o;};
        part(n,{0,1.98,-.15},{b.hx,1.08,1.42});part(n,{0,2.12,-.95},{.90,.92,.78});part(n,{0,2.20,.72},{.80,.86,.70});
        for(double x:{-1.,1.})for(double z:{-1.,1.})elephantLeg(n,{x*.52,1.55,z*.98-.12},1.55);
        elephantHead(n,{0,2.62,1.48},true);
        pipe3(n,{0,2.3,-1.68},{0,1.35,-1.98},.045,pinkDeep);oval(n,{0,1.30,-1.99},{.07,.13,.07},0x3b2030);
        placard(n,{-1.9,1.2,1.4},-.1,2.2,@"PRE-EXISTING",@"condition");
        std::vector<CGPoint> bowl;for(int k=0;k<=8;k++){double a=.02+k*M_PI_2/8.6;bowl.push_back({std::sin(a),std::cos(a)});}
        for(int j=0;j<Golf::blockCount;j++){
            auto p=piece(root,Golf::Elephant,j);
            if(!j)elephantHead(p,{0,.25,-.1},true);
            else if(j<3){auto s=node(p,lathe(bowl,28),{0,0,-.35},pink);s.eulerAngles=xyz({M_PI_2,0,0});s.scale=xyz({.95,.70,1.2});s.geometry.firstMaterial.doubleSided=YES;auto in=node(p,lathe(bowl,28),{0,0,-.36},0x8c8579);in.eulerAngles=s.eulerAngles;in.scale=xyz({.92,.66,1.17});in.geometry.firstMaterial.doubleSided=YES;}
            else if(j<7)elephantLeg(p,{0,.75,0},1.5);
            else{auto e=node(p,[SCNShape shapeWithPath:[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(-.5,-.62,1.0,1.24)] extrusionDepth:.06],{},pink);e.geometry.firstMaterial=plain(j%2?pink:pinkDeep,.55);}
        }
    }
}
// Chain link all the way round, as in the original: posts, a top and a bottom rail, and wire that gives where it is hit.
static void enclosure(SCNNode *root){
    constexpr double lim=Golf::fence,tall=Golf::fenceTop,step=lim/50;constexpr int cols=100;
    std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<unsigned> tri;Painted frame;
    for(int side=0;side<4;side++){
        auto at=[&](int i){double u=-lim+i*step;V v=side==0?V{lim,0,u}:side==1?V{-lim,0,u}:side==2?V{u,0,lim}:V{u,0,-lim};v.y=std::max(Golf::height(v),-.1);return v;};
        V in=side==0?V{-1,0,0}:side==1?V{1,0,0}:side==2?V{0,0,-1}:V{0,0,1};constexpr int rows=5;const unsigned first=unsigned(p.size());
        for(int i=0;i<=cols;i++){
            V foot=at(i);
            for(int j=0;j<rows;j++){double h=.05+(tall-.08)*j/(rows-1);p.push_back(xyz(foot+V{0,h,0}));q.push_back(xyz(in));uv.push_back(CGPointMake(i*step/.42,-h/.42));
                if(i&&j){unsigned a=first+i*rows+j,b=a-rows;tri.insert(tri.end(),{b-1,b,a,b-1,a,a-1});}}
            if(i%2==0)frame.tube(foot-V{0,.25,0},foot+V{0,tall+.05,0},.034,.034,0x9aa2a2,7);
            if(!i)continue;V last=at(i-1);
            frame.tube(last+V{0,tall-.02,0},foot+V{0,tall-.02,0},.022,.022,0xb4bbbb,6);frame.tube(last+V{0,.07,0},foot+V{0,.07,0},.012,.012,0x8d9595,5);
        }
    }
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto net=[SCNNode nodeWithGeometry:[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]]];
    auto m=chainLink(.36);m.diffuse.contentsTransform=SCNMatrix4Identity;m.diffuse.wrapS=m.diffuse.wrapT=SCNWrapModeRepeat;m.diffuse.maxAnisotropy=16;net.geometry.firstMaterial=m;
    auto posts=[SCNNode nodeWithGeometry:frame.made()];net.castsShadow=posts.castsShadow=NO;net.renderingOrder=5;
    for(auto n:{posts,net})[root addChildNode:n];
    // dent: where it was struck, x and z, and how far out it stands now.
    NSString *give=@"#pragma arguments\nfloat4 dent;\n#pragma body\n"
        "float3 q=_geometry.position.xyz;float2 d=q.xz-dent.xy;float w=dent.z*exp(-dot(d,d)*0.55)*smoothstep(-0.1,1.0,q.y-dent.w)*(1.0-0.45*smoothstep(1.1,1.9,q.y-dent.w));"
        "if(abs(dent.x)>abs(dent.y))_geometry.position.x+=sign(dent.x)*w;else _geometry.position.z+=sign(dent.y)*w;\n";
    wire=@[net.geometry.firstMaterial,posts.geometry.firstMaterial];
    for(SCNMaterial *k in wire){NSMutableDictionary *all=[NSMutableDictionary dictionaryWithDictionary:k.shaderModifiers];all[SCNShaderModifierEntryPointGeometry]=give;k.shaderModifiers=all;[k setValue:[NSValue valueWithSCNVector4:SCNVector4Make(0,0,0,0)] forKey:@"dent"];}
    veil(net);veil(posts);
}
// A hut as in the original: eight sides, boards up to the sill, a shelf, open above, and a shingled roof with a deep skirt.
static void hut(SCNNode *root,V at){
    double low=1e6,high=-1e6;for(int k=0;k<8;k++){double h=Golf::height(at+V{1.9*std::cos(k*M_PI_4),0,1.9*std::sin(k*M_PI_4)});low=std::min(low,h);high=std::max(high,h);}
    at.y=high+.06;auto n=node(root,nil,at,0);auto wood=timber();const double sunk=high-low+.4;
    auto eight=[&](double r0,double y0,double r1,double y1,SCNMaterial *m,double u,double v){
        std::vector<SCNVector3> p,q;std::vector<CGPoint> uv;std::vector<unsigned> tri;
        for(int k=0;k<8;k++){
            double a=(k-.5)*M_PI_4,b=a+M_PI_4,mid=k*M_PI_4,l=std::hypot(r0-r1,y1-y0);V out{std::cos(mid)*(y1-y0)/l,(r0-r1)/l,std::sin(mid)*(y1-y0)/l};unsigned f=unsigned(p.size());
            for(int j=0;j<2;j++)for(double c:{a,b}){double r=j?r1:r0;p.push_back(xyz({r*std::cos(c),j?y1:y0,r*std::sin(c)}));q.push_back(xyz(out));uv.push_back(CGPointMake(u*(.5+(c==a?-.5:.5)*r/std::max(r0,r1)),v*(1-j)));}
            tri.insert(tri.end(),{f,f+2,f+3,f,f+3,f+1});
        }
        auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
        auto g=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:p.data() count:p.size()],[SCNGeometrySource geometrySourceWithNormals:q.data() count:q.size()],[SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()]] elements:@[el]];
        m.doubleSided=YES;g.firstMaterial=m;[n addChildNode:[SCNNode nodeWithGeometry:g]];
    };
    auto tiles=shingles(.8,1);
    eight(2.0,-sunk,2.0,.10,plain(0xa79f93),1,1);eight(2.0,.10,.01,.10,plain(0xb9ad9b),1,1);
    eight(2.55,2.42,1.30,3.10,tiles,1,1);eight(1.30,3.10,.02,3.95,tiles,1,1);eight(2.62,2.26,2.55,2.42,plain(0x5d5a56),1,1);eight(2.60,2.28,.02,2.62,plain(0x57493d),1,1);
    for(int k=0;k<8;k++){
        double a=(k-.5)*M_PI_4;pipe3(n,{1.8*std::cos(a),.05,1.8*std::sin(a)},{1.8*std::cos(a),2.5,1.8*std::sin(a)},.075,0x8a7461);
        if(k==2)continue;   // the way in, on the uphill side
        auto wall=node(n,nil,{1.66*std::cos(k*M_PI_4),0,1.66*std::sin(k*M_PI_4)},0);wall.eulerAngles=xyz({0,M_PI_2-k*M_PI_4,0});
        auto board=[&](V p,V s){auto b=box(wall,p,s,0,.008);b.geometry.firstMaterial=wood;};
        for(int j=0;j<4;j++)board({0,.24+j*.225,0},{1.34,.205,.05});
        board({0,1.13,.03},{1.40,.06,.26});board({0,1.80,0},{1.34,.06,.05});for(double s:{-.33,.33})board({s,1.80,0},{.055,1.3,.05});
    }
}
// Behind the fence: the tan cliffs and the windmill with its bulbs. Just inside it, the two huts. Golf::scenery has what a body meets there.
static void backdrop(SCNNode *root){
    auto face=skin(@"rock_face_01_diff_1k",@"rock_face_01_nor_gl_1k");face.doubleSided=YES;face.multiply.contents=rgb(0xf0d9b4);
    auto wall=[&](double x,double z,double yaw,int i){auto w=prop(root,@"Cliff",face,V{x,Golf::height({x,0,z})+1.5,z});w.scale=xyz({7.2,6.2+1.8*std::sin(i*2.3),4.2});w.eulerAngles=xyz({0,yaw+.18*std::sin(i*1.7),0});w.castsShadow=NO;};
    for(int i=0;i<9;i++)wall(-76.5+std::sin(i*2.)*1.2,-68+i*9.4,M_PI_2,i);
    for(int i=0;i<5;i++)wall(-68+i*9.6,-76.5+std::cos(i*2.),0,i+3);
    {
        V at=surfaceAt(Golf::windmill);box(root,at-V{0,.6,0},{2.5,1.5,2.5},0x9c9488,.05);auto n=node(root,nil,at,0);
        for(int k=0;k<12;k++){double a=k*M_PI/6;auto s=node(n,[SCNBox boxWithWidth:.62 height:6 length:.12 chamferRadius:0],{1.12*std::sin(a),3,1.12*std::cos(a)},k%2?0xf0e8da:0xb8323a);s.eulerAngles=xyz({0,a,0});}
        node(n,[SCNCylinder cylinderWithRadius:1.28 height:.25],{0,6.05,0},0xf0e8da);node(n,[SCNSphere sphereWithRadius:1.12],{0,6.15,0},0xb8323a);box(n,{0,.95,1.2},{.7,1.9,.12},0x3a2a26,.05);
        pipe3(n,{0,5.9,.8},{0,5.9,1.75},.13,0x3a2a26);sails=node(n,nil,{0,5.9,1.7},0);
        for(int k=0;k<4;k++){auto arm=node(sails,nil,{},0);arm.eulerAngles=xyz({0,0,k*M_PI_2});box(arm,{0,1.95,0},{.72,3.3,.07},0x4a5a96,.02);
            for(int j=0;j<6;j++){auto bulb=oval(arm,{0,.55+j*.55,.06},{.13,.13,.06},0xfff6da);bulb.geometry.firstMaterial.emission.contents=rgb(0xb8a878);}}
    }
    for(V at:Golf::huts)hut(root,at);
    enclosure(root);
}
static void courseMoves(const Golf &g){
    sails.eulerAngles=xyz({0,0,g.clock*.55});
    // Struck wire bellies out, swings back past straight and settles.
    static double shown=0;double t=g.clock-g.dent.time,out=t>=0&&t<1.6?g.dent.depth*std::exp(-t*3.2)*std::cos(t*17)*Game::ease(std::min(1.,t/.03+.2)):0;
    if(out!=shown){shown=out;auto v=[NSValue valueWithSCNVector4:SCNVector4Make(g.dent.at.x,g.dent.at.z,out,std::max(Golf::height(g.dent.at),-.1))];for(SCNMaterial *m in wire)[m setValue:v forKey:@"dent"];}
    if(!(g.smashed>>(3+Golf::Volcano)&1)){
        molten.diffuse.contentsTransform=SCNMatrix4MakeTranslation(0,-std::fmod(g.clock*.035,1.),0);
        for(size_t k=0;k<smoke.size();k++){double t=std::fmod(g.clock*.16+k/double(smoke.size()),1.),s=.7+1.5*t;smoke[k].position=xyz({.7*t+.25*std::sin(k*2.+g.clock*.4),2*Golf::sets[Golf::Volcano].hy+.4+3.4*t,0});smoke[k].scale=xyz({s,s,s});smoke[k].opacity=.75*std::min(1.,t*6)*(1-t);}
    }
    // Grass gives way to the bodywork and stands up again behind it.
    V f=g.forward(),r=g.right();
    for(auto &c:clumps){
        V d=c.at-g.pos;if(!c.bent&&d.x*d.x+d.z*d.z>12)continue;double x=dot(d,r),z=dot(d,f),near=std::max(std::abs(x)/1.25,std::abs(z)/1.9),press=std::abs(d.y)>1.2?0:Game::ease((1.35-near)/.5);
        auto stand=simd_quaternion(float(c.yaw),F3{0,1,0});
        if(press<=0){if(c.bent)c.n.simdOrientation=stand;c.bent=false;continue;}
        c.bent=true;
        V away=unit(r*(x<0?-1.:1.)*.8+f*(z>0?.9:-.5)),axis{away.z,0,-away.x};
        c.n.simdOrientation=simd_mul(simd_quaternion(float(c.flat*press),point(axis)),stand);
    }
}
}

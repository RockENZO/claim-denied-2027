// The top of the slope as in the original: a slab of rock with the performer squatting on its lip, a man in black sitting
// behind him, red rock and pale stacks down the sides, and the road with its guard rail across the far end.
#include "../Unreal/Source/Claims/Kickoff.h"
namespace Ledge {
static SCNNode *boss,*beanie,*shade[2];static SCNMaterial *overalls;
struct Outcrop{double x,d,r,tall;};
// Clear of the play area (|x| < 7.35) and of the lamp posts at night.
static constexpr Outcrop red[]={{11.2,18,3.5,4.6},{-11.4,29,3.3,3.9},{-11.0,53,3.0,4.4},{11.3,63,3.5,4.3},{-11.4,90,3.5,4.8},{11.1,103,3.2,4.0}};
// How red the dirt is there.
static double rust(double x,double z){
    double k=0;for(auto &o:red)k=std::max(k,1-std::hypot(x-o.x,(z+o.d)*.8)/(o.r*2.1));return Game::ease(k*1.5);
}
// Dark in the middle, nothing at the rim.
static NSImage *softSpot(){
    static NSImage *spot=[NSImage imageWithSize:NSMakeSize(96,96) flipped:NO drawingHandler:^BOOL(NSRect){
        auto g=[[NSGradient alloc]initWithColors:@[[NSColor colorWithWhite:0 alpha:.9],[NSColor colorWithWhite:0 alpha:.5],[NSColor colorWithWhite:0 alpha:.12],[NSColor colorWithWhite:0 alpha:0]]];
        [g drawFromCenter:NSMakePoint(48,48) radius:0 toCenter:NSMakePoint(48,48) radius:47 options:0];return YES;}];
    return spot;
}
// Ambient occlusion treats a see-through black card as a surface of its own and burns a hard ring into it. Multiplying what is
// already there leaves that alone.
static void shadeOnly(SCNMaterial *m){
    m.writesToDepthBuffer=NO;m.blendMode=SCNBlendModeMultiply;
    m.shaderModifiers=@{SCNShaderModifierEntryPointFragment:@"#pragma transparent\n#pragma body\n_output.color=float4(float3(1.0-_output.color.a),1.0);"};
}
static double noise(double a,double b){return std::sin(a*2.3+b*1.7)*.5+std::sin(a*5.1-b*3.3+1)*.3+std::sin(a*9.7+b*6.1+2)*.2;}
static SCNNode *slabNode(){
    // Rings from the middle of the top out over a worn edge and down the sides. The top is flat: people sit on it.
    constexpr int around=180,flats=9,rings=flats+9;std::vector<SCNVector3> pts,nrm;std::vector<CGPoint> uv;std::vector<unsigned> tri;std::vector<float> tint;
    V centre={.5,Canyon::slab,1.6};double total=0;V spot[around+1];double run[around+1];
    {   // evenly spaced points on the rim
        double length=0;constexpr int n=6;for(int i=0;i<n;i++)length+=std::hypot(Canyon::rim[(i+1)%n].x-Canyon::rim[i].x,Canyon::rim[(i+1)%n].z-Canyon::rim[i].z);
        for(int k=0;k<=around;k++){
            double s=length*k/around;int i=0;double edge=0;
            for(;i<n;i++){edge=std::hypot(Canyon::rim[(i+1)%n].x-Canyon::rim[i].x,Canyon::rim[(i+1)%n].z-Canyon::rim[i].z);if(s<=edge||i==n-1)break;s-=edge;}
            auto a=Canyon::rim[i],b=Canyon::rim[(i+1)%n];double u=std::min(1.,s/edge);spot[k]={a.x+(b.x-a.x)*u,Canyon::slab,a.z+(b.z-a.z)*u};
            {V o=unit(V{spot[k].x-centre.x,0,spot[k].z-centre.z});double chip=.045*std::sin(k*2*M_PI/around*9)+.035*std::sin(k*2*M_PI/around*23+1)+.02*std::sin(k*2*M_PI/around*47);spot[k]=spot[k]+o*chip;}   // a broken edge, not a sawn one
           run[k]=length*k/around;
        }total=length;
    }
    for(int j=0;j<rings;j++)for(int k=0;k<=around;k++){
        V out=unit(V{spot[k].x-centre.x,0,spot[k].z-centre.z}),p;double down=0;
        if(j<flats){constexpr double part[]={0,.16,.32,.48,.62,.75,.86,.94,.982};p=centre+(spot[k]-centre)*part[j];}
        else{
            constexpr double drop[]={.035,.13,.30,.52,.80,1.12,1.5,2.0,2.6};down=drop[j-flats];
            double rough=.055*noise(run[k]*2*M_PI/total*4,down*1.6)*std::min(1.,down*5);
            p=spot[k]+out*(down/4+rough-(j==flats?.012:0));p.y-=down;
        }
        pts.push_back(xyz(p));uv.push_back(j<flats?CGPointMake(p.x/2.6,p.z/2.6):CGPointMake(run[k]/2.6,down/2.6));
        float wear=j<flats?float(.90+.13*noise(p.x*.8,p.z*.8)+.16*std::max(0.,j-flats+3.)/2):j==flats?1.14f:float(std::clamp(.86-.14*down+.12*noise(run[k],down*3),.40,1.));tint.insert(tint.end(),{wear,wear*.98f,wear*.95f,1});
        if(j&&k){unsigned c=j*(around+1)+k,up=c-around-1;if(j!=flats)tri.insert(tri.end(),{up-1,c-1,c,up-1,c,up});}
    }
    // The seam between the top's flat map and the side's own: same places, both sets of coordinates.
    unsigned base=unsigned(pts.size());
    for(int k=0;k<=around;k++){pts.push_back(pts[flats*(around+1)+k]);auto q=pts.back();uv.push_back(CGPointMake(q.x/2.6,q.z/2.6));tint.insert(tint.end(),{1.1f,1.07f,1.03f,1});
        if(k){unsigned c=base+k,up=(flats-1)*(around+1)+k;tri.insert(tri.end(),{up-1,c-1,c,up-1,c,up});}}
    std::vector<V> n(pts.size());
    for(size_t t=0;t<tri.size();t+=3){V a={pts[tri[t]].x,pts[tri[t]].y,pts[tri[t]].z},b={pts[tri[t+1]].x,pts[tri[t+1]].y,pts[tri[t+1]].z},c={pts[tri[t+2]].x,pts[tri[t+2]].y,pts[tri[t+2]].z};
        V u=b-a,v=c-a,w={u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};for(int k=0;k<3;k++)n[tri[t+k]]=n[tri[t+k]]+w;}
    for(int k=0;k<=around;k++){V sum=n[flats*(around+1)+k]+n[base+k];n[flats*(around+1)+k]=n[base+k]=sum;}
    for(int j=flats;j<rings;j++){V sum=n[j*(around+1)]+n[j*(around+1)+around];n[j*(around+1)]=n[j*(around+1)+around]=sum;}
    for(auto &q:n)nrm.push_back(xyz(unit(q.y<-1e-6&&q.len()<1e-9?V{0,1,0}:q)));
    auto el=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:tri.data() length:tri.size()*4] primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:tri.size()/3 bytesPerIndex:4];
    auto geo=[SCNGeometry geometryWithSources:@[[SCNGeometrySource geometrySourceWithVertices:pts.data() count:pts.size()],[SCNGeometrySource geometrySourceWithNormals:nrm.data() count:nrm.size()],
        [SCNGeometrySource geometrySourceWithTextureCoordinates:uv.data() count:uv.size()],groundTint(tint)] elements:@[el]];
    auto m=geo.firstMaterial;repeatMap(m.diffuse,surface(@"sandstone_cracksDiffuse"),1,1);repeatMap(m.normal,surface(@"sandstone_cracksnor_gl"),1,1);
    m.multiply.contents=rgb(0xc6c4cc);m.normal.intensity=1.3;m.doubleSided=YES;auto slab=[SCNNode nodeWithGeometry:geo];slab.name=@"slab";return slab;
}
static void road(SCNNode *stage){
    // A two-lane bridge past the finish, on piers, with a W-beam rail and posts on both sides.
    constexpr double z=-136,half=30;const double deck=Canyon::ground(0,z)+9.5;auto set=[SCNNode node];
    auto top=box(set,{0,deck,z},{2*half,.34,7.2},0xffffff);auto tar=top.geometry.firstMaterial;repeatMap(tar.diffuse,surface(@"asphalt_02_diff_1k"),12,1.6);tar.multiply.contents=rgb(0xc9c3b8);
    box(set,{0,deck-.55,z},{2*half,.8,5.6},0xa79a88);
    for(double s:{-1.,1.}){
        box(set,{0,deck+.18,z+s*3.3},{2*half,.02,.14},0xece6d6);
        box(set,{0,deck+.82,z+s*3.55},{2*half,.32,.07},0xb9bcbb);box(set,{0,deck+.82,z+s*3.50},{2*half,.09,.10},0x8d9191);
        for(double x=-half+1;x<half;x+=2)box(set,{x,deck+.5,z+s*3.6},{.12,.9,.14},0x4a4139);
    }
    for(double x=-half+2;x<half;x+=6)box(set,{x,deck+.18,z},{3,.02,.12},0xe3b23c);
    for(double x:{-15.,-5.,5.,15.}){double h=Canyon::ground(std::clamp(x,-14.,14.),z)-1;box(set,{x,(h+deck)*.5,z},{1.1,deck-h,1.6},0xb3a690);}
    [stage addChildNode:fused(set)];
}
static void make(SCNNode *stage){
    [stage addChildNode:slabNode()];
    auto rust=skin(@"namaqualand_boulder_03_diff_1k",@"namaqualand_boulder_03_nor_gl_1k"),pale=skin(@"namaqualand_boulder_03_diff_1k",@"namaqualand_boulder_03_nor_gl_1k");
    rust.doubleSided=pale.doubleSided=YES;rust.multiply.contents=rgb(0xf08e68);pale.multiply.contents=rgb(0xffe9c4);
    rust.diffuse.intensity=1.15;pale.diffuse.intensity=1.5;
    int i=0;auto set=[SCNNode node];
    for(auto &o:red){
        V p={o.x,Canyon::ground(std::copysign(9.,o.x),-o.d)-.4,-o.d};
        auto n=prop(set,@"Boulder",rust,p);n.scale=xyz({o.r,o.tall,o.r*1.15});n.eulerAngles=xyz({0,1.1+i*2.2,0});
        auto lump=prop(set,@"Boulder",rust,p+V{std::copysign(.6,o.x),-.3,o.r*1.15});lump.scale=xyz({o.r*.55,o.tall*.5,o.r*.6});lump.eulerAngles=xyz({0,i*1.7,0});
        // A pale stack behind each red one: narrow in the waist, a cap on top.
        V q={std::copysign(13.2,o.x),Canyon::ground(std::copysign(10.,o.x),-o.d-7.5)-.5,-o.d-7.5};
        const double size[]={1.5,1.15,.95,1.35},up[]={0,1.7,3.3,4.7};
        for(int k=0;k<4;k++){auto s=prop(set,@"Boulder",pale,q+V{.12*std::sin(i+k*2.),up[k],.1*std::cos(i*2.+k)});s.scale=xyz({size[k],1.35,size[k]});s.eulerAngles=xyz({0,i+k*1.3,0});}
        i++;
    }
    [stage addChildNode:fused(set)];road(stage);
    // What the weather has left on the slab, and what grows round it.
    auto grit=skin(@"namaqualand_boulder_03_diff_1k",@"namaqualand_boulder_03_nor_gl_1k");auto rubble=[SCNNode node];
    for(int k=0;k<46;k++){
        double x=.5+2.7*std::sin(k*2.4)*std::sqrt((k+4)/50.),z=1.7+2.2*std::cos(k*2.4)*std::sqrt((k+4)/50.),s=.018+.05*std::pow(.5+.5*std::sin(k*7.7),3);
        if(Canyon::inside(x,z)<.10||(std::abs(x)<.75&&z<2.6))continue;
        auto n=prop(rubble,@"Boulder",grit,{x,Canyon::slab+s*.15,z});n.scale=xyz({s,s*.6,s*1.2});n.eulerAngles=xyz({0,k*1.9,0});
    }
    constexpr double brush[][3]={{-2.35,.35,.62},{-2.75,1.7,.85},{3.55,.35,.7},{3.75,1.9,.9},{2.3,-.95,.42},{-1.75,-.55,.38}};
    for(int k=0;k<6;k++)for(int j=0;j<3;j++){auto n=prop(rubble,[NSString stringWithFormat:@"Shrub%d",j],skin(@"wild_rooibos_bush_diff_1k",nil,j==2?nil:@"wild_rooibos_bush_opacity"),{brush[k][0],Canyon::ground(brush[k][0],brush[k][1])-.03,brush[k][1]});
        double s=brush[k][2];n.scale=xyz({s,s,s});n.eulerAngles=xyz({0,k*2.1,0});}
    [stage addChildNode:fused(rubble)];
    boss=node(stage,nil,{0,Canyon::slab,0},0);boss.name=@"boss";
    if(!overalls){overalls=[fabric copy];overalls.shaderModifiers=nil;overalls.multiply.contents=NSColor.whiteColor;overalls.diffuse.contents=Stagehand::figure(true).paint;overalls.normal.intensity=.3;}
    beanie=node(boss,nil,{},0);
    auto crown=node(beanie,[SCNSphere sphereWithRadius:.114],{.004,.690,.022},0x17181b);crown.scale=xyz({1.02,1.58,1.13});
    crown.geometry.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"#pragma body\n_geometry.position.y=max(_geometry.position.y,0.0);"};
    auto band=node(beanie,[SCNTorus torusWithRingRadius:.101 pipeRadius:.016],{.004,.704,.022},0x24262a);band.scale=xyz({1.04,1.3,1.14});
    for(auto &n:shade){n=node(stage,[SCNPlane planeWithWidth:1 height:1],{0,Canyon::slab+.012,0},0);n.eulerAngles=xyz({-M_PI_2,0,0});n.castsShadow=NO;
        auto m=n.geometry.firstMaterial;m.lightingModelName=SCNLightingModelConstant;m.diffuse.contents=softSpot();shadeOnly(m);}
}
// Heels on the rock, hands on the knees. Drawn with the scan's own bones until the boot is off him.
static void squat(const Canyon &c){
    extra.limp=1;for(int k=0;k<2;k++){extra.flat[k]=1;extra.toe[k]=float(c.glance());}   // soles down until he is off, limbs at their own length
    held=Held{};held.on=held.pavement=true;held.under=[](F3 p){return Canyon::floor(p.x,p.z)-p.y;};
}
static float dread(const Canyon &c){double t=c.boot();return float(t<=0?.12+.10*std::abs(c.glance()):t<Canyon::punt?.18+.45*Game::ease((t-.3)/.3):.95);}
static void sync(const Canyon &c){
    // Behind the camera by then, and only ever a speck in a close-up: he moves every eighth tick. Once he has sat up again and the
    // performer is well down the hill, all that is left is his breathing, less than a pixel: he stays as he was last drawn.
    static int posed=-1;static double when=0;const double down=-c.man.body[0].z;int beat=int(c.time*15);bool far=down>9&&c.boot()>4;
    if(far&&(posed==beat||(down>34&&when>4)))return;
    posed=far?beat:-1;when=c.boot();
    Kickoff k(c);static Game shown;shown.phase=Game::Fall;shown.released=false;shown.stature=1;shown.side=k.rest.side;shown.time=c.boot()+c.wait;shown.fall=shown.impact=0;
    shown.body=k.rest.body;
    extra=Extra{};extra.body=-1;extra.head=1;extra.dress=overalls;extra.shape=Stagehand::figure(true).mesh;extra.limp=0;
    for(int s=0;s<2;s++){extra.flat[s]=float(k.flat[s]);extra.toe[s]=float(-k.look*.8);}
    extra.ground=[](F3 p){return -p.y;};held=Held{};held.on=held.pavement=true;held.under=[](F3 p){return -p.y;};
    animateRunner(shown,boss,overalls,nullptr,float(k.tense));
    beanie.simdOrientation=rig[17].simdOrientation;beanie.simdPosition=rig[17].simdPosition+simd_act(beanie.simdOrientation,restPos[0]);
    // Under his seat and, once he lies back, under his shoulders.
    for(int s=0;s<2;s++){V q=k.rest.body[s];shade[s].position=xyz({q.x,Canyon::slab+.012+.002*s,q.z});shade[s].scale=xyz({s?.75:.70,s?.55:.62,1});shade[s].opacity=std::clamp(.62-(q.y-.18)*1.1,0.,.6);}
    extra=Extra{};held={};
}
}

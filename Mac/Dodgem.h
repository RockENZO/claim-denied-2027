// Dodgem bodywork: a moulded shell with a real cockpit, a high rear cowl carrying a hand-painted
// name, and a seat that slides and packs out to fit whoever is in it. Car space, nose along -z.
namespace Dodgem {
constexpr double floorY=.18,axis=.05,waist=.44,backMax=.66,recline=.10;
constexpr V hub{0,.735,-.215};               // steering wheel
constexpr double rimRadius=.165,rake=.72;
static double soft(double t){t=std::clamp(t,0.,1.);return t*t*(3-2*t);}
// Distance from the vertical axis to a rounded outline; angle 0 is the nose.
static double outline(double angle,double wide,double nose,double tail){
    double s=std::abs(std::sin(angle)),c=std::cos(angle);
    return std::pow(std::pow(s/wide,2.5)+std::pow(std::abs(c)/(c>0?nose:tail),2.5),-.4);
}
static double lip(double angle){return .66+.36*soft(((1-std::cos(angle))*.5-.36)/.46);}
static V around(double angle,double r,double y){return {r*std::sin(angle),y,axis-r*std::cos(angle)};}
static double mouth(double angle){return outline(angle,.47,.52,.67);}
// t: 0 at the belly of the shell, 1 where it meets the cockpit edge.
static V skin(double angle,double t){
    double belly=outline(angle,.93,1.05,.98),in=mouth(angle)+.045;
    return around(angle,belly+(in-belly)*(1-std::cos(t*M_PI_2)),.40+(lip(angle)-.40)*std::sin(t*M_PI_2));
}
// Inside wall at a given height: wide round the feet, closing in to the cockpit edge.
static double inner(double angle,double y){
    double low=outline(angle,.68,.90,.80),u=(y-waist)/(lip(angle)-waist);
    return low+(mouth(angle)-low)*soft(u);
}
// How far a point has gone into the bodywork or the floor pan, 0 when it is in free air.
static double buried(V p){
    double angle=std::atan2(p.x,axis-p.z),r=std::hypot(p.x,p.z-axis);
    if(p.y>=lip(angle)||r>outline(angle,.93,1.05,.98))return 0;
    return std::max({0.,floorY-p.y,std::min(r-inner(angle,p.y),lip(angle)-p.y)});
}
struct Seat {
    double hip=.30,lift=0,back=.45,top=.36;         // rider's hip and how far it is raised, backrest face at mid height, cushion top
    SCNNode *cushion=nil,*rest=nil;
    int who=-1;float girth=0;double size=0;
};
static Seat seats[4];
static SCNNode *arcs[4][7];
static SCNGeometry *surfaceOf(int rows,int cols,bool wrap,V (^at)(double,double)){
    std::vector<V> p;std::vector<simd_float3> tint(size_t(rows)*cols,simd_float3{1,1,1});
    for(int i=0;i<rows;i++)for(int j=0;j<cols;j++)p.push_back(at(double(i)/(rows-1),double(j)/(cols-1)));
    return Bedding::mesh(p,tint,rows,cols,wrap,1./(rows-1));
}
static SCNMaterial *finish(int colour,double metal,double rough){
    auto m=[SCNMaterial material];m.diffuse.contents=rgb(colour);m.lightingModelName=SCNLightingModelPhysicallyBased;
    m.metalness.contents=@(metal);m.roughness.contents=@(rough);m.doubleSided=YES;return m;
}
static NSImage *signature(NSString *words){
    return drawn(512,512,^{
        auto style=[NSMutableParagraphStyle new];style.alignment=NSTextAlignmentCenter;style.maximumLineHeight=168;
        // Hand lettering shrinks until the longest word fits; a wrapped word would lose its end.
        auto font=[NSFont fontWithName:@"MarkerFelt-Wide" size:170]?:[NSFont boldSystemFontOfSize:150];
        double wide=[words sizeWithAttributes:@{NSFontAttributeName:font}].width;
        if(wide>490)font=[NSFont fontWithDescriptor:font.fontDescriptor size:font.pointSize*490/wide];
        [words drawInRect:NSMakeRect(0,96,512,400) withAttributes:@{NSFontAttributeName:font,NSForegroundColorAttributeName:rgb(0x15110f),NSParagraphStyleAttributeName:style}];
    });
}
static void build(SCNNode *car,int i,int paint,NSString *name){
    auto rubber=node(car,[SCNTorus torusWithRingRadius:.914 pipeRadius:.202],{0,.247,0},0x171719);
    rubber.scale=xyz({.94,1,1.07});
    auto part=[&](SCNGeometry *g,SCNMaterial *m){auto n=[SCNNode nodeWithGeometry:g];g.firstMaterial=m;[car addChildNode:n];return n;};
    constexpr double turn=2*M_PI;
    part(surfaceOf(21,73,true,^V(double u,double v){
        double a=-v*turn;if(u<.15)return around(a,outline(a,.93,1.05,.98)-.05*(1-u/.15),.26+.14*u/.15);
        return skin(a,(u-.15)/.85);
    }),finish(paint,.30,.24));
    auto black=finish(0x1b1b20,.05,.62);
    part(surfaceOf(21,73,true,^V(double u,double v){
        double a=-v*turn;
        if(u<.7){double y=lip(a)+(floorY-lip(a))*u/.7;return around(a,inner(a,y),y);}
        return around(a,inner(a,floorY)*(1-(u-.7)/.3),floorY);
    }),black);
    // Padded edge round the cockpit.
    part(surfaceOf(9,73,true,^V(double u,double v){
        double a=-v*turn,b=u*turn;return around(a,mouth(a)+.022+.033*std::cos(b),lip(a)+.030*std::sin(b));
    }),finish(0x101013,0,.48));
    auto label=part(surfaceOf(25,25,false,^V(double u,double v){
        double a=M_PI+.54-1.08*u,t=.86-.66*v;V p=skin(a,t),q=p-V{0,.40,axis};return p+unit(q)*.006;
    }),finish(white,0,.7));
    label.geometry.firstMaterial.diffuse.contents=signature(name);label.castsShadow=NO;
    label.geometry.firstMaterial.writesToDepthBuffer=NO;
    // Tail strip and lamps follow the shell.
    auto onShell=[&](double a,double t){return skin(a,t);};
    auto strip=box(car,onShell(M_PI,.10)+V{0,0,.0},{.54,.085,.05},0xb9b4a8,.02);strip.eulerAngles=xyz({0,0,0});
    for(double s:{-1.,1.}){
        auto lamp=box(car,onShell(M_PI,.10)+V{s*.20,0,.012},{.14,.066,.05},0xc22a18,.02);
        lamp.geometry.firstMaterial.emission.contents=rgb(0x5a0d06);
        V eye=skin(s*.44,.36);oval(car,eye,{.125,.072,.06},0xffe7aa).eulerAngles=xyz({0,-s*.44,0});
    }
    V foot=skin(M_PI,.93)+V{0,-.03,.03};
    pipe3(car,foot,{0,2.92,foot.z},.016,0x55565b);
    box(car,{.17,2.76,foot.z},{.32,.24,.024},paint);
    for(auto &n:arcs[i]){
        n=pipe3(car,{0,0,0},{0,1,0},.013,white);n.castsShadow=NO;n.hidden=YES;
        n.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;n.geometry.firstMaterial.diffuse.contents=rgb(0xe6f3ff);
    }
    // Controls.
    pipe3(car,hub+V{0,.02,0},{0,.44,-.56},.028,0x2a2b30);
    auto wheel=node(car,[SCNTorus torusWithRingRadius:rimRadius pipeRadius:.0155],hub,0x0d0d10);wheel.eulerAngles=xyz({rake,0,0});
    for(int k=0;k<3;k++){double a=k*turn/3+M_PI_2;pipe3(wheel,{0,0,0},{rimRadius*cos(a),0,rimRadius*sin(a)},.011,0x8d8e92);}
    for(double s:{-1.,1.}){auto pedal=box(car,{s*.13,.30,-.60},{.10,.18,.02},0x6d6e72,.008);pedal.eulerAngles=xyz({-.45,0,0});}
    seats[i].cushion=node(car,[SCNBox boxWithWidth:.60 height:.2 length:.6 chamferRadius:.045],{},0x2d2c36);
    seats[i].rest=node(car,[SCNBox boxWithWidth:.56 height:.52 length:.1 chamferRadius:.045],{},0x2d2c36);
    seats[i].rest.eulerAngles=xyz({recline,0,0});
}
// Sitting pose for this rider: feet on the pedals, hands on the rim, back on the rest.
static Game pose(double size,double hip,double lift,V toss){
    Game g;g.phase=Game::Fall;g.stature=size;auto &p=g.body;
    // Thrown back the seat stops the ribs at once; the head may whip a little further.
    toss.x=std::clamp(toss.x,-.22,.22);
    p[0]={0,.39+.09*size+lift,hip};
    p[1]=p[0]+V{0,.40*std::cos(recline),.40*std::sin(recline)}*size+V{toss.x*.35,0,std::min(0.,toss.z)*.35};
    p[2]=p[1]+V{0,.262,-.035}*size+V{toss.x*.6,0,std::clamp(toss.z,-.34,.10)*.6};
    V raise{0,std::sin(rake),-std::cos(rake)};
    for(int s=0;s<2;s++){
        double x=s?1:-1;
        V grip=hub+V{x*rimRadius*.95,0,0}+raise*(rimRadius*.31);
        V shoulder=p[1]+V{x*.2*size,0,0};
        p[4+s*2]=grip-unit(grip-shoulder)*(.078*size)+V{0,.028,0};
        p[3+s*2]=(shoulder+p[4+s*2])*.5+V{x*.13,-.2,.05};
        p[8+s*2]={x*.13,floorY+.149*size,-.42};
        p[7+s*2]=(p[0]+p[8+s*2])*.5+V{x*.16,.3,0};
    }
    return g;
}
// The pedals tip the shoe up, which rolls blended heel skin a little lower than its bones suggest.
static double under(V p){return floorY+.014-p.y;}
// The pole arcs while a boost is drawing current. Shape depends on match time only, so replays match.
static void spark(int i,double strength,double time){
    V last=skin(M_PI,.93)+V{0,.05,.03};double z=last.z;int beat=int(time*24);
    for(int k=0;k<7;k++){
        auto noise=[&](int s){double v=std::sin((beat*12.9898+k*78.233+s*37.719+i*4.1))*43758.5453;return v-std::floor(v)-.5;};
        V next{k==6?0:noise(1)*.24,last.y+.10+.05*noise(3),k==6?z:z+noise(2)*.16};
        auto n=arcs[i][k];n.hidden=strength<=0;if(!n.hidden){aim(n,last,next);n.scale=xyz({strength,(next-last).len(),strength});}
        last=next;
    }
}
}

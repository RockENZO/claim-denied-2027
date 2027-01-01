// The golf cart after the 2007 level: crimson tub with an open tray behind a split white bench, black rear posts,
// white windscreen frame and a crowned white canopy. Cart space, nose along -z, y up from the tyres.
namespace Buggy {
constexpr double floorY=.34,bench=.73,restY=1.0,backZ=.30,recline=.12,seatX=-.29;
constexpr V hub{seatX,1.145,-.36};            // steering wheel
constexpr double rimRadius=.18,rake=.80,wind=.8;    // wind: how far full lock turns the wheel
static SCNNode *wheels[4],*steering,*binders[3];static SCNMaterial *canopy,*liner;
static SCNMaterial *gloss(int colour,double rough=.28,double metal=.12){return Dodgem::finish(colour,metal,rough);}
// A side profile, drawn as (z, y), given a width across the cart.
static SCNNode *profile(SCNNode *car,NSBezierPath *path,double width,double x,SCNMaterial *m,double round=.02){
    path.flatness=.004;
    auto shape=[SCNShape shapeWithPath:path extrusionDepth:width];shape.chamferRadius=round;shape.firstMaterial=m;
    auto n=[SCNNode nodeWithGeometry:shape];n.position=xyz({x,0,0});n.eulerAngles=xyz({0,-M_PI_2,0});[car addChildNode:n];return n;
}
static NSPoint at(double z,double y){return NSMakePoint(z,y);}
// The near half of a wheel opening, from one cut in the bottom edge to another.
static void arch(NSBezierPath *p,double z,double from,double to){[p appendBezierPathWithArcWithCenter:at(z,.278) radius:.345 startAngle:from endAngle:to clockwise:from>to];}
static void build(SCNNode *car){
    int trim=0x1b1b1f;
    auto red=gloss(0xa3142a),black=gloss(trim,.62,.02),cream=gloss(0xf1eadb,.55,0),white=gloss(0xf6f4ee,.38,0),steel=gloss(0xb9b9b6,.3,.7);
    auto panel=[&](V p,V s,SCNMaterial *m,double r=.02){auto n=box(car,p,s,0,r);n.geometry.firstMaterial=m;return n;};
    auto tube=[&](V a,V b,double r,SCNMaterial *m){auto n=pipe3(car,a,b,r,0);n.geometry.firstMaterial=m;return n;};
    // Cowl: one swept nose over the feet, with mudguards outside it.
    auto nose=[&](NSBezierPath *p){[p curveToPoint:at(-1.20,.80) controlPoint1:at(-.90,1.02) controlPoint2:at(-1.13,.93)];[p curveToPoint:at(-1.285,.46) controlPoint1:at(-1.26,.71) controlPoint2:at(-1.285,.60)];};
    auto mid=[NSBezierPath bezierPath];[mid moveToPoint:at(-.72,.32)];[mid lineToPoint:at(-.72,.985)];nose(mid);[mid lineToPoint:at(-1.25,.32)];[mid closePath];
    profile(car,mid,1.09,0,red,.012);
    for(int s:{-1,1}){
        auto wing=[NSBezierPath bezierPath];[wing moveToPoint:at(-.72,.985)];nose(wing);[wing lineToPoint:at(-1.27,.34)];[wing lineToPoint:at(-1.18,.34)];
        arch(wing,-.84,170,10);[wing lineToPoint:at(-.455,.34)];[wing curveToPoint:at(-.70,.76) controlPoint1:at(-.455,.60) controlPoint2:at(-.66,.60)];[wing closePath];
        profile(car,wing,.215,s*.648,red,.018);
        // Side and tail in one panel, cut round the back wheel and dipped where people climb in.
        auto side=[NSBezierPath bezierPath];[side moveToPoint:at(-.14,.30)];[side lineToPoint:at(-.16,.66)];[side curveToPoint:at(.30,.70) controlPoint1:at(-.10,.71) controlPoint2:at(.12,.69)];
        [side curveToPoint:at(.56,.90) controlPoint1:at(.42,.71) controlPoint2:at(.42,.90)];[side lineToPoint:at(1.20,.90)];[side curveToPoint:at(1.27,.80) controlPoint1:at(1.25,.90) controlPoint2:at(1.27,.87)];
        [side lineToPoint:at(1.27,.40)];[side lineToPoint:at(1.133,.40)];arch(side,.81,20,170);[side lineToPoint:at(.46,.30)];[side closePath];
        profile(car,side,.07,s*.722,red,.02);
        panel({s*.69,.32,-.27},{.14,.09,.42},black,.02);
        // Lamps front and back.
        auto lamp=oval(car,{s*.42,.77,-1.205},{.085,.06,.035},0xfff3cf);lamp.geometry.firstMaterial.emission.contents=rgb(0x4a4230);lamp.eulerAngles=xyz({.25,0,0});
        auto tail=panel({s*.54,.72,1.275},{.24,.085,.03},gloss(0xe2392c,.3,0),.012);tail.geometry.firstMaterial.emission.contents=rgb(0x4c0b06);
        // White windscreen frame in front, black posts behind the bench.
        tube({s*.66,.93,-.80},{s*.72,1.985,-.98},.021,white);
        tube({s*.715,.86,.50},{s*.745,1.985,.74},.021,black);
    }
    tube({-.68,1.30,-.859},{.68,1.30,-.859},.014,white);tube({-.665,.97,-.807},{.665,.97,-.807},.016,white);
    // Floor, engine cover and the inside of the wheel wells.
    panel({0,.325,-.42},{1.08,.03,.66},black,.004);
    panel({0,.47,.175},{1.38,.34,.51},red,.03);panel({0,.44,.80},{1.02,.30,.92},black,.01);
    // Open tray: floor, front and tail walls.
    panel({0,.635,.84},{1.40,.035,.84},gloss(0x7c0f20,.5),.004);
    panel({0,.76,.42},{1.40,.24,.05},red,.02);panel({0,.67,1.245},{1.42,.46,.05},red,.02);
    for(int k=-3;k<=3;k++)panel({k*.18,.657,.84},{.03,.012,.80},gloss(0x64101d,.5),.004);
    panel({0,.43,1.285},{1.54,.10,.07},black,.03);panel({0,.41,-1.285},{1.50,.11,.07},black,.03);
    // Split white bench.
    for(int s:{-1,1}){
        panel({s*.345,bench-.055,.11},{.665,.11,.46},cream,.05);
        auto back=panel({s*.345,restY,backZ+.05},{.665,.36,.10},cream,.048);back.eulerAngles=xyz({recline,0,0});
        tube({s*.345,.74,.40},{s*.345,.93,.40},.02,black);
    }
    // Dash: gauges, a glovebox and the wheel on its column.
    panel({0,.885,-.705},{1.28,.19,.05},red,.02);panel({.33,.885,-.678},{.42,.13,.012},gloss(0x7c0f20,.4),.01);
    for(int k=0;k<4;k++){
        auto dial=node(car,[SCNCylinder cylinderWithRadius:.034 height:.012],{-.13+(k%2)*.085+(k/2)*.62,.90,-.676},0xf7f4e8);dial.eulerAngles=xyz({M_PI_2,0,0});
        dial.geometry.firstMaterial.emission.contents=rgb(0x3a3833);
        auto needle=box(car,{-.13+(k%2)*.085+(k/2)*.62,.90,-.668},{.005,.040,.003},0xb41c32);needle.eulerAngles=xyz({0,0,.7-k*.5});
    }
    tube(hub+V{0,-.01,-.01},{seatX,.80,-.71},.027,black);
    auto mount=node(car,nil,hub,0);mount.eulerAngles=xyz({rake,0,0});steering=node(mount,nil,{},0);
    auto rim=node(steering,[SCNTorus torusWithRingRadius:rimRadius pipeRadius:.0155],{},0);rim.geometry.firstMaterial=black;
    for(int k=0;k<3;k++){double a=k*2*M_PI/3+M_PI_2;auto n=pipe3(steering,{0,0,0},{rimRadius*cos(a),0,rimRadius*sin(a)},.011,0);n.geometry.firstMaterial=steel;}
    oval(steering,{0,.01,0},{.045,.022,.045},trim);
    for(double x:{-.10,.08}){auto pedal=panel({seatX+x,.44,-.700},{.085,.13,.02},steel,.008);pedal.eulerAngles=xyz({-.3,0,0});}
    // Closed claims, as thick as they need to be: something for short drivers to put their feet on.
    for(int k=0;k<3;k++){
        static constexpr int covers[]={0x26406b,0x7a1f2b,0x2f5a3c};
        auto b=binders[k]=node(car,nil,{seatX+(k==1?.008:-.004),floorY,-.50},0);b.eulerAngles=xyz({0,(k-1)*.045,0});b.hidden=YES;
        box(b,{0,.5,0},{.405,.80,.262},0xf3efe2);for(double y:{.05,.95})box(b,{0,y,0},{.42,.10,.28},covers[k]);
        box(b,{0,.5,.139},{.42,1,.007},covers[k]);box(b,{-.06,.5,.1435},{.16,.62,.002},0xf4e6c4);box(b,{-.06,.5,.1448},{.11,.16,.001},0xbe1c30);
    }
    // Crowned canopy with a rolled edge, a little narrower at the front.
    auto edge=[](double a){double c=std::abs(cos(a)),s=std::abs(sin(a));return std::pow(std::pow(s/.89,7)+std::pow(c/1.26,7),-1./7);};
    auto top=[SCNNode nodeWithGeometry:Dodgem::surfaceOf(15,97,true,^V(double u,double v){
        double a=-v*2*M_PI,r=edge(a),in,y;
        // Four slopes up to a blunt peak, as on the original's vinyl roof, so there is a lit side and a shaded one.
        if(u<.55){in=std::max(.004,u/.55*.95);y=2.152-.13*std::hypot(in,.16);}
        else if(u<.8){double t=(u-.55)/.25*M_PI;in=.95+.05*sin(t);y=1.991+.036*cos(t);}
        else{in=std::max(.004,.95*(1-(u-.8)/.2));y=1.955;}
        V p{r*in*sin(a),y,-r*in*cos(a)};if(p.z<0)p.x*=1+p.z*.07;return p;
    })];
    // Vinyl a shade under white: anything paler burns out in the sun and under the night lamp.
    canopy=top.geometry.firstMaterial=gloss(0xdedbd2,.62,0);[car addChildNode:top];
    // From the seats it is a stretched headliner over three bows. The sky picture is black underneath, so what the grass
    // throws back up has to be painted in.
    auto under=[SCNNode nodeWithGeometry:Dodgem::surfaceOf(9,97,true,^V(double u,double v){
        double a=v*2*M_PI,in=std::max(.004,.945*(1-u)),r=edge(a);V p{r*in*sin(a),1.9505+.002*(1-in*in),-r*in*cos(a)};if(p.z<0)p.x*=1+p.z*.07;return p;
    })];
    liner=under.geometry.firstMaterial=gloss(0x9c988a,.95,0);liner.emission.contents=rgb(0x4b4d42);under.castsShadow=NO;[car addChildNode:under];
    auto bow=gloss(0x55534b,.7,0);bow.emission.contents=rgb(0x1a1b17);
    for(double z:{-.62,.0,.62})tube({-.80*(z<0?1+z*.07:1),1.944,z},{.80*(z<0?1+z*.07:1),1.944,z},.011,bow).castsShadow=NO;
    for(int side:{-1,1})for(int j=0;j<2;j++){
        auto w=wheels[2*j+(side>0)]=node(car,nil,{side*.66,.278,j?.81:-.84},0);
        auto tyre=node(w,[SCNTube tubeWithInnerRadius:.150 outerRadius:.262 height:.205],{},0x17171a);tyre.eulerAngles=xyz({0,0,M_PI_2});tyre.geometry.firstMaterial.shininess=.1;
        for(int e:{-1,1}){auto wall=node(w,[SCNTorus torusWithRingRadius:.222 pipeRadius:.055],{e*.052,0,0},0x1c1c1f);wall.eulerAngles=xyz({0,0,M_PI_2});}
        auto dish=node(w,[SCNCylinder cylinderWithRadius:.158 height:.17],{},0);dish.eulerAngles=xyz({0,0,M_PI_2});dish.geometry.firstMaterial=cream;
        auto cap=node(w,[SCNCylinder cylinderWithRadius:.062 height:.215],{},0);cap.eulerAngles=xyz({0,0,M_PI_2});cap.geometry.firstMaterial=steel;
        for(int k=0;k<5;k++)oval(w,{side*.088,.108*cos(k*M_PI*.4),.108*sin(k*M_PI*.4)},{.008,.02,.02},trim);
    }
    auto plate=node(car,[SCNPlane planeWithWidth:.56 height:.17],{0,.72,1.2725},::white);
    plate.geometry.firstMaterial.diffuse.contents=drawn(390,118,^{wash(0,0,390,118,0xfaf2ce);print(@"NO COVER",195,6,62,0x30212b);});
}
struct Fit {double sole=0,ball=-.5,belly=.10;int who=-1;float girth=9;double size=0,y=.89,z=.14,room=.08,tuck=0,air=0;};   // room: how far the thighs can rise before the rim stops them; tuck: short legs hang this far off the floor; belly: how far the trunk can swing forward before the rim stops it; air: daylight left under the seat of the trousers
static Fit fit;
// Arms, spine and legs of whoever drives, in cart space. steer turns the wheel under the hands; brow shades the eyes.
static Game pose(double size,V sway,double steer,double brow,double clock){
    Game g;g.phase=Game::Fall;g.stature=size;g.time=clock;g.side={1,0,0};auto &p=g.body;
    V lean{sway.x,0,std::clamp(sway.z,-std::min(.18,fit.belly*1.5),.012)};
    double rise=std::min(sway.y+.35*std::abs(sway.x),fit.room);   // leaning over lifts one hip off the cushion
    p[0]={seatX+sway.x*.08,fit.y+rise,fit.z};
    p[1]=p[0]+unit(V{0,std::cos(recline),std::sin(recline)}*(.4*size)+lean)*(.4*size);
    p[2]=p[1]+unit(V{0,.262,-.035}*size+lean*.7)*(.264*size);
    V up{0,std::sin(rake),-std::cos(rake)};
    for(int s=0;s<2;s++){
        double x=s?1:-1,turn=x*1.3+steer*wind;
        V grip=hub+V{std::sin(turn)*rimRadius,0,0}+up*(std::cos(turn)*rimRadius);
        V shoulder=p[1]+V{x*.2*size,0,0};
        V hand=grip-unit(grip-shoulder)*(.078*size)+V{0,.026,0};
        V bend=(shoulder+hand)*.5+V{x*.15,-.2,.04};
        if(s&&brow>0){
            // The original's driver looks for the first tee under one hand while he waits.
            V salute=p[2]+V{.20,.0,-.125}*size,out=(shoulder+salute)*.5+V{.25,.05,-.06};
            hand=hand+(salute-hand)*brow+V{.05,0,-.06}*std::sin(brow*M_PI);bend=bend+(out-bend)*brow;
        }
        p[4+s*2]=hand;p[3+s*2]=bend;
        p[8+s*2]={seatX+x*.115,floorY+.149*size+fit.tuck+std::max(0.,rise),std::max(-.71+.23*size,fit.z-.47*size-.02-.05*std::max(0.f,fit.girth)*std::clamp((1-size)*12,0.,1.))};   // short thick calves need the feet further out
        p[7+s*2]=(p[0]+p[8+s*2])*.5+V{x*.06,.3,-.22};
    }
    return g;
}
static double brow(const Golf &g){return g.phase==Golf::Ready?0:Game::ease((g.clock-.45)/.4)*(1-Game::ease((g.clock-2.55)/.5));}
static double under(V p){return p.z>-.72&&p.z<-.10?floorY+.012-p.y:-1;}
// steer and brow as given to pose(): the hands go round with the rim, and the right one leaves it to shade the eyes.
static Clasp hand(int s,double steer,double brow){
    float on=float(1-Game::ease(brow/.3));return onRim(s,hub,rake,rimRadius,(s?1.3:-1.3)+steer*wind,s?on:1,s?on:1);
}
static void dress(SCNNode *driver,const Game &g,float strain,double steer=0,double brow=0){
    V shoe{0,-.115,-.1};
    held.on=true;held.under=[](F3 p){return under({p.x,p.y,p.z});};
    for(int s=0;s<2;s++)extra.hold[s]=hand(s,steer,brow);
    extra.seated=1;animateRunner(g,driver,fabric,&shoe,strain);held={};extra.seated=0;extra.grab(0,0);
}
// Top of the cushion, rounded off toward its front edge.
static double roll(double z){double t=std::clamp(.05-(z+.12),0.,.05);return bench-.05+std::sqrt(.0025-t*t);}
static double rimDepth(V p){
    V d=p-hub;double c=std::cos(rake),s=std::sin(rake),y=d.y*c+d.z*s,z=-d.y*s+d.z*c;
    return .0155-std::hypot(std::hypot(d.x,z)-rimRadius,y);
}
// Slide this body onto the bench: thighs on the cushion, back (or rucksack) against the rest.
static void settle(SCNNode *driver,double size){
    if(fit.who==look&&fit.girth==bulk&&fit.size==size)return;
    fit=Fit{};fit.who=look;fit.girth=bulk;fit.size=size;fit.y=bench+.17*size;fit.z=.12;
    for(int pass=0;pass<14;pass++){
        dress(driver,pose(size,{},0,0,0),0);
        auto src=[driver.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
        auto bytes=(const char*)src.data.bytes+src.dataOffset;double back=-9,low=9,dip=0;
        for(NSInteger k=0;k<src.vectorCount;k++){
            auto p=(const float*)(bytes+k*src.dataStride);
            if(std::abs(p[0]-seatX)>.26)continue;
            if(p[1]>.81&&p[1]<1.19)back=std::max(back,p[2]-(p[1]-restY)*std::tan(recline));
            if(p[2]>fit.z+.02&&p[2]<.36&&p[1]>.5)low=std::min(low,double(p[1]));
            if(p[2]>-.10&&p[2]<fit.z+.02&&p[1]>.5)dip=std::max(dip,std::min(roll(p[2])-.016-p[1],p[2]+.12));
        }
        double gap=.08;
        for(NSInteger k=0;k<src.vectorCount;k++){
            auto p=(const float*)(bytes+k*src.dataStride);
            if(p[1]<.7||p[1]>hub.y-.05||p[2]>fit.z||p[2]<hub.z||std::abs(p[0]-seatX)>.3)continue;
            for(double up=0;up<gap;up+=.004)if(rimDepth({p[0],p[1]+up,p[2]})>-.002){gap=up;break;}
        }
        fit.room=gap;
        double dy=bench-.016-low,dz=backZ+.008-back;
        // Short arms: perch forward until both hands stay on the rim from lock to lock.
        auto at=[&](int j){return rig[j].simdPosition+simd_act(rig[j].simdOrientation,restPos[j]*float(size));};
        double arm=(simd_distance(restPos[13],restPos[14])+simd_distance(restPos[14],restPos[15]))*size;
        double over=-9;
        for(double turned:{-1.,0.,1.})for(int s=0;s<2;s++){auto c=hand(s,turned,0);F3 want=c.at+simd_act(c.frame,railWrist(palmOf(independent(look)?look:-1,s),s,size,c.radius));
            over=std::max(over,simd_distance(at(13+8*s),want-F3{0,float(dy),0})-arm*.975);}
        dz=std::min(dz,-over*1.05);
        fit.air=low-bench;
        fit.tuck=std::clamp(fit.tuck+(dip-(gap<.004?.0095:.003))*1.2,0.,.16);
        fit.y+=dy*.9;fit.z+=dz*.9;if(std::abs(dy)+std::abs(dz)<.001&&dip<.004)break;
    }
    // Where the soles ended up decides how many files go under them.
    dress(driver,pose(size,{},0,0,0),0);
    auto src=[driver.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
    auto bytes=(const char*)src.data.bytes+src.dataOffset;double sole=9,toe=9,heel=-9;
    auto feet=[&](auto see){for(NSInteger k=0;k<src.vectorCount;k++){auto p=(const float*)(bytes+k*src.dataStride);if(p[1]<.7&&p[2]<-.1&&std::abs(p[0]-seatX)<.35)see(p);}};
    feet([&](const float *p){sole=std::min(sole,double(p[1]));});
    feet([&](const float *p){if(p[1]<sole+.03){toe=std::min(toe,double(p[2]));heel=std::max(heel,double(p[2]));}});
    for(NSInteger k=0;k<src.vectorCount;k++){
        auto p=(const float*)(bytes+k*src.dataStride);if(p[1]<.95||p[1]>1.32||p[2]<hub.z+.05||std::abs(p[0]-seatX)>.17)continue;
        for(double on=0;on<fit.belly;on+=.004)if(rimDepth({p[0],p[1],p[2]-on})>-.004){fit.belly=on;break;}
    }
    fit.sole=sole-floorY;fit.ball=std::clamp((toe+heel)/2,-.575,-.26);
    const int files=fit.sole<.02?0:std::min(3,int(std::ceil(fit.sole/.055)));
    for(int k=0;k<3;k++){binders[k].hidden=k>=files;if(k>=files)continue;double thick=fit.sole/files;binders[k].position=xyz({seatX+(k==1?.008:-.004),floorY+k*thick,fit.ball});binders[k].scale=xyz({1,thick,1});}
}
// The shortest way out of the bodywork for a leg that is leaving through the doorway, in cart space.
static V berth(V p){
    const double x=std::abs(p.x),side=p.x<0?-1:1;
    if(x>.7575||p.z<-1.3||p.z>1.28||p.y>.985||p.y<0)return {};
    // Front mudguard with the wheel in it: back inside, back into the doorway, over it, or on outward.
    const double back=Golf::guard(std::max(.34,p.y))-p.z,over=.985-p.y;
    if(x>.5385&&back>0){
        const double in=x-.5385,out=.7575-x,by=std::min({in,out,back,over});
        return by==in?V{-side*in,0,0}:by==out?V{side*out,0,0}:by==back?V{0,0,back}:V{0,over,0};
    }
    // Cowl and dash in front of the feet.
    if(x<=.5385&&p.z<-.722)return p.y>.32?over<-.722-p.z?V{0,over,0}:V{0,0,-.722-p.z}:V{};
    // Seat and side panel: up over them, or off the front edge.
    if(x>.68&&p.z>-.15&&p.z<.30){const double up=(p.z<0?.68:.705)-p.y,out=.7575-x;return up<=0?V{}:up<out?V{0,up,0}:V{side*out,0,0};}
    if(x<.67&&p.z>-.12&&p.z<.34){const double up=roll(p.z)-.02-p.y,ahead=p.z+.12;return up<=0?V{}:up<ahead?V{0,up,0}:V{0,0,-ahead};}
    return {};
}
// How far a point has gone into the bodywork, with the name of the part.
template<class F> static void solids(V p,F hit){
    struct Part {V lo,hi;const char *name;};
    static constexpr Part parts[]={{{-.76,.10,-.72},{.76,.34,-.10},"floor"},{{-.755,.30,-1.29},{.755,.98,-.722},"cowl"},{{-.64,.79,-.73},{.64,.98,-.68},"dash"},
        {{-.69,.30,-.08},{.69,.63,.43},"seat box"},{{-.755,.30,.40},{.755,.90,1.28},"tray"},{{-.89,1.955,-1.26},{.89,2.06,1.26},"canopy"}};
    for(auto &b:parts){double d=std::min({p.x-b.lo.x,b.hi.x-p.x,p.y-b.lo.y,b.hi.y-p.y,p.z-b.lo.z,b.hi.z-p.z});if(d>0)hit(d,b.name);}
    // Upholstery gives 2 cm under the driver and against the calves; only what goes past that counts.
    if(std::abs(p.x)<.67&&p.z>-.12&&p.z<.34&&p.y<bench&&p.y>.55)hit(std::min(roll(p.z)-.02-p.y,p.z+.10),"cushion");
    double face=backZ+(p.y-restY)*std::tan(recline)+.015;
    if(std::abs(p.x)<.67&&p.y>.82&&p.y<1.18&&p.z>face&&p.z<face+.09)hit(std::min({p.z-face,1.18-p.y}),"seat back");
}
}

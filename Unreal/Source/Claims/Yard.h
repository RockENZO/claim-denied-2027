#pragma once
#include "People.h"
namespace Roof {
// The block behind the launch garden, in metres. Distance from the sling runs along -z.
// Garden, patio and trampoline, court and greenhouse, pool, repair shop, live road, building site.
struct Yard {
    enum Goal {Glasshouse,Parked,Smash,Slide,Pool,Bay,Traffic,Forward,GoalCount};
    static constexpr double side=14.4,back=93,kerb=59.6,verge=70.4;
    struct Solid {V c,h;double bounce;};
    static constexpr Solid solids[]={
        // Picket fence over the sunflower bed, hedge, then the fences between neighbours.
        {{0,.55,-9.3},{15,.55,.16},.2},{{0,.22,-8.5},{6.6,.22,.5},.15},{{0,.62,-22.6},{15,.62,.42},.04},
        {{0,.8,-33.8},{15,.8,.16},.2},{{0,.8,-45.4},{15,.8,.16},.2},{{0,.65,-58.8},{15,.65,.15},.2},
        // Corrugated fence with the site gate, and the tall boundary fence.
        {{-18.1,1.05,-71.6},{15.9,1.05,.16},.3},{{18.1,1.05,-71.6},{15.9,1.05,.16},.3},{{0,2.2,-93.2},{16,2.2,.25},.25},
        // Slide, hoop post, greenhouse plinth.
        {{3.3,.85,-17.4},{.35,.85,1.1},.3},{{-.5,1.7,-32.7},{.14,1.7,.14},.3},
        {{9.5,.3,-24.2},{3.5,.3,.16},.2},{{9.5,.3,-31.2},{3.5,.3,.16},.2},{{6.1,.3,-27.7},{.16,.3,3.5},.2},{{12.9,.3,-27.7},{.16,.3,3.5},.2},
        // Pool house, diving board.
        {{11.4,1.2,-40},{1.6,1.2,1.6},.2},{{-6.1,.55,-39.5},{1.5,.07,.28},.6},
        // Repair shop: side and back walls, lintel over the open door, flat roof.
        {{2.9,1.8,-52.5},{.2,1.8,4.5},.2},{{13.1,1.8,-52.5},{.2,1.8,4.5},.2},{{8,1.8,-57.1},{5.3,1.8,.2},.2},
        {{8,3.75,-48},{5.3,.45,.2},.2},{{8,4,-52.5},{5.3,.2,4.7},.2},
        // Wrecks in the yard: the white car with its bonnet up, and the red one behind it.
        {{-2.6,.62,-50.6},{.86,.37,2.1},.22},{{-2.6,1.15,-50.9},{.72,.28,1.0},.22},
        {{-6.6,.55,-55.6},{2.1,.4,.86},.22},{{-12.3,1.1,-55.8},{1.3,1.1,1.1},.2},
        // House frame, lumber stack and slabs on the site.
        {{-6,1.3,-85.6},{.12,1.3,.12},.3},{{-1.2,1.3,-85.6},{.12,1.3,.12},.3},{{-3.6,2.55,-85.6},{2.5,.12,.12},.3},
        {{-1.2,1.3,-81},{.12,1.3,.12},.3},{{-1.2,2.55,-83.3},{.12,.12,2.4},.3},{{-9.6,.4,-79},{1.1,.4,2},.2},
        {{7.05,.39,-27.7},{.46,.39,3.1},.2},{{11.95,.39,-27.7},{.46,.39,3.1},.2},     // greenhouse benches
        {{-.5,3.15,-32.45},{.72,.5,.05},.45}      // backboard
    };
    static constexpr int parkedA=22,parkedB=23;
    // Water: an oval pool with a vertical wall, and the shallow site pond.
    static constexpr V pool={0,-.12,-39.5},pond={5.2,-.10,-83};
    static constexpr double poolA=5,poolB=3.1,poolDeep=1.9,pondA=6,pondB=4.3,pondDeep=.75;
    static double oval(double x,double z,V c,double a,double b){double u=(x-c.x)/a,v=(z-c.z)/b;return u*u+v*v;}
    static bool inPool(double x,double z){return oval(x,z,pool,poolA,poolB)<1;}
    // Metres outside the pool's edge, negative over the water, and which way is out. Good near the edge, where it is asked.
    static double rim(V p,V &out){
        const double u=(p.x-pool.x)/poolA,v=(p.z-pool.z)/poolB,k=std::max(1e-6,std::hypot(u,v));
        V slope={u/(poolA*k),0,v/(poolB*k)};const double steep=slope.len();out=slope*(1/steep);return (k-1)/steep;
    }
    static bool inPond(double x,double z){return oval(x,z,pond,pondA,pondB)<1;}
    static double ground(double x,double z){
        if(inPool(x,z))return -poolDeep;
        double q=oval(x,z,pond,pondA,pondB);
        if(q<1)return -pondDeep*std::min(1.,(1-q)*2.2);
        double m=oval(x,z,{12.2,0,-83.5},3.4,4.2);
        return m<1?1.7*(1-m)*(1-m):0;
    }
    // How far a point of a drawn body is under the ground, negative above it. ground() falls 1.9 m at the pool's edge, and a
    // sleeve or a lock of hair a centimetre past it was pulled all the way up to the deck. Here both sides meet at the edge.
    static double depth(V p){
        V out;const double beyond=rim(p,out);
        if(beyond>1)return ground(p.x,p.z)-p.y;
        if(beyond>=0)return p.y<0?std::min(-p.y,beyond):-p.y;
        return std::max(-poolDeep-p.y,-std::hypot(3*beyond,std::max(0.,p.y)));
    }
    static double surfaceAt(double x,double z){return inPool(x,z)?pool.y:inPond(x,z)?pond.y:ground(x,z);}
    static constexpr V mat={7.6,.95,-14.2};           // trampoline bed
    static constexpr double matHalf=2.2;
    static bool onMat(V p){return std::abs(p.x-mat.x)<matHalf&&std::abs(p.z-mat.z)<matHalf;}
    static bool inBay(V p){return p.x>3.1&&p.x<12.9&&p.z<-48.1&&p.z>-56.9&&p.y<3.7;}
    // Greenhouse glazing. The frame stays, the panes do not.
    static constexpr int paneCount=24;
    std::array<double,paneCount> shattered{};         // clock time of the break, 0 while whole
    static Solid pane(int i){
        int face=i/4,k=i%4;double along=(k-1.5)*1.7;
        switch(face){
            case 0:return {{9.5+along,1.55,-24.2},{.83,.93,.1},0};
            case 1:return {{9.5+along,1.55,-31.2},{.83,.93,.1},0};
            case 2:return {{6.1,1.55,-27.7+along},{.1,.93,.83},0};
            case 3:return {{12.9,1.55,-27.7+along},{.1,.93,.83},0};
            case 4:return {{7.8,3.05,-27.7+along},{1.65,.5,.83},0};
        }
        return {{11.2,3.05,-27.7+along},{1.65,.5,.83},0};
    }
    // Roof panes lean, so test against the slope instead of their box.
    static double roofGap(V p){return p.y-(2.5+1.15*(1-std::abs(p.x-9.5)/3.4));}
    enum Kind:uint8_t {Carton,Block,Chair,Table,Trike,Pot,Float,Lounger,Tyre,Cabinet,Bike,Drum,Cone,Mixer,Toolbox,Loo,Picnic,KindCount};
    struct Spec {V h;double mass;int fee;const char *name;};
    static const Spec& spec(int k){
        static constexpr Spec table[]={
            {{.5,.5,.5},14,40,"carton"},{{.4,.2,.2},16,40,"cinder block"},{{.34,.45,.34},9,60,"garden chair"},{{.6,.38,.6},22,90,"patio table"},
            {{.3,.28,.42},6,70,"tricycle"},{{.2,.24,.2},7,40,"prize marrow"},{{.62,.16,.62},2,60,"pool toy"},{{.34,.2,.9},11,60,"sun lounger"},
            {{.33,.12,.33},10,40,"tyre"},{{.42,.7,.28},75,150,"tool chest"},{{.26,.5,.95},120,150,"motorbike"},{{.3,.45,.3},24,70,"oil drum"},
            {{.17,.35,.17},4,30,"traffic cone"},{{.45,.65,.6},130,160,"cement mixer"},{{.3,.13,.16},9,50,"toolbox"},{{.55,1.15,.55},85,250,"portable toilet"},
            {{.76,.38,.74},42,110,"picnic table"}
        };
        return table[k];
    }
    struct Loose {
        V p,v;Kind kind=Carton;bool hit=false;
        double spin=0,omega=0,tip=0,tipRate=0,toward=0;
        const V& half()const{return spec(kind).h;}
        // Upright boxes keep their footprint. A toppled one lies along its fall line.
        V extent()const{
            V h=half();double c=std::cos(tip),s=std::sin(tip),flat=std::max(h.x,h.z);
            double reach=h.y*s;
            return {flat*(tip>.05?c:0)+(tip>.05?0:h.x)+reach*std::abs(std::sin(toward)),h.y*c+std::min(h.x,h.z)*s,
                    flat*(tip>.05?c:0)+(tip>.05?0:h.z)+reach*std::abs(std::cos(toward))};
        }
        void kick(V at,V dv){
            V arm=at-p,h=half();
            omega=std::clamp(omega+2.2*(arm.z*dv.x-arm.x*dv.z)/(h.x*h.x+h.z*h.z),-9.,9.);
            double push=std::hypot(dv.x,dv.z);
            if(tip<.05&&push>.6&&h.y>h.x*.8)toward=std::atan2(dv.x,dv.z);
            // Hit above the middle, or hard enough to trip on its own base.
            if(h.y>std::min(h.x,h.z)*.8)tipRate+=push*(arm.y+h.y*.55)/(h.y*h.y+h.x*h.x)*.75;
            tipRate=std::min(tipRate,9.);
            v=v+dv;
        }
    };
    static constexpr int looseCount=60;
    std::array<Loose,looseCount> loose{};
    using Dent=Chassis::Dent;
    // A rigid body like the street's cars. x runs along the lane, off is how far it has been pushed across it.
    struct Vehicle:Chassis {
        double x=0,cruise=0,noticed=0,off=0;
        int lane=0,kind=0,model=SedanB;
        double dir()const{return lane?-1:1;}
        double z()const{return (lane?-67.2:-62.8)+off;}
        double base()const{return lane?-1.5707963267948966:1.5707963267948966;}
        double turn()const{return yaw-base();}
        bool upset()const{return w!=0||slip!=0||yaw!=base();}
        double length()const{return kind?3.5:shape(model).half;}
        double width()const{return kind?1.12:shape(model).wide;}
        // Car axes (x forward along the lane, z across) to the world, turned with the body.
        V at(V local)const{double c=std::cos(turn()),n=std::sin(turn());V l={local.x*dir(),0,local.z};
            return {x+l.x*c-l.z*n,local.y+heave,z()+l.x*n+l.z*c};}
        // World offset to the car's unturned axes about its centre.
        V straighten(V d)const{double c=std::cos(-turn()),n=std::sin(-turn());return {d.x*c-d.z*n,d.y,d.x*n+d.z*c};}
        V unstraighten(V d)const{double c=std::cos(turn()),n=std::sin(turn());return {d.x*c-d.z*n,d.y,d.x*n+d.z*c};}
        Footprint footprint()const{return {{x,0,z()},forward(),length(),width()};}
    };
    // Sedan (each model its own body and cabin), flatbed with lumber, flatbed with mattresses.
    struct Part {V c,h;bool soft;};
    static const std::array<Part,3>& parts(int kind){
        static constexpr std::array<Part,3> sedan={{{{0,.62,0},{2.1,.37,.86},false},{{-.15,1.18,0},{1.05,.25,.72},false},{{0,.62,0},{0,0,0},false}}};
        static constexpr std::array<Part,3> lumber={{{{2.35,1.35,0},{.95,1.1,1.05},false},{{-.95,.95,0},{2.45,.2,1.12},false},{{-.95,1.42,0},{2.2,.27,.95},false}}};
        static constexpr std::array<Part,3> beds={{{{2.35,1.35,0},{.95,1.1,1.05},false},{{-.95,.95,0},{2.45,.2,1.12},false},{{-.95,1.50,0},{2.3,.35,1.05},true}}};
        return kind==0?sedan:kind==1?lumber:beds;
    }
    static std::array<Part,3> parts(const Vehicle &c){
        if(c.kind)return parts(c.kind);
        const Shape &s=shape(c.model);constexpr double clearance=.25;
        return {{{{0,(clearance+s.waist)*.5,0},{s.half,(s.waist-clearance)*.5,s.wide},false},
                 {{s.cabinAt,(s.waist+s.roof)*.5,0},{s.cabin,(s.roof-s.waist)*.5,s.wide*.86},false},{{0,.62,0},{0,0,0},false}}};
    }
    static constexpr int vehicleCount=8;
    static constexpr double loop=56;
    std::array<Vehicle,vehicleCount> traffic{};
    // The car on the lift. A hard knock lets the hydraulics go, and a body underneath stops it.
    double lift=1.75,liftRate=0,liftShake=0;bool leaking=false;
    static constexpr V hoist={8.6,0,-53.2};
    Solid raised()const{return {{hoist.x,lift+.55,hoist.z},{.86,.5,2.1},.15};}
    // Round bars: the swing frame, four splayed legs under one beam.
    struct Rod {V a,b;double r;};
    static constexpr Rod frame[]={{{-.9,0,-18.55},{-.9,2.35,-17.6},.045},{{-.9,0,-16.65},{-.9,2.35,-17.6},.045},
        {{2.5,0,-18.55},{2.5,2.35,-17.6},.045},{{2.5,0,-16.65},{2.5,2.35,-17.6},.045},{{-1,2.35,-17.6},{2.6,2.35,-17.6},.05}};
    // Swings hang on chains. Angle is positive with the seat toward the pool.
    struct Swing {double angle=.1,rate=0;};
    std::array<Swing,2> swing{};
    static constexpr double beam=2.35,chain=1.77,seatMass=4;
    static V pivot(int k){return {.1+1.35*k,beam,-17.6};}
    // Hoop: a sprung rim that stays bent after a hard hang, and a net that drags and swings.
    static constexpr V hoop={-.5,2.85,-32.16};static constexpr double hoopR=.23;
    double droop=0,droopRate=0;bool bent=false;V net{},netPace{};
    // Sunflowers in the raised bed. Bend is the lean of the stem along x and z.
    static constexpr int flowerCount=64;
    struct Flower {float x=0,z=0,rx=0,rz=0;bool broken=false,off=false,landed=false;float at[3]{},pace[3]{};};
    std::array<Flower,flowerCount> flowers{};
    static V root(int i){return {-6.3+.2*i+.05*std::sin(i*5.),.42,-8.5+.24*std::sin(i*2.3)};}
    static double stem(int i){return .5+.17*std::sin(i*3.7);}
    // The dog wanders the launch garden, scratches, and gets out of the way faster than anybody else.
    struct Dog {enum Mode:uint8_t {Scratch,Walk,Flee,Sniff} mode=Scratch;V p{-3.4,0,-4.6},v{};double yaw=.9,phase=0,wait=4,sit=1,bark=-9;int spot=0;bool bumped=false;};
    Dog dog;
    // Round shrubs against the fences. They take the weight of a landing, spring back, and stop nobody dead.
    struct Shrub {double x,z,r,h;};
    static constexpr Shrub shrubs[]={{5.2,-21.2,.72,1.05},{7.5,-21.3,.62,.9},{12.6,-21.1,.78,1.1},{-6.3,-32.6,.74,1.05},{4.3,-32.6,.66,.95},
        {-9.6,-44.2,.80,1.15},{-3.6,-44.3,.72,1.05},{2.9,-44.3,.76,1.1},{8.7,-44.2,.68,1.0}};
    static constexpr int shrubCount=sizeof(shrubs)/sizeof(shrubs[0]);
    struct Bush {float x=0,z=0,rx=0,rz=0,press=0;};
    std::array<Bush,shrubCount> bushes{};
    double rustle=-9;
    static constexpr double dogMass=24;
    // People on the block, west to east as the 2007 level has them, plus our site worker.
    enum Who {Neighbour,Bather,Mechanic,Courier,Worker,crowd};
    // notice: how long before the landing they look up. reaction comes off that.
    struct Post {double x,z,yaw,range,pace,notice,reaction,legs;People::Role role;};
    static constexpr Post posts[crowd]={{10.7,-18.2,2.6,0,0,.70,.40,2.2,People::Magenta},{7.2,-41.4,-1.2,0,0,.70,.50,1.8,People::Cap},{-9.9,-51.7,3.3,0,0,.65,.42,2.2,People::Magenta},
        {-3,-70.1,1.5708,6.5,1.1,.72,.36,2.4,People::Magenta},{-1.4,-78.2,.3,0,0,.66,.36,2.2,People::Cap}};
    struct Person:People::Walker {double yaw=0,walk=0,rest=0,grudge=0;V home;People::Recovery up;};
    std::array<Person,crowd> people{};
    int bystanders()const{int n=0;for(auto &w:people)n+=w.struck;return n;}
    double clock=0;
    double sag=0;                                     // trampoline bed depth, for drawing and the next push
    struct Splash {V at;double time=-9,size=0;};
    std::array<Splash,4> splash{};int splashes=0;
    int smashed=0,salvage=0,lastKind=-1;double smashedAt=-9;int parkedDents=0;std::array<Dent,6> parkedDent{};

    Yard(){
        int n=0;
        auto add=[&](Kind k,double x,double z,double y=0,double spin=0){
            Loose &o=loose[n++];o.kind=k;o.spin=spin;o.p={x,y+spec(k).h.y+std::max(0.,ground(x,z)),z};
        };
        add(Table,-8,-14.4);for(double a:{.5,2.4,4.4})add(Chair,-8+1.35*std::sin(a),-14.4+1.35*std::cos(a),0,a);
        add(Trike,1.2,-13,0,.7);
        for(int i=0;i<6;i++)add(Pot,i%2?11.9:7.1,-25.6-1.9*(i/2),.78);
        add(Float,1.6,-39.2,pool.y-.02);add(Float,-2.1,-40.4,pool.y-.02,1);
        add(Lounger,5.9,-36.9,0,.3);add(Lounger,7.3,-37.1,0,.3);
        for(int i=0;i<4;i++)add(Bike,-12.6+1.35*i,-49.6-.3*(i%2));
        for(int i=0;i<9;i++)add(Tyre,i<5?4.1:11.9,-50.3,.24*(i<5?i:i-5));
        add(Cabinet,11.8,-55.9);add(Cabinet,10.8,-56.1);
        for(int i=0;i<3;i++)add(Drum,.6+.7*(i%2),-55.9-.7*(i/2));
        for(double x:{-9.,-3.,3.,9.})add(Cone,x,-60.6);
        for(int i=0;i<5;i++)add(Carton,-4.9+1.03*(i%3)+.5*(i/3),-75.6,1.*(i/3));
        for(int i=0;i<5;i++)add(Carton,-4.4+1.03*(i%3)+.5*(i/3),-77.2,1.*(i/3));
        for(int i=0;i<6;i++)add(Block,2.2+.85*(i%2),-75.9-.45*(i%3==2),.4*((i/2)%2+(i>3?1:0)));
        add(Mixer,-.2,-80.2,0,.4);add(Toolbox,-3.4,-81.6,0,.2);add(Loo,10.2,-75.2);
        for(;n<looseCount-2;)add(Cone,-8+n%7*2.4,-72.8);
        add(Picnic,1.2,-48.3,0,.12);add(Picnic,.9,-52.4,0,-.16);       // where the shop has lunch
        for(int i=0;i<vehicleCount;i++){
            auto &c=traffic[i];c.lane=i%2;c.kind=i==2||i==5?2:i==1||i==6?1:0;
            constexpr int bodies[]={SedanB,Wagon,Hatch,SedanA};c.model=bodies[i/2];
            c.mass=c.kind?5200:shape(c.model).mass;c.yaw=c.base();
            c.spread=c.kind?(4*3.5*3.5+4*1.12*1.12)/12:spread(shape(c.model));
            c.x=-loop+(i/2)*28.+(i%2?9:0);if(c.lane)c.x=-c.x;
            c.cruise=c.v=c.lane?9.6:11.2;
        }
        for(int i=0;i<crowd;i++){auto &w=people[i];w.home=w.p={posts[i].x,0,posts[i].z};w.yaw=posts[i].yaw;w.phase=i*1.7;place(i);}
    }
    void ripple(V at,double size){
        if(size<.6)return;
        auto &s=splash[splashes++%splash.size()];s={at,clock,std::min(size,24.)};
    }
    void spoil(Loose &o){
        if(o.hit)return;
        o.hit=true;smashed++;salvage+=spec(o.kind).fee;lastKind=o.kind;smashedAt=clock;
    }
    static V boxNormal(V d,V h,double r,V was,double &depth){
        // Leave through the face the point came in by, so a fast limb cannot pop out of the far side.
        V over={h.x+r-std::abs(d.x),h.y+r-std::abs(d.y),h.z+r-std::abs(d.z)};
        depth=std::min({over.x,over.y,over.z});
        if(depth<=0)return {};
        double best=1e9;V n;
        auto face=[&](double o,double w,double half,V axis,double sign){
            bool outside=std::abs(w)>=half+r-.02;
            double rank=o+(outside?0:100);
            if(rank<best){best=rank;depth=o;n=axis*std::copysign(1.,outside?w:sign);}
        };
        face(over.x,was.x,h.x,{1,0,0},d.x);face(over.y,was.y,h.y,{0,1,0},d.y);face(over.z,was.z,h.z,{0,0,1},d.z);
        // Fully crossed the middle: push back the long way round.
        V half=h;double along=dot(d,n),reach=std::abs(n.x)*half.x+std::abs(n.y)*half.y+std::abs(n.z)*half.z+r;
        depth=reach-along;return n;
    }
    struct Report {int part=0;double speed=0,slide=0;unsigned goals=0;bool soft=false,touched=false,aboard=false;int vehicle=-1;};
    // One contact: remove the approach speed, rub along the surface, bounce. Returns the velocity change.
    static V press(Game &m,int i,V n,double depth,double bounce,double rub,V surface,double pain,Report &r){
        V &q=m.body[i],&old=m.prev[i];
        V v=q-old-surface*dt;double inward=std::max(0.,-dot(v,n));
        V tangent=v+n*inward;
        if(inward/dt*pain>r.speed){r.part=i;r.speed=inward/dt*pain;}
        r.slide=std::max(r.slide,tangent.len());r.touched=true;
        q=q+n*depth;
        V after=tangent*(1-std::min(.4,inward*rub/(1e-6+tangent.len())))+n*(bounce*inward);
        old=q-surface*dt-after;
        return (after-v)*(1/dt);
    }
    static V facing(double yaw){return {std::sin(yaw),0,-std::cos(yaw)};}
    void place(int i){
        auto &w=people[i];
        w.p.y=std::max(0.,ground(w.p.x,w.p.z));
        People::balance(w,posts[i].role,facing(w.yaw),w.walk>.5,People::shuffle(posts[i].role));
        if(w.grudge>0)People::complain(w,std::min({1.,w.grudge/.35,(fume-w.grudge)/.35})*std::max(0.,1-3*w.alarm),clock);
    }
    static constexpr double fume=2.4;                // how long they shake a fist
    // Room for somebody to stand: off the water, clear of walls and furniture.
    bool clear(double x,double z)const{
        if(inPool(x,z)||inPond(x,z)||std::abs(x)>side-.5)return false;
        for(auto &b:shrubs)if(std::hypot(x-b.x,z-b.z)<b.r+.1)return false;
        for(auto &s:solids)if(s.c.y-s.h.y<1.6&&std::abs(x-s.c.x)<s.h.x+.3&&std::abs(z-s.c.z)<s.h.z+.3)return false;
        for(auto &o:loose){V e=o.extent();if(o.p.y-e.y<1.6&&std::abs(x-o.p.x)<e.x+.25&&std::abs(z-o.p.z)<e.z+.25)return false;}
        return true;
    }
    // Where a flying body will come down to chest height, and how soon.
    struct Threat {V at,v;double in=99;};
    static Threat threat(const Game &m){
        V p=m.body[0],v;for(int k=0;k<11;k++)v=v+(m.body[k]-m.prev[k])*(1/(11*dt));
        double drop=p.y-1;Threat t{p,v,0};
        if(drop>0)t.in=(v.y+std::sqrt(v.y*v.y+2*gravity*drop))/gravity;
        t.at=p+V{v.x,0,v.z}*t.in;t.at.y=0;return t;
    }
    // How close the rest of the flight passes to a spot on the ground. along: seconds until then.
    static double pass(const Threat &t,V spot,double &along){
        V d=spot-t.at;d.y=0;V v={t.v.x,0,t.v.z};double pace=v.len();
        // After landing a body still slides on for a moment.
        double more=pace>.5?std::clamp(dot(d,v)/(pace*pace),0.,.7):0;along=t.in+more;
        return (d-v*more).len();
    }
    void stroll(int i,const Threat *t){
        auto &w=people[i];auto &post=posts[i];V before=w.p;
        double when=99,miss=t?pass(*t,w.p,when):99;bool danger=miss<1.4&&when<post.notice&&(t->v.len()>1.5);
        w.noticed=danger?w.noticed+dt:std::max(0.,w.noticed-dt*.3);
        if(danger&&w.noticed>post.reaction){
            if(w.state==Person::Stroll){
                // Pick a side once: away from the line of flight, unless something is in the way.
                V line=unit(V{t->v.x,0,t->v.z}+V{0,0,-1e-6}),across={-line.z,0,line.x};
                w.sense=dot(w.p-t->at,across)<0?-1:1;
                V go=w.p+across*(w.sense*.8);if(!clear(go.x,go.z))w.sense*=-1;
                w.escape=across*w.sense;
                w.state=Person::Dodge;
            }
        }
        if(w.state==Person::Dodge){
            V step=People::evade(w,danger&&miss<1.3?post.legs:0.);
            if(clear(w.p.x+step.x,w.p.z+step.z))w.p=w.p+step;
            else w.drift={};
        }
        bool near=t&&std::hypot(t->at.x-w.p.x,t->at.z-w.p.z)<5&&t->in<post.notice;
        bool alarmed=(danger&&w.noticed>post.reaction)||(w.state==Person::Dodge&&near);
        w.alarm+=((alarmed?1.:0.)-w.alarm)*std::min(1.,dt*(alarmed?11:2.2));
        double want=post.yaw;w.walk=0;
        if(w.state==Person::Dodge){
            if(near){V d=t->at-w.p;want=std::atan2(d.x,-d.z);}
            if(!alarmed&&w.alarm<.04){w.state=Person::Stroll;w.sense=w.p.x>post.x?-1:1;}
        }else if(w.grudge>0){
            // Say it to the performer's face, or to the sling if they are already back in it.
            V d=(t?t->at:V{0,0,1.5})-w.p;want=std::atan2(d.x,-d.z);w.grudge=std::max(0.,w.grudge-dt);
        }else if(w.alarm<.1){
            // Rounds on the pavement, or back to where they were standing.
            bool rounds=post.range>0&&w.home.x==post.x;
            V goal={w.home.x+(rounds?post.range*w.sense:0),0,w.home.z},d=goal-w.p;d.y=0;
            if(d.len()>.08){
                V go=unit(d)*(std::max(.9,post.pace)*dt);
                // Walk round whatever has been knocked into the way; otherwise stay put.
                if(!clear(w.p.x+go.x,w.p.z+go.z)){V aside=V{-go.z,0,go.x};go=clear(w.p.x+aside.x,w.p.z+aside.z)?aside:V{};}
                if(go.len()>0){w.p=w.p+go;w.walk=1;want=std::atan2(go.x,-go.z);}
                else if(rounds)w.sense*=-1;
            }else if(rounds)w.sense*=-1;
        }
        double turn=std::remainder(want-w.yaw,2*M_PI);w.yaw+=std::clamp(turn,-(w.grudge>0?3:7)*dt,(w.grudge>0?3:7)*dt);
        w.phase+=dt*(w.walk>.5?6.6:w.alarm>.3?4:1.6);
        V base=w.p;place(i);w.v=(base-before)*(1/dt);w.v.y=0;
    }
    void topple(Person &w,bool performer){
        if(w.state==Person::Down)return;
        bool owed=w.struck;People::release(w,performer);w.struck|=owed;w.rest=w.grudge=0;
    }
    // Which garden a spot is in. The gate in the corrugated fence is the only way through.
    static int plot(double z){int n=0;for(double f:{-9.3,-22.6,-33.8,-45.4,-58.8,-71.6})n+=z<f;return n;}
    // Once they have lain still for a moment and there is room to stand, they start getting up.
    void stir(Person &w,const Game *m){
        w.rest=w.still>.7?w.rest+dt:0;if(w.rest<.25+std::min(1.2,w.impact*.06))return;
        V hip=w.body[0],spine=unit(w.body[1]-hip),chest={spine.y*w.side.z-spine.z*w.side.y,spine.z*w.side.x-spine.x*w.side.z,spine.x*w.side.y-spine.y*w.side.x};
        w.rest=0;                                    // no luck: look again after another wait
        // On a car, on the lumber, in the water: they stay where they are.
        if(inPool(hip.x,hip.z)||inPond(hip.x,hip.z)||onMat(hip)||hip.y-ground(hip.x,hip.z)>.5)return;
        bool prone=chest.y<0;V along={spine.x,0,spine.z},front={chest.x,0,chest.z};
        V face=along.len()>.35?along*(prone?1.:-1.):front.len()>.1?front:V{0,0,1};face=unit(face);
        for(double turn:{0.,.5,-.5,1.,-1.,1.5,-1.5,2.2,-2.2}){
            double c=std::cos(turn),n=std::sin(turn);V way={face.x*c-face.z*n,0,face.x*n+face.z*c},base=V{hip.x,0,hip.z}+way*.42;
            if(!clear(base.x,base.z)||onMat(base)||(m&&(V{m->body[0].x,0,m->body[0].z}-base).len()<1.1))continue;
            base.y=ground(base.x,base.z);
            w.up={w.body,w.side,base,way,0,1+.5*std::min(1.,w.impact/14),prone};w.state=Person::Rise;return;
        }
    }
    void rise(Person &w){
        People::Role role=posts[&w-&people[0]].role;
        if(People::recover(w,w.up,role,[](double x,double z){return inPool(x,z)?0:ground(x,z);}))return;
        auto &post=posts[&w-&people[0]];
        w.yaw=std::atan2(w.up.face.x,-w.up.face.z);w.walk=0;if(w.struck)w.grudge=fume;
        // Thrown over a fence, they make do with the garden they are in.
        w.home=plot(w.p.z)==plot(post.z)?V{post.x,0,post.z}:V{w.p.x,0,w.p.z};
    }
    // Anybody upright in the road can be run down again.
    void jaywalk(Person &w){
        V p=w.body[0];if(-p.z<kerb||-p.z>verge)return;
        for(auto &c:traffic)if(c.v>.8&&std::abs(p.x-c.x)<c.length()+.25&&std::abs(p.z-c.z())<1.2){topple(w,false);return;}
    }
    // A bystander who has been hit falls by the same rules as the performer: walls, water, glass, cars.
    void tumble(Person &w){
        bool road=-w.body[0].z>kerb&&-w.body[0].z<verge;
        if(w.still>.7&&!road)return;
        static thread_local Game m;Report r;bool wet=false,bed=false;
        const auto began=w.body;m.body=w.body;m.prev=w.prev;m.side=w.side;m.stature=1;m.phase=Game::Fall;
        for(int i=0;i<11;i++){
            V v=(m.body[i]-m.prev[i])*.9998,a=force(m,i,v*(1/dt),wet,bed);
            m.prev[i]=m.body[i];m.body[i]=m.body[i]+v+(a+V{0,-gravity,0})*(dt*dt);
        }
        for(int pass=0;pass<6;pass++){
            for(auto j:bones)m.constrain(j,1);
            for(auto j:braces)m.constrain(j,.21);
            m.jointLimits();if(pass==0)m.torsoContacts();m.limbContacts();
            for(int i=0;i<11;i++)contacts(m,i,70./11,r,began);
        }
        double pace=0;for(int i=0;i<11;i++)pace+=(m.body[i]-m.prev[i]).len()/dt/11;
        m.trackRoll();w.body=m.body;w.prev=m.prev;w.side=m.side;w.impact=std::max(w.impact,r.speed);
        w.p={m.body[0].x,surfaceAt(m.body[0].x,m.body[0].z),m.body[0].z};w.still=pace<(wet?.6:.45)?w.still+dt:0;
    }
    void moveDog(const Threat *t,const Game *m){
        static constexpr V spots[]={{-3.4,0,-4.6},{-5.9,0,-3.9},{-2.7,0,-6.2},{-4.6,0,-6.9}};
        Dog &d=dog;V home=spots[d.spot%4];
        if(d.p.y>0||d.v.y>0){// Airborne after a shove: it lands on its feet.
            d.v.y-=gravity*dt;d.p=d.p+d.v*dt;if(d.p.y<=0){d.p.y=0;d.v=d.v*.6;d.v.y=0;}
        }else{
            double when=99,miss=t?pass(*t,d.p,when):99;
            bool danger=miss<1.7&&when<.9&&t->v.len()>1.5,lying=m&&t->v.len()<1.2&&t->in<.2&&m->body[0].z>-7.6;
            if(danger&&d.mode!=Dog::Flee){d.mode=Dog::Flee;d.wait=1.1;d.bark=clock;}
            V want{};double pace=0;
            if(d.mode==Dog::Flee){
                V away=d.p-t_at(t,d.p);away.y=0;want=away.len()>.05?unit(away):V{-1,0,0};
                // Along the fence rather than into it.
                if((d.p.z<-7.1&&want.z<0)||(d.p.z>-2.4&&want.z>0))want=unit(V{want.x<0?-1.:1.,0,0});
                pace=5.4;d.wait-=dt;if(d.wait<=0){d.mode=Dog::Walk;}
            }else if(lying){
                // Somebody has come to rest on the lawn. Worth a sniff.
                V head=m->body[2];V gap=V{head.x,0,head.z}-d.p;d.mode=gap.len()>.62?Dog::Walk:Dog::Sniff;d.wait=1;
                if(gap.len()>.62){want=unit(gap);pace=2.6;}else{want=unit(gap);pace=0;}
            }else if(d.mode==Dog::Walk){
                V gap=home-d.p;gap.y=0;
                if(gap.len()<.1){d.mode=Dog::Scratch;d.wait=5;}else{want=unit(gap);pace=1.1;}
            }else if((d.wait-=dt)<0){d.mode=Dog::Walk;d.spot++;}
            V wish=want*pace-d.v;double grip=(d.mode==Dog::Flee?22:9)*dt,l=wish.len();
            d.v=l>grip?d.v+wish*(grip/l):want*pace;d.v.y=0;d.p=d.p+d.v*dt;d.p.y=0;
            if(want.len()>0){double turn=std::remainder(std::atan2(want.x,-want.z)-d.yaw,2*M_PI);d.yaw+=std::clamp(turn,-9*dt,9*dt);}
            d.phase+=d.v.len()*dt*7;
        }
        if(std::abs(d.p.x)>12.6){d.p.x=std::copysign(12.6,d.p.x);d.v.x=0;}
        if(d.p.z<-7.55){d.p.z=-7.55;d.v.z=std::max(0.,d.v.z);}if(d.p.z>-1.7){d.p.z=-1.7;d.v.z=std::min(0.,d.v.z);}
        d.sit+=((d.mode==Dog::Scratch||d.mode==Dog::Sniff?1.:0.)-d.sit)*std::min(1.,dt*(d.mode==Dog::Flee?16:7));
    }
    static V t_at(const Threat *t,V from){return t?t->at:from+V{1,0,0};}
    // Things that give way. Once per tick, before the solver passes tidy up the bones.
    void yield(Game &m,double mass,Report &r){
        V hip=m.body[0];
        auto felt=[&](int part,double speed){if(speed>r.speed){r.part=part;r.speed=speed;}r.touched=true;};
        for(auto &w:people){
            V d=w.body[0]-hip;if(d.len()>2.6)continue;
            if(w.state!=Person::Down){if(!People::meets(m,w))continue;topple(w,true);noteHit=int(&w-&people[0]);}
            auto blow=People::tangle(m,mass,w,70./11);if(blow.part>=0&&blow.speed>.3)felt(blow.part,blow.speed);
        }
        if((dog.p-hip).len()<2.4){
            V c=dog.p+V{0,.32,0};
            for(auto &l:People::limbs){
                V &a=m.body[l.a],&b=m.body[l.b],u=b-a;double s=std::clamp(dot(c-a,u)/std::max(1e-9,dot(u,u)),0.,1.);
                V gap=a+u*s-c;double reach=.23+l.r*m.stature,g=gap.len();if(g>=reach||g<1e-6)continue;
                V n=gap*(1/g),pace=((a-m.prev[l.a])*(1-s)+(b-m.prev[l.b])*s)*(1/dt)-dog.v;
                double f0=1-s,f1=s,closing=std::max(0.,-dot(pace,n)),kick=closing*1.05/((f0*f0+f1*f1)/mass+1/dogMass);
                V push=n*(kick/mass*dt),move=n*((reach-g)*.5);
                a=a+move*f0;m.prev[l.a]=m.prev[l.a]+(move-push)*f0;b=b+move*f1;m.prev[l.b]=m.prev[l.b]+(move-push)*f1;
                V given=n*(-kick/dogMass);given.y=std::min(1.6,std::max(given.y,0.)+.12*closing);dog.v=dog.v+given;dog.v=dog.v*std::min(1.,5/std::max(5.,dog.v.len()));
                V out=n*((g-reach)*.5);dog.p=dog.p+V{out.x,0,out.z};
                if(closing>.8){dog.bumped=true;if(dog.mode!=Dog::Flee)dog.bark=clock;dog.mode=Dog::Flee;dog.wait=1.6;felt(s<.5?l.a:l.b,kick/mass*std::max(f0,f1));}
            }
        }
        brush(m);
        for(int i=0;i<11;i++){
            V &q=m.body[i],&old=m.prev[i];double rad=m.stature*(i==2?.17:i<2?.16:.08);
            if(q.z<-7.6&&q.z>-9.4&&q.y<1.6&&std::abs(q.x)<7){
                V v=(q-old)*(1/dt);double flat=std::hypot(v.x,v.z);
                for(int k=0;k<flowerCount;k++){
                    auto &f=flowers[k];V b=root(k);double h=stem(k);
                    if(std::abs(q.x-b.x)>.75||q.y>b.y+h+rad+.06||(f.broken&&q.y>b.y+.3))continue;
                    double u=std::clamp((q.y-b.y)/h,.25,1.);V d={q.x-b.x-f.x*h*u,0,q.z-b.z-f.z*h*u};double l=d.len(),reach=rad+.05;if(l>=reach)continue;
                    V way=flat>.4?V{v.x/flat,0,v.z/flat}:l>1e-5?d*(-1/l):V{0,0,-1};
                    double lean=std::min(.5,(reach-l)/(h*u));f.x+=float(way.x*lean);f.z+=float(way.z*lean);
                    double swing=std::min(flat,6.)/h;f.rx=float(way.x*swing);f.rz=float(way.z*swing);
                    // A stem takes about twelve newtons before it lies down.
                    double pace=v.len();if(pace>.05)old=old+v*(std::min(1.,12/mass*dt/pace)*dt);
                    if(!f.off&&pace>6&&u>.55){f.off=true;V head=b+V{f.x*h,h,f.z*h},go=v*.55+V{.8*std::sin(k*3.),1.3,0};
                        f.at[0]=float(head.x);f.at[1]=float(head.y);f.at[2]=float(head.z);f.pace[0]=float(go.x);f.pace[1]=float(go.y);f.pace[2]=float(go.z);}
                }
            }
            if(q.z<-15.4&&q.z>-19.8&&q.y<beam+.2&&q.x>-.6&&q.x<2)for(int k=0;k<2;k++){
                auto &w=swing[k];V o=pivot(k);double c=std::cos(w.angle),n=std::sin(w.angle),dx=std::abs(q.x-o.x);
                V dir={0,-c,-n},perp={0,n,-c},rel=q-o;double along=dot(rel,dir),off=dot(rel,perp);
                if(along<.15||along>chain+rad+.03)continue;
                bool seat=along>chain-rad-.03&&dx<.25+rad;
                if(!seat&&std::abs(dx-.2)>rad)continue;
                double reach=rad+(seat?.1:.01);if(std::abs(off)>=reach)continue;
                V v=(q-old)*(1/dt);double sink=rad+.02-std::abs(along-chain);
                if(seat&&along<chain&&dot(v,dir)>0&&sink<reach-std::abs(off)){
                    // Sat on it: the chains take the weight.
                    press(m,i,dir*-1,std::max(0.,sink),.1,.5,perp*(w.rate*along),1,r);continue;
                }
                double was=dot(old-o,perp),sign=std::abs(was)>1e-4?std::copysign(1.,was):std::copysign(1.,off);V face=perp*sign;
                double inertia=seatMass*chain*chain,closing=w.rate*along*sign-dot(v,face),depth=reach-off*sign;
                double hand=1/(1/mass+along*along/inertia),share=hand/mass;
                q=q+face*(std::min(depth,.1)*share);old=old+face*(std::min(depth,.1)*share);w.angle-=sign*std::min(depth,.1)*(1-share)/along;
                if(closing<=0)continue;
                double kick=closing*1.15*hand;old=old-face*(kick/mass*dt);w.rate-=sign*kick*along/inertia;
                if(closing>1)felt(i,kick/mass);if(closing>2&&clock-rattle>.35)rattle=clock;
            }
            V in=q-hoop;
            if(std::hypot(in.x,in.z)<hoopR+.1&&in.y<.05&&in.y>-.5){
                V v=(q-old)*(1/dt);netPace=netPace+(v-netPace)*(10*dt);old=old+v*(dt*std::min(1.,5*dt));
                if(v.len()>2&&clock-rattle>.35)rattle=clock;
            }
        }
    }
    // Branches lean away from whatever pushes through them.
    void brush(const Game &m){
        V hip=m.body[0];if(hip.y>3)return;
        for(int k=0;k<shrubCount;k++){
            auto &s=shrubs[k];if(std::hypot(hip.x-s.x,hip.z-s.z)>s.r+1.1)continue;auto &b=bushes[k];
            for(int i=0;i<11;i++){
                double deep=inShrub(s,m.body[i]);if(deep<=0)continue;
                V v=(m.body[i]-m.prev[i])*(1/dt);float share=float(std::min(1.,deep*2)*9*dt);
                b.rx+=float(std::clamp(v.x,-5.,5.))*share*.45f;b.rz+=float(std::clamp(v.z,-5.,5.))*share*.45f;b.press=std::max(b.press,float(std::min(1.,deep*1.6)));
                if(v.len()>2&&clock-rustle>.5)rustle=clock;
            }
        }
    }
    // 0 at the outer leaves, 1 in the middle.
    static double inShrub(const Shrub &s,V q){
        double u=(q.x-s.x)/s.r,v=(q.y-s.h*.45)/(s.h*.55),w=(q.z-s.z)/s.r;return 1-std::sqrt(u*u+v*v+w*w);
    }
    double rattle=-9;int noteHit=-1;                  // for sound and captions
    void sway(){
        for(auto &f:flowers){
            if(f.off&&!f.landed){
                f.pace[1]-=float(gravity*dt);for(int k=0;k<3;k++)f.at[k]+=float(f.pace[k]*dt);
                // Stay on the near side of the picket fence unless it clears the top.
                if(f.at[2]<-9.1f&&f.at[2]>-9.4f&&f.at[1]<1.05f){f.at[2]=-9.1f;f.pace[2]*=-.25f;}
                double low=surfaceAt(f.at[0],f.at[2])+.05;if(std::abs(f.at[2]+8.5)<.45&&std::abs(f.at[0])<6.6)low=.5;
                if(f.at[1]<low){f.at[1]=float(low);f.pace[1]*=-.2f;f.pace[0]*=.6f;f.pace[2]*=.6f;
                    f.landed=std::abs(f.pace[0])+std::abs(f.pace[1])+std::abs(f.pace[2])<.12f;}
            }
            double lean=std::hypot(f.x,f.z);if(lean<1e-4&&std::abs(f.rx)+std::abs(f.rz)<1e-3)continue;
            if(lean>1.05)f.broken=true;
            double k=f.broken?0:90,c=f.broken?9:3.2;
            f.rx+=float((-k*f.x-c*f.rx)*dt);f.rz+=float((-k*f.z-c*f.rz)*dt);
            if(f.broken&&lean<1.35){f.rx+=float(f.x/lean*14*dt);f.rz+=float(f.z/lean*14*dt);}
            f.x+=float(f.rx*dt);f.z+=float(f.rz*dt);lean=std::hypot(f.x,f.z);
            if(lean>1.4){f.x*=float(1.4/lean);f.z*=float(1.4/lean);f.rx=f.rz=0;}
        }
        for(auto &b:bushes){
            b.press*=float(1-2.5*dt);if(std::abs(b.x)+std::abs(b.z)+std::abs(b.rx)+std::abs(b.rz)<1e-4f)continue;
            b.rx+=float((-70*b.x-5*b.rx)*dt);b.rz+=float((-70*b.z-5*b.rz)*dt);b.x+=float(b.rx*dt);b.z+=float(b.rz*dt);
            float lean=std::hypot(b.x,b.z);if(lean>.6f){b.x*=.6f/lean;b.z*=.6f/lean;b.rx*=.5f;b.rz*=.5f;}
        }
        for(int k=0;k<2;k++){
            auto &w=swing[k];w.rate+=(-gravity/chain*std::sin(w.angle)-(std::abs(w.rate)>1?.35:.15)*w.rate+.045*std::sin(clock*2.3+k*1.4))*dt;
            w.angle+=w.rate*dt;if(std::abs(w.angle)>1.9){w.angle=std::copysign(1.9,w.angle);w.rate*=-.3;}
        }
        droopRate+=(-380*(droop-(bent?.42:0))-9*droopRate)*dt;droop=std::clamp(droop+droopRate*dt,-.1,.9);
        netPace=netPace+(net*-120-netPace*5)*dt;net=net+netPace*dt;double far=net.len();if(far>.3)net=net*(.3/far);
    }
    // Everything one body point can touch. Called inside the solver passes.
    // began: where the joints were when the tick began. Contacts rewrite Game::prev as they go, so that cannot say which side
    // of a wall a joint came from: one pushed back into the pool looked as if it had been under the deck all along, and was
    // lifted a metre or more onto it in one tick.
    void contacts(Game &m,int i,double mass,Report &r,const std::array<V,11> &began){
        V &q=m.body[i];double rad=m.stature*(i==2?.22:i<2?.18:.105);
        auto against=[&](const Solid &s,V surface,double rub,double pain)->V{
            V d=q-s.c;
            if(std::abs(d.x)>s.h.x+rad||std::abs(d.y)>s.h.y+rad||std::abs(d.z)>s.h.z+rad)return {};
            double depth;V n=boxNormal(d,s.h,rad,m.prev[i]-(s.c-surface*dt),depth);
            return depth>0?press(m,i,n,depth,s.bounce,rub,surface,pain,r):V{};
        };
        double z=-q.z;
        // Side fences, open where the road crosses.
        // Out on the road the limit is far away, and the houses on either side of it present an end wall.
        constexpr double near=kerb-.8,far=verge+1;double from=-began[i].z;
        bool road=z>near&&z<far;
        if(!road&&std::abs(q.x)>side+.25&&from>near-.4&&from<far+.4){
            bool ahead=z>=far;press(m,i,{0,0,ahead?1.:-1.},ahead?z-far+.01:near-z+.01,.2,.5,{},1,r);
        }else{
            double wall=road?34:side;
            if(std::abs(q.x)>wall-rad)press(m,i,{q.x>0?-1.:1.,0,0},std::abs(q.x)-wall+rad,.2,.5,{},1,r);
        }
        if(q.z>6)press(m,i,{0,0,-1},q.z-6,.2,.5,{},1,r);
        // Ground, with a vertical wall round the pool.
        V was=m.prev[i],out,ignored;
        const double beyond=rim(q,out),up=rad-q.y,aside=beyond+rad;
        const bool came=began[i].y<0||rim(began[i],ignored)<0;      // from over the water, or from in it
        if(up>0&&aside>0&&beyond<=0){
            // Still over the water: the rounded edge of the deck, and the wall below it.
            V d=out*beyond+V{0,std::max(0.,q.y),0};const double l=d.len();
            if(l<rad)press(m,i,l>1e-6?d*(1/l):out*-1,rad-l,.1,.2,{},.8,r);
        }
        if(beyond>0&&beyond<1.5&&came&&aside<up){
            press(m,i,out*-1,aside,.1,.2,{},.8,r);
        }else{
            double h=ground(q.x,q.z);
            if(q.y<h+rad*1.8){
                V n=rim(q,ignored)<.1?V{0,1,0}:unit({(h-ground(q.x+.02,q.z))*50,1,(h-ground(q.x,q.z+.02))*50});
                if(n.y<.5)n={0,1,0};
                double depth=rad-(q.y-h)*n.y;
                if(depth>0)press(m,i,n,depth,road?.2:.26,road?.5:.42,{},1,r);
            }
        }
        for(int k=0;k<int(std::size(solids));k++){
            auto &s=solids[k];if(std::abs(q.z-s.c.z)>s.h.z+rad)continue;
            V dv=against(s,{},.5,k==2?.25:1);
            if((k==parkedA||k==parkedB)&&dv.len()>1.2){
                r.goals|=1<<Parked;
                if(dv.len()>4&&parkedDents<int(parkedDent.size()))parkedDent[parkedDents++]={{q.z+50.6,q.y,-q.x-2.6},std::min(.2,dv.len()*.011)};
            }
        }
        auto round=[&](V at,double thick,V surface,double bounce)->V{
            V d=q-at;double l=d.len(),reach=rad+thick;
            return l<reach&&l>1e-6?press(m,i,d*(1/l),reach-l,bounce,.4,surface,1,r):V{};
        };
        if(z>16&&z<19.4&&q.x>-1.3&&q.x<2.9)for(auto &k:frame){
            V u=k.b-k.a;round(k.a+u*std::clamp(dot(q-k.a,u)/dot(u,u),0.,1.),k.r,{},.25);
        }
        if(std::abs(q.x-hoop.x)<.6&&std::abs(q.z-hoop.z)<.6&&std::abs(q.y-hoop.y)<.6){
            // Nearest point of the ring, hinged at the board.
            V d=q-hoop;double flat=std::hypot(d.x,d.z);V at=hoop+(flat>1e-6?V{d.x,0,d.z}*(hoopR/flat):V{hoopR,0,0});
            double arm=at.z+32.40;at.y-=arm*std::sin(droop);
            V dv=round(at,.016,{0,-arm*droopRate,0},.2);
            if(dv.y>0){droopRate=std::min(14.,droopRate+dv.y*mass/9*arm*2.2);if(dv.y>4)bent=true;}
            if(dv.len()>2&&clock-rattle>.35)rattle=clock;
        }
        if(z>24&&z<31.6&&q.x>5.8&&q.x<13.2)for(int k=0;k<paneCount;k++){
            if(shattered[k])continue;
            Solid s=pane(k);V d=q-s.c;
            if(k<16?std::abs(d.x)>s.h.x+rad||std::abs(d.y)>s.h.y+rad||std::abs(d.z)>s.h.z+rad:
                std::abs(d.x)>s.h.x||std::abs(d.z)>s.h.z||std::abs(roofGap(q))>rad+.1)continue;
            V n=k<8?V{0,0,1}:k<16?V{1,0,0}:unit({k<20?-.32:.32,1,0});
            V v=q-was;double into=std::abs(dot(v,n))/dt;
            if(into<1.1){
                // Too slow to break it: lean on the glass.
                double sign=dot(v,n)>0?-1:1;
                press(m,i,n*sign,0,.1,.3,{},1,r);continue;
            }
            shattered[k]=std::max(1e-6,clock);r.goals|=1<<Glasshouse;
            m.prev[i]=q-(v-n*(dot(v,n)*.30));
            if(into*.55>r.speed){r.part=i;r.speed=into*.55;}r.touched=true;
        }
        Solid car=raised();
        if(inBay(q)){
            V dv=against(car,{0,liftRate,0},.45,1);
            if(dv.len()>2.2){liftShake=std::min(1.,liftShake+dv.len()*.05);if(dv.len()>5)leaking=true;}
            for(double x:{hoist.x-1.25,hoist.x+1.25})against({{x,1.4,hoist.z},{.12,1.4,.2},.2},{},.5,1);
        }
        if(z>kerb-1&&z<verge+1)for(int k=0;k<vehicleCount;k++){
            auto &c=traffic[k];if(std::abs(q.x-c.x)>c.length()+1)continue;
            V centre={c.x,0,c.z()},rel=q-centre;rel.y=0;
            V pace=c.motion(rel)+V{0,c.heaveRate,0};
            // Solve in the car's own unturned axes, then turn the result back.
            auto turned=[&](const Solid &s,V surface,double rub,double pain){
                if(!c.upset())return against(s,surface,rub,pain);
                V &old=m.prev[i];q=centre+c.straighten(q-centre);old=centre+c.straighten(old-centre);
                V dv=against(s,c.straighten(surface),rub,pain);
                q=centre+c.unstraighten(q-centre);old=centre+c.unstraighten(old-centre);
                return c.unstraighten(dv);
            };
            for(auto &p:parts(c)){
                if(p.h.x==0)continue;
                V at={p.c.x*c.dir(),p.c.y,p.c.z};
                Solid s={{c.x+at.x,at.y+c.heave,c.z()+at.z},p.h,p.soft?0:.22};
                V dv=turned(s,pace,p.soft?8:.6,p.soft?.14:1);
                if(dv.len()<1e-9)continue;
                r.vehicle=k;if(p.soft||(p.h.y<.3&&q.y>s.c.y))r.aboard=true;
                // Equal and opposite: the vehicle takes the momentum where it was struck, turns, rocks and dents.
                V push=dv*(-mass/c.mass),d=c.straighten(q-centre);double sign=c.dir();
                c.impulse(rel,dv*(-mass));
                c.take({d.x*sign,q.y-c.heave,d.z*sign},{dot(push,c.forward()),push.y,dot(push,c.right())},dv.len(),p.soft);
                if(dv.len()>1.5)r.goals|=1<<Traffic;
            }
        }
        for(auto &o:loose){
            V e=o.extent(),d=q-o.p;
            if(std::abs(d.x)>e.x+rad||std::abs(d.y)>e.y+rad||std::abs(d.z)>e.z+rad)continue;
            double depth;V n=boxNormal(d,e,rad,was-(o.p-o.v*dt),depth);if(depth<=0)continue;
            // Three joints' worth of body stands behind the point that lands.
            double body=mass*3,own=spec(o.kind).mass,share=own/(own+body);
            V v=(q-was)*(1/dt)-o.v;double closing=-dot(v,n);
            depth=std::min(depth,.12);
            V move=n*(depth*share);q=q+move;m.prev[i]=m.prev[i]+move;
            if(o.hit||closing>1.1)o.p=o.p-n*(depth*(1-share)*(n.y>.7?.1:1));
            if(closing<=0)continue;
            double kick=closing*1.2;
            m.prev[i]=m.prev[i]-n*(kick*share*dt);
            double hurt=closing*share*1.15;if(hurt>r.speed){r.part=i;r.speed=hurt;}r.touched=true;
            if(closing>1.1)spoil(o);
            if(o.hit)o.kick(q,n*(-kick*(1-share)));
        }
    }
    // Forces that act through the volume: pool water, pond sludge, trampoline bed.
    V force(Game &m,int i,V v,bool &wet,bool &sprung){
        V q=m.body[i];double rad=m.stature*(i<3?.17:.09);
        bool deep=inPool(q.x,q.z),mud=inPond(q.x,q.z);
        if(deep||mud){
            double level=deep?pool.y:pond.y,under=std::clamp((level-q.y+rad)/(2*rad),0.,1.);
            if(under>0){
                if(!wet&&-v.y>2)ripple({q.x,level,q.z},-v.y);
                wet=true;
                // Slightly lighter than water, with form drag that stops a dive in about two metres.
                double drag=(mud?2.6:1.3)+(mud?1.1:.62)*v.len();
                return (V{0,gravity*1.07*under,0})-v*std::min(50.,drag*under);
            }
        }
        for(auto &s:shrubs){
            if(std::abs(q.x-s.x)>s.r||std::abs(q.z-s.z)>s.r||q.y>s.h)continue;
            double deep=inShrub(s,q);if(deep<=0)continue;
            // Twigs: resistance grows with depth and pace, and holds up part of the weight.
            return V{0,gravity*.55*std::min(1.,deep*2),0}-v*(std::min(1.,deep*2.5)*(2.2+.55*std::min(14.,v.len())));
        }
        if(onMat(q)&&q.y<mat.y+rad&&q.y>.05&&m.prev[i].y>.1){
            double deepness=mat.y+rad-q.y;
            sprung=true;sag=std::max(sag,std::min(.9,deepness));
            return {-v.x*.5,std::min(1500.,700*deepness)-(v.y>0?.9:.3)*v.y,-v.z*.5};
        }
        return {};
    }
    double floorFor(const Loose &o)const{
        if(inPool(o.p.x,o.p.z))return pool.y-(o.kind==Float?.05:o.half().y*.9);
        if(inPond(o.p.x,o.p.z))return pond.y-o.half().y*.6;
        return ground(o.p.x,o.p.z);
    }
    void moveLoose(){
        for(auto &o:loose){
            if(!o.hit){if(o.kind==Float)o.p.y=pool.y-.05+o.half().y+.02*std::sin(clock*1.7+o.p.x*3);continue;}
            o.v.y-=gravity*dt;o.p=o.p+o.v*dt;
            V e=o.extent();double floor=floorFor(o)+e.y;bool down=o.p.y<=floor;
            if(down){
                o.p.y=floor;
                bool wet=inPool(o.p.x,o.p.z)||inPond(o.p.x,o.p.z);
                if(wet&&o.v.y<-2)ripple(o.p-V{0,e.y,0},-o.v.y*.6);
                o.v=groundImpact(o.v,{0,1,0},wet?0:.2,o.kind==Tyre?.25:.5);
                if(wet)o.v=o.v*(1-2*dt);
            }
            o.spin+=o.omega*dt;o.omega*=down?.95:.998;
            // Topple: gravity rights it until the weight passes the edge, then carries it over.
            V h=o.half();double lean=std::atan2(std::min(h.x,h.z),h.y);
            if(o.tip>0||o.tipRate>0){
                if(down)o.tipRate+=std::sin(o.tip-lean)*gravity*.75/std::max(.2,h.y)*dt;
                o.tip+=o.tipRate*dt;
                if(o.tip<0){o.tip=0;o.tipRate=0;}
                if(o.tip>M_PI_2){o.tip=M_PI_2;o.tipRate=o.tipRate>2?-o.tipRate*.2:0;}
            }
            auto out=[&](const Solid &s,V pace){
                V d=o.p-s.c;double gx=s.h.x+e.x-std::abs(d.x),gy=s.h.y+e.y-std::abs(d.y),gz=s.h.z+e.z-std::abs(d.z);
                if(gx<=0||gy<=0||gz<=0)return false;
                V n=gx<gy&&gx<gz?V{std::copysign(1.,d.x),0,0}:gy<gz?V{0,std::copysign(1.,d.y),0}:V{0,0,std::copysign(1.,d.z)};
                o.p=o.p+n*std::min({gx,gy,gz});
                double closing=dot(pace-o.v,n);if(closing>0)o.kick(s.c,n*(closing*1.2));
                return true;
            };
            for(auto &s:solids)if(std::abs(o.p.z-s.c.z)<s.h.z+1.2)out(s,{});
            if(-o.p.z>kerb-1&&-o.p.z<verge+1)for(auto &c:traffic)if(std::abs(o.p.x-c.x)<5)for(auto &p:parts(c))if(p.h.x>0)
                out({c.at(p.c),p.h,.2},{c.v*c.dir(),0,0});
            if(std::abs(o.p.x)>side-e.x&&!(-o.p.z>kerb-1&&-o.p.z<verge+1)){o.p.x=std::copysign(side-e.x,o.p.x);o.v.x*=-.3;}
        }
        for(int i=0;i<looseCount;i++)for(int j=i+1;j<looseCount;j++){
            auto &a=loose[i],&b=loose[j];if(!a.hit&&!b.hit)continue;
            V d=b.p-a.p;if(std::abs(d.z)>2.4||std::abs(d.x)>2.4)continue;
            V ea=a.extent(),eb=b.extent();
            double gx=ea.x+eb.x-std::abs(d.x),gy=ea.y+eb.y-std::abs(d.y),gz=ea.z+eb.z-std::abs(d.z);
            if(gx<=0||gy<=-.03||gz<=0)continue;
            // Whatever stood on a struck box comes down with it.
            if(gy<.04&&gx>.05&&gz>.05){
                if(a.hit&&!b.hit&&d.y>0&&a.v.len()>.5){b.hit=true;smashed++;salvage+=spec(b.kind).fee;}
                else if(b.hit&&!a.hit&&d.y<0&&b.v.len()>.5){a.hit=true;smashed++;salvage+=spec(a.kind).fee;}
            }
            if(gy<=0)continue;
            V n=gx<gy&&gx<gz?V{std::copysign(1.,d.x),0,0}:gy<gz?V{0,std::copysign(1.,d.y),0}:V{0,0,std::copysign(1.,d.z)};
            double depth=std::min({gx,gy,gz}),closing=dot(a.v-b.v,n);
            for(Loose *rest:{&a,&b})if(!rest->hit&&closing>1.2)spoil(*rest);
            double ma=a.hit?1/spec(a.kind).mass:0,mb=b.hit?1/spec(b.kind).mass:0,sum=ma+mb;if(sum<=0)continue;
            a.p=a.p-n*(depth*ma/sum);b.p=b.p+n*(depth*mb/sum);
            if(closing<=0)continue;
            double blow=closing*1.15/sum;V at=(a.p+b.p)*.5;
            if(a.hit)a.kick(at,n*(-blow*ma));
            if(b.hit)b.kick(at,n*(blow*mb));
        }
    }
    void moveTraffic(const Game *m,bool aboard){
        for(int k=0;k<vehicleCount;k++){
            auto &c=traffic[k];double gap=99;
            for(int j=0;j<vehicleCount;j++)if(j!=k&&traffic[j].lane==c.lane){
                double ahead=(traffic[j].x-c.x)*c.dir();if(ahead<0)ahead+=2*loop;
                gap=std::min(gap,ahead-c.length()-traffic[j].length()-1.6);
            }
            // Drivers need half a second to believe what is lying in the lane.
            bool seen=false;
            if(m&&!aboard){
                for(int i:{0,1,2,8,10}){
                    V p=m->body[i];double ahead=(p.x-c.x)*c.dir()-c.length();
                    if(std::abs(p.z-c.z())<1.35&&p.y<1.9&&ahead>-.2&&ahead<26){seen=true;if(c.noticed>.5)gap=std::min(gap,ahead-1.2);}
                }
            }
            for(auto &w:people){
                double ahead=(w.body[0].x-c.x)*c.dir()-c.length()-.5;
                if(std::abs(w.body[0].z-c.z())<1.7&&ahead>-.2&&ahead<26){seen=true;if(c.noticed>.5)gap=std::min(gap,ahead-1.2);}
            }
            c.noticed=seen?c.noticed+dt:0;
            if(c.noticed>.5&&c.horn<clock-1.4&&c.v>2)c.horn=clock;
            if(c.struck){c.wait=3.2;c.struck=false;c.noticed=std::max(c.noticed,.2);}
            c.wait=std::max(0.,c.wait-dt);
            double stop=c.v*c.v/(2*6.2);
            double want=gap<stop+.3?-std::min(8.2,6.2+std::max(0.,stop-gap)*2):c.wait>0&&!aboard?-6.5:gap<stop+3?0:(c.cruise-c.v)*1.2;
            want=std::clamp(want,-8.2,2.2);
            if(want<0)c.v=c.v>0?std::max(0.,c.v+want*dt):std::min(0.,c.v-want*dt);else c.v+=want*dt;
            if(!c.upset())c.x+=c.v*c.dir()*dt;
            else{c.p={c.x,0,c.z()};c.move(dt);c.x=c.p.x;c.off+=c.p.z-c.z();}
            c.tyres(7,c.cruise>0&&c.wait<=0,c.base(),c.off*c.dir());
            if(std::abs(c.yaw-c.base())<1e-7&&c.w==0&&c.slip==0)c.yaw=c.base();
            if(c.x*c.dir()>loop){c.x-=2*loop*c.dir();c.dents=0;c.shock=0;c.off=c.slip=c.w=0;c.yaw=c.base();}
            c.settle();
        }
        // Rigid bodies: car against car.
        for(int a=0;a<vehicleCount;a++)for(int b=a+1;b<vehicleCount;b++){
            auto &c=traffic[a],&d=traffic[b];
            if(std::abs(c.x-d.x)>c.length()+d.length()+.2||std::abs(c.z()-d.z())>4)continue;
            c.p={c.x,0,c.z()};d.p={d.x,0,d.z()};
            V n,point;double closing=crash(c,c.footprint(),&d,d.footprint(),n,point);
            c.off+=c.p.z-c.z();c.x=c.p.x;d.off+=d.p.z-d.z();d.x=d.p.x;
            if(closing<=0)continue;
            for(auto *e:{&c,&d}){V r=point-V{e->x,0,e->z()};e->take({dot(r,e->forward()),.6,dot(r,e->right())},{},closing*1.6,false);}
        }
    }
    void step(const Game *m,bool aboard){
        clock+=dt;sag*=1-9*dt;liftShake*=1-2.4*dt;liftRate=0;
        if(leaking&&lift>.28){
            bool caught=false;Solid s=raised();
            if(m)for(V p:m->body)caught|=std::abs(p.x-s.c.x)<s.h.x+.2&&std::abs(p.z-s.c.z)<s.h.z+.2&&p.y<lift+.1&&lift-p.y<.42;
            if(!caught){liftRate=-.9;lift=std::max(.28,lift+liftRate*dt);}
        }
        moveTraffic(m,aboard);moveLoose();
        Threat coming;if(m)coming=threat(*m);const Threat *t=m?&coming:nullptr;
        for(int i=0;i<crowd;i++){
            auto &w=people[i];
            if(w.state==Person::Down){tumble(w);stir(w,m);}else if(w.state==Person::Rise)rise(w);else stroll(i,t);
            if(w.state!=Person::Down)jaywalk(w);
        }
        moveDog(t,m);sway();
    }
};
}

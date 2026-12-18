#pragma once
#include "Stunt.h"
#include <cstdint>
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
        {{7.05,.39,-27.7},{.46,.39,3.1},.2},{{11.95,.39,-27.7},{.46,.39,3.1},.2}      // greenhouse benches
    };
    static constexpr int parkedA=22,parkedB=23;
    // Water: an oval pool with a vertical wall, and the shallow site pond.
    static constexpr V pool={0,-.12,-39.5},pond={5.2,-.10,-83};
    static constexpr double poolA=5,poolB=3.1,poolDeep=1.9,pondA=6,pondB=4.3,pondDeep=.75;
    static double oval(double x,double z,V c,double a,double b){double u=(x-c.x)/a,v=(z-c.z)/b;return u*u+v*v;}
    static bool inPool(double x,double z){return oval(x,z,pool,poolA,poolB)<1;}
    static bool inPond(double x,double z){return oval(x,z,pond,pondA,pondB)<1;}
    static double ground(double x,double z){
        if(inPool(x,z))return -poolDeep;
        double q=oval(x,z,pond,pondA,pondB);
        if(q<1)return -pondDeep*std::min(1.,(1-q)*2.2);
        double m=oval(x,z,{12.2,0,-83.5},3.4,4.2);
        return m<1?1.7*(1-m)*(1-m):0;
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
    enum Kind:uint8_t {Carton,Block,Chair,Table,Trike,Pot,Float,Lounger,Tyre,Cabinet,Bike,Drum,Cone,Mixer,Toolbox,Loo,KindCount};
    struct Spec {V h;double mass;int fee;const char *name;};
    static const Spec& spec(int k){
        static constexpr Spec table[]={
            {{.5,.5,.5},14,40,"carton"},{{.4,.2,.2},16,40,"cinder block"},{{.34,.45,.34},9,60,"garden chair"},{{.6,.38,.6},22,90,"patio table"},
            {{.3,.28,.42},6,70,"tricycle"},{{.2,.24,.2},7,40,"prize marrow"},{{.62,.16,.62},2,60,"pool toy"},{{.34,.2,.9},11,60,"sun lounger"},
            {{.33,.12,.33},10,40,"tyre"},{{.42,.7,.28},75,150,"tool chest"},{{.26,.5,.95},120,150,"motorbike"},{{.3,.45,.3},24,70,"oil drum"},
            {{.17,.35,.17},4,30,"traffic cone"},{{.45,.65,.6},130,160,"cement mixer"},{{.3,.13,.16},9,50,"toolbox"},{{.55,1.15,.55},85,250,"portable toilet"}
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
    static constexpr int looseCount=58;
    std::array<Loose,looseCount> loose{};
    struct Dent {V at;double deep=0;};
    struct Vehicle {
        double x=0,v=0,cruise=0,roll=0,rollRate=0,heave=0,heaveRate=0,shock=0,wait=0,noticed=0,horn=-9;
        int lane=0,kind=0,dents=0;bool struck=false;
        std::array<Dent,5> dent{};
        double dir()const{return lane?-1:1;}
        double z()const{return lane?-67.2:-62.8;}
        double mass()const{return kind?5200:1250;}
        double length()const{return kind?3.5:2.15;}
        V at(V local)const{return {x+local.x*dir(),local.y+heave,z()+local.z};}
    };
    // Sedan, flatbed with lumber, flatbed with mattresses.
    struct Part {V c,h;bool soft;};
    static const std::array<Part,3>& parts(int kind){
        static constexpr std::array<Part,3> sedan={{{{0,.62,0},{2.1,.37,.86},false},{{-.15,1.18,0},{1.05,.25,.72},false},{{0,.62,0},{0,0,0},false}}};
        static constexpr std::array<Part,3> lumber={{{{2.35,1.35,0},{.95,1.1,1.05},false},{{-.95,.95,0},{2.45,.2,1.12},false},{{-.95,1.42,0},{2.2,.27,.95},false}}};
        static constexpr std::array<Part,3> beds={{{{2.35,1.35,0},{.95,1.1,1.05},false},{{-.95,.95,0},{2.45,.2,1.12},false},{{-.95,1.50,0},{2.3,.35,1.05},true}}};
        return kind==0?sedan:kind==1?lumber:beds;
    }
    static constexpr int vehicleCount=8;
    static constexpr double loop=56;
    std::array<Vehicle,vehicleCount> traffic{};
    // The car on the lift. A hard knock lets the hydraulics go, and a body underneath stops it.
    double lift=1.75,liftRate=0,liftShake=0;bool leaking=false;
    static constexpr V hoist={8.6,0,-53.2};
    Solid raised()const{return {{hoist.x,lift+.55,hoist.z},{.86,.5,2.1},.15};}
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
        for(;n<looseCount;)add(Cone,-8+n%7*2.4,-72.8);
        for(int i=0;i<vehicleCount;i++){
            auto &c=traffic[i];c.lane=i%2;c.kind=i==2||i==5?2:i==1||i==6?1:0;
            c.x=-loop+(i/2)*28.+(i%2?9:0);if(c.lane)c.x=-c.x;
            c.cruise=c.v=c.lane?9.6:11.2;
        }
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
    void dentVehicle(Vehicle &c,V at,double speed){
        V local={(at.x-c.x)*c.dir(),at.y-c.heave,at.z-c.z()};
        for(int k=0;k<std::min<int>(c.dents,c.dent.size());k++)if((c.dent[k].at-local).len()<.5){c.dent[k].deep=std::max(c.dent[k].deep,std::min(.22,speed*.012));return;}
        if(c.dents<int(c.dent.size()))c.dent[c.dents++]={local,std::min(.22,speed*.012)};
    }
    // Everything one body point can touch. Called inside the solver passes.
    void contacts(Game &m,int i,double mass,Report &r){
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
        constexpr double near=kerb-.8,far=verge+1;double from=-m.prev[i].z;
        bool road=z>near&&z<far;
        if(!road&&std::abs(q.x)>side+.25&&from>near-.4&&from<far+.4){
            bool ahead=z>=far;press(m,i,{0,0,ahead?1.:-1.},ahead?z-far+.01:near-z+.01,.2,.5,{},1,r);
        }else{
            double wall=road?34:side;
            if(std::abs(q.x)>wall-rad)press(m,i,{q.x>0?-1.:1.,0,0},std::abs(q.x)-wall+rad,.2,.5,{},1,r);
        }
        if(q.z>6)press(m,i,{0,0,-1},q.z-6,.2,.5,{},1,r);
        // Ground, with a vertical wall round the pool.
        V was=m.prev[i];
        if(q.y<-.06&&inPool(was.x,was.z)&&!inPool(q.x,q.z)){
            V n=unit({(pool.x-q.x)/(poolA*poolA),0,(pool.z-q.z)/(poolB*poolB)});
            press(m,i,n,.02+std::max(0.,std::sqrt(oval(q.x,q.z,pool,poolA,poolB))-1)*poolB,.1,.2,{},.8,r);
        }else{
            double h=ground(q.x,q.z);
            if(q.y<h+rad*1.8){
                V n=inPool(q.x,q.z)?V{0,1,0}:unit({(h-ground(q.x+.02,q.z))*50,1,(h-ground(q.x,q.z+.02))*50});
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
                if(dv.len()>4&&parkedDents<int(parkedDent.size()))parkedDent[parkedDents++]={q,std::min(.2,dv.len()*.011)};
            }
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
            V pace={c.v*c.dir(),c.heaveRate,0};
            for(auto &p:parts(c.kind)){
                if(p.h.x==0)continue;
                V at={p.c.x*c.dir(),p.c.y,p.c.z};
                Solid s={{c.x+at.x,at.y+c.heave,c.z()+at.z},p.h,p.soft?0:.22};
                V dv=against(s,pace,p.soft?8:.6,p.soft?.14:1);
                if(dv.len()<1e-9)continue;
                r.vehicle=k;if(p.soft||(p.h.y<.3&&q.y>s.c.y))r.aboard=true;
                // Equal and opposite: the vehicle slows, rocks on its springs and dents.
                V push=dv*(-mass/c.mass());
                c.v=std::max(0.,c.v+push.x*c.dir());c.rollRate+=push.z*1.5;c.heaveRate+=push.y*1.3;
                if(dv.len()>1.5){r.goals|=1<<Traffic;c.shock=std::max(c.shock,dv.len());if(!p.soft)c.struck=true;}
                if(dv.len()>5&&!p.soft)dentVehicle(c,q,dv.len());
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
            if(-o.p.z>kerb-1&&-o.p.z<verge+1)for(auto &c:traffic)if(std::abs(o.p.x-c.x)<5)for(auto &p:parts(c.kind))if(p.h.x>0)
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
            c.noticed=seen?c.noticed+dt:0;
            if(c.noticed>.5&&c.horn<clock-1.4&&c.v>2)c.horn=clock;
            if(c.struck){c.wait=3.2;c.struck=false;c.noticed=std::max(c.noticed,.2);}
            c.wait=std::max(0.,c.wait-dt);
            double stop=c.v*c.v/(2*6.2);
            double want=gap<stop+.3?-std::min(8.2,6.2+std::max(0.,stop-gap)*2):c.wait>0&&!aboard?-6.5:gap<stop+3?0:(c.cruise-c.v)*1.2;
            c.v=std::max(0.,c.v+std::clamp(want,-8.2,2.2)*dt);
            c.x+=c.v*c.dir()*dt;
            if(c.x*c.dir()>loop){c.x-=2*loop*c.dir();c.dents=0;c.shock=0;}
            c.rollRate+=(-95*c.roll-5.5*c.rollRate)*dt;c.roll=std::clamp(c.roll+c.rollRate*dt,-.16,.16);
            c.heaveRate+=(-150*c.heave-9*c.heaveRate)*dt;c.heave=std::clamp(c.heave+c.heaveRate*dt,-.16,.12);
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
    }
};
}

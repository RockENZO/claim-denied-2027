#pragma once
#include "People.h"
#include <vector>
namespace Roof {
struct Golf {
    enum Phase {Ready,Count,Drive,Bail,Done} phase=Ready;
    static constexpr double edge=67;
    static constexpr V stamps[]={{-12,0,5},{12,0,-21},{-40,0,24},{44,0,-28}};
    static constexpr V trees[]={{-11,0,40},{-17,0,37},{14,0,33},{18,0,31},{-24,0,12},{-29,0,14},{23,0,11},{27,0,14},{-14,0,-22},{-8,0,-26},{21,0,-14},{32,0,-22},{-33,0,-43},{33,0,-46},{-44,0,32},{-47,0,29},{-12,0,-54},{11,0,-52}};
    static constexpr V signs[]={{0,0,16},{-18,0,19},{16,0,5},{-31,0,-16},{24,0,-35},{0,0,-49},{-41,0,35},{46,0,37},{36,0,-9}};
    static constexpr V holes[]={{9,0,25},{-17,0,-13},{32,0,21},{-38,0,-36},{6,0,-37},
        {-24,0,43},{43,0,10},{-49,0,-20},{23,0,-52}};
    static constexpr int pinCount=sizeof(holes)/sizeof(holes[0]);
    static constexpr V bunkers[]={{-10,0,29},{14,0,14},{-27,0,-25},{33,0,34},{10,0,-32},{-42,0,11}};
    // Giant fibreglass balls on tees, the course's own landmarks. One stands in the creek.
    static constexpr V statues[]={{-5,0,35},{21,0,23},{-22,0,-6}};
    static constexpr double ballRadius=1.15,teeHeight=.95;
    // Large set dressing besides the balls: a toy fort in the left rough, a shark breaching the creek, and after the original's
    // course a shingled pyramid, a volcano with a gorilla in front of it and a pink elephant. All burst into blocks like the balls.
    // The bench and the notice at the first tee are matchwood: they break at a touch and nobody is paid for them.
    // Boxes for physics: centre on the ground (or the water), yaw, half sizes. taper: how far the walls have closed in at the top.
    struct Set {double x,z,yaw,hx,hy,hz,sink,taper;};
    // Keep, Cousin and Annex: the original has its castles, its elephants and its pyramids in pairs.
    enum {Fort,Shark,Pyramid,Volcano,Elephant,Keep,Cousin,Annex,Bench,Notice};
    static constexpr int setCount=10,paidSets=8,blockCount=10;
    static constexpr Set sets[setCount]={{-31,28,.35,2.3,1.9,2.3,0,0},{26,-3.92,M_PI_2,.75,1.25,2.35,.5,0},
        {-16,-40,-.3,3.4,2.4,3.4,.4,1},{-50,-50,-.6,3.7,2.5,3.7,.15,.76},{-24,-28,.45,1.05,1.65,1.9,.05,0},
        {48,-18,-.55,2.3,1.9,2.3,0,0},{-33,-26,.8,.95,1.49,1.71,.05,0},
        {-43,-59.5,.3,3.1,2.2,3.1,.4,1},
        {6.5,39.7,.12,.80,.23,.21,0,0},{3.7,43.0,.2,.34,.60,.05,0,0}};
    // Half the thickness of a piece as it lies: thin slabs and beams, a gorilla or an elephant's head whole.
    static bool trunked(int k){return k==Elephant||k==Cousin;}
    static double bulk(int k,int j){return k==Fort||k==Keep?.24:k<Pyramid?.072:k==Volcano&&!j?.42:trunked(k)?(!j?.45:j<3?.34:j<7?.20:.07):k==Volcano?.24:k>=paidSets?.035:.07;}
    static V setBase(int k){V c={sets[k].x,0,sets[k].z};c.y=std::max(height(c),-.03)-sets[k].sink;return c;}
    // Where p sits in a set's own frame: x across, z along, y up from its base.
    static V setLocal(int k,V p){V d=p-setBase(k);double c=std::cos(sets[k].yaw),s=std::sin(sets[k].yaw);return {d.x*c+d.z*s,d.y,-d.x*s+d.z*c};}
    static V setWorld(int k,V q){double c=std::cos(sets[k].yaw),s=std::sin(sets[k].yaw);return setBase(k)+V{q.x*c-q.z*s,q.y,q.x*s+q.z*c};}
    // Five groundskeepers to flatten, as the original counts them, and two members who only get in the way.
    // brace: plant the feet and hold both palms out at the cart. The others jump aside.
    struct Post {double x,z;bool staff,brace;People::Role role;double reaction,legs;};
    // At the first tee, as in the original's opening: the woman with the cane by her bench and a man in a dark jacket on the path.
    static constexpr int crowd=9,lady=7,gent=8;
    static constexpr Post posts[crowd]={{.6,34,true,true,People::Cap,.30,2.2},{7.4,28.2,true,false,People::Cap,.26,2.6},{-14.6,-9.6,true,true,People::Cap,.32,2.2},
        {29.4,17.6,true,false,People::Cap,.24,2.7},{3.6,-33.4,true,true,People::Cap,.30,2.2},{-35.2,-31.8,false,false,People::Magenta,.36,2.3},{10.8,10.2,false,false,People::Magenta,.40,2.0},
        {5.2,39.2,false,false,People::Cane,.62,.75},{1.8,38.6,false,false,People::Magenta,.30,2.5}};
    static constexpr double track=.66,mass=430,personMass=75;
    static double creek(double x){return -4+4*sin(.12*x);}
    static double smooth(double x){x=std::clamp(x,0.,1.);return x*x*(3-2*x);}
    static double sand(V p){
        double d=2;
        for(auto b:bunkers){double x=(p.x-b.x)/7,z=(p.z-b.z)/4;d=std::min(d,x*x+z*z+.12*sin(p.x));}
        return 1-smooth((d-.8)/.5);
    }
    static double ramp(V p){
        double z=p.z-4;
        return (1-smooth((std::abs(p.x)-3)/1.8))*smooth((9-z)/7)*smooth((z+2)/4)*2.55;
    }
    // The plank bridge below the ramp, level with the path at both ends as in the original. yaw: which way it runs, like the cart's.
    // Its banks are cut down to meet it, so a cart rolls on instead of dropping off the shoulder of the creek.
    static constexpr V bridge={9.6,0,-.35};
    static constexpr double bridgeYaw=.2,bridgeLong=5.0,bridgeWide=1.65,bridgeTop=.60;
    // x across the planks, z along the bridge, back toward the first tee.
    static V bridgeLocal(V p){static const double c=std::cos(bridgeYaw),s=std::sin(bridgeYaw);double x=p.x-bridge.x,z=p.z-bridge.z;return {x*c+z*s,p.y,z*c-x*s};}
    static V bridgeWorld(V q){static const double c=std::cos(bridgeYaw),s=std::sin(bridgeYaw);return {bridge.x+q.x*c-q.z*s,q.y,bridge.z+q.z*c+q.x*s};}
    static bool spans(V p){
        if(std::abs(p.x-bridge.x)>3||std::abs(p.z-bridge.z)>5.5)return false;
        V q=bridgeLocal(p);return std::abs(q.x)<=bridgeWide&&std::abs(q.z)<=bridgeLong;
    }
    static double cutting(V p,double h){
        if(std::abs(p.x-bridge.x)>13||std::abs(p.z-bridge.z)>18)return h;
        V q=bridgeLocal(p);const double floor=bridgeTop-.015,out=std::abs(q.z);if(h<=floor||out>16)return h;
        // The ramp is close on the left, so that shoulder is short; the path leaves over the other one.
        double keep=smooth((std::abs(q.x)-2.2)/(q.x<0?2.6:5.5));
        return h-(h-floor)*(1-smooth((out-5)/11))*(1-keep);
    }
    static double height(V p){
        double x=p.x,z=p.z;
        double h=1.35+.68*sin(x*.17+z*.06)+.61*cos(z*.2)+.47*sin(x*.21-z*.13);
        double bank=smooth((std::abs(z-creek(x))-2.8)/5.2);
        double rim=std::max(0.,std::max(std::abs(x),std::abs(z))-60);
        return cutting(p,-.37+bank*(h+.37-.39*sand(p)))+ramp(p)+.032*rim*rim;
    }
    static V normal(V p){
        V x={.1,0,0},z={0,0,.1};
        return unit({height(p-x)-height(p+x),.2,height(p-z)-height(p+z)});
    }
    // The two stone planters where the paved tee ends. As in the original they are low and solid: a cart jolts over them and
    // crushes the flowers, a body or a loose piece comes to rest against or on top of them.
    static constexpr V planters[]={{-2.45,0,36.4},{3.05,0,36.4}};
    static constexpr double bedX=.57,bedZ=.79,bedTop=.17;
    // Height of a planter above the turf at p. soft: how far out the edge starts to lift, a tyre being round.
    static double kerb(V p,double soft=.08){
        for(auto b:planters){
            double in=std::min(bedX-std::abs(p.x-b.x),bedZ-std::abs(p.z-b.z));if(in<=-soft)continue;
            return std::max(0.,height(b)+bedTop-height(p))*smooth(in/soft+1);
        }
        return 0;
    }
    // What a loose body lies on, planters included.
    static double bed(V p){return spans(p)?bridgeTop:height(p)+kerb(p);}
    // The same for something at height p.y: beside or under the bridge it lies in the creek, not on the planks.
    static double lie(V p){return spans(p)&&p.y>bridgeTop-.25?bridgeTop:height(p)+kerb(p);}
    // How deep a point is in the turf or the planks, negative above them. For the drawn body: it changes evenly across the
    // edge of the deck, where lie() steps, so a limb hanging over the side is not thrown from one height to the other.
    static double depth(V p){
        double in=height(p)+kerb(p)-p.y;V q=bridgeLocal(p);if(std::abs(q.z)>bridgeLong||std::abs(q.x)>bridgeWide+3)return in;
        return std::max(in,std::min({bridgeTop-p.y,bridgeWide-std::abs(q.x),p.y-bridgeTop+.5}));
    }
    // For feet and wheels.
    static double ground(V p){return spans(p)?bridgeTop:height(p);}
    static V slope(V p){
        if(spans(p)&&p.y>bridgeTop-.25)return {0,1,0};
        if(std::abs(p.z-36.4)>1.2||std::abs(p.x-.3)>3.7)return normal(p);
        V x={.05,0,0},z={0,0,.05};return unit({bed(p-x)-bed(p+x),.1,bed(p-z)-bed(p+z)});
    }
    // A chain-link fence shuts the course in, as in the original. Whoever clears it meets the trees, the windmill
    // or the cliffs behind it.
    static constexpr double fence=68.35,fenceTop=1.8,cliff=74.8;
    // Everywhere the cliffs do not stand a wood closes the view, as in the original, with undergrowth too thick to fly through.
    // At the far end it opens for the walls of the blue-roofed castle, which nobody gets into.
    static constexpr double thicket=73.7,wallFrom=19,wallTo=59;
    static bool walled(double x){return x>wallFrom&&x<wallTo;}
    // How far out a body gets on the side it is on, and whether what stops it is stone. far: the z axis; side: which way.
    static double outer(V p,bool far,double side,bool &stone){
        stone=side<0&&(far?p.x<=-23||walled(p.x):p.z<=13);return stone?cliff:thicket;
    }
    // Boulders: a round one with its top worn flat beside a low slab, inside the fence as in the original, and two that bulge from the
    // foot of the cliffs. Ellipsoids sunk in the turf, up: how high the middle sits; none of them gives way.
    struct Rock {double x,z,hx,hy,hz,up;};
    static constexpr Rock rocks[]={{-28.6,-57.2,1.36,1.28,1.30,1.02},{-31.4,-56.5,2.05,.50,1.45,.14},{-73.3,-15.5,2.6,3.1,4.0,.9},{-73.6,1.5,2.3,2.5,3.4,.7}};
    static V rockBase(const Rock &k){V p={k.x,0,k.z};p.y=height(p)+k.up;return p;}
    // Reach of a boulder toward a flat direction.
    static double girth(const Rock &k,V d){return 1/std::sqrt(d.x*d.x/(k.hx*k.hx)+d.z*d.z/(k.hz*k.hz));}
    // The black ship lies behind the fence under the cliffs, bow to the left. u: -1 at the bow, 1 at the stern.
    static constexpr V ship={-37,0,-71.45};
    static constexpr double shipLong=8.2,shipBeam=1.75,mastAt=-.08,mastHigh=13.2;
    static double shipBase(){static const double y=height(ship)-.45;return y;}
    static double hull(double u){return u<0?1-std::pow(-u,2.3):1-.34*u*u*u;}
    static double rail(double u){return u>.52?4.0+.5*(u-.52):2.45+(u<0?1.25*u*u:0);}
    static constexpr int beltCount=64;
    static constexpr V windmill={12,0,-71.4};
    // The two shingled huts stand inside the fence, as in the original, and do not give way.
    static constexpr V huts[]={{36,0,-61.5},{61.5,0,-40}};
    static constexpr double hutRadius=1.95;
    static V belt(int i){double a=i*2.4;V p={cos(a),0,sin(a)};return p*((71.6+1.3*sin(i))/std::max(std::abs(p.x),std::abs(p.z)));}
    static bool beltStands(int i){V p=belt(i);return !(p.z<-fence&&walled(p.x))&&std::hypot(p.x-windmill.x,p.z-windmill.z)>=4&&
        !(p.z<-fence&&std::abs(p.x-ship.x)<shipLong+3)&&!(p.x<-fence&&(std::abs(p.z+15.5)<4||std::abs(p.z-1.5)<4));}
    static V facing(double yaw){return {std::sin(yaw),0,-std::cos(yaw)};}
    static V ballCentre(int i){V c=statues[i];c.y=height(c)+teeHeight+ballRadius;return c;}
    V pos={0,0,48},vel{};
    double yaw=0,steer=0,spin=0,bank=0,pitch=0,turn=0,cam=0,clock=0,time=0,air=0,longest=0,wet=0,travel=0,age=0,peak=0,hit=-9;
    // Rolling over onto the wheels of one side: angle about that side's tyres and its rate. Positive lifts the right.
    double roll=0,rollRate=0,tippedAt=-9;
    // How far the tipped cart is held up by whatever of it touches the turf: roof edge, flank or wheels.
    double lift=0;
    // The driver's upper body on a sprung waist, cart frame: x right, y up, z back. It lags every change of the cart's speed.
    V sway{},swing{};
    // smashed and paidStatues: bits 0-2 the balls, then the sets in order.
    unsigned broken=0,flags=0,smashed=0,paidStatues=0,staffHit=0,membersHit=0;
    double collected[pinCount]{},direction[pinCount]{};
    double struck[9]{},cracked[3]{};
    // Loose pieces: sign boards and statue shells. Thrown along the blow, they bounce, slide and float.
    struct Chip {V p,v,e,w;double rest=0;};
    Chip chips[9][6]{},shells[3][8]{},blocks[setCount][blockCount]{};
    // Dust kicked up where fibreglass bursts, boards splinter or the cart lands in a bunker.
    struct Puff {V at;double time=-9,size=0;};
    std::array<Puff,8> puffs{};int puffCount=0;
    struct Splash {V at;double time=-9,size=0;};
    std::array<Splash,6> splashes{};int splashCount=0;
    // bracing: standing their ground in front of a driven cart. Anything else coming, the empty cart or a flying body, they jump from.
    struct Person:People::Walker {double yaw=0,walk=0,rest=0,grudge=0;V home;People::Recovery up;bool bracing=false;};
    std::array<Person,crowd> people{};
    People::Stick stick;
    int ticks=0;
    // How far a planter holds the cart up, and the last dent in the fence.
    double raised=0;
    struct Dent {V at;double time=-9,depth=0;} dent;
    // The last body to hit something that answers with a sound of its own: a boulder, or the hollow side of the ship.
    struct Thud {double time=-9,hard=0;bool hull=false;} thud;
    void knell(double hard,bool hull){if(hard>1.5&&(clock-thud.time>.18||hard>thud.hard*1.5))thud={clock,hard,hull};}
    bool ejected=false;
    // How far apart the braced joints were in the seat. The braces are cut for a standing body: used at full length at once
    // they snap a sitting one straight, hips over the bonnet and elbows out.
    std::array<double,std::size(braces)> folded{};
    Game man;
    Golf(){
        pos.y=height(pos);seat();
        for(int i=0;i<crowd;i++){
            auto &w=people[i];w.home=w.p={posts[i].x,0,posts[i].z};
            // Facing back down the fairway toward the first tee.
            V d=V{0,0,48}-w.p;w.yaw=std::atan2(d.x,-d.z);w.phase=i*1.9;stand(i);
        }
        stick.step(people[lady],people[lady].up,ground,true);
    }
    V forward()const{return {sin(yaw),0,-cos(yaw)};}
    V right()const{return {cos(yaw),0,sin(yaw)};}
    V world(V q)const{
        if(roll!=0){
            // Pivot on the tyres that stay down.
            double px=roll>0?-track:track,x=q.x-px,y=q.y;
            q.x=px+x*cos(roll)-y*sin(roll);q.y=y*cos(roll)+x*sin(roll);
        }
        double x=q.x*cos(bank)-q.y*sin(bank),y=q.y*cos(bank)+q.x*sin(bank);
        return pos+V{0,lift,0}+right()*x+V{0,y*cos(pitch)-q.z*sin(pitch),0}-forward()*(q.z*cos(pitch)+y*sin(pitch));
    }
    // The other way: a world point in the cart's own frame.
    V local(V p)const{
        V o=world({}),d=p-o,x=world({1,0,0})-o,y=world({0,1,0})-o,z=world({0,0,1})-o;
        return {dot(d,x),dot(d,y),dot(d,z)};
    }
    // Where the driver's joints sit in the cart, thrown about by `sway`.
    std::array<V,11> seated()const{
        std::array<V,11> points={V{0,.92,.1},V{0,1.26,.05},V{0,1.52,0}};
        for(int s=0;s<2;s++){
            double k=s?1:-1;
            points[3+2*s]={.26*k,1.14,-.16};points[4+2*s]={.18*k,1.16,-.45};
            points[7+2*s]={.16*k,.86,-.36};points[8+2*s]={.17*k,.44,-.59};
        }
        for(int i=0;i<11;i++)if(i&&i!=4&&i!=6&&i!=8&&i!=10)points[i]=points[0]+(points[i]-points[0])*man.stature;
        // The spine swings from the hips at its own length; hands and feet stay where they hold on.
        V chest=points[1]-points[0],after=unit(chest+V{sway.x,0,sway.z})*chest.len(),shift=after-chest;
        points[1]=points[0]+after;
        V neck=points[2]-(points[1]-shift);points[2]=points[1]+unit(neck+V{sway.x,0,sway.z}*.6)*neck.len();
        for(int i:{3,5})points[i]=points[i]+shift*.6;
        for(int i:{0,1,2,3,5,7,9})points[i].y+=sway.y*(i>6?.5:1);
        for(auto &q:points)q.x-=.29;
        return points;
    }
    void seat(){
        man.phase=Game::Fall;man.side=right()*cos(bank+roll)+V{0,sin(bank+roll),0};
        auto points=seated();for(int i=0;i<11;i++)man.body[i]=world(points[i]);
    }
    // accel: what the cart just did. The body wants to carry on, and gravity pulls it down the slope.
    void jostle(V accel){
        V f=forward(),s=right();
        auto cap=[](double a){return std::clamp(a,-70.,70.);};
        V push={-cap(dot(accel,s))-gravity*.5*sin(bank+roll),-cap(accel.y),cap(dot(accel,f))+gravity*.5*sin(pitch)};
        swing=swing+(push-sway*95-swing*13)*dt;sway=sway+swing*dt;
        // Held by the seat back, the cushion, the wheel and the driver's own grip.
        auto stop=[](double &q,double &v,double lo,double hi){if(q<lo){q=lo;v=std::max(0.,v);}if(q>hi){q=hi;v=std::min(0.,v);}};
        stop(sway.x,swing.x,-.13,.13);stop(sway.y,swing.y,-.006,.075);stop(sway.z,swing.z,-.12,.012);
    }
    // Corners the cart can lie on: tyre walls, bonnet, tail and canopy.
    static constexpr V corners[]={{.77,0,.81},{.77,0,-.84},{.77,.55,.81},{.77,.55,-.84},{.76,.92,1.22},{.76,.92,-.9},{.89,1.96,1.2},{.89,1.96,-1.2},{.89,2.06,1.2},{.89,2.06,-1.2}};
    // Turf or planks below a point of the cart. Down in the creek the bridge is a wall, not a floor.
    double under(V q)const{return spans(q)&&pos.y>bridgeTop-.25?bridgeTop:height(q);}
    void prop(){
        double w=smooth((std::abs(roll)-.12)/.6),was=lift;
        if(w<=0){lift=0;return;}
        lift=0;double need=-9;
        for(V c:corners)for(int side:{-1,1}){V q=world({c.x*side,c.y,c.z});need=std::max(need,under(q)-q.y);}
        double want=need*w;
        // Up at once so nothing sinks in; down no faster than it would drop.
        lift=want>was?want:std::max(want,was-2.5*dt);
    }
    // The bodywork as loose bodies meet it once the cart is over: panels round an open cab, not one block.
    struct Panel {V lo,hi;};
    static constexpr Panel panels[]={{{-.76,.30,-1.29},{.76,.98,-.71}},{{-.68,.28,-.71},{.68,.34,-.10}},{{-.74,.30,-.14},{.74,.84,1.28}},   // seat base and tray are one: a limb pushed out of one must not land in the other
        {{-.70,.80,.30},{.70,1.25,.41}},{{-.89,1.95,-1.26},{.89,2.07,1.26}}};
    bool panelled(V &p,V &old,double r,double most)const{
        V q=local(p);bool any=false;
        for(auto &b:panels){
            double gaps[]={q.x-b.lo.x+r,b.hi.x+r-q.x,q.y-b.lo.y+r,b.hi.y+r-q.y,q.z-b.lo.z+r,b.hi.z+r-q.z};
            int least=0;for(int k=0;k<6;k++){if(gaps[k]<=0){least=-1;break;}if(gaps[k]<gaps[least])least=k;}
            if(least<0)continue;
            // Whoever sinks into the seat came from the cab: never drag the hips out through the floor.
            if(least==2&&&b==&panels[2]&&gaps[2]>r+.02)least=3;
            V n{};(least<2?n.x:least<4?n.y:n.z)=least%2?1:-1;
            V out=world(n)-world({}),step=out*std::min(gaps[least],most);
            V v=(p-old)*(1/dt);p=p+step;
            // Give up only the closing speed; easing out of an overlap must not fling anybody.
            // A rolling panel sweeps the passenger along, even when the axle has stopped.
            V pivot=world({roll>0?-track:track,0,0}),arm=p-pivot;
            V x=world({1,0,0})-world({}),y=world({0,1,0})-world({});
            V face=vel+(y*dot(arm,x)-x*dot(arm,y))*rollRate;
            v=v+out*std::max(0.,dot(face-v,out));old=p-v*dt;q=local(p);any=true;
        }
        return any;
    }
    // The back edge of the front mudguard, which whoever jumps out has to get their feet round. y: height above the tyres.
    static constexpr double bench=.73;
    static double guard(double y){return y>.76?-.70-.02*std::min(1.,(y-.76)/.225):-.455-.245*std::pow(std::clamp((y-.34)/.42,0.,1.),2.2);}
    // Shins and shoes against the cowl on the way out. Shallowest way clear: back into the doorway, over the top,
    // or on outward. A shoe is drawn up to 10 cm further in than its joint, hence the wider berth on that side.
    void clear(int i){
        V &p=man.body[i];V q=local(p);const bool foot=i==8||i==10;const double r=man.stature*(foot?.075:.085),toe=foot?man.stature*.10:0;
        const double back=guard(q.y-(foot?.06:0))+r+toe-q.z,over=.985+r-q.y,out=.7555+(foot?.16*man.stature:r)-std::abs(q.x),up=bench+r+(foot?.02*man.stature:0)-q.y,ahead=q.z+.14+r;
        V n{};double by=0;
        if(out<=0||q.z<-1.2)return;
        // From the cab the mudguard is a wall first: the shoe slides back along its inner face until it is past the edge.
        const double in=std::abs(q.x)+(foot?.055*man.stature:r)-.5405;
        if(back>0&&over>0&&in>0){by=std::min({out,back,over,in});n=by==in?V{q.x<0?1.:-1.,0,0}:by==out?V{q.x<0?-1.:1.,0,0}:by==back?V{0,0,1}:V{0,1,0};}
        // Drawn back too far, they would go into the seat: up over the cushion, or forward off its edge.
        else if(foot&&up>0&&ahead>0&&q.z<.4){by=std::min(up,ahead);n=by==up?V{0,1,0}:V{0,0,-1};}
        else return;
        n=world(n)-world({});V v=(p-man.prev[i])*(1/dt);
        p=p+n*std::min(by,.012);man.prev[i]=p-(v+n*std::max(0.,dot(vel-v,n)))*dt;
    }
    // The seat back behind whoever is getting up: the hips go no further into it than they sat, the shoulders 3 cm.
    void upright(int i){
        V &p=man.body[i];V q=local(p);const double most=i?.13-.05*man.stature:.1;
        if(q.z<=most||std::abs(q.x)>.70||q.y>1.45||q.z>.5)return;
        V n=world({0,0,-1})-world({}),v=(p-man.prev[i])*(1/dt);
        p=p+n*std::min(q.z-most,.012);man.prev[i]=p-(v+n*std::max(0.,dot(vel-v,n)))*dt;
    }
    // Arms are held, not hung: until something hits them the elbows stay bent. Pulls a hand in toward its own shoulder.
    void hold(double strength){
        for(int s=0;s<2;s++){
            V &hand=man.body[4+2*s],&chest=man.body[1];V d=hand-(chest+man.side*((s?.2:-.2)*man.stature));
            const double far=d.len(),most=.54*man.stature;if(far<=most)continue;
            V pull=d*((far-most)/far*strength);hand=hand-pull*.8;chest=chest+pull*.2;
        }
    }
    // thrown: the cart went over and the seat flung the driver, rather than a jump to the left.
    void bail(bool thrown=false){
        if(phase!=Drive)return;
        phase=Bail;ejected=thrown;age=0;longest=std::max(longest,air);
        for(size_t k=0;k<folded.size();k++)folded[k]=(man.body[braces[k].b]-man.body[braces[k].a]).len();
        double px=roll>0?-track:track;
        for(int i=0;i<11;i++){
            V q=man.body[i]-pos;
            V v=vel+V{-q.z,0,q.x}*turn;
            if(thrown){
                // Each joint keeps the speed it had swinging round the tyres, plus a little lift off the seat.
                double lx=dot(q,right())-px,ly=q.y;
                v=v+right()*(-rollRate*ly)+V{0,rollRate*lx,0}+V{0,1.2,0};
            }else{
                v=v-right()*(3.8+q.y*.85)+forward()*(q.y*.9)+V{0,2.65+.35*q.x,0};
                // The feet come up and back from under the dash before they follow the rest out past the mudguard.
                if(i==8||i==10)v=v-forward()*3+V{0,1.2,0};
            }
            man.prev[i]=man.body[i]-v*dt;
        }
    }
    void ripple(V at,double size){
        if(size<1.2)return;
        for(auto &s:splashes)if(clock-s.time<.15&&(s.at-at).len()<1.5){s.size=std::max(s.size,std::min(size,14.));return;}
        auto &s=splashes[splashCount++%splashes.size()];s={at,clock,std::min(size,14.)};
    }
    void dust(V at,double size){
        auto &d=puffs[puffCount++%puffs.size()];d={at,clock,std::min(size,6.)};
    }
    // Push p out of an intact set box, radius r. Returns the outward normal or zero.
    V setPush(int k,V &p,double r)const{
        if(smashed&(1u<<(3+k)))return {};
        auto &b=sets[k];V q=setLocal(k,p);
        if(b.taper>0){
            // Sloping walls: push square to whichever face is nearest, a little upward.
            double up=std::clamp(q.y,0.,2*b.hy),in=1-b.taper*up/(2*b.hy),run=b.hx*b.taper/(2*b.hy),k1=1/std::sqrt(1+run*run);
            if(q.y<-r||q.y>2*b.hy+r)return {};
            double ox=(b.hx*in-std::abs(q.x))*k1+r,oz=(b.hz*in-std::abs(q.z))*k1+r;if(ox<=0||oz<=0)return {};
            double c=std::cos(b.yaw),s=std::sin(b.yaw);
            V out=ox<oz?V{c,0,s}*(q.x<0?-k1:k1):V{-s,0,c}*(q.z<0?-k1:k1);out.y=run*k1;
            p=p+out*std::min(ox,oz);return out;
        }
        double ox=b.hx+r-std::abs(q.x),oz=b.hz+r-std::abs(q.z),top=2*b.hy+r-q.y;
        if(ox<=0||oz<=0||top<=0||q.y<-r)return {};
        double c=std::cos(b.yaw),s=std::sin(b.yaw);V n;
        if(top<ox&&top<oz){p.y+=top;return {0,1,0};}
        if(ox<oz){n=V{c,0,s}*(q.x<0?-1:1);p=p+n*ox;}else{n=V{-s,0,c}*(q.z<0?-1:1);p=p+n*oz;}
        return n;
    }
    // How far a planter lifts one wheel: left and right in front, then behind.
    double tyre(int i)const{return kerb(pos+right()*(i%2?track:-track)+forward()*(i<2?.84:-.81),.28);}
    // How far one wheel hangs over the side of the bridge while the cart is still on it.
    double brink(int i)const{
        if(!spans(pos)||pos.y<bridgeTop-.12)return 0;
        V q=bridgeLocal(pos+right()*(i%2?track:-track)+forward()*(i<2?.84:-.81));
        return std::abs(q.z)>bridgeLong?0:-.62*smooth((std::abs(q.x)-bridgeWide)/.4);
    }
    // The side of the bridge for a body part or a loose piece: beams from the planks down to the water, with an edge to fall over.
    static double flank(V &p,V &old,double r){
        if(std::abs(p.x-bridge.x)>3.4||std::abs(p.z-bridge.z)>5.7)return 0;
        V q=bridgeLocal(p);const double side=q.x<0?-1:1,out=std::abs(q.x)-bridgeWide,up=p.y-bridgeTop;
        if(std::abs(q.z)>bridgeLong||out>=r||up>=r)return 0;
        V n{side,0,0};double by=r-out;
        if(out<=0){if(up>-.25)return 0;}   // on the planks: lie() holds it up
        else if(up>0){double l=std::hypot(out,up);if(l>=r)return 0;n={side*out/l,up/l,0};by=r-l;}
        V at=bridgeWorld(n)-bridgeWorld({});at.y=n.y;V v=(p-old)*(1/dt);p=p+at*by;old=p-groundImpact(v,at,.15,.5)*dt;
        return std::max(0.,-dot(v,at));
    }
    // A boulder, pushed straight out from its middle. Below its waist only sideways: nobody is pressed into the turf under it.
    static double boulder(const Rock &k,V &p,V &old,double r){
        if(std::abs(p.x-k.x)>k.hx+r||std::abs(p.z-k.z)>k.hz+r)return 0;
        V c=rockBase(k);if(p.y<c.y)c.y=p.y;V d=p-c,s{k.hx+r,k.hy+r,k.hz+r};double in=std::sqrt(d.x*d.x/(s.x*s.x)+d.y*d.y/(s.y*s.y)+d.z*d.z/(s.z*s.z));
        if(in>=1||in<1e-6)return 0;
        V n=unit({d.x/(s.x*s.x),d.y/(s.y*s.y),d.z/(s.z*s.z)}),v=(p-old)*(1/dt);p=c+d*(1/in);old=p-groundImpact(v,n,.12,.5)*dt;
        return std::max(0.,-dot(v,n));
    }
    // The ship's side, deck and mast.
    static double aboard(V &p,V &old,double r){
        double u=(p.x-ship.x)/shipLong;if(std::abs(u)>=1||std::abs(p.z-ship.z)>shipBeam+r)return 0;
        const double wide=shipBeam*hull(u)+r-std::abs(p.z-ship.z),top=shipBase()+rail(u)+r-p.y;if(wide<=0||top<=0)return 0;
        V n=top<wide?V{0,1,0}:V{0,0,p.z<ship.z?-1.:1.},v=(p-old)*(1/dt);p=p+n*std::min(top,wide);old=p-groundImpact(v,n,.15,.5)*dt;
        return std::max(0.,-dot(v,n));
    }
    void rattle(V at,double speed){
        if(speed<1.5||(clock-dent.time<.25&&speed*.055<dent.depth))return;
        dent={at,clock,std::min(.55,speed*.055)};
    }
    // The fence for a body part or a loose piece. Returns how hard it struck. from: where it was when the tick began, which
    // tells the side; `old` will not do, since every contact in a solver pass rewrites it.
    double netting(V &p,V &old,double r,V from){
        double worst=0;
        for(int k=0;k<2;k++){
            double &a=k?p.z:p.x;
            if(std::abs(a)<fence-r||std::abs(a)>fence+r+1)continue;
            double side=a<0?-1:1,was=k?from.z:from.x;V foot=p;(k?foot.z:foot.x)=side*fence;
            if(p.y>height(foot)+fenceTop)continue;
            bool in=std::abs(was)<fence;if(!in&&std::abs(a)>fence+r)continue;
            V n{};(k?n.z:n.x)=in?-side:side;V v=(p-old)*(1/dt);double hard=std::max(0.,-dot(v,n));
            a=side*(in?fence-r:fence+r);old=p-groundImpact(v,n,.3,.35)*dt;
            // Wire gives: it hurts less than a trunk would.
            worst=std::max(worst,hard*.6);rattle(foot,hard*.5);
        }
        return worst;
    }
    // Trees, the DENIED stamps and standing statues, for any body part of radius r. Returns how hard it struck.
    double scenery(V &p,V &old,double r,V from){
        double worst=0;
        auto post=[&](V at,double radius,double top){
            if(p.y>height(at)+top)return;
            V d=p-at;d.y=0;double gap=d.len(),reach=radius+r;if(gap>=reach)return;
            V n=gap>1e-6?d*(1/gap):V{1,0,0},v=(p-old)*(1/dt);
            worst=std::max(worst,-dot(v,n));
            p=p+n*(reach-gap);old=p-groundImpact(v,n,.12,.5)*dt;
        };
        // Wide and low: whoever comes down on top stays on top instead of being shoved metres sideways. fall: how steeply the lid slopes.
        auto drum=[&](V at,double radius,double top,double fall){
            V d=p-at;d.y=0;double gap=d.len(),side=radius+r-gap,up=height(at)+top+r-p.y;if(side<=0||up<=0)return;
            V out=gap>1e-6?d*(1/gap):V{1,0,0},n=up<side?unit(out*fall+V{0,1,0}):out,v=(p-old)*(1/dt);
            worst=std::max(worst,-dot(v,n));
            p=p+n*(up<side?up*n.y:side);old=p-groundImpact(v,n,.12,.5)*dt;
        };
        for(auto t:trees)post(t,.3,3.4);
        for(auto s:stamps)drum(s,2.6,1.6,0);
        for(auto s:stamps)post(s,.55,5.6);
        for(int i=0;i<3;i++){
            post(statues[i],.32,teeHeight);
            if(smashed&(1u<<i))continue;
            V c=ballCentre(i),d=p-c;double gap=d.len(),reach=ballRadius+r;if(gap>=reach)continue;
            V n=gap>1e-6?d*(1/gap):V{0,1,0},v=(p-old)*(1/dt);
            worst=std::max(worst,-dot(v,n));
            p=c+n*reach;old=p-groundImpact(v,n,.2,.4)*dt;
        }
        for(auto h:huts)drum(h,hutRadius,3.2,.45);
        for(auto &k:rocks){double hard=boulder(k,p,old,r);knell(hard,false);worst=std::max(worst,hard);}
        worst=std::max(worst,flank(p,old,r));
        if(std::max(std::abs(p.x),std::abs(p.z))>fence-1){
            worst=std::max(worst,netting(p,old,r,from));
            if(std::max(std::abs(p.x),std::abs(p.z))>fence){
                post(windmill,1.25,6.4);
                {double hard=aboard(p,old,r);knell(hard,true);worst=std::max(worst,hard);}post({ship.x+mastAt*shipLong,0,ship.z},.25,mastHigh-1);
                for(int i=0;i<beltCount;i++)if(beltStands(i))post(belt(i),.2,3);
                // Cliffs down the left side and half way along the far end, castle walls beyond them, brush everywhere else.
                for(int k=0;k<2;k++){
                    double &a=k?p.z:p.x;double side=a<0?-1:1;bool stone;double reach=outer(p,k,side,stone)-r;if(std::abs(a)<reach)continue;
                    V n{};(k?n.z:n.x)=-side;V v=(p-old)*(1/dt);worst=std::max(worst,-dot(v,n)*(stone?1:.35));a=side*reach;old=p-groundImpact(v,n,stone?.15:0,stone?.5:.9)*dt;
                }
            }
        }
        for(int k=0;k<setCount;k++){
            V v=(p-old)*(1/dt),n=setPush(k,p,r);if(n.len()==0)continue;
            worst=std::max(worst,-dot(v,n));old=p-groundImpact(v,n,.2,.4)*dt;
        }
        return worst;
    }
    // The cart for loose bodies: the tub to bonnet height, the seat back and the roof. Above the bonnet the front is open,
    // so a body that is hit folds onto it and over instead of being shoved along upright.
    // loose: a piece of scenery. It slides on the painted, crowned canopy instead of riding along on it.
    bool cartBox(V &p,V &old,double r,bool loose=false){
        if(std::abs(roll)>.5)return (p-world({0,1,0})).len()<2.4+r&&panelled(p,old,r,.02);
        struct Part {double z,hx,hz,y0,y1;};
        static constexpr Part parts[]={{0,.79,1.29,0,.97},{-.36,.72,.1,.97,1.26},{0,.89,1.26,1.93,2.07}};
        V d=p-pos;double up=p.y-pos.y,x=dot(d,right()),z=dot(d,forward());bool any=false;
        for(auto &q:parts){
            double ox=q.hx+r-std::abs(x),oz=q.hz+r-std::abs(z-q.z),top=q.y1+r-up,bottom=up-(q.y0-r);
            if(ox<=0||oz<=0||top<=0||bottom<=0)continue;
            V v=(p-old)*(1/dt);V n;double depth;
            double least=std::min({ox,oz,top,bottom});
            if(least==top){n={0,1,0};depth=top;}
            else if(least==bottom){n={0,-1,0};depth=bottom;}
            else if(least==ox){n=right()*(x<0?-1:1);depth=ox;}else{n=forward()*(z-q.z<0?-1:1);depth=oz;}
            p=p+n*depth;
            // Whatever the cart is doing at that face is what the body now has to do; a little grip on top.
            double gain=std::max(0.,dot(vel-v,n));V after=v+n*gain;
            if(n.y>.5&&loose&&q.y1>2){
                // Paint on paint grips at a fifth of the weight. The crown, the cart's lean and the wind take it off.
                V slip=after-vel;slip.y=0;double l=slip.len();if(l>1e-9)after=after-slip*(std::min(l,.2*gravity*dt)/l);
                after=after+(right()*(.16*x/q.hx-std::sin(bank))+forward()*(.16*(z-q.z)/q.hz-std::sin(pitch)))*(gravity*dt);
                // Thin boards and hollow shells: at speed the wind over the roof is stronger than that grip.
                after=after-vel*(.05*vel.len()*dt);
            }else if(n.y>.5){V slip=after-vel;slip.y=0;after=after-slip*std::min(1.,dt*6);}
            old=p-after*dt;any=true;x=dot(p-pos,right());z=dot(p-pos,forward());up=p.y-pos.y;
        }
        return any;
    }
    void fly(Chip &c,double size){
        if(c.rest>.6)return;
        c.v.y-=gravity*dt;c.p=c.p+c.v*dt;c.e=c.e+c.w*dt;
        if(std::max(std::abs(c.p.x),std::abs(c.p.z))>fence-1){V was=c.p-c.v*dt;if(netting(c.p,was,.1,was)>0)c.v=(c.p-was)*(1/dt);}
        {V was=c.p-c.v*dt;double hard=flank(c.p,was,.1);for(auto &k:rocks)hard+=boulder(k,c.p,was,.1);if(hard>0)c.v=(c.p-was)*(1/dt);}
        double floor=lie(c.p);bool wet=floor<0;
        double base=(wet?-.03:floor)+size*.08;
        if(c.p.y<base){
            V n=wet?V{0,1,0}:slope(c.p);
            double in=-dot(c.v,n);
            if(in>2.5&&wet)ripple({c.p.x,0,c.p.z},in*.6);
            if(in>0)c.v=c.v+n*(in*(wet?.95:1.3));
            V slide=c.v-n*dot(c.v,n);double l=slide.len();
            double lose=std::min(l,(wet?1.2:6.5)*dt);
            if(l>1e-9)c.v=c.v-slide*(lose/l);
            if(wet)c.v=c.v+V{(.35-c.v.x)*dt*.6,0,0};   // the creek carries it a little
            c.p.y=base;c.w=c.w*(1-dt*(wet?3:9));
            // Settle flat: face up or face down, whichever is nearer.
            double flatX=std::round((c.e.x-M_PI_2)/M_PI)*M_PI+M_PI_2,flatZ=std::round(c.e.z/M_PI)*M_PI;
            c.e.x+=(flatX-c.e.x)*std::min(1.,dt*7);c.e.z+=(flatZ-c.e.z)*std::min(1.,dt*7);
            c.rest=c.v.len()<.12&&!wet?c.rest+dt:0;
        }
    }
    void burst(Chip *set,int count,V at,V hit,double size,double lift,int seed){
        V side=unit(V{hit.z,0,-hit.x}+V{1e-6,0,0}),dir=unit(V{hit.x,0,hit.z}+V{0,0,1e-6});
        double speed=std::hypot(hit.x,hit.z);
        for(int j=0;j<count;j++){
            double a=sin(j*2.7+seed*1.3),b=cos(j*1.9+seed*.7);
            auto &c=set[j];c.rest=0;
            c.p=at+side*(a*size*.9)+V{0,lift+.25*b,0};
            // Mostly where the cart was going, fanned out, with some of its speed and a hop.
            c.v=dir*(speed*(.62+.22*b))+side*(a*(1+speed*.18))+V{0,2.1+1.3*std::abs(b)+.08*speed,0};
            c.e={a*.4,j*1.1,b*.3};c.w={(4+2*a)*(speed*.25+1),3*b,(2+3*std::abs(a))*(j%2?1:-1)};
        }
    }
    int props()const{return __builtin_popcount(broken);}
    int pins()const{return __builtin_popcount(flags);}
    int staff()const{return __builtin_popcount(staffHit);}
    int members()const{return __builtin_popcount(membersHit);}
    int statuesBroken()const{return __builtin_popcount(paidStatues);}
    // The original's cart icon carries a clock that runs down from 1.50 s while all four wheels are off the ground and resets on landing.
    static constexpr double hang=1.5;
    int stunts()const{return (longest>.24?750:0)+(longest>=hang?750:0)+(wet>.12?450:0);}
    int score()const{return std::max(0,props()*350+pins()*550+staff()*300+statuesBroken()*600+stunts()-members()*120);}
    static constexpr double fume=2.4;
    bool clear(double x,double z)const{
        if(std::abs(x)>edge-1||std::abs(z)>edge-1)return false;
        for(auto t:trees)if(std::hypot(x-t.x,z-t.z)<.75)return false;
        for(auto h:huts)if(std::hypot(x-h.x,z-h.z)<hutRadius+.4)return false;
        for(auto &k:rocks){V d={x-k.x,0,z-k.z};double l=d.len();if(l<1e-6||l<girth(k,d*(1/l))+.35)return false;}
        // Nobody steps up or down over the side of the bridge.
        {V q=bridgeLocal({x,0,z});if(std::abs(q.z)<bridgeLong&&std::abs(std::abs(q.x)-bridgeWide)<.28&&height({x,0,z})<bridgeTop-.25)return false;}
        for(auto b:planters)if(std::abs(x-b.x)<bedX+.3&&std::abs(z-b.z)<bedZ+.3)return false;
        for(auto s:stamps)if(std::hypot(x-s.x,z-s.z)<3.1)return false;
        for(auto s:statues)if(std::hypot(x-s.x,z-s.z)<(smashed?.6:1.5))return false;
        for(int k=0;k<setCount;k++){V p={x,setBase(k).y+.5,z};if(setPush(k,p,.3).len()>0)return false;}
        V d={x-pos.x,0,z-pos.z};if(std::abs(dot(d,right()))<1.3&&std::abs(dot(d,forward()))<1.8)return false;
        return true;
    }
    void stand(int i){
        auto &w=people[i];auto &post=posts[i];
        w.p.y=ground(w.p);
        People::balance(w,post.role,facing(w.yaw),w.walk>.5,People::shuffle(post.role));
        if(w.bracing)People::halt(w,w.alarm);
        if(w.grudge>0)People::complain(w,std::min({1.,w.grudge/.35,(fume-w.grudge)/.35})*std::max(0.,1-3*w.alarm),clock,post.role==People::Cane);
    }
    // What is coming at a spot: the cart, or the performer once thrown. Time until closest, and how close.
    // driven: the threat is the cart with somebody at the wheel. from: where it is now.
    bool coming(V at,double &when,double &miss,V &line,bool &driven,V &from)const{
        auto test=[&](V start,V v,bool cart){
            V flat={v.x,0,v.z};double pace=flat.len();if(pace<1.5)return;
            V d=at-start;d.y=0;double t=dot(d,flat)/(pace*pace);if(t<0||t>3)return;
            // Whatever will actually pass close comes first; a body sailing wide must not hide the cart behind it.
            double m=(d-flat*t).len();bool near=m<2.5,best=miss<2.5;
            if(near&&!best?true:near==best&&t<when){when=t;miss=m;line=flat*(1/pace);driven=cart&&phase==Drive;from=start;}
        };
        when=99;miss=99;driven=false;
        test(pos,vel,true);
        if(phase==Bail){V v{};for(int k=0;k<11;k++)v=v+(man.body[k]-man.prev[k])*(1/(11*dt));test(man.body[0],v,false);}
        return when<99;
    }
    // Where to walk next to get home. Straight there, unless a side of the bridge is in the way: then round by the nearer end.
    static V wayHome(V p,V home){
        if(std::abs(p.z-bridge.z)>12&&std::abs(home.z-bridge.z)>12&&(p.z<bridge.z)==(home.z<bridge.z))return home;
        V a=bridgeLocal(p),b=bridgeLocal(home);bool blocked=false;
        for(double s:{-1.,1.}){double x=s*(bridgeWide+.35);if((a.x<x)==(b.x<x))continue;double z=a.z+(b.z-a.z)*(x-a.x)/(b.x-a.x);blocked|=std::abs(z)<bridgeLong+.1;}
        if(!blocked)return home;
        const double end=(a.z+b.z<0?-1:1)*(bridgeLong+.7);
        V via=bridgeWorld(std::abs(a.z)<bridgeLong+.5?V{a.x,0,end}:V{std::copysign(bridgeWide+.7,b.x),0,end});via.y=home.y;return via;
    }
    void stroll(int i){
        auto &w=people[i];auto &post=posts[i];V before=w.p;
        double when,miss;V line,from;bool driven,seen=coming(w.p,when,miss,line,driven,from);
        // Only a driven cart is worth standing up to. A runaway cart or a flying body is easier to see coming than a driver who means it.
        bool brace=post.brace&&driven;
        bool danger=seen&&miss<(driven?1.9:2.2)&&when<(brace?1.3:driven?.78:1.7);
        w.noticed=danger?w.noticed+dt:std::max(0.,w.noticed-dt*.3);
        bool alarmed=danger&&w.noticed>post.reaction;
        if(alarmed)w.bracing=brace;else if(w.alarm<.05)w.bracing=false;
        double want=w.yaw;w.walk=0;
        if(alarmed&&!brace&&w.state==Person::Stroll){
            V across={-line.z,0,line.x};
            w.sense=dot(w.p-from,across)<0?-1:1;
            if(!clear(w.p.x+across.x*w.sense*.9,w.p.z+across.z*w.sense*.9))w.sense*=-1;
            w.escape=across*w.sense;w.state=Person::Dodge;
        }
        if(w.state==Person::Dodge){
            V step=People::evade(w,alarmed?post.legs:0.);
            if(clear(w.p.x+step.x,w.p.z+step.z))w.p=w.p+step;else w.drift={};
            if(!alarmed&&w.drift.len()<.05&&w.alarm<.05)w.state=Person::Stroll;
        }
        w.alarm+=((alarmed?1.:0.)-w.alarm)*std::min(1.,dt*(alarmed?10:2));
        if(alarmed){V d=(phase==Bail?man.body[0]:pos)-w.p;want=std::atan2(d.x,-d.z);}
        else if(w.grudge>0){
            V d=(phase==Bail?man.body[0]:pos)-w.p;want=std::atan2(d.x,-d.z);w.grudge=std::max(0.,w.grudge-dt);
        }else if(w.alarm<.1&&w.state==Person::Stroll){
            V d=wayHome(w.p,w.home)-w.p;d.y=0;
            if(d.len()>.1){
                const double pace=post.role==People::Cane?.55:1.15;V go=unit(d)*(pace*dt);
                if(!clear(w.p.x+go.x,w.p.z+go.z)){V aside={-go.z,0,go.x};go=clear(w.p.x+aside.x,w.p.z+aside.z)?aside:V{};}
                if(go.len()>0){w.p=w.p+go;w.walk=1;want=std::atan2(go.x,-go.z);}
            }else{V d0=V{0,0,48}-w.home;want=std::atan2(d0.x,-d0.z);}
        }
        double rate=w.grudge>0?3:brace&&alarmed?9:7;
        double turn=std::remainder(want-w.yaw,2*M_PI);w.yaw+=std::clamp(turn,-rate*dt,rate*dt);
        w.phase+=dt*(w.walk>.5?(post.role==People::Cane?6.05:6.4):w.alarm>.3?4:1.6);
        stand(i);w.v=(w.p-before)*(1/dt);w.v.y=0;
    }
    // The cart reaches someone still on their feet: they go over the bonnet with its speed.
    void runDown(int i){
        auto &w=people[i];
        V rel=vel-w.v;rel.y=0;double pace=rel.len();if(pace<1.2)return;
        bool touch=false;double side=0;
        for(auto &b:w.body){
            V d=b-pos;double up=b.y-pos.y,x=dot(d,right()),z=dot(d,forward());
            if(std::abs(roll)<.5&&up>-.1&&up<2.05&&std::abs(x)<.84&&std::abs(z)<1.34){touch=true;side+=x;}
            else if(std::abs(roll)>=.5&&(b-world({0,.7,0})).len()<1.3){touch=true;side+=x;}
        }
        if(!touch)return;
        People::release(w,true);w.rest=w.grudge=0;w.bracing=false;
        V lateral=right()*(side<0?-1:1);
        for(int k=0;k<11;k++){
            double h=w.body[k].y-w.p.y;
            // Legs are taken out from under them; the upper body folds onto the bonnet and over.
            V v=w.v+rel*(h<.8?1.05:.82)+lateral*(.35+.06*pace)+V{0,.6+.16*pace*std::clamp(h,0.,1.6),0};
            w.prev[k]=w.body[k]-v*dt;
        }
        w.impact=std::max(w.impact,pace);
        // A cart with nobody aboard is an accident, not a take.
        unsigned bit=1u<<i;
        if(phase==Drive){if(posts[i].staff)staffHit|=bit;else membersHit|=bit;}
        // Momentum shared with the person, most of it lost to the crumpling of a body on fibreglass.
        vel=vel-rel*(personMass*.55/(mass+personMass));
        hit=clock;peak=std::max(peak,pace*.45);
        rollRate+=dot(rel,right())*-.04;
    }
    // A knocked-down groundskeeper falls by the same rules as the performer: ground, water, trees, the cart.
    void topple(Person &w){
        V hip=w.body[0];
        if(w.still>.7&&!cartBox(hip,hip,.2))return;
        static thread_local Game m;
        m.body=w.body;m.prev=w.prev;m.side=w.side;m.stature=1;m.phase=Game::Fall;m.impact=0;
        for(int i=0;i<11;i++){
            V p=m.body[i],v=p-m.prev[i];
            bool water=p.y<0&&height(p)<0;
            v=v*(water?1-dt*2.6:.9995);
            m.prev[i]=p;m.body[i]=p+v+V{0,-gravity*(water&&p.y<-.12?.55:1)*dt*dt,0};
            if(water&&m.prev[i].y>=0&&v.len()/dt>2)ripple({p.x,0,p.z},v.len()/dt);
        }
        double worst=0;
        for(int pass=0;pass<6;pass++){
            for(auto j:bones)m.constrain(j,1);
            for(auto j:braces)m.constrain(j,.21);
            m.jointLimits();if(!pass)m.torsoContacts();
            for(int i=0;i<11;i++){
                V &p=m.body[i];double r=i==2?.15:i<2?.15:.08;
                double floor=lie(p)+r;
                if(p.y<floor){
                    V v=(p-m.prev[i])*(1/dt),n=slope(p);worst=std::max(worst,-dot(v,n));
                    p.y=floor;m.prev[i]=p-groundImpact(v,n,.18,.46)*dt;
                }
                worst=std::max(worst,scenery(p,m.prev[i],r,w.body[i]));
                cartBox(p,m.prev[i],r);
            }
        }
        m.trackRoll();
        double pace=0;for(int i=0;i<11;i++)pace+=(m.body[i]-m.prev[i]).len()/dt/11;
        w.body=m.body;w.prev=m.prev;w.side=m.side;w.impact=std::max(w.impact,worst);
        w.p={m.body[0].x,lie(m.body[0]),m.body[0].z};w.still=pace<.45?w.still+dt:0;
    }
    void stir(Person &w){
        w.rest=w.still>.7?w.rest+dt:0;if(w.rest<.3+std::min(1.2,w.impact*.06))return;
        w.rest=0;
        V hip=w.body[0],spine=unit(w.body[1]-hip),chest={spine.y*w.side.z-spine.z*w.side.y,spine.z*w.side.x-spine.x*w.side.z,spine.x*w.side.y-spine.y*w.side.x};
        if(hip.y-lie(hip)>.5||lie(hip)<-.3)return;   // on the cart, or lying in the deep middle of the creek
        bool prone=chest.y<0;V along={spine.x,0,spine.z},front={chest.x,0,chest.z};
        V face=along.len()>.35?along*(prone?1.:-1.):front.len()>.1?front:V{0,0,1};face=unit(face);
        for(double turn:{0.,.5,-.5,1.,-1.,1.5,-1.5,2.2,-2.2}){
            double c=std::cos(turn),n=std::sin(turn);V way={face.x*c-face.z*n,0,face.x*n+face.z*c},base=V{hip.x,0,hip.z}+way*.42;
            if(!clear(base.x,base.z))continue;
            if(phase==Bail&&(V{man.body[0].x,0,man.body[0].z}-base).len()<1.1)continue;
            base.y=ground(base);
            w.up={w.body,w.side,base,way,0,1+.5*std::min(1.,w.impact/14),prone};w.state=Person::Rise;return;
        }
    }
    void rise(int i){
        auto &w=people[i];
        if(People::recover(w,w.up,posts[i].role,[](double x,double z){return ground({x,0,z});}))return;
        w.yaw=std::atan2(w.up.face.x,-w.up.face.z);w.walk=0;w.grudge=fume;
    }
    void crowdStep(){
        for(int i=0;i<crowd;i++){
            auto &w=people[i];
            if(w.state==Person::Down){topple(w);stir(w);}
            else if(w.state==Person::Rise)rise(i);
            else{stroll(i);runDown(i);}
        }
        stick.step(people[lady],people[lady].up,ground);
    }
    void tumble(){
        age+=dt;man.fall=age;const auto from=man.body;
        for(int i=0;i<11;i++){
            V p=man.body[i],v=p-man.prev[i];
            bool water=p.y<0&&height(p)<0;
            if(water&&man.prev[i].y>=0)ripple({p.x,0,p.z},v.len()/dt);
            man.body[i]=p+v*(water?1-dt*2.6:p.y<0?.92:.999)+V{0,-gravity*(water&&p.y<-.12?.55:1)*dt*dt,0};
            man.prev[i]=p;
        }
        // Somebody in the way: bone against bone, and they go down.
        for(int k=0;k<crowd;k++){
            auto &w=people[k];if((w.body[0]-man.body[0]).len()>2.6)continue;
            if(w.state!=Person::Down){
                if(!People::meets(man,w))continue;
                People::release(w,true);w.rest=w.grudge=0;w.bracing=false;
                if(posts[k].staff)staffHit|=1u<<k;else membersHit|=1u<<k;
            }
            auto blow=People::tangle(man,personMass/11,w,70./11);
            if(blow.speed>man.impact){man.impact=blow.speed;man.worst=blow.part;}
        }
        // Use the moving canopy's own plane so the edge also follows body roll.
        V roofUp=world({0,1,0})-world({}),roofSide=world({1,0,0})-world({}),roofBack=world({0,0,1})-world({});
        const double unfold=smooth(age/.9),tense=1-smooth((age-.5)/.5);
        for(int pass=0;pass<7;pass++){
            for(auto j:bones)man.constrain(j,1);
            for(size_t k=0;k<folded.size();k++)man.constrain(braces[k],.22,folded[k]+(man.stature*(pose[braces[k].b]-pose[braces[k].a]).len()-folded[k])*unfold);
            if(tense>0)hold(.12*tense);
            man.jointLimits();man.torsoContacts();
            if(age<.3&&!ejected&&std::abs(roll)<=.5)for(int i=0;i<2;i++)upright(i);
            if(age<.45&&std::abs(roll)<=.5)for(int i=7;i<11;i++)clear(i);
            for(int i=0;i<11;i++){
                V &p=man.body[i];double r=man.stature*(i==2?.183:i<2?.15:.09);
                double floor=lie(p)+r;
                if(p.y<floor){
                    V v=(p-man.prev[i])*(1/dt),n=slope(p);
                    double speed=-dot(n,v);
                    if(speed>man.impact){man.impact=speed;man.worst=i;}
                    p.y=floor;man.prev[i]=p-groundImpact(v,n,.18,.46)*dt;
                }
                if(std::abs(roll)<=.5){
                V local=p-pos;
                // The head is drawn a little above its joint, and has to be all the way out before it may come up past the edge.
                double headroom=1.947-(i==2?.05*man.stature:0)-dot(local,roofUp);
                if(age<.35&&headroom<r&&std::abs(dot(local,roofSide))<.89+(i==2?.2:0)&&std::abs(dot(local,roofBack))<1.26){
                    V v=(p-man.prev[i])*(1/dt);
                    p=p-roofUp*(r-headroom);
                    man.prev[i]=p-(v-roofUp*std::max(0.,dot(v-vel,roofUp)))*dt;
                }
                // The unoccupied cart can still catch a tumbling performer.
                if(age>.24&&p.y>pos.y&&p.y<pos.y+.78){
                    // Out by the nearest face. Always sideways would sling whoever lies across the bonnet half a metre in one step.
                    V d=p-pos;double x=dot(d,right()),z=dot(d,forward()),side=.73+r-std::abs(x),end=1.24+r-std::abs(z),over=pos.y+.78-p.y;
                    if(side>0&&end>0){
                        const double least=std::min({side,end,over});
                        V n=least==side?right()*(x<0?-1:1):least==end?forward()*(z<0?-1:1):V{0,1,0};
                        V v=(p-man.prev[i])*(1/dt);
                        p=p+n*least;
                        man.prev[i]=p-(v+n*std::max(0.,dot(vel-v,n)))*dt;
                    }
                }
                }
                if(std::abs(roll)>.5)panelled(p,man.prev[i],r*.85,.024);
                // Trunks and stamps last: a cart sliding into a tree must not press the body through it.
                double struck=scenery(p,man.prev[i],r,from[i]);
                if(struck>man.impact){man.impact=struck;man.worst=i;}
            }
        }
        man.trackRoll();
        if(age>=3.6)phase=Done;
    }
    // Loose pieces against the cart, anyone's limbs and each other. Transfer the closing impulse, never the overlap correction.
    void knock(){
        struct Loose {Chip *c;double r;};
        std::array<Loose,9*6+3*8+setCount*blockCount> all;int n=0;
        for(int i=0;i<9;i++)if(broken&(1u<<i))for(auto &c:chips[i])all[n++]={&c,.3};
        for(int i=0;i<3;i++)if(smashed&(1u<<i))for(auto &c:shells[i])all[n++]={&c,.42};
        for(int i=0;i<setCount;i++)if(smashed&(1u<<(3+i)))for(auto &c:blocks[i])all[n++]={&c,.4};
        auto wake=[](Chip &c){c.rest=0;if(c.v.len()==0)c.v={0,1e-6,0};};
        for(int i=0;i<n;i++){
            Chip &c=*all[i].c;double r=all[i].r;
            V old=c.p-c.v*dt;
            // Light foam signs, hollow shells and heavier scenery blocks, in kg.
            double kg=r<.35?.35:r>.41?1.1:1.8;
            if((c.p-pos).len()<3&&cartBox(c.p,old,r,true)){
                V delta=((c.p-old)*(1/dt)-c.v)*(mass/(mass+kg));
                c.v=c.v+delta;vel=vel-delta*(kg/mass);wake(c);
            }
            auto limb=[&](V b,V &prev){
                V bv=(b-prev)*(1/dt);
                V d=c.p-b;double gap=d.len(),reach=r+.16;if(gap>=reach)return;
                V nrm=gap>1e-6?d*(1/gap):V{0,1,0};c.p=b+nrm*reach;
                double in=dot(c.v-bv,nrm);if(in<0){
                    constexpr double limbMass=personMass/11;
                    V impulse=nrm*(-1.25*in/(1/kg+1/limbMass));
                    c.v=c.v+impulse*(1/kg);
                    prev=prev+impulse*(dt/limbMass);
                }
                if(in<-.3)wake(c);
            };
            for(auto &w:people)if((w.body[0]-c.p).len()<2.2)for(int k=0;k<11;k++)limb(w.body[k],w.prev[k]);
            if(phase!=Drive&&(man.body[0]-c.p).len()<2.2)for(int k=0;k<11;k++)limb(man.body[k],man.prev[k]);
        }
        for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){
            Chip &a=*all[i].c,&b=*all[j].c;if(a.rest>.6&&b.rest>.6)continue;
            V d=a.p-b.p;double reach=all[i].r+all[j].r,gap=d.len();if(gap>=reach)continue;
            V nrm=gap>1e-6?d*(1/gap):V{0,1,0};double push=(reach-gap)*.5;
            a.p=a.p+nrm*push;b.p=b.p-nrm*push;
            double in=dot(a.v-b.v,nrm);
            if(in<0){V j2=nrm*(.65*in);a.v=a.v-j2;b.v=b.v+j2;if(in<-.3){wake(a);wake(b);}}
        }
    }
    // Weight on one side's tyres. Per unit mass, about the tyres that stay down.
    static double tipping(double r,double ax,double ay){
        constexpr double h=.68;
        double rx=track*cos(r)-h*sin(r),ry=track*sin(r)+h*cos(r);
        return (rx*ay-ry*ax)/(.3+track*track+h*h);
    }
    void rollOver(bool ground,double lateral,V n){
        if(ground){
            V s=right();double tilt=-atan2(dot(n,s),n.y);
            double ax=-lateral-gravity*sin(tilt),ay=-gravity*cos(tilt);
            double alpha=roll>0?tipping(roll,ax,ay):roll<0?-tipping(-roll,-ax,ay):0;
            if(roll==0){
                double up=tipping(0,ax,ay),down=-tipping(0,-ax,ay);
                alpha=up>0?up:down<0?down:0;
                if(alpha==0&&std::abs(rollRate)<1e-9)return;
            }
            rollRate=rollRate*(1-dt*.9)+alpha*dt;
        }
        double was=roll;roll+=rollRate*dt;
        if(was!=0&&(roll==0||(roll>0)!=(was>0))){
            // Back on four wheels.
            if(std::abs(rollRate)>1.4){hit=clock;peak=std::max(peak,std::abs(rollRate)*track);}
            roll=0;rollRate=0;
        }else if(was==0&&roll!=0&&!ground)roll=was;
        if(std::abs(roll)>=M_PI_2){
            if(std::abs(rollRate)>.6){hit=clock;peak=std::max(peak,std::abs(rollRate)*1.4);}
            roll=std::copysign(M_PI_2,roll);
            if(roll*rollRate>0)rollRate*=-.18;
            if(tippedAt<0)tippedAt=clock;
        }
    }
    void step(double steerInput,double gas){
        if(phase==Ready||phase==Done)return;
        clock+=dt;
        if(phase==Count){if(clock>=3)phase=Drive;return;}
        bool driving=phase==Drive;V entry=vel;
        if(driving)time=++ticks*dt;
        else gas=steerInput=0;
        steer+=(steerInput-steer)*(1-exp(-dt*8));
        const auto grade=[this]{return spans(pos)&&pos.y>bridgeTop-.25?V{0,1,0}:normal(pos);};
        V f=forward(),s=right(),n=grade();
        double speed=dot(vel,f),lateral=dot(vel,s),sandiness=sand(pos);
        bool ground=pos.y<=under(pos)+raised+.035&&vel.y<.6+dot(vel-V{0,vel.y,0},n)*(-1/n.y);
        bool water=pos.y<0,wheels=std::abs(roll)<.35,side=std::abs(roll)>1.;
        if(driving&&water)wet+=dt;
        if(!wheels)gas=0;
        // Firm turf holds about one g, a little more than the cart's track over its centre of mass:
        // full lock at speed lifts the inside wheels, and the lost load lets it slide before it goes over.
        double grip=water?3.5:9.5-4.5*sandiness;
        double cornering=0;
        if(ground){
            double drive=gas*speed<0?12.:gas<0?4.:7.7;
            double resistance=(water?1.45:.09+sandiness*.59)+.021*std::abs(speed);
            double pull=gas*drive-speed*resistance+gravity*dot(n,f);
            if(side){
                // On its side the cart is a sledge.
                V flat=vel-n*dot(vel,n);double l=flat.len();
                if(l>1e-9)vel=vel-flat*(std::min(l,(water?3.:5.5)*dt)/l);
                vel=vel+(V{0,-gravity,0}-n*dot(V{0,-gravity,0},n))*dt;
                turn*=1-dt*4;
            }else{
                double next=speed+pull*dt;
                if(!gas||speed*gas<0)next-=std::clamp(next,-dt*1.4,dt*1.4);
                // The tyres in the air hold nothing.
                double load=std::max(0.,1-std::abs(roll)*2.2);
                double sideForce=std::clamp(-lateral*10.,-grip,grip)*load+gravity*dot(n,s);
                vel=vel+f*(std::max(-6.,next)-speed)+s*(sideForce*dt);
                double rate=steer*speed*.32/(1+.016*speed*speed)*load;
                turn+=(rate-turn)*(1-exp(-dt*7));
                cornering=std::clamp(turn*speed,-grip,grip)*load;
            }
            bank+=(-atan2(dot(n,s),n.y)+.014*turn*speed*(wheels?1:0)-bank)*(1-exp(-dt*8));
            pitch+=(-atan2(dot(n,f),n.y)+.009*pull-pitch)*(1-exp(-dt*9));
        }else{air+=dt;pitch-=.34*dt;}
        // Which wheels stand on a planter: the cart leans off it, its springs taking most of the edge.
        if(ground&&raised>0){
            double under[4];for(int i=0;i<4;i++)under[i]=tyre(i);
            bank+=((under[1]+under[3]-under[0]-under[2])/(4*track))*dt*14;
            pitch+=((under[0]+under[1]-under[2]-under[3])/(2*1.65))*dt*14;
        }
        if(ground&&spans(pos)){
            // Wheels over the side of the bridge: the cart leans out before it goes.
            double hung[4];for(int i=0;i<4;i++)hung[i]=brink(i);
            bank+=((hung[1]+hung[3]-hung[0]-hung[2])/(4*track))*dt*8;
            pitch+=((hung[0]+hung[1]-hung[2]-hung[3])/(2*1.65))*dt*8;
        }
        rollOver(ground,cornering,n);
        bank=std::clamp(bank,-.52,.52);pitch=std::clamp(pitch,-.68,.68);
        yaw+=turn*dt;cam+=(yaw-cam)*(1-exp(-dt*5));
        if(wheels)spin+=speed*dt/.275;
        bool dry=pos.y>=0;
        vel.y-=gravity*dt;pos=pos+vel*dt;
        double was=raised;raised=0;for(int i=0;i<4;i++)raised+=.25*tyre(i);
        if(ground&&raised>was){
            double climb=raised-was,fast=vel.len();
            if(was==0&&fast>2)hit=clock;
            // Lifting the cart costs speed, and the driver leaves the cushion.
            if(fast>1)vel=vel*std::sqrt(std::max(.6,1-4.4*gravity*climb/(fast*fast)));
            swing.y+=climb*9;
        }
        double floor=under(pos)+raised;
        if(pos.y<=floor){
            n=grade();double landing=std::max(0.,-dot(vel,n));
            if(driving&&air>.08){longest=std::max(longest,air);if(landing>peak)peak=landing;if(landing>3)hit=clock;}
            if(air>.08&&landing>2&&sand(pos)>.5)dust(pos,1+landing*.25);
            // Landing on one side's wheels starts it rolling.
            if(air>.08&&std::abs(bank)>.25)rollRate+=bank*landing*.12;
            air=0;pos.y=floor;
            double limit=vel.len();
            vel.y=-(vel.x*n.x+vel.z*n.z)/n.y;
            if(vel.len()>limit&&limit>0)vel=unit(vel)*limit;
        }
        if(dry&&pos.y<0&&floor<0)ripple({pos.x,0,pos.z},vel.len()*1.4);
        if(!ground&&pos.y-floor<.035&&vel.y<=0)air=0;
        if(driving)longest=std::max(air,longest);
        if(driving)travel+=std::hypot(vel.x,vel.z)*dt;
        for(double *axis:{&pos.x,&pos.z}){
            const bool across=axis==&pos.z;
            // The bumper, or the flank if it slides in sideways, meets the wire.
            double reach=std::abs(roll)>.5?1.3:std::abs(across?forward().z:forward().x)*1.29+std::abs(across?right().z:right().x)*.79;
            if(std::abs(*axis)<=fence-reach)continue;
            auto &v=across?vel.z:vel.x;double side=std::copysign(1.,*axis),into=v*side;
            *axis=side*(fence-reach);
            if(into>0){V at=pos;(across?at.z:at.x)=side*fence;rattle(at,into);v*=-.34;hit=clock;if(driving)peak=std::max(peak,into*.4);}
        }
        auto obstacle=[&](V tree,double radius){
            V d=pos-tree;d.y=0;double gap=d.len();
            if(gap>=radius)return;
            V away=gap>.0001?unit(d):f*-1;
            pos=pos+away*(radius-gap);
            double speed=-dot(vel,away);
            if(speed>0){
                V before=vel;
                vel=vel+away*(1.27*speed);
                // A blow from the side, below the centre of mass, trips the cart toward whatever it hit.
                if(std::abs(roll)<1)rollRate+=dot(vel-before,right())*.45;
                if(driving){peak=std::max(peak,speed);hit=clock;}
            }
        };
        for(auto tree:trees)obstacle(tree,1.23);
        for(auto stamp:stamps)obstacle(stamp,3.46);
        for(auto h:huts){V d=pos-h;d.y=0;d=unit(d+V{1e-6,0,0});obstacle(h,hutRadius+std::abs(dot(d,forward()))*1.29+std::abs(dot(d,right()))*.79);}
        for(auto &k:rocks)if(pos.y<rockBase(k).y+k.hy){V d=pos-V{k.x,0,k.z};d.y=0;d=unit(d+V{1e-6,0,0});obstacle({k.x,0,k.z},girth(k,d)+std::abs(dot(d,f))*1.29+std::abs(dot(d,s))*.79);}
        // In the creek the bridge stands in the way.
        if(pos.y<bridgeTop-.12){
            V q=bridgeLocal(pos),across=bridgeWorld({1,0,0})-bridgeWorld({});double side=q.x<0?-1:1,reach=std::abs(dot(across,s))*.79+std::abs(dot(across,f))*1.29,in=bridgeWide+reach-std::abs(q.x);
            if(std::abs(q.z)<bridgeLong+.3&&in>0){
                V away=across*side;double into=-dot(vel,away);
                // Whoever has just slid off the side is eased clear of it, not thrown.
                pos=pos+away*std::min(in,std::max(0.,into)*dt+.018);
                if(into>0){V before=vel;vel=vel+away*(into*(into>1?1.27:1.));if(std::abs(roll)<1)rollRate+=dot(vel-before,right())*.45;if(into>1){hit=clock;if(driving)peak=std::max(peak,into);}}
            }
        }
        for(int i=0;i<3;i++){
            if(smashed&(1u<<i)){obstacle(statues[i],.62);continue;}
            V d=pos-statues[i];d.y=0;
            if(d.len()<1.62&&-dot(vel,unit(d))>2.4&&pos.y<height(statues[i])+2.6){
                // Fibreglass gives way: the shell bursts and the cart drives through the middle.
                smashed|=1u<<i;cracked[i]=clock;if(driving)paidStatues|=1u<<i;
                V c=ballCentre(i);burst(shells[i],8,c-V{0,ballRadius*.4,0},vel*.8,ballRadius*1.2,.4,i+20);dust(c-V{0,ballRadius*.5,0},3.2);
                for(int j=0;j<8;j++){double a=j*M_PI/4;shells[i][j].p=c+V{cos(a)*ballRadius*.7,sin(j*1.7)*.6,sin(a)*ballRadius*.7};}
                vel=vel*.7;hit=clock;peak=std::max(peak,vel.len()*.6);
                if(c.y<.6&&height(statues[i])<0)ripple({c.x,0,c.z},9);
            }else obstacle(statues[i],1.62);
        }
        for(int k=0;k<setCount;k++){
            if(smashed&(1u<<(3+k)))continue;
            V at=pos+V{0,.6,0},n=setPush(k,at,.85);if(n.len()==0)continue;
            bool light=k>=paidSets;n.y=0;n=unit(n);
            double into=-dot(vel,n);
            if(into>(light?.8:2.4)){
                // The sets are thin fibreglass on a frame: they burst into blocks and the cart goes on.
                smashed|=1u<<(3+k);if(driving&&!light)paidStatues|=1u<<(3+k);
                auto &b=sets[k];
                burst(blocks[k],blockCount,setBase(k),vel*.5,std::max(b.hx,b.hz)*.8,b.hy*.9,k+40);
                for(int j=0;j<blockCount;j++){
                    double u=std::sin(j*2.3+k),w=std::cos(j*1.7);
                    blocks[k][j].p=setWorld(k,{u*b.hx*.7,b.hy*(.4+.9*std::abs(std::sin(j*1.1))),w*b.hz*.7});
                }
                // The volcano goes off: rock and lava are thrown up as well as along.
                if(k==Volcano)for(int j=1;j<blockCount;j++)blocks[k][j].v=blocks[k][j].v+V{2.2*std::sin(j*2.4),3.2+2.4*std::abs(std::sin(j*1.3)),2.2*std::cos(j*2.4)};
                // On land a cloud of dust, in the creek a sheet of water.
                if(light)dust(setBase(k)+V{0,.3,0},.8);
                else if(height(setBase(k))<0)ripple({b.x,0,b.z},12);else dust(setBase(k)+V{0,b.hy*.6,0},5.5);
                vel=vel*(light?.96:.72);hit=clock;peak=std::max(peak,into*(light?.15:.6));
            }else if(into>0){
                pos.x=at.x;pos.z=at.z;
                V before=vel;vel=vel+n*(1.27*into);
                if(std::abs(roll)<1)rollRate+=dot(vel-before,right())*.45;
                if(driving){peak=std::max(peak,into);hit=clock;}
            }else{pos.x=at.x;pos.z=at.z;}
        }
        if(driving){
            auto targets=[&](const auto &list,unsigned &bits,double radius){
                int i=0;for(V at:list){
                    unsigned bit=1u<<i++;
                    if(!(bits&bit)&&std::hypot(at.x-pos.x,at.z-pos.z)<radius&&pos.y<height(at)+2.3){
                        if(&bits==&broken){
                            struck[i-1]=clock;
                            V base=at;base.y=height(at);burst(chips[i-1],6,base,vel,1.1,1.3,i);dust(base+V{0,.6,0},1.3);
                        }
                        if(&bits==&flags){
                            collected[i-1]=clock;
                            direction[i-1]=std::hypot(vel.x,vel.z)>.1?std::atan2(vel.x,vel.z):M_PI-yaw;
                        }
                        bits|=bit;vel=vel*.84;hit=clock;
                    }
                }
            };
            targets(signs,broken,1.54);targets(holes,flags,1.06);
        }else{
            // Pins and boards the empty cart runs into still fall, but nobody is paid for them.
        }
        for(auto &set:chips)for(auto &c:set)if(c.v.len()>0||c.rest>0)fly(c,1.09);
        for(auto &set:shells)for(auto &c:set)if(c.v.len()>0||c.rest>0)fly(c,ballRadius);
        for(int k=0;k<setCount;k++)for(int j=0;j<blockCount;j++){auto &c=blocks[k][j];if(c.v.len()>0||c.rest>0)fly(c,bulk(k,j)/.08);}
        knock();
        crowdStep();
        prop();
        if(driving){
            jostle((vel-entry)*(1/dt));seat();
            if(std::abs(roll)>1.)bail(true);
            else if(ticks>=10800)phase=Done;
        }else tumble();
    }
};
// Ninety seconds tick by tick would need hundreds of megabytes once the crowd and the pieces are in.
// Keep the inputs and a full copy every four seconds, and play back by running the same steps again.
struct GolfTape {
    static constexpr size_t every=480;
    struct Beat {float steer,gas;uint8_t bail;};
    std::vector<Beat> beats;
    std::vector<Golf> marks;
    Golf shown;
    size_t at=0;
    bool pending=false;
    bool empty()const{return beats.empty();}
    size_t size()const{return beats.size();}
    void clear(){beats.clear();marks.clear();pending=false;at=0;}
    void bail(Golf &g){g.bail();if(g.phase==Golf::Bail)pending=true;}
    void step(Golf &g,double steer,double gas){
        bool mark=beats.size()%every==0;
        if(mark)marks.push_back(g);
        beats.push_back({float(steer),float(gas),uint8_t(mark?0:pending)});pending=false;
        g.step(float(steer),float(gas));
    }
    void rewind(){if(marks.empty())return;shown=marks[0];at=0;}
    bool advance(){
        if(at>=beats.size())return false;
        const Beat &b=beats[at++];
        if(b.bail)shown.bail();
        shown.step(b.steer,b.gas);return at<beats.size();
    }
};
}

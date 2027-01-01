#include "../Unreal/Source/Claims/Golf.h"
#include <cassert>
#include <cstdio>
using namespace Roof;
static Golf start(V p={0,0,48}){
    Golf g;g.phase=Golf::Drive;g.pos=p;g.pos.y=Golf::height(p);g.seat();return g;
}
int main(){
    Golf countdown;countdown.phase=Golf::Count;
    for(int i=0;i<359;i++)countdown.step(1,1);
    assert(countdown.phase==Golf::Count&&!countdown.time&&countdown.pos.z==48);
    auto straight=start();
    for(int i=0;i<850;i++)straight.step(0,1);
    assert(straight.props()==1&&straight.longest>.3&&straight.score()>=1100);
    auto slow=start({-10,0,29}),grass=start({0,0,32}),water=start({0,0,-4});
    for(auto g:{&slow,&grass,&water}){
        g->vel={0,0,-6};
        for(int i=0;i<50;i++)g->step(0,0);
    }
    assert(water.wet>.12&&water.score()==450&&water.vel.len()<grass.vel.len());
    assert(slow.vel.len()<grass.vel.len());
    auto reverse=start();for(int i=0;i<180;i++)reverse.step(0,-1);
    assert(reverse.pos.z>49&&reverse.vel.z<=6.1);
    auto obstacle=start({-11,0,42});obstacle.vel.z=-11;
    for(int i=0;i<19;i++)obstacle.step(0,0);
    assert(obstacle.vel.z>0&&obstacle.peak>8);
    auto flag=start(Golf::holes[0]);for(int i=0;i<10800;i++)flag.step(0,0);
    assert(flag.phase==Golf::Done&&flag.score()==550&&flag.time==90);
    static_assert(Golf::pinCount==9);
    auto nine=start();
    for(int i=0;i<Golf::pinCount;i++){
        V at=Golf::holes[i];assert(Golf::height(at)>.05);
        nine.pos=at;nine.pos.y=Golf::height(at);nine.vel={0,0,-2};nine.seat();
        nine.step(0,0);double t=nine.collected[i];nine.step(0,0);
        assert(nine.collected[i]==t&&t>0&&nine.flags==(1u<<(i+1))-1&&nine.score()==550*(i+1));
    }
    printf("Pins: %d, $%d, no repeats\n",nine.pins(),nine.score());
    {
        auto g=start();g.broken=1;
        for(auto &c:g.chips[0])c.p={50,20,0};
        auto &c=g.chips[0][0];c.p=g.pos+V{1.08,.6,0};c.v={-10,0,0};
        g.knock();
        assert(g.vel.x<0&&std::abs(g.vel.x*Golf::mass+.35*(c.v.x+10))<1e-8);
        g.bail();g.man.body[0]=g.man.prev[0]={10,7.3,0};g.man.body[2]=g.man.prev[2]={10,8,0};
        c.p={10.45,8,0};c.v={-10,0,0};g.knock();
        double head=(g.man.body[2].x-g.man.prev[2].x)/dt;
        assert(head<0&&std::abs(head*Golf::personMass/11+.35*(c.v.x+10))<1e-8);
        printf("Sign fragment at 10 m/s: cart %.4f, head %.4f m/s\n",g.vel.x,head);
    }
    double worst=0,deep=0;
    for(double stature:{.90,1.,1.11})for(int tick:{0,240,530,660})for(double steer:{-.26,0.,.26}){
        auto g=start();g.man.stature=stature;g.seat();
        for(int i=0;i<tick;i++)g.step(steer,1);
        V hip=g.man.body[0];auto copy=g;g.bail();copy.bail();
        assert((g.man.body[0]-hip).len()==0);
        assert(dot((g.man.body[0]-g.man.prev[0])*(1/dt)-g.vel,g.right())< -2);
        int fee=g.score(),s0=g.staff(),m0=g.members();
        for(int i=0;i<460;i++){
            g.step(0,0);copy.step(0,0);
            assert(g.score()==fee+300*g.staff()-120*g.members()-300*s0+120*m0||g.score()==0);
            V head=g.man.body[2]-g.pos;
            if(g.age<.35&&std::abs(dot(head,g.world({1,0,0})-g.pos))<.89&&std::abs(dot(head,g.world({0,0,1})-g.pos))<1.26)
                assert(dot(head,g.world({0,1,0})-g.pos)+.183*stature<=1.94701);
            for(auto p:g.man.body){
                assert(std::isfinite(p.len()));deep=std::max(deep,Golf::height(p)-p.y);
            }
            for(auto b:bones)worst=std::max(worst,std::abs((g.man.body[b.a]-g.man.body[b.b]).len()/(stature*(pose[b.a]-pose[b.b]).len())-1.));
        }
        assert(g.phase==Golf::Done&&g.man.impact>0);
        assert((g.man.body[0]-copy.man.body[0]).len()==0);
    }

    // GOLF-12. Nobody is slung: dropped on a stamp, on a hut or across the nose and tail of the empty cart, no joint ever moves
    // much faster than the fall gave it, and the blow on record is the fall's.
    {
        double fastest=0,blow=0;int n=0,rung=0;
        auto drop=[&](Golf &g,V at,double turn){
            g.bail();g.age=1.2;double c=std::cos(turn),s=std::sin(turn);
            // Lying flat, 60 cm above whatever is there.
            for(int i=0;i<11;i++){V q=pose[i]-pose[0];q={q.x,q.z,-q.y};q=q*g.man.stature;V p=at+V{q.x*c-q.z*s,q.y,q.x*s+q.z*c};g.man.body[i]=g.man.prev[i]=p;}
            g.man.impact=0;n++;
            for(int i=0;i<280;i++){g.step(0,0);for(int k=0;k<11;k++)fastest=std::max(fastest,(g.man.body[k]-g.man.prev[k]).len()/dt);}
            blow=std::max(blow,g.man.impact);rung+=g.thud.time>0;
        };
        for(double turn:{0.,.8,1.6,2.4}){
            for(double out:{1.7,2.2,2.6})for(V at:{Golf::stamps[0],Golf::stamps[1],Golf::huts[0],Golf::huts[1]}){
                auto g=start({0,0,48});const bool hut=Golf::height(at)>0&&std::abs(at.x)>35;V p=at+V{out*std::cos(turn),0,out*std::sin(turn)};p.y=Golf::height(at)+(hut?3.2:1.6)+.8;drop(g,p,turn*2);
            }
            for(double z:{-1.5,-1.2,-.9,.9,1.2,1.5})for(double x:{-.3,0.,.3}){
                auto g=start({0,0,48});V p=g.world({x,1.3,z});drop(g,p,turn);
            }
        }
        printf("Dropped %d times on stamps, huts, bonnet and tail: no joint over %.1f m/s, hardest blow %.1f\n",n,fastest,blow);
        assert(fastest<16&&blow<12&&!rung);
        auto g=start({0,0,48});V p=Golf::rockBase(Golf::rocks[0])+V{0,2.2,0};drop(g,p,0);assert(rung==1&&!g.thud.hull);
    }

    // GOLF-02. The straight run meets the braced groundskeeper first: down, thrown forward, back on their feet and home.
    {
        auto g=start();double flew=0,upAt=-1,homeAt=-1,hitAt=-1;V home=g.people[0].home;
        for(int i=0;i<10800&&g.phase==Golf::Drive;i++){
            g.step(0,i<900?1:-1);
            auto &w=g.people[0];if(hitAt<0&&g.staffHit&1)hitAt=g.clock;
            if(w.state==Golf::Person::Down)flew=std::max(flew,home.z-w.body[0].z);
            if(g.staffHit&1&&upAt<0&&w.state==Golf::Person::Stroll)upAt=g.clock;
            if(upAt>0&&homeAt<0&&std::hypot(w.p.x-home.x,w.p.z-home.z)<.2)homeAt=g.clock;
        }
        assert(g.staff()>=1&&flew>2&&upAt>0&&homeAt>upAt);
        double rest=0;
        int lying=0,ahead=0;
        for(auto &c:g.chips[0]){
            double floor=std::max(Golf::height(c.p),-.03);
            if(c.rest>.6&&std::abs(c.p.y-floor-1.09*.08)<.02)lying++;
            if(c.p.z<Golf::signs[0].z)ahead++;
            rest=std::max(rest,std::abs(c.p.y-floor));
        }
        assert(lying>=5&&ahead>=5);
        printf("Groundskeeper carried/thrown %.1f m, on his feet %.1f s after the hit, home %.1f s after; %d/6 sign pieces flat, %d past the post\n",flew,upAt-hitAt,homeAt-hitAt,lying,ahead);
    }
    // Dodgers: how often each speed catches the one who jumps aside.
    {
        int caught[4]{};double speeds[4]={4,7,10,13};
        for(int k=0;k<4;k++)for(int lane=-2;lane<=2;lane++){
            auto g=start({Golf::posts[1].x+lane*.35,0,Golf::posts[1].z+16});g.vel={0,0,-speeds[k]};
            for(int i=0;i<480;i++)g.step(0,1);
            caught[k]+=g.staffHit>>1&1;
        }
        printf("Dodging keeper caught at 4/7/10/13 m/s: %d %d %d %d of 5\n",caught[0],caught[1],caught[2],caught[3]);
        int all=caught[0]+caught[1]+caught[2]+caught[3];assert(all>2&&all<18);
    }
    // Side impacts trip the cart toward the tree; a hard one puts it on its side and throws the driver.
    {
        double tips[5];int over=0;
        for(int k=0;k<5;k++){
            auto g=start({Golf::trees[2].x-1.6,0,Golf::trees[2].z});g.yaw=0;g.vel={2.+k,0,0};g.seat();
            double most=0;for(int i=0;i<360;i++){g.step(0,0);most=std::max(most,std::abs(g.roll));}
            tips[k]=most;over+=g.phase!=Golf::Drive;
            if(k==4)assert(g.phase!=Golf::Drive&&g.ejected&&g.tippedAt>0);
            if(k==0)assert(most<.2);
        }
        printf("Side into a tree at 2..6 m/s, peak roll %.2f %.2f %.2f %.2f %.2f rad, %d thrown\n",tips[0],tips[1],tips[2],tips[3],tips[4],over);
        // Full lock at full throttle on the opening fairway: up on two wheels at times, but no rollover from steering alone.
        auto g=start();double most=0;
        for(int i=0;i<1200;i++){g.step(1,1);most=std::max(most,std::abs(g.roll));}
        printf("Ten seconds of full lock: peak roll %.2f rad, %s\n",most,g.phase==Golf::Drive?"still driving":"over");
        assert(most>.08&&most<.5&&g.phase==Golf::Drive);
    }
    // Thrown into a tree trunk: no part ends up inside it.
    {
        double inside=0;
        auto g=start({Golf::trees[0].x+2.2,0,Golf::trees[0].z+.4});g.yaw=0;g.vel={-6,0,0};g.seat();g.bail();
        for(int i=0;i<460;i++){
            g.step(0,0);
            for(auto p:g.man.body){V d=p-Golf::trees[0];d.y=0;if(p.y<Golf::height(Golf::trees[0])+3)inside=std::max(inside,.3+.08-d.len());}
        }
        assert(inside<.03);printf("Trunk: deepest %.3f m\n",std::max(0.,inside));
    }
    // The creek: the cart throws water, so does a body landing in it.
    {
        auto g=start({0,0,2});g.vel={0,0,-7};for(int i=0;i<60;i++)g.step(0,0);
        int carts=g.splashCount;g.bail();for(int i=0;i<460;i++)g.step(0,0);
        assert(carts>0&&g.splashCount>carts);printf("Creek splashes: cart %d, with the body %d\n",carts,g.splashCount);
    }
    // Statue: the shell bursts along the cart's way and the pieces come to rest on the ground.
    {
        auto g=start({Golf::statues[0].x,0,Golf::statues[0].z+9});
        for(int i=0;i<900;i++)g.step(0,i<240?1:-1);
        int settled=0;for(auto &c:g.shells[0])settled+=c.rest>.6;
        assert(g.statuesBroken()==1&&settled>=6);printf("Statue: %d/8 shell pieces at rest\n",settled);
    }
    // GOLF-04. A runaway cart: the members and the keepers see it coming and get out of the way; a driven one still gets them.
    {
        int runaway=0,driven=0,tries=0;
        for(int who:{1,5,6})for(int lane=-2;lane<=2;lane++)for(int empty:{0,1}){
            auto g=start({Golf::posts[who].x+lane*.35,0,Golf::posts[who].z+12});g.vel={0,0,-10};g.smashed=3u<<(3+Golf::Bench);if(empty)g.bail();   // the tee furniture is in this lane
            bool down=false;for(int i=0;i<300;i++){g.step(0,empty?0:1);down|=g.people[who].state==Golf::Person::Down;}
            (empty?runaway:driven)+=down;tries+=empty;
        }
        // The braced keeper stands up to a driven cart, but steps aside from an empty one.
        auto g=start({Golf::posts[0].x,0,Golf::posts[0].z+12});g.vel={0,0,-10};g.bail();
        bool braced=false,down=false;for(int i=0;i<300;i++){g.step(0,0);braced|=g.people[0].bracing;down|=g.people[0].state==Golf::Person::Down;}
        printf("Runaway cart knocks down %d of %d, driven %d of %d; braced keeper %s the empty cart\n",runaway,tries,driven,tries,braced?"braces for":down?"is hit by":"steps away from");
        assert(runaway<=2&&driven>=12&&!braced&&!down);
    }
    // The big sets burst into blocks with a cloud of dust and pay like the balls; slow, they stop the cart. The bench and the notice only break.
    {
        for(int k=0;k<Golf::setCount;k++){
            auto &b=Golf::sets[k];V far=Golf::setWorld(k,{0,0,-(b.hz+7)});
            auto g=start(far);V to=Golf::setBase(k)-far;to.y=0;g.yaw=g.cam=std::atan2(to.x,-to.z);g.vel=unit(to)*9;g.seat();
            int dusts=g.puffCount;const bool paid=k<Golf::paidSets;
            for(int i=0;i<1500;i++)g.step(0,i<120?1:-.3*(g.vel.len()>.3));
            int settled=0;double lowest=9;
            for(auto &c:g.blocks[k]){settled+=c.rest>.6||c.v.len()<.3||(Golf::height(c.p)<0&&c.v.len()<.6);lowest=std::min(lowest,c.p.y-std::max(-.03,Golf::height(c.p)));
                assert(std::isfinite(c.p.len()));}
            assert(g.smashed>>(3+k)&1&&g.statuesBroken()==paid&&(g.puffCount>dusts||Golf::height(Golf::setBase(k))<0)&&settled>=8&&lowest>-.05);
            double pace=paid?1.5:.5;   // held against the slope
            auto slow=start(Golf::setWorld(k,{0,0,-(b.hz+2)}));slow.yaw=g.yaw;slow.vel=unit(to)*pace;slow.seat();for(int i=0;i<600;i++)slow.step(0,dot(slow.vel,slow.forward())<pace?.3:-.4);
            V q=Golf::setLocal(k,slow.pos);
            double in=1-b.taper*std::clamp(q.y+.6,0.,2*b.hy)/(2*b.hy);
            assert(!(slow.smashed>>(3+k)&1)&&(std::abs(q.x)>b.hx*in+.75||std::abs(q.z)>b.hz*in+.75));
            printf("Set %d: burst at 9 m/s, %d/10 blocks settled, %d dust clouds, $%d; at %.1f m/s it holds\n",k,settled,g.puffCount-dusts,g.statuesBroken()*600,paid?1.5:.5);
        }
    }
    // Nothing rides on the canopy for long: pieces slide off the paint in a straight cruise, sooner in a turn or under the brakes.
    {
        double left[4]={};const char *how[]={"cruising","turning","braking","parked"};
        for(int k=0;k<4;k++)for(int lane=0;lane<5;lane++){
            auto g=start({30,0,46});g.vel=k==3?V{}:V{0,0,-7};g.broken=1;g.smashed=((1u<<Golf::setCount)-1)<<3;
            for(auto &c:g.chips[0])c={{60,40,60},{},{},{},1};
            auto &c=g.chips[0][0];c.p=g.pos+V{(lane-2)*.3,2.07+.3,.35-.2*lane};c.v=g.vel+V{0,-.5,0};c.rest=0;
            double off=9;for(int i=0;i<1080;i++){
                g.step(k==1?.8:0,k==2?-1:k==3?0:.35);V d=c.p-g.pos;
                if(c.p.y<g.pos.y+1.8||std::abs(dot(d,g.right()))>1.2||std::abs(dot(d,g.forward()))>1.6){off=i*dt;break;}
            }
            left[k]=std::max(left[k],off);
        }
        printf("Off the canopy at the latest: %s %.1f s, %s %.1f, %s %.1f, %s %.1f\n",how[0],left[0],how[1],left[1],how[2],left[2],how[3],left[3]);
        assert(left[1]<2.5&&left[2]<2.5&&left[0]<5);
    }
    // Full lock across a bank. The same lock that only lifts a wheel on the flat goes over where the ground falls away outside the turn.
    {
        int over[2]={},n=0;double steep=0;
        for(int x=-54;x<=54;x+=6)for(int z=-54;z<=54;z+=6)for(int s:{-1,1}){
            auto g=start({double(x),0,double(z)});if(g.pos.y<.3||!g.clear(x+4,z))continue;
            V m=Golf::normal(g.pos);double lean=std::acos(m.y);if(lean<.12)continue;
            steep=std::max(steep,lean);n++;g.smashed=~0u;g.broken=511;
            // Heading along the contour. s=1 turns uphill, so the thrown weight points down the bank.
            V level=unit(V{-m.z,0,m.x});g.yaw=g.cam=std::atan2(level.x,-level.z);
            double up=-(g.right().x*m.x+g.right().z*m.z);g.vel=g.forward()*11;g.seat();
            for(int i=0;i<150&&g.phase==Golf::Drive;i++){bool struck=false;for(auto t:Golf::trees)struck|=std::hypot(g.pos.x-t.x,g.pos.z-t.z)<1.6;for(auto t:Golf::stamps)struck|=std::hypot(g.pos.x-t.x,g.pos.z-t.z)<3.8;if(struck)break;g.step(up*s>0?1:-1,1);}
            over[s>0]+=g.phase!=Golf::Drive;
        }
        printf("Full lock at 11 m/s on banks of 7 to %.0f degrees, %d runs: over %d turning uphill, %d turning downhill\n",steep*57.3,n,over[1],over[0]);
    }
    // The first tee. She has a bench to stand by and a stick she never lets go of; run down, she gets up, says so and goes back.
    {
        auto g=start({Golf::posts[Golf::lady].x,0,Golf::posts[Golf::lady].z+7});g.vel={0,0,-8};
        double slip=0,sunk=0,upAt=-1,hitAt=-1,homeAt=-1;auto &w=g.people[Golf::lady];
        for(int i=0;i<7200;i++){
            g.step(0,i<60?1:-(g.vel.z<-.2));
            slip=std::max(slip,std::abs((g.stick.tip-People::Stick::handle(w)).len()-People::Stick::length));
            sunk=std::max(sunk,Golf::height(g.stick.tip)-g.stick.tip.y);
            if(hitAt<0&&w.state==Golf::Person::Down)hitAt=g.clock;
            if(hitAt>0&&upAt<0&&w.state==Golf::Person::Stroll)upAt=g.clock;
            if(upAt>0&&homeAt<0&&std::hypot(w.p.x-w.home.x,w.p.z-w.home.z)<.2)homeAt=g.clock;
        }
        printf("Woman with the cane: down at %.1f s, up %.1f s later, home %.1f s later; stick off its length by %.6f, %.4f m under ground\n",hitAt,upAt-hitAt,homeAt-hitAt,slip,std::max(0.,sunk));
        assert(hitAt>0&&upAt>0&&homeAt>0&&slip<1e-6&&sunk<.02&&g.membersHit>>Golf::lady&1&&g.staff()==0);
        // Down the middle the cart misses her and her bench, and the man on the path jumps clear.
        auto past=start();for(int i=0;i<300;i++)past.step(0,1);
        assert(past.people[Golf::lady].state!=Golf::Person::Down&&!(past.smashed>>(3+Golf::Bench)&1));
        printf("Straight off the tee: man on the path %s\n",past.people[Golf::gent].state==Golf::Person::Down?"run down":"jumps clear");
    }
    // Hanging in the air for the original's 1.50 s pays a second time; the plain ramp jump does not reach it.
    {
        double best=0;int reach=0;for(int k=-10;k<=10;k++){auto g=start();for(int i=0;i<1000&&g.phase==Golf::Drive;i++)g.step(k*.004,1);best=std::max(best,g.longest);reach+=g.longest>=Golf::hang;
            assert(g.stunts()==(g.longest>.24?750:0)+(g.longest>=1.5?750:0)+(g.wet>.12?450:0));}
        printf("Hang time off the ramp: best %.2f s, %d of 21 lines reach 1.50\n",best,reach);assert(reach>0&&reach<21);
    }
    // Pieces stack and scatter rather than pass through each other or the cart.
    {
        auto g=start({Golf::statues[0].x,0,Golf::statues[0].z+9});
        for(int i=0;i<900;i++)g.step(0,i<240?1:-1);
        double overlap=0;
        for(int i=0;i<8;i++)for(int j=i+1;j<8;j++)overlap=std::max(overlap,.84-(g.shells[0][i].p-g.shells[0][j].p).len());
        // Drive back through the resting shells: every one the cart reaches is pushed, none is left inside it.
        V before[8];for(int j=0;j<8;j++)before[j]=g.shells[0][j].p;
        V mid{};for(auto &c:g.shells[0])mid=mid+c.p*(1./8);
        V back=mid+V{0,0,7};g.pos=back;g.pos.y=Golf::height(back);g.yaw=g.cam=0;g.vel={};g.roll=g.rollRate=0;g.seat();
        double inside=0;int moved=0;
        for(int i=0;i<480;i++){
            g.step(0,1);
            for(auto &c:g.shells[0]){V d=c.p-g.pos;double x=dot(d,g.right()),z=dot(d,g.forward()),up=c.p.y-g.pos.y;
                if(up>0&&up<.97)inside=std::max(inside,std::min(.79-std::abs(x),1.29-std::abs(z)));}
        }
        for(int j=0;j<8;j++)moved+=(g.shells[0][j].p-before[j]).len()>.3;
        printf("Shells: worst overlap %.3f m at rest, cart pushed %d/8, deepest inside the tub %.3f m\n",std::max(0.,overlap),moved,std::max(0.,inside));
        assert(overlap<.12&&inside<.1&&moved>=1);
    }
    // A cart on its side rests on its roof edge and wheels, and the driver it threw lies in or beside it, not through it.
    {
        static constexpr V hull[]={{.77,0,.81},{.77,0,-.84},{.76,.9,1.2},{.89,2.,1.2},{.89,2.,-1.2},{.77,.55,.81},{.77,.55,-.84}};
        static constexpr V box[][2]={{{-.76,.30,-1.29},{.76,.98,-.71}},{{-.70,.30,-.14},{.70,.80,.40}},{{-.76,.30,.40},{.76,.92,1.28}},{{-.89,1.95,-1.26},{.89,2.07,1.26}}};
        int over=0,stuck=0;double sunk=0,afloat=0,through=0;
        for(int t=0;t<18;t++)for(int s:{-1,1}){
            V at=Golf::trees[t];auto g=start({at.x-1.7*s,0,at.z});g.vel={6.*s,0,0};g.seat();
            for(int i=0;i<900&&g.phase!=Golf::Done;i++)g.step(0,0);
            if(!g.ejected||std::abs(g.roll)<1)continue;
            over++;double low=9,in=0;V o=g.world({}),ax=g.world({1,0,0})-o,ay=g.world({0,1,0})-o,az=g.world({0,0,1})-o;
            for(V c:hull)for(int k:{-1,1}){V q=g.world({c.x*k,c.y,c.z});low=std::min(low,q.y-Golf::height(q));}
            for(auto &p:g.man.body){V d=p-o,q{dot(d,ax),dot(d,ay),dot(d,az)};
                for(auto &b:box)in=std::max(in,std::min({q.x-b[0].x,b[1].x-q.x,q.y-b[0].y,b[1].y-q.y,q.z-b[0].z,b[1].z-q.z}));}
            sunk=std::max(sunk,-low);afloat=std::max(afloat,low);through=std::max(through,in);stuck+=in>.05;
        }
        printf("Rolled carts: %d on their side, deepest %.3f m into the ground, highest %.3f m off it; driver at worst %.3f m inside a panel, %d takes over 5 cm\n",over,sunk,afloat,through,stuck);
        assert(over>=20&&sunk<.03&&afloat<.05&&through<.05&&stuck==0);
    }
    // The driver rides the cart rather than being bolted to it: thrown about by a knock, bounded, and settled again.
    {
        auto g=start();for(int i=0;i<240;i++)g.step(0,.4);
        double calm=g.sway.len(),most=0;g.vel=g.vel+g.right()*4;
        for(int i=0;i<60;i++){g.step(0,.4);most=std::max(most,std::abs(g.sway.x));}
        auto still=start();for(int i=0;i<600;i++)still.step(0,0);
        printf("Driver sway: %.3f m cruising, %.3f m in a side knock, %.4f m parked\n",calm,most,still.sway.len());
        assert(most>.05&&most<=.1301&&still.sway.len()<.04&&still.swing.len()<.01);
    }
    // Replay from inputs and four-second copies matches the live take to the bit.
    {
        Golf live;live.phase=Golf::Drive;GolfTape tape;
        for(int i=0;i<2400;i++){
            if(i==1500)tape.bail(live);
            tape.step(live,.4*sin(i*.01),live.phase==Golf::Drive?1.:0.);
        }
        tape.rewind();while(tape.advance()){}
        auto &r=tape.shown;
        assert(r.pos.x==live.pos.x&&r.pos.z==live.pos.z&&r.score()==live.score()&&r.clock==live.clock);
        for(int k=0;k<11;k++)assert((r.man.body[k]-live.man.body[k]).len()==0);
        for(int k=0;k<Golf::crowd;k++)for(int j=0;j<11;j++)assert((r.people[k].body[j]-live.people[k].body[j]).len()==0);
        printf("Tape: %zu beats, %zu copies, %zu KB instead of %zu MB\n",tape.beats.size(),tape.marks.size(),(tape.marks.size()*sizeof(Golf)+tape.beats.size()*sizeof(GolfTape::Beat))/1024,tape.beats.size()*sizeof(Golf)>>20);
    }
    {
        Golf live;live.phase=Golf::Count;GolfTape tape;
        for(int i=0;i<11200&&live.phase!=Golf::Done;i++)
            tape.step(live,sin(i*.0038),.67);
        assert(live.ticks==10800&&live.phase==Golf::Done&&!live.ejected);
        tape.rewind();while(tape.advance()){}
        assert(tape.shown.phase==Golf::Done&&tape.shown.ticks==10800&&tape.shown.score()==live.score());
        assert((tape.shown.pos-live.pos).len()==0&&tape.shown.cam==live.cam);
        size_t bytes=sizeof(tape)+sizeof(Golf)*tape.marks.capacity()+sizeof(GolfTape::Beat)*tape.beats.capacity();
        printf("Full tape: %zu beats, %zu checkpoints, %zu KiB allocated, %.1f m\n",tape.size(),tape.marks.size(),bytes/1024,live.travel);
        assert(bytes<4*1024*1024&&live.travel>250&&live.wet>1&&live.longest>.3);
    }
    {
        // Planters: a cart jolts over them at any pace, is slowed, never wedged and never paid for the hop.
        auto clearPath=[](Golf &g){for(auto &w:g.people){w.p=w.home={60,Golf::height({60,0,60}),60};}};
        for(double x:{-3.4,-2.45,-1.6,3.05,3.9})for(double v:{0.,3.,6.,9.,12.}){
            auto g=start({x,0,39.5});clearPath(g);g.vel={0,0,-v};double top=0,tilt=0,last=g.pos.y,jump=0;int i=0;
            for(;i<600&&g.pos.z>33.5;i++){g.step(0,1);top=std::max(top,g.raised);tilt=std::max(tilt,std::abs(g.roll));jump=std::max(jump,std::abs(g.pos.y-last));last=g.pos.y;}
            assert(g.pos.z<=33.5&&top>.04&&top<=Golf::bedTop+.12&&tilt<.3&&g.longest<.24&&g.phase==Golf::Drive&&jump<.12);
        }
        auto rides=start({3.05,0,39.5});clearPath(rides);rides.vel={0,0,-6};for(int i=0;i<400&&rides.pos.z>34.5;i++)rides.step(0,1);
        assert(rides.hit>0);
        // A body thrown at one lies on it or beside it, never in it.
        double sunk=0;
        for(double x:{-2.45,3.05})for(double off:{-1.,-.4,0.,.5,1.2}){
            auto g=start({x+off+2.6,0,39.2});clearPath(g);g.vel={0,0,-4};g.bail();
            while(g.phase!=Golf::Done){g.step(0,0);if(g.age>1)for(int k=0;k<11;k++){V p=g.man.body[k];double r=g.man.stature*(k==2?.183:k<2?.15:.09);sunk=std::max(sunk,Golf::bed(p)+r-p.y);}}
        }
        assert(sunk<.02);
        // The gentleman and the staff walk round.
        assert(!start().clear(-2.45,36.4)&&!start().clear(3.4,36.9)&&start({20,0,48}).clear(.3,36.4));
        // The fence holds a cart at every angle, whichever part of it arrives first.
        double over=0;
        for(int side=0;side<4;side++)for(double a:{-1.2,-.6,0.,.5,1.1})for(double v:{4.,8.,13.}){
            double yaw=side*M_PI_2+a;V out=Golf::facing(side*M_PI_2),along{-out.z,0,out.x};
            auto g=start(out*62+along*(side==1||side==3?4:-20));clearPath(g);g.smashed=~0u;g.yaw=g.cam=yaw;g.vel=out*v;g.seat();
            for(int i=0;i<500;i++){g.step(0,.4);if(std::abs(g.roll)<.3&&g.phase==Golf::Drive)for(double x:{-.79,.79})for(double z:{-1.29,1.29}){V c=g.pos+g.right()*x+g.forward()*z;over=std::max(over,std::max(std::abs(c.x),std::abs(c.z))-Golf::fence);}}
            assert(g.dent.depth<=.55&&(v<9||std::abs(a)>.7||g.dent.depth>.05));
        }
        assert(over<.02);
        // A body thrown at it: low ones stay in, one that flies over lands outside and stops short of the cliffs.
        int in=0,away=0;
        for(int side=0;side<4;side++)for(double v:{5.,9.,13.})for(double up:{0.,3.,7.}){
            V out=Golf::facing(side*M_PI_2);auto g=start(out*64.5);clearPath(g);g.vel=out*v+V{0,up,0};g.bail();
            std::array<V,11> was=g.man.body;
            while(g.phase!=Golf::Done){
                g.step(0,0);
                for(int k=0;k<11;k++){
                    double a=dot(was[k],out),b=dot(g.man.body[k],out);V p=g.man.body[k],foot=p-out*(b-Golf::fence);
                    if(a<Golf::fence&&b>Golf::fence)assert(p.y>Golf::height(foot)+Golf::fenceTop-.35);   // only ever over the top
                    was[k]=p;
                }
            }
            double end=dot(g.man.body[0],out);(end<Golf::fence?in:away)++;assert(end<80);
            if(side==3)assert(g.man.body[0].x>-Golf::cliff);
        }
        assert(in>0&&away>0);
        // Over the top and into the trees: the undergrowth takes the speed off, stone does not. Nobody gets through either.
        {
            double deepest=0;int landed=0,brush=0;
            for(int side=0;side<4;side++)for(double u:{-45.,-8.,6.,40.})for(double v:{12.,18.}){
                V out=Golf::facing(side*M_PI_2),along{-out.z,0,out.x};auto g=start(out*66+along*u);clearPath(g);g.vel=out*v+V{0,9,0};g.bail();
                while(g.phase!=Golf::Done){g.step(0,0);for(V p:g.man.body){bool stone;double far=dot(p,out),lim=Golf::outer(p,!(side&1),dot(out,V{1,0,1}),stone);deepest=std::max(deepest,far-lim);brush+=!stone&&far>lim-.25;}}
                landed+=dot(g.man.body[0],out)>Golf::fence;
            }
            printf("Woods: %d of 32 throws come down behind the fence, %d body ticks held by brush, deepest past it %.3f\n",landed,brush,std::max(0.,deepest));
            assert(landed>8&&brush>0&&deepest<.02);
        }
        // The wire hurts, but less than a trunk at the same speed.
        {
            auto g=start({20,0,64});clearPath(g);g.yaw=g.cam=M_PI;g.vel={0,0,9};g.seat();for(int i=0;i<60;i++)g.step(0,.4);
            assert(g.peak>1.5&&g.peak<6&&g.dent.depth>.2);
        }
        // Huts and the windmill are solid; no trunk stands inside either.
        for(V h:Golf::huts){auto g=start(h+V{0,0,9});clearPath(g);g.vel={0,0,-9};double close=99;for(int i=0;i<400;i++){g.step(0,1);V d=g.pos-h;d.y=0;close=std::min(close,d.len());}assert(close>Golf::hutRadius+1.2&&g.peak>3);
            for(V t:Golf::trees)assert(std::hypot(t.x-h.x,t.z-h.z)>4);for(V t:Golf::holes)assert(std::hypot(t.x-h.x,t.z-h.z)>4);}
        for(int i=0;i<Golf::beltCount;i++)assert(std::max(std::abs(Golf::belt(i).x),std::abs(Golf::belt(i).z))>Golf::fence+1);
        // Loose boards rebound from the wire.
        auto g=start({20,0,30});g.broken=1;for(auto &c:g.chips[0])c.p={60,20,0};auto &c=g.chips[0][0];c.p={66.5,Golf::height({66.5,0,0})+.8,0};c.v={11,0,0};
        for(int i=0;i<240;i++)g.step(0,0);assert(std::abs(c.p.x)<Golf::fence);
        printf("Edges: planters 25 crossings, body sunk %.3f; fence 60 hits, cart past it %.3f; 36 throws, %d stayed in, %d went over\n",sunk,over,in,away);
    }
    {
        // Out of the seat: a sitting body must not be snapped straight over the bonnet.
        double hips=9,caught=0,rest=-9;int takes=0;
        for(double size:{.90,1.,1.09})for(int v=0;v<12;v++){
            Golf g;g.phase=Golf::Drive;g.man.stature=size;const int at=300+50*v;
            for(int i=0;i<at+20;i++){
                if(i==at){assert(g.phase==Golf::Drive);g.bail();takes++;}
                g.step(.3*sin(i*.01),1);if(i<at)continue;
                if(i<at+10)hips=std::min(hips,g.local(g.man.body[0]).z);
                // Nor may an ankle cut through the front mudguard, or the shoulders through the seat back.
                if(i<at+14)for(int k:{8,10}){V q=g.local(g.man.body[k]);if(q.y<.985)caught=std::max(caught,std::min({std::abs(q.x)-.5405,.7555-std::abs(q.x),Golf::guard(q.y)-q.z}));}
                if(i<at+14){V q=g.local(g.man.body[1]);if(std::abs(q.x)<.67&&q.y<1.45)rest=std::max(rest,q.z);}
            }
        }
        printf("Out of the seat: %d takes, hips at most %.2f m ahead of the cart's middle in the first ten ticks, an ankle %.3f m into the mudguard, shoulders back to %.2f m\n",takes,-hips,caught,rest);
        assert(hips>-.25&&caught<.01&&rest<.1);
    }
    printf("Golf: 36 exits, max limb error %.3f, penetration %.3f, air %.2f s, coast sand/grass/water %.2f %.2f %.2f m/s, frame %zu bytes\n",worst,deep,straight.longest,slow.vel.len(),grass.vel.len(),water.vel.len(),sizeof(Golf));
    assert(deep<.02&&worst<.35);
}

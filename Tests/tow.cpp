#include "../Unreal/Source/Claims/Drape.h"
#include "../Unreal/Source/Claims/TowTape.h"
#include <cstdio>
#include <cassert>
using namespace Roof;
// Seventeen metres of lean toward a ramp, released over its barrier.
static double towardRamp(double s){for(double r:Route::ramps)if(s>r-17&&s<r+10)return .51;return 0;}
int main(){
    // A loose letterbox is supported by each car's bonnet and roof. A
    // glancing side hit transfers momentum without changing the rider's tally.
    {
        int tin=0;while(tin<Kerb::count&&Kerb::sites[tin].kind!=Kerb::Tin)tin++;
        assert(tin<Kerb::count);int drops=0,sides=0;
        for(int j=0;j<trafficCount;j++){
            auto &h=shape(traffic[j].model);
            for(bool roof:{false,true}){
                Tow t;auto &c=t.cars[j];auto &o=t.kerb.props[tin];
                double at=roof?h.cabinAt:h.half-.28;
                if(!roof&&at-h.cabinAt<h.cabin+.27)continue;
                c.v=0;o.loose=true;o.p=c.p+c.forward()*at+V{0,3,0};o.v.y=-2;
                double surface=roof?h.roof:h.waist;
                bool bounced=false;
                for(int k=0;k<300;k++){
                    t.kerb.roll(tin);t.propContact(tin,j);c.settle();
                    bounced|=o.v.y>1;
                    assert(o.p.y-Kerb::corner(o,Kerb::Tin).y>=surface+c.p.y+c.heave-.003);
                }
                assert(bounced&&!o.hit&&std::abs(o.p.y-c.p.y-surface-.14)<.005);
                drops++;
            }
            Tow t;auto &c=t.cars[j];auto &o=t.kerb.props[tin];
            // Enter from the front in this tick even though the top is closer.
            c.v=12;o.loose=true;o.p=c.p+c.forward()*(h.half+.08)+c.right()*.6+V{0,h.waist+.075,0};
            o.spin=atan2(c.forward().x,c.forward().z);
            auto initial=c.velocity()*c.mass;t.propContact(tin,j);
            V error=initial-c.velocity()*c.mass-o.v*Kerb::mass(Kerb::Tin);
            assert(std::hypot(error.x,error.z)<1e-8&&o.v.y>0&&std::abs(c.w)>.001&&!o.hit);
            assert(o.tumbling&&std::abs(o.tipRate)>1);
            auto copy=t.kerb;
            for(int k=0;k<900;k++){t.kerb.roll(tin);copy.roll(tin);}
            assert(o.still>.6&&o.tip==copy.props[tin].tip&&(o.p-copy.props[tin].p).len()==0);
            sides++;
        }
        // Direct roof drops of all three objects, then the car moves out
        // from underneath. A sleeping bin must not stay suspended in the air.
        for(int kind:{Kerb::Bin,Kerb::Tin,Kerb::Wood}){
            Tow t;int i=0;while(i<Kerb::count&&Kerb::sites[i].kind!=kind)++i;
            assert(i<Kerb::count);auto &o=t.kerb.props[i];auto &c=t.cars[1];
            auto roof=shape(traffic[1].model).roof;
            o.loose=true;o.p=c.p+V{0,3,0};o.tipRate=4;
            for(int tick=0;tick<480;tick++){t.kerb.roll(i);t.propContact(i,1);c.settle();}
            assert(std::abs(o.p.y-Kerb::corner(o,kind).y-roof)<.01);
            c.p.x+=5;
            for(int tick=0;tick<480;tick++){t.kerb.roll(i);t.propContact(i,1);}
            assert(!o.hit&&o.still>.6&&std::abs(o.p.y-Kerb::corner(o,kind).y-Route::height(o.p))<.001);
        }
        printf("Loose mail: %d supported drops, %d moving strikes with matching momentum and replay\n",drops,sides);
    }
    // Round trips on the straights, both arcs and the edge of the grass.
    for(double d=0;d<=Tow::finish+20;d+=.125){
        Route r(d);
        assert(std::abs(dot(r.forward,r.right))<1e-9);
        assert(std::abs((Route(d+.01).p-r.p).len()-.01)<1e-7);
        for(double side:{-9.,0.,9.})
            assert(std::abs(Route::project(r.p+r.right*side)-d)<1e-7);
    }
    for(double from:Route::ramps)for(double speed:{5.,12.}){
        Tow t;t.jump();t.station=from+Route::rampRun-.02;t.time=t.station/11.5;Route r(t.station);
        t.board=r.p+r.right*Route::rampLane;t.board.y=Route::height(t.board);
        t.velocity=r.forward*speed+V{0,speed*Route::rampSlope,0};t.step(0);
        assert(t.launched&&std::abs(t.velocity.y-(speed*Route::rampSlope-gravity*dt))<1e-7);
    }
    Tow side;side.jump();side.station=81;side.time=81/11.5;
    side.board=Route(81).p+V{0,0,.599};side.velocity={11,0,2};side.step(0);
    assert(side.phase==Tow::Spill);
    enum Strategy {Center,NoJump,LetGo,HardRight,HardLeft,NoSteer,Cut,Ramp,Last};
    for(int route=0;route<Last;route++){
        Tow t;t.jump();bool pulled=false,grass=false,eastbound=false;
        for(int i=0;i<12000&&t.phase!=Tow::Done;i++){
            if(route==Center||route==NoSteer||route==Cut||route==Ramp)
                for(double d:hurdles)if(!(route==Ramp&&Route::rampBefore(d)>=0)&&d-t.distance()<=5.2&&d>t.distance())t.jump();
            if(route==LetGo&&i==140)t.spill(true);
            double steer=route==HardRight?1:route==HardLeft?-1:0;
            if(route==Center||route==Cut||route==Ramp){
                double curve=Route(t.station).bend*.5;
                if(route==Ramp)curve+=towardRamp(t.station);
                steer=std::clamp(curve-.37*t.lateral(),-1.,1.);
                if(route==Cut&&t.station>30&&t.station<60)steer=1;
            }
            double last=t.cameraAngle;
            t.step(steer);
            assert(std::abs(t.cameraAngle-last)<=1.851*dt);
            assert(std::isfinite(t.board.len())&&t.tension>=0&&t.tension<=38);
            if(t.phase==Tow::Ride){
                assert((t.man.body[8]-t.deckPoint({-.09,.26,-.29})).len()<1e-8);
                assert((t.man.body[10]-t.deckPoint({.09,.26,.30})).len()<1e-8);
                grass|=Route::roadOffset(t.board)>7.5&&t.board.y<.13;
                eastbound|=t.velocity.x>10&&t.station>65&&t.station<105;
            }
            pulled|=t.tension>0;
        }
        printf("%d %.1fm %.2fs %d cleared %d pts\n",route,t.distance(),t.time,t.cleared,t.score());
        assert(t.phase==Tow::Done&&pulled&&t.won()==(route==Center||route==Cut||route==Ramp));
        if(t.won()){
            assert(t.cleared==hurdleCount&&eastbound&&(t.board-Route(Tow::finish).p).len()<3&&t.time<Tow::clockLimit);
            assert(t.launched==(route==Ramp));
            assert(grass==(route==Cut));
        }
        if(route==LetGo)assert(t.released);
        if(route==NoSteer)assert(t.distance()>70&&t.distance()<85);
        if(route==HardRight||route==HardLeft)assert(t.distance()>19&&t.distance()<21);
    }
    // Balance: the kicker lands at about 5.7 m/s. A steady performer sticks it, a shaky one spills.
    for(double balance:{.1,.9}){
        Tow t;t.balance=balance;t.jump();
        for(int i=0;i<12000&&t.phase!=Tow::Done;i++){
            for(double d:hurdles)if(Route::rampBefore(d)<0&&d-t.distance()<=5.2&&d>t.distance())t.jump();
            double curve=Route(t.station).bend*.5;
            curve+=towardRamp(t.station);
            t.step(std::clamp(curve-.37*t.lateral(),-1.,1.));
        }
        assert(t.launched&&t.won()==(balance>.5));
        printf("balance %.1f: landing limit %.2f m/s, %s\n",balance,t.landingLimit(),t.won()?"stuck the ramp":"spilled on the ramp");
    }
    // Rope, skid and landing: the load builds instead of snapping, a late turn throws the rider wide.
    auto drive=[](Tow &t){
        for(double d:hurdles)if(d-t.distance()<=5.2&&d>t.distance())t.jump();
        return std::clamp(Route(t.station).bend*.5-.37*t.lateral(),-1.,1.);
    };
    double swing[2]{},skid[2]{};
    for(int late=0;late<2;late++){
        Tow t;t.jump();double last=0,rate=0,top=0,squat=0,limp=0;
        for(int i=0;i<12000&&t.phase!=Tow::Done;i++){
            double steer=drive(t);
            if(late&&t.station>40&&t.station<62)steer=-.15;
            t.step(steer);
            rate=std::max(rate,std::abs(t.tension-last)/dt);last=t.tension;
            if(t.station<30)top=std::max(top,t.velocity.len());
            if(t.station>3&&t.tension==0)limp+=dt;
            squat=std::max(squat,t.compression);
            if(t.station>40&&t.station<66){swing[late]=std::max(swing[late],-t.lateral());skid[late]=std::max(skid[late],t.slide);}
            assert(std::abs(t.carve)<=.521);
        }
        assert(t.won()&&rate<500&&top<13.5&&squat>.1);
        if(!late)assert(limp==0);
        printf("%s turn: swing %.2f m, skid %.2f, rope rate %.0f, pull-away %.1f m/s, landing squat %.0f mm\n",
            late?"late":"clean",swing[late],skid[late],rate,top,squat*1000);
    }
    assert(swing[1]>swing[0]+2&&skid[1]>.9&&skid[0]<.3);
    // Letting go at speed: the body slides to rest under clothing friction instead of sticking.
    for(int at:{140,300,500,700}){
        Tow t;t.jump();V start;double pace=0,worst=0,last=0;
        for(int i=0;i<12000&&t.phase!=Tow::Done;i++){
            if(i==at){t.spill(true);start=t.man.body[0];pace=t.velocity.len();}
            t.step(t.phase==Tow::Ride?drive(t):0);
            if(i>at&&(i-at)%30==0){
                V v;for(int k=0;k<11;k++)v=v+(t.man.body[k]-t.man.prev[k])*(1/dt/11);
                v.y=0;if(i-at>30)worst=std::max(worst,(last-v.len())/.25);last=v.len();
            }
        }
        double slid=(t.man.body[0]-start).len();
        printf("released at %.1f m/s: slid %.1f m, hardest quarter second %.1f m/s2, rest %.2f m/s\n",pace,slid,worst,last);
        assert(slid>10&&slid<22&&worst<16&&last<1.5);
    }
    // Cars: momentum goes both ways, bodywork dents, nobody ends up inside a car and drivers stop.
    auto buried=[](const Tow &t){
        double worst=0;
        for(int j=0;j<trafficCount;j++)for(int i=0;i<11;i++){
            V f=t.heading(j),side={-f.z,0,f.x},d=t.man.body[i]-t.vehicle(j);const Shape &q=shape(traffic[j].model);
            worst=std::max(worst,std::min({q.half-std::abs(dot(d,f)),q.wide-std::abs(dot(d,side)),q.waist+t.cars[j].heave-d.y}));
        }
        return worst;
    };
    struct Crash {double lane,from;int car;};
    for(auto c:{Crash{-3,0,0},Crash{-3,60,2},Crash{-3,120,4},Crash{3,0,1},Crash{3,60,3},Crash{3,120,5},Crash{5.8,60,16},Crash{5.8,120,17}}){
        Tow t;t.jump();double before=0,drop=0,deepest=0,tilt=0,given=0;int since=0;V f=t.heading(c.car);
        auto pace=[&]{V v;for(int k=0;k<11;k++)v=v+(t.man.body[k]-t.man.prev[k])*(1/dt/11);return dot(v,f);};
        for(int i=0;i<12000&&t.phase!=Tow::Done;i++){
            auto &car=t.cars[c.car];
            if(!t.strikes){before=car.v;given=pace();}
            t.step(std::clamp(Route(t.station).bend*.5-.37*(t.lateral()-(t.station>c.from?c.lane:0)),-1.,1.));
            for(double d:hurdles)if(d-t.distance()<=5.2&&d>t.distance())t.jump();
            if(t.strikes&&since++<12){drop=before-car.v-(before>0?8.2*dt*since:0);if(since==12)given=pace()-given;}
            tilt=std::max({tilt,std::abs(car.roll),std::abs(car.pitch)});
            deepest=std::max(deepest,buried(t));
            assert(std::isfinite(car.v+car.roll+car.pitch+car.heave)&&car.v>-.05&&car.v<12);
        }
        auto &car=t.cars[c.car];
        printf("into car %d at lane %+.1f: felt %.1f m/s, car %.0f -> %.2f m/s slower, rocked %.1f deg, %d dents, deepest %.0f mm inside; momentum %.0f to the body, %.0f from the car\n",
            c.car,c.lane,t.man.impact,before,drop,tilt*57.3,car.dents,deepest*1000,given*80,drop*car.mass);
        if(before>0)assert(std::abs(given*80-drop*car.mass)<.1*given*80);
        assert(t.strikes>=1&&car.dents>0&&t.man.impact>8&&deepest<.02&&std::abs(car.v)<.01&&tilt>.003);
        if(before>0)assert(drop>.2&&drop<1.9);
    }
    // Somebody lying in the lane: the driver honks and brakes. Riding down the middle leaves every car alone.
    Tow lying;lying.phase=Tow::Spill;lying.velocity={};
    for(int i=0;i<11;i++){lying.man.body[i]={-3+pose[i].x,.2+.02*i,-12+pose[i].y*.8};lying.man.prev[i]=lying.man.body[i];}
    lying.board=lying.deck={3,.0,-12};
    for(int i=0;i<700&&lying.phase!=Tow::Done;i++)lying.step(0);
    double gap=(lying.vehicle(0)-lying.man.body[0]).len();
    printf("body in the lane: honked at %.1f s, car at %.2f m/s, %.1f m away\n",lying.cars[0].horn,lying.cars[0].v,gap);
    Tow calm;calm.jump();for(int i=0;i<12000&&calm.phase!=Tow::Done;i++)calm.step(drive(calm));
    for(int j=0;j<trafficCount;j++)assert(calm.lost[j]==0&&calm.cars[j].v==traffic[j].speed&&!calm.cars[j].dents&&calm.cars[j].w==0&&calm.cars[j].slip==0);
    assert(calm.wrecks==0);
    // Along the kerb. Put the rider on the pavement just before a target and hold that line.
    auto place=[](double s,double x,double pace=11.5){
        Tow t;t.jump();Route r(s);t.station=s;t.time=s/11.5;t.board=r.p+r.right*x;t.board.y=Route::height(t.board);t.velocity=r.forward*pace;return t;
    };
    auto hold=[](Tow &t,double x){t.step(std::clamp(x-t.lateral(),-1.,1.));};
    // Nothing on the kerb moves by itself, and people stay on their beat with limbs the right length.
    {
        Tow t;for(int i=0;i<2400;i++){
            t.stepKerb();
            for(auto &o:t.kerb.props)assert(!o.loose&&!o.hit);
            for(int j=0;j<Kerb::crowd;j++){
                auto &w=t.kerb.people[j];assert(w.state==Kerb::Walker::Stroll&&std::abs(w.s-Kerb::beats[j].s)<=Kerb::beats[j].range+.05);
                for(int k=1;k<11;k++)assert(w.body[k].y>.05&&(w.body[k]-w.body[0]).len()<1.2);
            }
        }
    }
    // A bin and both mailboxes: the prop leaves, the rider slows a little and stays on.
    for(int j:{0,2,4,19,20}){
        auto q=Kerb::sites[j];Tow t=place(q.s-3,q.x);double before=0,lost=0,quick=0;
        for(int i=0;i<200&&t.phase==Tow::Ride&&t.station<q.s+1.2;i++){
            double v=t.velocity.len();bool was=t.kerb.props[j].hit;hold(t,q.x);
            if(!was&&t.kerb.props[j].hit){before=v;lost=v-t.velocity.len();quick=t.kerb.props[j].v.len();}
        }
        bool riding=t.phase==Tow::Ride;auto start=Route(q.s).p+Route(q.s).right*q.x;
        for(int i=0;i<600;i++)t.kerb.roll(j);
        auto &o=t.kerb.props[j];V d=o.p-start;double flew=std::hypot(d.x,d.z);
        printf("%s: rider %.1f m/s loses %.2f, prop leaves at %.1f, travels %.1f m, rests tipped %.0f deg\n",
            q.kind==Kerb::Bin?"bin":q.kind==Kerb::Tin?"tin mailbox":"wooden mailbox",before,lost,quick,flew,o.tip*57.3);
        assert(o.hit&&riding&&lost>.1&&lost<2.5&&quick<before*1.6);
        assert(flew>1&&flew<30&&o.v.len()<.2&&o.p.y>Route::height(o.p));
        if(q.kind!=Kerb::Bin){
            assert(flew>4&&flew<11&&quick<before);
            assert(o.postLean>.5&&o.postLean==o.postRest&&o.postRate==0);
        }
    }
    // The post is a separate pivot. A car can kick the detached box without
    // swinging the original post around or crediting another mailbox.
    for(int j:{19,20}){
        Kerb k;auto &o=k.props[j];
        k.knock(j,{0,2,-10},.05,true);
        assert(o.postLean==0&&o.postRate>0&&o.v.len()<8);
        auto yaw=o.postYaw;
        for(int tick=0;tick<18;tick++){
            double old=o.postLean;k.roll(j);
            assert(o.postLean>old&&o.postLean-old<.09);
        }
        Kerb replay=k;
        V old=o.v;k.knock(j,{3,0,0},-.2,false);
        assert(std::abs(o.v.x-old.x-3)<1e-8&&o.postYaw==yaw&&k.mail()==1);
        for(int i=0;i<480;i++){
            k.roll(j);replay.roll(j);
            assert(o.postLean==replay.props[j].postLean&&o.postLean<1.55);
        }
        Kerb light;light.knock(j,{0,0,-1},0,true);
        assert(light.props[j].postRest<o.postRest);
    }
    // Somebody too slow to get out of the way goes over, keeps their shape, stays above ground and costs money.
    {
        auto beat=Kerb::beats[2];Tow t=place(beat.s-4,beat.x);double stretch=0,low=9,pace=t.velocity.len();bool fell=false;
        for(int i=0;i<700&&t.phase!=Tow::Done;i++){
            hold(t,beat.x);auto &w=t.kerb.people[2];
            if(t.phase==Tow::Ride&&t.station<beat.s+2)pace=std::min(pace,t.velocity.len());
            fell|=w.state==Kerb::Walker::Down;
            if(w.state==Kerb::Walker::Down){
                for(auto q:bones)stretch=std::max(stretch,std::abs((w.body[q.a]-w.body[q.b]).len()/(pose[q.a]-pose[q.b]).len()-1));
                for(auto p:w.body){low=std::min(low,p.y);assert(std::isfinite(p.len())&&p.y<3);}
            }
        }
        auto &w=t.kerb.people[2];
        printf("pedestrian: felt %.1f m/s, rider down to %.1f m/s, limbs stretch %.0f%%, lowest %.2f m, %d to pay\n",w.impact,pace,stretch*100,low,t.claims());
        assert(fell&&w.struck&&w.impact>2&&pace<11.3&&stretch<.4&&low>.0);
        assert(t.kerb.bystanders()>=1&&t.claims()==t.kerb.bystanders()*Tow::bystanderFee&&t.score()>=0);
    }
    // Knocked down on the pavement, each of them gets up again (AIR-05's stand-up) and walks back to their spot.
    {
        int draped=0;double gap=0,kneeGap=0;
        double sunk=0,tipStep=0,transition=0,plantGap=0,freeFist=0;
        int tracked=0,standing=0;
        int up=0,home=0,tried=0;double slowest=0,fastest=99,worst=0,fist=0;
        for(int j=0;j<Kerb::crowd;j++){
            Tow t;auto &w=t.kerb.people[j];Route r(w.s);
            // The performer is far away; a shove off the kerb toward the road.
            t.phase=Tow::Spill;for(int k=0;k<11;k++){t.man.body[k]=V{0,.2,40}+pose[k];t.man.prev[k]=t.man.body[k];}t.time=60;
            for(int i=0;i<200;i++)t.stepKerb();
            w.v=r.right*(w.x>0?-2.5:2.5)+V{0,1,0};t.kerb.topple(j,true);tried++;
            double rose=-1;
            for(int i=0;i<int(30/dt);i++){
                auto prior=t.kerb.sticks[j].tip;auto state=w.state;
                t.time+=dt;t.stepKerb();
                if(Kerb::beats[j].role==Kerb::Cane){
                    auto &stick=t.kerb.sticks[j];tracked++;
                    assert(std::abs((stick.tip-Kerb::Stick::handle(w)).len()-Kerb::Stick::length)<1e-8);
                    double step=(stick.tip-prior).len();
                    tipStep=std::max(tipStep,step);
                    if(state!=w.state)transition=std::max(transition,step);
                    double clearance=stick.tip.y-Route::height(stick.tip)-Kerb::Stick::rubber;
                    sunk=std::max(sunk,-clearance);
                    if(t.kerb.grudge[j]>.45&&t.kerb.grudge[j]<1.4){
                        standing++;freeFist=std::max(freeFist,w.body[4].y-w.body[2].y);
                        plantGap=std::max(plantGap,clearance);
                    }
                }
                if(Kerb::beats[j].role==Kerb::Cane&&i%5==0){
                    auto local=w.body;for(auto &p:local)p=p-w.p;
                    Drape brief(local.data(),w.side,true);
                    for(auto &ring:brief.point)for(auto p:ring)assert(std::isfinite(p.len())&&p.y>=.013&&(p-local[0]).len()<1.1);
                    // The short one ends at the knee, in every pose.
                    for(int side:{0,1}){
                        double nearest=10;for(auto p:brief.point[Drape::rows-1])nearest=std::min(nearest,(p-local[7+side*2]).len());
                        kneeGap=std::max(kneeGap,nearest);
                    }
                    Drape cloth(local.data(),w.side);draped++;
                    for(auto &ring:cloth.point)for(auto p:ring){
                        assert(std::isfinite(p.len())&&p.y>=.013);
                        assert((p-local[0]).len()<1.4);
                    }
                    for(int side:{0,1}){
                        V knee=local[7+side*2],ankle=local[8+side*2];
                        double nearest=10;
                        for(auto p:cloth.point[Drape::rows-1])
                            nearest=std::min(nearest,(p-(knee*.325+ankle*.675)).len());
                        gap=std::max(gap,nearest);
                    }
                }
                if(w.state==Kerb::Walker::Rise||w.state==Kerb::Walker::Stroll)for(auto q:bones)worst=std::max(worst,std::abs((w.body[q.a]-w.body[q.b]).len()/(pose[q.a]-pose[q.b]).len()-1));
                if(rose<0&&w.state==Kerb::Walker::Stroll){rose=i*dt;up++;}
                if(rose>=0&&t.kerb.grudge[j]>0)fist=std::max(fist,(w.body[6].y-w.body[2].y));
            }
            if(rose>=0){slowest=std::max(slowest,rose);fastest=std::min(fastest,rose);}
            home+=!t.kerb.astray(j)&&w.state==Kerb::Walker::Stroll;
        }
        printf("drape: %d poses, furthest shin to hem %.3f m, knee to short hem %.3f m\n",draped,gap,kneeGap);
        assert(draped>0&&gap<.30&&kneeGap<.19);
        printf("Cane: %d ticks, %d standing, sink %.5f m, max step %.4f m, transition %.4f m, plant gap %.4f m, fist %.3f m\n",tracked,standing,sunk,tipStep,transition,plantGap,freeFist);
        assert(tracked==21600&&standing>0&&freeFist>0);
        assert(sunk<.002&&tipStep<.08&&transition<.03&&plantGap<.01);
        printf("pedestrians knocked over: %d of %d get up in %.1f-%.1f s, %d back on their beat, bones within %.1f%% getting up, fist %.2f m above the head\n",up,tried,fastest,slowest,home,worst*100,fist);
        assert(up>=tried-2&&home>=up-2&&worst<.18&&fist>0);
    }
    // With room to see it coming the quick ones step aside.
    {
        auto beat=Kerb::beats[3];// Closer than the parked car behind them, and a little to one side.
        Tow t=place(beat.s-4,beat.x+.5);bool dodged=false;
        for(int i=0;i<200&&t.phase==Tow::Ride&&t.station<beat.s+4;i++){hold(t,beat.x+.5);dodged|=t.kerb.people[3].state==Kerb::Walker::Dodge;}
        printf("quick pedestrian: %s, struck %d\n",dodged?"sidesteps":"stands",t.kerb.people[3].struck);
        assert(dodged&&!t.kerb.people[3].struck);
    }
    // Cross-step, brake and recover. Use the same near miss as --street dodge.
    {
        Kerb street;
        constexpr int j=1;
        auto &w=street.people[j];V start=w.p;Route road(w.s);
        int plants=0,feet=0;double turn=0;Kerb replay;
        for(int tick=0;tick<450;tick++){
            auto before=w;
            auto advance=[&](Kerb &k){k.stroll(j,true,start+road.forward*(12*tick*dt-10)+road.right*.4,road.forward*12);};
            advance(street);
            if(tick==60)replay=street;
            if(tick>60){
                advance(replay);
                for(int k=0;k<11;k++)assert((w.body[k]-replay.people[j].body[k]).len()==0);
            }
            turn=std::max(turn,(w.side-before.side).len());
            if(w.drift.len()>1.5){
                feet|=1<<w.foot;
                int support=w.foot?8:10;
                if((w.body[support]-before.body[support]).len()<1e-7&&std::abs(w.body[support].y-w.p.y-.15)<.002)plants++;
            }
            if(tick==60){
                auto copy=street;
                auto &hit=copy.people[j];
                copy.topple(j,true);
                assert(hit.struck&&hit.state==Kerb::Walker::Down);
                assert((hit.prev[8]-before.body[8]).len()<1e-8);
                assert(((hit.body[8]-hit.prev[8])-(hit.body[10]-hit.prev[10])).len()>dt);
            }
        }
        printf("Dodge: %d planted ticks, max turn %.3f rad/tick\n",plants,turn);
        assert(feet==3&&plants>20&&turn<.051&&w.state==Kerb::Walker::Stroll&&w.drift.len()<1e-8);
    }
    // A shoved car skids sideways against its tyres and stops.
    {
        Tow t;t.cars[16].slip=1.4;double was=t.laneOffset(16);
        for(int i=0;i<240;i++)t.driveTraffic();
        printf("car shoved sideways at 1.4 m/s: skids %.0f mm\n",(t.laneOffset(16)-was)*1000);
        assert(t.cars[16].slip==0&&t.laneOffset(16)-was>.10&&t.laneOffset(16)-was<.18);
    }
    // Rigid bodies. Car into car keeps momentum and angular momentum and never gains energy.
    {
        Chassis a,b;a.mass=1600;b.mass=1250;a.spread=spread(shape(SedanA));b.spread=spread(shape(SedanB));
        a.p={0,0,0};a.yaw=0;a.v=6;b.p={.7,0,-4.5};b.yaw=.4;b.v=0;
        auto momentum=[&]{return a.velocity()*a.mass+b.velocity()*b.mass;};
        auto spin=[&]{V la=a.velocity()*a.mass,lb=b.velocity()*b.mass;return a.inertia()*a.w+b.inertia()*b.w+(a.p.x*la.z-a.p.z*la.x)+(b.p.x*lb.z-b.p.z*lb.x);};
        auto energy=[&]{return .5*(a.mass*dot(a.velocity(),a.velocity())+b.mass*dot(b.velocity(),b.velocity())+a.inertia()*a.w*a.w+b.inertia()*b.w*b.w);};
        a.p=a.p+V{0,0,-.2};V n,point;V m0=momentum();double e0=energy();Chassis a0=a,b0=b;
        double closing=crash(a,{a.p,a.forward(),shape(SedanA).half,shape(SedanA).wide},&b,{b.p,b.forward(),shape(SedanB).half,shape(SedanB).wide},n,point);
        V m1=momentum();double e1=energy(),L1=spin();
        // Before the blow, measured about the same origin with the cars where the blow found them.
        Chassis a1=a,b1=b;a=a0;b=b0;a.p=a1.p;b.p=b1.p;double L0=spin();a=a1;b=b1;
        printf("car into car at %.1f m/s: momentum %.2e off, angular %.2e off, energy kept %.0f%%, struck one spins %.2f rad/s\n",closing,(m1-m0).len(),std::abs(L1-L0),100*e1/e0,b.w);
        assert(closing>4&&(m1-m0).len()<1e-6&&std::abs(L1-L0)<1e-3*std::abs(L0)+1e-6&&e1<e0&&std::abs(b.w)>.1);
    }
    // An off-centre knock spins a parked car; its tyres scrub the slide and the spin away.
    {
        Tow t;auto &c=t.cars[16];double yaw=c.yaw;
        c.impulse(c.forward()*shape(traffic[16].model).half,c.right()*1500.);
        double turn=c.w;
        for(int i=0;i<300;i++)t.driveTraffic();
        printf("parked car kicked at the nose: %.2f rad/s, comes to rest turned %.1f deg, %.2f m sideways\n",turn,(c.yaw-yaw)*57.3,t.laneOffset(16));
        assert(turn>.5&&c.w==0&&c.slip==0&&std::abs(c.v)<1e-9&&std::abs(c.yaw-yaw)>.05&&t.laneOffset(16)>.05);
    }
    // A moving car knocked sideways stops for the driver to look, then steers back into its lane.
    {
        Tow t;t.time=1;auto &c=t.cars[4];
        c.impulse(c.forward()*2.,c.right()*3500.);c.struck=true;
        double widest=0,still=9;
        for(int i=0;i<int(11/dt);i++){t.time+=dt;t.driveTraffic();widest=std::max(widest,std::abs(t.laneOffset(4)));if(c.v<.01)still=std::min(still,t.time);}
        double error=std::remainder(c.yaw-std::atan2(Tow::laneHeading(4).x,-Tow::laneHeading(4).z),6.283185307179586);
        printf("moving car knocked sideways: out %.2f m, stops at %.1f s, back to %.2f m and %.2f deg, %.1f m/s\n",widest,still,t.laneOffset(4),error*57.3,c.v);
        assert(widest>.3&&still<4&&std::abs(t.laneOffset(4))<.25&&std::abs(error)<.03&&c.v>3);
    }
    // A car shoved into the one parked in front of it: the knock carries over, both dent, nothing overlaps.
    {
        Tow t;auto &c=t.cars[13],&d=t.cars[14];V start=d.p;c.v=7;
        double deepest=0;
        for(int i=0;i<int(3/dt);i++){
            t.driveTraffic();V n,point;double depth;
            if(overlap(t.footprint(13),t.footprint(14),n,depth,point))deepest=std::max(deepest,depth);
        }
        printf("parked car shoved into the next: pushed it %.2f m, %d and %d dents, %d knocks, deepest overlap %.0f mm\n",(d.p-start).len(),c.dents,d.dents,t.wrecks,deepest*1000);
        assert((d.p-start).len()>.1&&c.dents&&d.dents&&t.wrecks>=1&&deepest<.05&&std::abs(d.v)<1e-9);
    }
    // The icons, what they pay, and no negative pay slips.
    {
        Tow t;assert(!t.goal(0)&&t.extras()==0&&t.claims()==0);
        for(int i=0;i<Kerb::count;i++)if(Kerb::sites[i].kind==Kerb::Bin&&t.kerb.bins()<Tow::binGoal)t.kerb.props[i].hit=true;
        assert(t.goal(3)&&!t.goal(4)&&t.extras()==Tow::binGoal*Tow::binFee);
        for(int i=0;i<Kerb::count;i++)if(Kerb::sites[i].kind!=Kerb::Bin&&t.kerb.mail()<Tow::mailGoal)t.kerb.props[i].hit=true;
        assert(t.goal(4)&&!t.goal(0));t.strikes=1;assert(t.goal(2)&&t.goal(0));
        assert(t.extras()==Tow::binGoal*Tow::binFee+Tow::mailGoal*Tow::mailFee+Tow::carFee+Tow::sweepFee);
        Tow sued;for(auto &w:sued.kerb.people)w.struck=true;assert(sued.score()==0);
    }
    // The street itself: everything fixed stands on a straight, clear of the bends and of its neighbours.
    {
        auto straight=[](double s,double room){
            for(auto &l:Street::Plan{}.leg)if(s-room>=l.from&&s+room<=l.to)return true;
            return false;
        };
        for(double d:hurdles){assert(straight(d,d<50?3:6));for(double q:planters)assert(std::abs(d-q)>4);}
        for(double d:planters)assert(straight(d,2.1));
        for(int k=0;k<Route::rampCount;k++){
            double up=Route::ramps[k];assert(straight(up+3,16));
            int over=0;for(double d:hurdles)over+=Route::rampBefore(d)==k;
            assert(over==1);
            // The run-up, the plywood and the landing are free of parked cars.
            for(auto &c:traffic)if(!c.speed)assert(std::abs(c.x-Route::rampLane)>2.1||c.start<up-6||c.start>up+8);
        }
        int parked=0,moving=0,mail=0;
        for(int i=0;i<trafficCount;i++){
            auto &c=traffic[i];double half=shape(c.model).half;
            if(c.speed){moving++;continue;}
            parked++;assert(straight(c.start,0));
            for(int j=0;j<i;j++)if(!traffic[j].speed&&std::abs(traffic[j].x-c.x)<1.9)assert(std::abs(traffic[j].start-c.start)>half+shape(traffic[j].model).half);
            for(auto &q:Kerb::sites)if(std::abs(q.s-c.start)<half+.3)assert(std::abs(q.x-c.x)>shape(c.model).wide+.2);
            for(double d:planters)assert(std::abs(c.x)<5||std::abs(d-c.start)>2+half);
        }
        for(auto &q:Kerb::sites){
            mail+=q.kind!=Kerb::Bin;assert(straight(q.s,1));
            for(double d:planters)assert(std::abs(d-q.s)>2.2);
            for(auto &o:Kerb::sites)assert(&o==&q||std::abs(o.s-q.s)>.6||std::abs(o.x-q.x)>.6);
        }
        for(auto &b:Kerb::beats){
            assert(straight(b.s,b.range));
            for(double d:planters)assert(std::abs(d-b.s)>2.2+b.range);
            for(auto &q:Kerb::sites)assert(std::abs(q.s-b.s)>b.range+.5||std::abs(q.x-b.x)>.6);
        }
        printf("street: %.0f m, %d parked, %d moving, %d mailboxes, %d bins, %d people\n",Tow::finish,parked,moving,mail,Kerb::count-mail,Kerb::crowd);
        assert(mail>=Tow::mailGoal*4);
    }
    // Oncoming cars are where they should be when the tow truck gets there, and never run into each other.
    {
        Tow t;double worst=0;
        for(int i=0;i<int(82/dt);i++){
            t.time+=dt;t.phase=Tow::Ride;t.board=Route(t.towStation()-8).p;t.driveTraffic();
            for(int j=0;j<trafficCount;j++)if(traffic[j].wake>0){
                double due=(traffic[j].start-8)/11.5;
                if(std::abs(t.time-due)<dt/2)worst=std::max(worst,(t.vehicle(j)-Route(traffic[j].start).p).len()-3);
                if(t.time>traffic[j].wake&&std::abs(t.time-due)<8)for(int k=0;k<trafficCount;k++)if(k!=j)
                    assert((t.vehicle(j)-t.vehicle(k)).len()>1.8);
            }
        }
        printf("oncoming cars meet the tow within %.2f m of their mark\n",worst);assert(worst<.2);
    }
    // Replay: the same inputs from any stored copy end in exactly the same place.
    for(int ending=0;ending<2;ending++){
        Tow t;TowTape tape;t.poseRider();tape.jump(t);
        for(int i=0;i<12000&&t.phase!=Tow::Done;i++){
            for(double d:hurdles)if(d-t.distance()<=5.2&&d>t.distance()&&std::abs(t.lateral())<2)tape.jump(t);
            // Wander onto the pavement now and then, through bins, mailboxes and people.
            double lane=t.station>62&&t.station<79?6.9:t.station>346&&t.station<372?7.6:0;
            if(ending&&i==1900)tape.bail(t);
            tape.step(t,std::clamp(Route(t.station).bend*.5-(lane?.9:.37)*(t.lateral()-lane)-(lane?.25:0)*t.sideways(),-1.,1.));
        }
        auto same=[&](const Tow &a){
            for(int k=0;k<11;k++)if((a.man.body[k]-t.man.body[k]).len()||(a.man.prev[k]-t.man.prev[k]).len())return false;
            for(int k=0;k<Kerb::count;k++)if((a.kerb.props[k].p-t.kerb.props[k].p).len())return false;
            for(int k=0;k<Kerb::crowd;k++)for(int j=0;j<11;j++)if((a.kerb.people[k].body[j]-t.kerb.people[k].body[j]).len())return false;
            for(int k=0;k<Kerb::crowd;k++){
                const auto &u=a.kerb.sticks[k],&v=t.kerb.sticks[k];
                if((u.tip-v.tip).len()||(u.velocity-v.velocity).len())return false;
            }
            for(int k=0;k<trafficCount;k++)if(a.cars[k].v!=t.cars[k].v||a.lost[k]!=t.lost[k])return false;
            return a.score()==t.score()&&a.phase==t.phase&&a.time==t.time;
        };
        for(double back:{4.,16.,90.}){tape.rewind(back);int n=1;while(tape.advance())n++;assert(same(tape.shown)&&n>=std::min(size_t(back/dt),tape.beats.size()));}
        printf("replay: %.1f s, %d bins, %d mail, %d people, tape %.1f MB, every copy ends identically\n",t.time,t.kerb.bins(),t.kerb.mail(),t.kerb.bystanders(),(tape.marks.size()*sizeof(Tow)+tape.beats.size()*sizeof(TowTape::Beat))/1e6);
        assert(ending?t.released:t.phase==Tow::Done);
    }
}

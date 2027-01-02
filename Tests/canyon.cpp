#include "../Unreal/Source/Claims/Canyon.h"
#include <cstdio>
#include <cassert>
using namespace Roof;
int main(){
    Canyon score;
    score.award(2,4);
    score.time=.16;score.award(2,6);
    assert(score.hits==1&&score.peak==4&&score.previousPart==-1);
    score.time=.25;score.award(3,3);
    assert(score.streak==2&&score.bonus==0);
    assert(score.hitPart==3&&score.previousPart==2&&score.peakPart==2);
    Canyon replayFrame=score;
    score.time=2.1;score.award(4,3);
    assert(score.streak==1&&score.best==2);
    assert(score.hitPart==4&&score.previousPart==-1&&score.peakPart==2);
    assert(replayFrame.hitPart==3&&replayFrame.previousPart==2);
    for(int i=0;i<11;i++){
        int oldBonus=score.bonus;
        score.time+=.6;score.award(i,8+i);
        assert(score.chainPayment()==score.bonus-oldBonus);
        assert(score.chainPayment()==(score.streak%5==0?80:0));
        assert(score.hitPart==i&&score.peakPart==i);
    }
    assert(score.best>=5&&score.bonus==score.best/5*Canyon::comboFee);
    int finishes=0,won=0,miss=0,gold=0,delivery=0;
    double legGap=9,armGap=9,rollError=0,rollStep=0;
    for(int i=-8;i<=8;i++){
        Canyon h;
        for(int i:{8,10}){
            V ankle=h.man.body[i];
            assert(std::abs(ankle.y-Canyon::floor(ankle.x,ankle.z)-.15)<1e-8);
        }
        h.press();
        V before{};
        for(int f=0;f<10800;f++){
            double prior=h.slideYards;V hip=h.man.body[0];
            h.step(std::sin(i*h.time),0);
            double delta=(h.slideYards-prior)*.9144;
            assert(delta>=0&&delta<=(h.man.body[0]-hip).len()+1e-8);
            if(h.time<.15)assert(h.slideYards==0);
            for(auto p:h.man.body)assert(std::isfinite(p.len())&&std::abs(p.x)<=7.36);
            if(h.state==Canyon::Done)continue;
            auto &b=h.man.body;
            // Closest points sampled along both shins, and each forearm against each shin.
            auto apart=[&](int a0,int a1,int b0,int b1){double d=9;for(int u=0;u<=10;u++)for(int v=0;v<=10;v++)
                d=std::min(d,(b[a0]*(1-u*.1)+b[a1]*(u*.1)-b[b0]*(1-v*.1)-b[b1]*(v*.1)).len());return d;};
            legGap=std::min(legGap,apart(7,8,9,10));
            for(int a:{3,5})for(int l:{7,9})armGap=std::min(armGap,apart(a,a+1,l,l+1));
            // The drawn chest follows the limbs and never flips.
            V axis=unit(b[1]-b[0]),side=h.man.side,limbs=(b[5]-b[3])+(b[9]-b[7]);
            limbs=limbs-axis*dot(limbs,axis);
            if(limbs.len()>.25)rollError=std::max(rollError,std::acos(std::clamp(dot(unit(limbs),side),-1.,1.)));
            if(f)rollStep=std::max(rollStep,std::acos(std::clamp(dot(side,before),-1.,1.)));
            before=side;
        }
        assert(h.state==Canyon::Done&&h.hits>0&&h.slideYards>0&&h.abrasion>0&&h.peak<50);
        assert(h.gates>=0&&h.gates<=3&&h.extra()==Canyon::gateFee*h.gates);
        if(h.win()&&h.gates)gold++;
        finishes+=h.win();
        int total=h.score();h.step(1,0);assert(total==h.score());
    }
    // Three throws per take, and every address can be reached from fixed inputs.
    auto throwTo=[](Canyon &h,double angle,int ticks,double x){
        h.angle=angle;h.press();for(int t=0;t<ticks;t++)h.step(0,0);
        assert(h.state==Canyon::Charging&&h.power>=0&&h.power<=1);
        V pocket=h.man.body[0];h.launch();assert((pocket-h.man.body[0]).len()<1e-8);
        while(h.state==Canyon::Flying){
            V q=h.man.body[0],v=(q-h.man.prev[0])*(1/dt);h.step(std::clamp((x-q.x)*.6-v.x*.45,-1.,1.),0);
            for(auto p:h.man.body)assert(std::isfinite(p.len())&&std::abs(p.x)<35&&p.z>-94&&p.y>-2.2);
        }
    };
    unsigned reached=0;
    for(int angle=20;angle<=64;angle+=11)for(int ticks=20;ticks<=104;ticks+=14)for(double x:{-3.,0.,7.8}){
        Canyon h(true);int before=0;
        for(int k=0;k<Canyon::launches;k++){
            assert(h.state==Canyon::Ready&&h.flown==k);
            throwTo(h,angle,ticks,x);assert(h.hits>=before);before=h.hits;
            if(h.state==Canyon::Done)break;
        }
        while(h.state!=Canyon::Done)h.step(0,0);
        assert(h.flown==Canyon::launches||h.clock>=Canyon::shift);
        assert(h.addresses()==__builtin_popcount(h.goals)&&h.win()==(h.addresses()>=Canyon::quota));
        int broken=0,fees=0;for(auto &o:h.yard.loose){assert(std::isfinite(o.p.len()));if(o.hit){broken++;fees+=Yard::spec(o.kind).fee;}}
        assert(broken==h.yard.smashed&&h.extra()==fees);
        assert(bool(h.goals>>Yard::Smash&1)==(broken>=2));
        reached|=h.goals;delivery+=h.win()&&broken>=2;
        auto total=h.score();h.step(1,0);assert(h.score()==total);
        won+=h.win();miss+=!h.win();
    }
    assert(reached==(1u<<Yard::GoalCount)-1);
    {
        // Three different addresses in one take wins it.
        Canyon h(true);throwTo(h,36,56,9.5);assert(h.goals>>Yard::Glasshouse&1);
        throwTo(h,64,77,0);assert(h.goals>>Yard::Pool&1);throwTo(h,24,92,8);assert(h.goals>>Yard::Bay&1);
        assert(h.state==Canyon::Done&&h.win());won++;
        // And one that breaks site stock on the way to its three.
        Canyon freight(true);throwTo(freight,36,56,9.5);throwTo(freight,44,104,-3.8);throwTo(freight,64,77,0);
        assert(freight.win()&&freight.yard.smashed>=2);delivery++;
        printf("Planned take: %d addresses, $%d\n",h.addresses(),h.score());
    }
    {
        // Sling: feet on the lawn, hands on the pouch, speed built through the stroke, a tumble that comes to rest.
        double hardest=0,bone=0,rolling=0,late=0,flying=0;int landed=0,thrown=0;
        for(double size:{160/178.,1.,197/178.})for(int angle:{18,38,65})for(int ticks:{20,50,80,105}){
            Canyon h(true,size);h.angle=angle;h.press();
            auto stretch=[&]{double worst=0;for(auto j:bones){double rest=size*(pose[j.a]-pose[j.b]).len();
                worst=std::max(worst,std::abs((h.man.body[j.a]-h.man.body[j.b]).len()/rest-1));}return worst;};
            for(int t=0;t<ticks;t++){
                h.step(0,0);bone=std::max(bone,stretch());
                for(int k:{8,10})assert(std::abs(h.man.body[k].y-h.footing())<.06);
                for(int k:{4,6})assert((h.man.body[k]-h.man.body[0]).len()<.40*size);
            }
            h.launch();thrown++;V last{};double pace=0;
            while(h.state==Canyon::Flying){
                bool held=h.cradled();int hits=h.hits;h.step(0,0);if(h.state!=Canyon::Flying)break;
                V v=(h.man.body[0]-h.man.prev[0])*(1/dt);
                if(held&&h.cradled()){hardest=std::max(hardest,(v-last).len()/dt);bone=std::max(bone,stretch());}
                else if(!held)flying=std::max(flying,stretch());
                last=v;pace=0;for(int k=0;k<11;k++)pace+=(h.man.body[k]-h.man.prev[k]).len()/dt/11;
                if(h.hits>hits){if(!hits)landed++;else late++;}
            }
            rolling=std::max(rolling,pace);
        }
        printf("Sling: stroke peaks at %.0f m/s2, limbs within %.1f%% on the pad and %.0f%% in a crash, rests at %.2f m/s, %.1f later hits\n",hardest,bone*100,flying*100,rolling,late/landed);
        // 30 m/s over the 2.35 m stroke is a steady 191 m/s2 plus gravity; anything above that is a jerk.
        assert(thrown==36&&landed>32&&hardest<210&&bone<.03&&flying<.6&&rolling<1.5&&late/landed>1.5);
    }
    {
        // A body on the road against each kind of vehicle. Momentum along the road must balance.
        auto onRoad=[](Canyon &h,int vehicle,double ahead,double height,V velocity){
            for(int k=0;k<Yard::vehicleCount;k++)if(k!=vehicle){h.yard.traffic[k].x=k%2?-50:50;h.yard.traffic[k].v=h.yard.traffic[k].cruise=0;}
            auto &c=h.yard.traffic[vehicle];c.x=0;c.v=c.cruise;
            h.press();h.step(0,0);h.launch();h.state=Canyon::Flying;h.stroke=1;
            V shift=V{ahead*c.dir(),height,c.z()}-h.man.body[0];
            for(int k=0;k<11;k++){h.man.body[k]=h.man.body[k]+shift;h.man.prev[k]=h.man.body[k]-velocity*dt;}
        };
        double slow[3]{},thrown2[3]{},hurt[3]{};
        for(int kind=0;kind<3;kind++){
            int id=kind==0?0:kind==1?6:2;Canyon h(true);assert(h.yard.traffic[id].kind==kind);
            onRoad(h,id,h.yard.traffic[id].length()+1.2,.95,{0,0,0});
            auto &c=h.yard.traffic[id];double fast=c.v,lost=0,fling=0;
            for(int f=0;f<90;f++){// Brakes manage 8.2 m/s2 at most. Whatever goes beyond that went into the body.
                double v=c.v;h.step(0,0);lost+=std::max(0.,v-c.v-8.2*dt);
                double vx=0;for(int k=0;k<11;k++)vx+=(h.man.body[k].x-h.man.prev[k].x)/dt/11*c.dir();fling=std::max(fling,vx);}
            slow[kind]=lost;thrown2[kind]=fling;hurt[kind]=h.peak;
            assert(h.goals>>Yard::Traffic&1);assert(c.wait>0&&c.dents>0&&c.shock>0);
            assert(h.hits>0&&h.peak>fast*.6&&fling>fast*.4&&fling<fast*1.8);
        }
        // The light car gives up more speed than a five tonne truck.
        assert(slow[0]>slow[1]&&slow[0]>.2);
        // Dropped from the same height onto lumber and onto mattresses.
        double landing[2]{};
        for(int soft=0;soft<2;soft++){
            int id=soft?2:6;Canyon h(true);auto &c=h.yard.traffic[id];onRoad(h,id,-.9,5,{c.cruise*c.dir(),-6,0});
            for(int f=0;f<150&&!h.aboard;f++)h.step(0,0);for(int f=0;f<60;f++)h.step(0,0);
            assert(h.aboard&&h.goals>>Yard::Traffic&1);landing[soft]=h.peak;
            // Riding along, not left behind.
            assert(std::abs(h.man.body[0].x-c.x)<4.5);
        }
        assert(landing[1]<landing[0]*.5);
        // No limb ends up inside a cab, at any point of its length or speed of the body.
        int inside=0,tries=0;
        for(int k=0;k<48;k++){
            int id=k%3==0?0:k%3==1?6:2;Canyon h(true);onRoad(h,id,-2.5+.11*k,2.7+.03*k,{0,-2.-.2*k,-.15*k});
            for(int f=0;f<200&&h.state==Canyon::Flying;f++){h.step(0,0);auto &c=h.yard.traffic[id];if(f<60)continue;
                for(auto &p:Yard::parts(c)){if(p.soft||!p.h.x)continue;V d=c.straighten(h.man.body[0]-V{c.x,0,c.z()})-V{p.c.x*c.dir(),p.c.y+c.heave,p.c.z};
                    inside+=std::abs(d.x)<p.h.x-.12&&std::abs(d.y)<p.h.y-.12&&std::abs(d.z)<p.h.z-.12;tries++;}}
        }
        // Drivers see a body lying in the lane and stop short of it when there is room.
        Canyon h(true);onRoad(h,6,22,.95,{0,0,0});double closest=99;
        for(int f=0;f<360;f++){h.step(0,0);if(h.state!=Canyon::Flying)break;auto &c=h.yard.traffic[6];closest=std::min(closest,std::abs(h.man.body[0].x-c.x)-c.length());}
        printf("Traffic: a standing body costs the car %.2f m/s, lumber truck %.2f, mattress truck %.2f; thrown at %.1f/%.1f/%.1f m/s, felt %.1f/%.1f/%.1f; dropped on lumber %.1f, on mattresses %.1f; hip inside bodywork %d of %d; braking truck stops %.1f m short\n",
            slow[0],slow[1],slow[2],thrown2[0],thrown2[1],thrown2[2],hurt[0],hurt[1],hurt[2],landing[0],landing[1],inside,tries,closest);
        assert(inside<tries/200&&closest>0);
    }
    {
        // Each sedan has its own body, and every vehicle on the road is a rigid body.
        Yard y;double lengths[4];int n=0;
        for(auto &c:y.traffic)if(!c.kind)lengths[n++]=Yard::parts(c)[0].h.x;
        assert(n==4&&lengths[0]!=lengths[2]&&lengths[1]!=lengths[3]);
        // A knock at the front quarter turns a sedan; the driver stops, then steers back into the lane.
        for(auto &c:y.traffic)c.x=c.lane?-20:20;
        auto &c=y.traffic[0];c.x=-50;double yaw=c.yaw;
        c.impulse({c.length(),0,0},{0,0,1400});c.struck=true;double spun=c.w,widest=0;
        for(int i=0;i<int(11/dt);i++){y.moveTraffic(nullptr,false);widest=std::max(widest,std::abs(c.off));}
        printf("Yard sedan knocked at the nose: %.2f rad/s, out %.2f m, back to %.2f m and %.2f deg\n",spun,widest,c.off,(c.yaw-yaw)*57.3);
        assert(std::abs(spun)>.3&&widest>.2&&std::abs(c.off)<.25&&std::abs(c.yaw-yaw)<.03);
        // Shoved across into the oncoming lane, it meets the truck coming the other way. Momentum balances.
        Yard z;for(auto &d:z.traffic)d.x=d.lane?-40:40;
        auto &s=z.traffic[0],&t=z.traffic[1];s.x=-3;s.v=0;s.cruise=0;s.off=-2.7;t.x=3;t.cruise=t.v=6;
        int knocks=0;
        for(int i=0;i<60;i++){double was=t.v;z.moveTraffic(nullptr,false);knocks+=t.v<was-8.3*dt;}
        printf("Yard sedan in the truck's lane: %d knocks, truck down to %.1f m/s, sedan pushed to %.1f m/s, %d and %d dents\n",knocks,t.v,s.velocity().x,s.dents,t.dents);
        assert(knocks>=1&&t.v<5.5&&s.velocity().x< -.5&&s.dents>0&&t.dents>0);
    }
    {
        // Put a flying body anywhere on the block with a given speed.
        auto place=[](Canyon &h,V at,V velocity){
            h.press();h.step(0,0);h.launch();h.state=Canyon::Flying;h.stroke=1;V shift=at-h.man.body[0];
            for(int k=0;k<11;k++){h.man.body[k]=h.man.body[k]+shift;h.man.prev[k]=h.man.body[k]-velocity*dt;}
        };
        auto push=[](const std::array<V,11> &b,const std::array<V,11> &p,double m){V t;for(int k=0;k<11;k++)t=t+(b[k]-p[k])*(m/dt);return t;};
        // Everybody on the block can be bowled over, by momentum that the performer gives up.
        for(int who=0;who<Yard::crowd;who++){
            Canyon h(true);V spot=h.yard.people[who].p;
            place(h,spot+V{0,1,.75},{0,0,-9});
            {   // The exchange itself, before anything touches the ground.
                auto y=h.yard;auto m=h.man;Yard::Report r;auto &w=y.people[who];
                for(int k=0;k<11;k++){V v=m.body[k]-m.prev[k];m.body[k]=m.body[k]+V{0,0,-.5};m.prev[k]=m.body[k]-v;}
                V before=push(m.body,m.prev,h.mass);y.topple(w,true);before=before+push(w.body,w.prev,70./11);
                y.yield(m,h.mass,r);V after=push(m.body,m.prev,h.mass)+push(w.body,w.prev,70./11);
                assert((after-before).len()<1e-6*before.len()&&push(w.body,w.prev,70./11).z<-20);
            }
            double stretch=0,slow=9,low=9;int ticks=0;
            for(;h.state==Canyon::Flying&&ticks<900;ticks++){
                h.step(0,0);auto &w=h.yard.people[who];if(h.state!=Canyon::Flying)break;
                if(w.state!=Yard::Person::Down)continue;
                for(auto j:bones)stretch=std::max(stretch,std::abs((w.body[j.a]-w.body[j.b]).len()/(pose[j.a]-pose[j.b]).len()-1));
                for(auto p:w.body){assert(std::isfinite(p.len()));low=std::min(low,p.y-Yard::ground(p.x,p.z));}
                double v=0;for(int k=0;k<11;k++)v-=(h.man.body[k].z-h.man.prev[k].z)/dt/11;slow=std::min(slow,v);
            }
            auto &w=h.yard.people[who];assert((w.state==Yard::Person::Down||w.state==Yard::Person::Rise||w.grudge>0)&&w.struck&&h.claims()==Canyon::bystanderFee*h.yard.bystanders());
            assert(h.score()==std::max(0,h.base+h.bonus+h.style+h.extra()+int(h.abrasion*Canyon::abrasionFee)-h.claims()));
            // They come to rest, and stay put for the next launch.
            for(int k=0;k<600&&h.state!=Canyon::Done;k++)h.step(0,0);double pace=0;for(int k=0;k<11;k++)pace+=(w.body[k]-w.prev[k]).len()/dt/11;
            static const char *names[]={"neighbour","bather","mechanic","courier","worker"};
            printf("Bystander %-9s felt %.1f m/s, performer %.1f, limbs stretch %.0f%%, lowest joint %.2f m, carried %.1f m, still for %.1f s\n",names[who],w.impact,h.peak,stretch*100,low,(w.body[0]-spot).len(),w.still);
            assert(w.impact>3&&stretch<.35&&low>-.02&&(w.state!=Yard::Person::Down||w.still>.6||pace<1.2));
        }
        {
            // Whoever can stand up does: no snapped joint, no stretched bone, the standing foot planted, then a word with the performer.
            int up=0,fell=0,wet=0,high=0,barred=0,home=0;double jump=0,stretch=0,slip=0,low=9,quick=99,slow=0;
            for(int who=0;who<Yard::crowd;who++)for(int way=0;way<12;way++)for(double speed:{5.,9.,14.}){
                Canyon h(true);auto &w=h.yard.people[who];double a=way*M_PI/6;V from={std::sin(a),0,std::cos(a)};
                place(h,w.p+V{0,1,0}+from*.8,from*-speed);
                for(int k=0;k<400&&h.state==Canyon::Flying;k++)h.step(0,0);
                if(!w.struck)continue;fell++;
                // The performer is carried back to the sling and the block goes on.
                bool rose=w.state!=Yard::Person::Down&&w.state!=Yard::Person::Rise;double start=-1;
                for(int k=0;k<2400;k++){
                    auto was=w.body;auto before=w.state;double t0=h.yard.clock;h.yard.step(nullptr,false);
                    if(w.state==Yard::Person::Rise&&before!=w.state)start=t0;
                    if(before!=Yard::Person::Rise)continue;
                    if(w.state==Yard::Person::Down)continue;     // run over on the way up
                    for(int j=0;j<11;j++){double d=(w.body[j]-was[j]).len()/dt;if(d>jump)jump=d;assert(std::isfinite(d));low=std::min(low,w.body[j].y-std::max(0.,Yard::ground(w.body[j].x,w.body[j].z)));}
                    if(w.state==Yard::Person::Rise){
                        // The upright stance has slightly shorter legs than the ragdoll, so leave its last stage out.
                        if(w.up.time>w.up.slow*.2&&w.up.time<w.up.slow*3.2)for(auto j:bones)stretch=std::max(stretch,std::abs((w.body[j.a]-w.body[j.b]).len()/(pose[j.a]-pose[j.b]).len()-1));
                        if(w.up.time>w.up.slow*2.26)slip=std::max(slip,(w.body[10]-was[10]).len());
                    }else{rose=true;double took=h.yard.clock-start;if(start>=0){quick=std::min(quick,took);slow=std::max(slow,took);}}
                }
                V q=w.body[0];
                if(rose&&w.state!=Yard::Person::Down){up++;assert(h.yard.clear(w.p.x,w.p.z));V d=w.p-V{Yard::posts[who].x,0,Yard::posts[who].z};home+=d.len()<Yard::posts[who].range*2+.3;}
                else if(Yard::inPool(q.x,q.z)||Yard::inPond(q.x,q.z))wet++;else if(Yard::onMat(q)||q.y-Yard::ground(q.x,q.z)>.5)high++;else barred++;
                assert(h.claims()==h.yard.bystanders()*Canyon::bystanderFee);
            }
            printf("Recovery: %d of %d get up in %.1f-%.1f s (%d in water, %d on top of something, %d without room), %d back at their post; fastest joint %.1f m/s, bones within %.1f%%, planted shoe slips %.1f mm, lowest %.2f m\n",up,fell,quick,slow,wet,high,barred,home,jump,stretch*100,slip*1000,low);
            assert(up>fell*.85&&home>up*.8&&quick>3&&slow<8&&jump<12&&stretch<.2&&slip<.002&&low>-.03);
        }
        // Seen in time, they step aside: the same arc, aimed at each of them from the sling side.
        int dodged=0,struck=0;
        for(int who=0;who<Yard::crowd;who++)for(double up:{6.,9.,12.}){
            Canyon h(true);double air=2*up/gravity;V spot=h.yard.people[who].p;place(h,spot+V{0,1,9*air},{0,up,-9});
            for(int k=0;k<int(air/dt)+30&&h.state==Canyon::Flying;k++)h.step(0,0);
            (h.yard.people[who].struck?struck:dodged)++;
        }
        assert(dodged>=3&&struck>=3);
        // The dog leaves early, and shrugs off what it cannot dodge.
        Canyon warned(true);place(warned,{-3.4,4.5,-1.2},{0,0,-3.2});for(int k=0;k<130;k++)warned.step(0,0);
        Canyon surprised(true);place(surprised,{-3.4,.9,-3.9},{0,0,-9});double flung=0,high=0;
        for(int k=0;k<240&&surprised.state==Canyon::Flying;k++){surprised.step(0,0);auto &d=surprised.yard.dog;flung=std::max(flung,d.v.len());high=std::max(high,d.p.y);assert(d.p.y>=0&&std::abs(d.p.x)<13&&d.p.z<-1.6&&d.p.z>-7.6);}
        assert(!warned.yard.dog.bumped&&(warned.yard.dog.p-V{-3.4,0,-4.6}).len()>.8);
        assert(surprised.yard.dog.bumped&&surprised.yard.dog.p.y==0&&flung>2&&flung<12);
        // Same input, same take, down to the last petal: replays copy this state tick by tick.
        Canyon one(true),two(true);throwTo(one,30,72,9.9);throwTo(two,30,72,9.9);assert(one.yard.people[Yard::Bather].struck&&one.score()==two.score());
        for(int i=0;i<Yard::crowd;i++)for(int k=0;k<11;k++)assert((one.yard.people[i].body[k]-two.yard.people[i].body[k]).len()==0);
        // The bill is for people, once each, however many launches they are lying there for.
        int owed=one.claims();while(one.state!=Canyon::Done)throwTo(one,30,72,9.9);assert(owed==Canyon::bystanderFee&&one.claims()==one.yard.bystanders()*Canyon::bystanderFee&&one.yard.people[Yard::Bather].struck);
        // Sunflowers: lean back up after a brush, lie down after a body.
        Canyon bed(true);place(bed,{0,1.05,-7.0},{0,0,-9});double fast=0;while(bed.state==Canyon::Flying)bed.step(0,0);
        int flat=0,heads=0;for(auto &f:bed.yard.flowers){flat+=f.broken;heads+=f.off;fast=std::max(fast,double(std::hypot(f.x,f.z)));assert(std::isfinite(f.x)&&std::isfinite(f.at[1]));if(f.off)assert(f.at[1]>-.1&&f.at[1]<3);}
        Yard calm;calm.flowers[10].x=.5f;for(int k=0;k<600;k++)calm.step(nullptr,false);
        assert(flat>=2&&flat<40&&heads>0&&fast<=1.41&&!calm.flowers[10].broken&&std::abs(calm.flowers[10].x)<.02);
        // Shrubs: softer than the lawn, they bend, spring back and let go of nobody at speed.
        double prickly[2]{},bent=0;
        for(int soft=0;soft<2;soft++){
            Canyon h(true);auto &s=Yard::shrubs[5];place(h,{s.x+(soft?0:2.2),5,s.z+(soft?0.:1.5)},{0,-2,-1});
            while(h.state==Canyon::Flying){h.step(0,0);if(soft)bent=std::max(bent,double(std::hypot(h.yard.bushes[5].x,h.yard.bushes[5].z)));}
            prickly[soft]=h.peak;if(soft){for(int k=0;k<600;k++)h.yard.step(nullptr,false);assert(std::hypot(h.yard.bushes[5].x,h.yard.bushes[5].z)<.02);}
        }
        printf("Shrub: a 5 m fall is felt at %.1f, on the lawn beside it %.1f; it leans %.2f rad\n",prickly[1],prickly[0],bent);
        assert(prickly[1]<prickly[0]*.8&&bent>.03&&bent<=.61);
        // Swings: idle ones barely move, a body sends one up and slows down, and nothing gains energy.
        double idle=0;for(int k=0;k<7200;k++){calm.step(nullptr,false);for(auto &w:calm.swing)idle=std::max(idle,std::abs(w.angle));}
        Canyon seat(true);place(seat,{.1,.95,-16.6},{0,0,-7});double arc=0;for(int k=0;k<240&&seat.state==Canyon::Flying;k++){seat.step(0,0);arc=std::max(arc,std::abs(seat.yard.swing[0].angle));}
        assert(idle>.03&&idle<.35&&arc>.5&&arc<=1.9);
        // Hoop: the rim gives and springs back from a brush, stays bent after a fall, and nobody drops through the board.
        Canyon dunk(true);place(dunk,{-.5,4.6,-31.95},{0,-2,-.6});double droop=0,net=0;
        for(int k=0;k<360&&dunk.state==Canyon::Flying;k++){dunk.step(0,0);droop=std::max(droop,dunk.yard.droop);net=std::max(net,dunk.yard.net.len());}
        Canyon board(true);place(board,{-.5,3.1,-31.3},{0,1,-8});double through=0;
        for(int k=0;k<90;k++){board.step(0,0);V q=board.man.body[0];if(std::abs(q.y-3.15)<.45&&std::abs(q.x+.5)<.65)through=std::min(through,q.z+32.45);}
        assert(droop>.1&&droop<=.9&&dunk.yard.bent&&net>.02&&net<=.31&&through>-.01);
        printf("Give: %d of 15 step aside, dog flung at %.1f m/s (hop %.2f m), %d stems down and %d heads off, swing idles at %.2f rad and flies to %.2f, rim drops %.2f rad, net swings %.2f m\n",dodged,flung,high,flat,heads,idle,arc,droop,net);
    }
    {
        // Water stops a dive without touching the tiles hard; the same drop on the lawn hurts.
        double felt[2]{};
        for(int wet=0;wet<2;wet++){
            Canyon h(true);h.press();h.step(0,0);h.launch();h.stroke=1;V shift=V{0,9,wet?-39.5:-20.}-h.man.body[0];
            for(int k=0;k<11;k++){h.man.body[k]=h.man.body[k]+shift;h.man.prev[k]=h.man.body[k]-V{0,-3,0}*dt;}
            while(h.state==Canyon::Flying){h.step(0,0);if(wet)for(int k=0;k<11;k++)assert(h.man.body[k].y>-Yard::poolDeep-.05);}
            felt[wet]=h.peak;if(wet)assert(h.goals>>Yard::Pool&1);
        }
        printf("Pool: a 9 m drop is felt at %.1f, on grass %.1f\n",felt[1],felt[0]);
        assert(felt[1]<felt[0]*.8);
    }
    {
        // Nobody stays pinned against a boulder: ground covered, over many fixed inputs.
        double stalled=0,total=0,longest=0;int done=0;
        for(int r=-30;r<=30;r++){
            Canyon h,twin;h.press();twin.press();V spot=h.man.body[0];double since=0;
            while(h.state!=Canyon::Done){
                h.step(std::sin(r*.5*h.time),0);if(r%10==0){twin.step(std::sin(r*.5*twin.time),0);assert((twin.man.body[0]-h.man.body[0]).len()==0);}
                total+=dt;since+=dt;
                if((h.man.body[0]-spot).len()>.5){if(since>1.5)stalled+=since;spot=h.man.body[0];since=0;}
                longest=std::max(longest,since);
            }
            if(since>1.5)stalled+=since;
            done+=h.win();
        }
        printf("Pinned: %.1f%% of time, longest %.1f s, %d/61 fixed inputs finish\n",100*stalled/total,longest,done);
        assert(longest<8&&stalled/total<.15&&done>25);
    }
    {
        // The flag's 30 seconds and the 90 second take are separate. Whoever holds a line into a boulder still gets down.
        int prompt=0,bottom=0,runs=0,freed=0;double slowest=0;
        for(double size:{160/178.,1.,197/178.})for(int plan=0;plan<3;plan++)for(int r=0;r<61;r++){
            Canyon h(false,size);h.press();bool stuck=false;
            while(h.state!=Canyon::Done){
                double x=h.man.body[0].x,vx=(x-h.man.prev[0].x)/dt,d=-h.man.body[0].z,lane=plan==1?(r-30)*.1:(d>=22&&d<60?3.4:-3.4)+(r-30)*.03;
                h.step(plan?std::clamp((lane-x)*.8-vx*.35,-1.,1.):(r-30)/30.,0);stuck|=h.idle>Canyon::patience;
                for(auto p:h.man.body)assert(std::isfinite(p.len())&&std::abs(p.x)<=7.4);
            }
            bool down=h.distance>=Canyon::finish;runs++;prompt+=h.win();bottom+=down;freed+=stuck&&down;slowest=std::max(slowest,h.time);
            assert(h.win()==(down&&h.time<=Canyon::prompt)&&h.late()==(h.time>Canyon::prompt));
            assert(h.win()?h.style>=200&&h.style<=800:h.style==0);
        }
        printf("Clock: %d of %d inside 30 s, %d at the bottom, slowest %.1f s, %d eased off a boulder\n",prompt,runs,bottom,slowest,freed);
        assert(bottom==runs&&prompt>runs*.3&&prompt<runs*.75&&slowest<75&&freed>0);
        // Nobody gets down: the take ends on the main clock, not on the flag's.
        Canyon h;h.press();
        for(int f=0;f<10800;f++){assert(h.state==Canyon::Flying);auto hold=V{0,2.4,-2}-h.man.body[0];for(int k=0;k<11;k++){h.man.body[k]=h.man.body[k]+hold;h.man.prev[k]=h.man.body[k];}h.step(0,0);}
        assert(h.state==Canyon::Done&&!h.win()&&h.style==0&&std::abs(h.time-Canyon::shift)<1e-6);
    }
    assert(gold>0&&gold<finishes&&delivery>0);
    printf("Sponsor runs: %d gold finishes, %d freight finishes\n",gold,delivery);
    assert(finishes>0&&miss>0&&won>0);
    printf("Tumble: shins stay %.3f m apart, forearms %.3f m from shins, chest within %.0f deg of the limbs, %.1f deg per tick at most\n",legGap,armGap,rollError*57.3,rollStep*57.3);
    assert(legGap>.08&&armGap>.06&&rollError<1.3&&rollStep<.2);
    printf("17 downhill routes (%d finishes), 105 sling takes (%d won), combo and cooldown checks passed\n",finishes,won);
    // The edge of the pool. Nobody may leave it faster than he came, and nobody is pressed into its wall.
    {
        int thrown=0,flung=0;double worst=0,wall=0;
        for(double size:{.9,1.,1.11})for(int angle=20;angle<=64;angle+=4)for(int ticks=60;ticks<=90;ticks+=6)for(double x:{-3.,3.,5.}){
            Canyon h(true,size);h.angle=angle;h.press();for(int i=0;i<ticks;i++)h.step(0,0);h.launch();
            std::array<V,11> old=h.man.body;bool near=false;double most=0;
            while(h.state==Canyon::Flying){
                const auto was=h.man.body;V q=was[0],v=(q-h.man.prev[0])*(1/dt);double fast=0;for(int k=0;k<11;k++)fast=std::max(fast,(was[k]-old[k]).len()/dt);
                h.step(std::clamp((x-q.x)*.6-v.x*.45,-1.,1.),0);if(h.state!=Canyon::Flying)break;
                if(h.touchdown>=0||h.wet)for(int k=0;k<11;k++){
                    V p=h.man.body[k];if(p.y>.8||std::abs(p.x)>5.6||std::abs(p.z-Yard::pool.z)>3.7)continue;
                    near=true;most=std::max(most,(p-was[k]).len()/dt-fast);
                    if(p.y<-.2)wall=std::max(wall,std::sqrt(Yard::oval(p.x,p.z,Yard::pool,Yard::poolA,Yard::poolB)));
                }
                old=was;
            }
            thrown+=near;flung+=most>8;worst=std::max(worst,most);
        }
        // What a drawn body rests on has no step at the edge, above the deck or below it.
        double step=0;
        for(double y=-1.8;y<.5;y+=.05)for(double a=0;a<6.28;a+=.1)for(double k=.9;k<1.1;k+=.0005){
            auto at=[&](double f){return Yard::depth({Yard::pool.x+Yard::poolA*f*std::cos(a),y,Yard::pool.z+Yard::poolB*f*std::sin(a)});};
            step=std::max(step,std::abs(at(k+.0005)-at(k)));
        }
        printf("Pool edge: %d throws, %d flung by it, at worst %.1f m/s faster than before the touch, joints out to %.3f of the wall, drawn ground changes %.1f mm per step\n",thrown,flung,worst,wall,step*1000);
        assert(thrown>100&&flung<=thrown/50&&worst<12&&wall<1&&step<.01);
    }
}

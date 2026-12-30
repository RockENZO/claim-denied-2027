// --contact fall: how far a tumbling body's drawn skin, rucksack and coat go into the ground and into the body itself.
// "raw" switches off the final flattening, to see how much of the work the pose does by itself.
// A performer number, or "hikers" for the three who wear the rucksack, limits who is measured. "trace" says where each bad frame is bad.
// Fixed takes, every other tick, for eight builds. --contact fall shots <event> [performer] saves fixed-distance stills.
namespace Falls {
struct Take {const char *name;int event,ticks,shown[4];};
static constexpr Take takes[]={{"roof",0,420,{60,90,150,400}},{"hill",20,1000,{300,440,620,960}},{"sling",21,900,{0,330,520,700}},
    {"spill",23,420,{16,60,120,300}},{"golf",26,420,{24,70,130,300}},{"dodgem",22,420,{60,100,160,400}}};
static int beat=1;   // ticks between drawings: "frames" sets 2, what a 60 Hz screen shows
static double drawing=0;static int drawings=0;   // CPU time spent posing, skinning and syncing the scene
// Plays one take. each(tick, scene, figure, ground) runs from the moment the body is loose.
static void play(Play *view,const Take &t,const std::function<void(int,SCNScene*,SCNNode*,const std::function<double(V)>&)> &each){
    if(t.event)[view selectEvent:t.event];view.scene=nil;
    auto loop=[&](int lead,auto step,auto draw,SCNScene *scene,SCNNode *figure,std::function<double(V)> ground){
        for(int i=0;i<lead+t.ticks;i++)@autoreleasepool{step(i);if(i>=lead&&(i-lead)%beat==0){double from=CACurrentMediaTime();draw();drawing+=CACurrentMediaTime()-from;drawings++;each(i-lead,scene,figure,ground);}}
    };
    if(!t.event){
        match.reset(game,false);game.phase=Game::Drive;
        loop(516,[&](int i){if(i==516)game.eject(true);match.step(game,0,false);},[&]{syncScene(game);},roofScene,actor,[](V){return 0.;});
    }else if(t.event==20||t.event==21){
        bool sling=t.event==21;hill.press();if(sling){for(int i=0;i<100;i++)hill.step(0,0);hill.launch();}
        loop(0,[&](int){hill.step(sling?0:sin(-hill.time),0);},[&]{syncHill();},valley,hero,[sling](V p){return sling?Canyon::ground(p.x,p.z,true):Canyon::floor(p.x,p.z);});
    }else if(t.event==23)
        loop(400,[&](int i){if(i==1)tow.jump();if(i==400)tow.spill(true);tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));},[&]{syncTow();},avenue,skater,[](V p){return Route::height(p);});
    else if(t.event==26){
        roundGolf.phase=Golf::Drive;
        loop(500,[&](int i){if(i==500)roundGolf.bail();roundGolf.step(.3*sin(i*.01),1);},[&]{Links::sync();},Links::scene,Links::driver,[](V p){return Golf::height(p);});
    }else{
        matchCars.phase=Bumper::Driving;matchCars.rider.stature=life.performer().stature();
        auto &c=matchCars.cars;c[0].p={-3,0,9};c[1].p={-12,0,-12};c[2].p={12,0,-12};c[3].p={-12,0,12};
        loop(130,[&](int i){if(i==130)matchCars.bail();matchCars.step(0,1);},[&]{syncArena();},arena,ejected,
            [](V p){return std::max(std::abs(p.x),std::abs(p.z))<Bumper::edge?0.:-99.;});
    }
}
struct Skin {std::vector<F3> p;};
static Skin drawn(SCNNode *n){
    auto src=[n.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;auto bytes=(const char*)src.data.bytes+src.dataOffset;Skin s;s.p.reserve(src.vectorCount);
    for(NSInteger i=0;i<src.vectorCount;i++){auto f=(const float*)(bytes+i*src.dataStride);s.p.push_back(simd_mul(n.simdWorldTransform,simd_make_float4(f[0],f[1],f[2],1)).xyz);}
    return s;
}
static std::vector<Contact::Cast> bodies(){
    std::vector<Contact::Cast> all;for(auto &c:Contact::crowd())if(strcmp(c.why,"wide-runner")&&strcmp(c.why,"wide-boxer"))all.push_back(c);return all;
}
// The rucksack as a box in bind space, trimmed to the bulk of its vertices.
struct Box {F3 lo={9,9,9},hi={-9,-9,-9};};
static Box packBox(const std::vector<uint8_t> &part){
    Box b;if(look!=1)return b;auto v=(const float*)ownBody[1].data.bytes;std::vector<float> axis[3];
    for(size_t i=0;i<part.size();i++)if(part[i]==Contact::Pack)for(int k=0;k<3;k++)axis[k].push_back(v[13*i+k]);
    for(int k=0;k<3;k++){std::sort(axis[k].begin(),axis[k].end());size_t n=axis[k].size();b.lo[k]=axis[k][n/25];b.hi[k]=axis[k][n-1-n/25];}
    return b;
}
// --contact grip: every handle, every build. How close the drawn hands lie to it, how far round it they go and how deep in.
static int grips(Play *view,bool shots,const char *only,int who){
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/grip" withIntermediateDirectories:YES attributes:nil error:nil];
    view.scene=nil;motion.enabled=true;bool good=true;auto space=[SCNNode node];
    for(auto &c:bodies()){
        if(shots&&c.id!=who)continue;
        life.cast=c.id;wardrobe();
        for(int kind=0;kind<4;kind++){
            static const char *names[]={"cart","dodgem","golf","tow"};if(only&&strcmp(only,names[kind]))continue;
            double away[2]={},deep=0;int wrap[2]={360,360},n=0;
            auto look_=[&](SCNScene *scene,SCNNode *figure,int i,bool photo){
                auto part=Contact::parts(look);auto mesh=(const float*)(independent(look)?ownBody[look].data:sourceData).bytes;
                auto s=drawn(figure);auto back=simd_inverse(figure.simdWorldTransform);
                for(int h=0;h<2;h++){
                    auto k=clasped[h];double near=9;bool ring[24]={};
                    if(kind==0){k.frame=simd_quaternion(0.f,F3{0,1,0});k.at=point(game.cart)+F3{0,1.022f,.596f};}
                    for(size_t v=0;v<s.p.size();v++){
                        auto ids=(const unsigned char*)(mesh+13*v+8);int best=0;for(int j=1;j<4;j++)if(mesh[13*v+9+j]>mesh[13*v+9+best])best=j;
                        if(ids[best]!=15+8*h)continue;
                        F3 q=simd_act(simd_conjugate(k.frame),simd_mul(back,simd_make_float4(s.p[v],1)).xyz-k.at);
                        if(kind&&std::abs(q.x)>.09f)continue;
                        if(k.bend>0)q-=k.inward*(q.x*q.x*.5f*k.bend);
                        double r=std::hypot(q.y,q.z)-k.radius;near=std::min(near,r);deep=std::max(deep,-r);
                        if(r<.012)ring[int((std::atan2(q.y,q.z)/M_PI+1)*12)%24]=true;
                    }
                    away[h]=std::max(away[h],near);wrap[h]=std::min(wrap[h],15*int(std::count(ring,ring+24,true)));
                    if(photo&&!h){
                        F3 at=simd_mul(figure.simdWorldTransform,simd_make_float4(kind?(clasped[0].at+clasped[1].at)*.5f:k.at,1)).xyz;
                        printf("camera on %s at tick %d: %.4f %.4f %.4f\n",names[kind],i,at.x,at.y,at.z);
                        space.position=xyz({at.x,at.y,at.z});space.simdOrientation=figure.simdWorldOrientation;
                        for(int side=0;side<2;side++)Contact::photograph(scene,space,{names[kind],side?V{-.55,.35,-.75}:V{.75,.65,.25},{0,0,0},36},[NSString stringWithFormat:@".build/grip/%s-%s-%d.jpg",names[kind],c.why,side]);
                    }
                }
                n++;
            };
            if(kind==0){match.reset(game,false);game.phase=Game::Drive;for(int i=0;i<500;i++)@autoreleasepool{match.step(game,0,i>400);if(i%10||i<30)continue;syncScene(game);look_(roofScene,actor,i,shots&&i==300);}}
            if(kind==1){[view selectEvent:22];view.scene=nil;matchCars.phase=Bumper::Driving;for(int i=0;i<300;i++)@autoreleasepool{matchCars.step(0,1);if(i%10)continue;syncArena();look_(arena,drivers[0],i,shots&&i==60);}}
            if(kind==2){[view selectEvent:26];view.scene=nil;roundGolf.phase=Golf::Drive;for(int i=0;i<500;i++)@autoreleasepool{roundGolf.step(std::sin(i*.013),1);if(i%10||i<20)continue;Links::sync();if(Buggy::brow(roundGolf)>0)continue;look_(Links::scene,Links::driver,i,shots&&i==490);}}
            if(kind==3){[view selectEvent:23];view.scene=nil;for(int i=0;i<400;i++)@autoreleasepool{if(i==1)tow.jump();tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));if(tow.phase>Tow::Ride)break;if(i%10)continue;syncTow();look_(avenue,skater,i,shots&&i==200);}}
            bool ok=std::max(away[0],away[1])<.004&&std::min(wrap[0],wrap[1])>=180&&deep<.008;good&=ok;
            printf("%-7s %-12s %3d poses | hands off by %.1f and %.1f cm at worst | round %d and %d degrees | %.1f cm in%s\n",names[kind],c.why,n,away[0]*100,away[1]*100,wrap[0],wrap[1],deep*100,ok?"":"  <--");fflush(stdout);
        }
    }
    return good?0:1;
}
// piece k0 of n0: every nth pairing of body and take, so several processes can share the work.
static bool trace=false,hikers=false;static int moment=-1;   // moment: photograph this tick, with the camera on the physics so that two builds can be compared
static int run(Play *view,bool shots,const char *only,int who,int k0=0,int n0=1){
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/fall" withIntermediateDirectories:YES attributes:nil error:nil];
    view.scene=nil;motion.enabled=true;auto crew=bodies();auto space=[SCNNode node];int total=0,frames=0,turn=-1;double worst=0;
    if(shots){auto pick=std::find_if(crew.begin(),crew.end(),[&](auto &c){return c.id==who;});Contact::Cast one=pick==crew.end()?Contact::Cast{who,"chosen"}:*pick;crew={one};}
    else if(who>=0)crew.erase(std::remove_if(crew.begin(),crew.end(),[&](auto &c){return c.id!=who;}),crew.end());
    for(auto &c:crew){
        life.cast=c.id;wardrobe();const float size=life.performer().stature();Contact::bodySize=size;if(hikers&&look!=1)continue;
        auto part=Contact::parts(look);const Box box=packBox(part);
        if(look==1&&!shots)printf("rucksack %.3f..%.3f  %.3f..%.3f  %.3f..%.3f\n",box.lo.x,box.hi.x,box.lo.y,box.hi.y,box.lo.z,box.hi.z);
        for(auto &t:takes){
            if(only&&strcmp(only,t.name))continue;
            if(!shots&&++turn%n0!=k0)continue;
            double deep[Contact::PartCount]={},self=0,stretch=0;double nape=0;int bad=0,crossed=0,nodded=0,last=-1,n=0;
            play(view,t,[&](int i,SCNScene *scene,SCNNode *figure,const std::function<double(V)> &ground){
                if(shots){
                    if(moment>=0?i!=moment:std::find(std::begin(t.shown),std::end(t.shown),i)==std::end(t.shown))return;
                    auto s=drawn(figure);F3 mid={};for(auto &p:s.p)mid+=p;mid/=float(s.p.size());
                    if(moment>=0){V hip=t.event==0?game.body[0]:t.event==26?roundGolf.man.body[0]:t.event==22?matchCars.rider.body[0]:t.event==23?V{}:hill.man.body[0];mid=t.event==23?simd_mul(figure.simdWorldTransform,simd_make_float4(point(tow.man.body[0]),1)).xyz:point(hip);}
                    space.position=xyz({mid.x,mid.y,mid.z});
                    double floor=ground({mid.x,mid.y,mid.z}),low=floor>-50?std::max(.25,floor+.35-mid.y):.25;
                    for(int side=0;side<3;side++){double a=side*2*M_PI/3+.5;
                        Contact::photograph(scene,space,{t.name,{2.3*sin(a),low,2.3*cos(a)},{0,0,0},46},[NSString stringWithFormat:@".build/fall/%s-%d-%03d-%d.jpg",t.name,who,i,side]);}
                    return;
                }
                if(i%2)return;
                auto s=drawn(figure);double now=0,inside=0,skull=0;int where=-1;F3 spot={};
                simd_float4x4 toWorld=figure.simdWorldTransform;auto &lead=leadOf(figure);auto q=simd_conjugate(lead.chest);   // other people may have used the rig since
                auto back=simd_inverse(toWorld);
                for(size_t k=0;k<s.p.size();k++){
                    F3 p=s.p[k];double d=ground({p.x,p.y,p.z})-p.y;
                    if(d<1){deep[part[k]]=std::max(deep[part[k]],d);now=std::max(now,d);}
                    if(look==1&&(part[k]==Contact::Arms||part[k]==Contact::Head)){
                        F3 b=simd_act(q,simd_mul(back,simd_make_float4(p,1)).xyz-lead.chestAt)/size;
                        float in=std::min({b.x-box.lo.x,box.hi.x-b.x,b.y-box.lo.y,box.hi.y-b.y,b.z-box.lo.z,box.hi.z-b.z});
                        if(part[k]==Contact::Arms&&in>inside){where=int(k);spot=b;}
                        (part[k]==Contact::Head?skull:inside)=std::max(part[k]==Contact::Head?skull:inside,double(in));
                    }
                }
                for(int a:{1,2,5,6,13,14,21,22}){
                    auto at=[&](int j){return lead.joints[j];};
                    const double pulled=simd_distance(at(a),at(a+1))/(simd_distance(restPos[a],restPos[a+1])*size);
                    if(trace&&pulled>1.01)printf("  tick %d bone %d stretched %.3f\n",i,a,pulled);
                    stretch=std::max(stretch,pulled);
                }
                if(trace&&inside>.02){auto ids=(const unsigned char*)ownBody[1].data.bytes+52*size_t(where)+32;auto w=(const float*)(ids+4);int best=0;for(int j=1;j<4;j++)if(w[j]>w[best])best=j;
                    printf("  tick %d bone %d %.1f cm in at %.3f %.3f %.3f, astray %.2f\n",i,ids[best],inside*100,spot.x,spot.y,spot.z,[&]{float a=0;for(auto &o:lead.momentum.off)a+=Momentum::angle(o);return a;}());}
                n++;bad+=now>.01;if(now>.01)last=i;crossed+=inside>.02;self=std::max(self,inside);nape=std::max(nape,skull);nodded+=skull>.02;
            });
            if(shots)continue;
            printf("%-7s %-12s %3d/%3d over 1 cm (last %d) |",t.name,c.why,bad,n,last);
            for(int k=0;k<Contact::PartCount;k++)printf(" %s %.1f",Contact::partNames[k],std::max(0.,deep[k])*100);
            if(look==1)printf(" | in the rucksack: arms %d, %.1f cm, head %d, %.1f cm",crossed,self*100,nodded,nape*100);
            printf(" | stretch %.3f\n",stretch);fflush(stdout);
            total+=bad;frames+=n;for(double d:deep)worst=std::max(worst,d);
        }
    }
    if(!shots)printf("scene sync %.2f ms per frame over %d frames (offline CPU time, not a frame rate)\n",drawing*1000/std::max(1,drawings),drawings);
    if(!shots)printf("TOTAL fall: %d of %d frames deeper than 1 cm, worst %.1f cm\n",total,frames,worst*100);
    return shots||worst<.02?0:1;
}
// --contact folk [street|yard|golf]: the same ruler for bystanders, from the knock until they are on their feet again.
static int folkRun(Play *view,const char *only,int k0,int n0){
    view.scene=nil;motion.enabled=true;life.salt=721;life.cast=0;wardrobe();int turn=-1,total=0,frames=0;double worst=0;
    static const char *places[]={"street","yard","golf"};static constexpr int crowds[]={4,int(Yard::crowd),int(Golf::crowd)};
    for(int place=0;place<3;place++)for(int who=0;who<crowds[place];who++)for(int way=0;way<4;way++){
        if(only&&strcmp(only,places[place]))continue;
        if(++turn%n0!=k0)continue;
        [view selectEvent:place==0?23:place==1?21:26];view.scene=nil;if(place==2)roundGolf.phase=Golf::Drive;
        // Across, along either way, or hard and low, all in the place's own axes.
        const V blow=way==0?V{2.5,1,0}:way==1?V{0,.6,3}:way==2?V{0,.6,-3}:V{4.5,.3,0};
        double lying=0,rising=0,sharp=0;int bad=0,n=0;Contact::Snap s;
        for(int i=0;i<960;i++)@autoreleasepool{
            People::Walker *w=place==0?(People::Walker*)&tow.kerb.people[who]:place==1?(People::Walker*)&hill.yard.people[who]:(People::Walker*)&roundGolf.people[who];
            if(i==60){if(place==0)tow.kerb.topple(who,true);else if(place==1)hill.yard.topple(hill.yard.people[who],true);else People::release(*w,true);for(auto &p:w->prev)p=p-blow*dt;}
            SCNNode *figure;std::function<double(V)> ground;V at=w->p;
            if(place==0){
                tow.time+=dt;tow.stepKerb();Route r(tow.kerb.people[who].s);V kept=tow.board;tow.board=w->p+r.right*-3;syncTow();tow.board=kept;figure=folk[who];ground=[](V p){return Route::height(p);};
            }else if(place==1){
                hill.step(0,0);V kept=hill.man.body[0];hill.man.body[0]=at+V{3,1,0};syncHill();hill.man.body[0]=kept;figure=locals[who];ground=[](V p){return Yard::ground(p.x,p.z);};
            }else{
                roundGolf.step(0,0);V kept=roundGolf.pos;roundGolf.pos=at+V{4,0,0};Links::sync();roundGolf.pos=kept;figure=Links::keepers[who];ground=[](V p){return Golf::height(p);};
            }
            const bool down=w->state==People::Walker::Down,up=w->state==People::Walker::Rise;if(i<58)continue;if(i>70&&!down&&!up)break;
            s.take(figure,i);if(i%2||!(down||up))continue;
            double deep=0;for(auto &p:drawn(figure).p){V q{p.x,p.y,p.z};const double d=ground(q)-p.y;if(d<1)deep=std::max(deep,d);}
            n++;bad+=deep>.01;(down?lying:rising)=std::max(down?lying:rising,deep);
        }
        for(auto &q:s.steps)sharp=std::max(sharp,q.size);
        printf("%-6s %d way %d %3d/%3d over 1 cm | lying %.1f cm, getting up %.1f cm | worst speed change %.1f cm\n",places[place],who,way,bad,n,lying*100,rising*100,sharp);fflush(stdout);
        total+=bad;frames+=n;worst=std::max({worst,lying,rising});
    }
    printf("TOTAL folk: %d of %d frames deeper than 1 cm, worst %.1f cm\n",total,frames,worst*100);
    return worst<.05?0:1;
}
}

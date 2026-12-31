// --contact: how far each performer's drawn skin goes into the cart, the dodgem and the lid,
// tick by tick, plus close-ups from fixed cameras. Offline only; nothing here runs in play.
#include <functional>
namespace Contact {
enum Part {Head,Torso,Pack,Arms,Legs,Feet,PartCount};
static const char *partNames[]={"head","torso","pack","arms","legs","feet"};
struct Reading {double deep[PartCount]={};int bad=0,frames=0;double stretch=0;const char *where[PartCount]={};
    void add(Part p,double d,const char *what){if(d>deep[p]){deep[p]=d;where[p]=what;}}
    double worst()const{return *std::max_element(deep,deep+PartCount);}
};
// Dominant bone decides the part; Kit's rucksack is whatever the spine carries well behind the back.
static std::vector<uint8_t> parts(int style){
    NSData *mesh=independent(style)?ownBody[style].data:sourceData;
    std::vector<uint8_t> out(mesh.length/52);auto v=(const float*)mesh.bytes;
    for(auto &p:out){
        auto ids=(const unsigned char*)(v+8);int best=0;for(int j=1;j<4;j++)if(v[9+j]>v[9+best])best=j;
        int b=ids[best];
        p=b>=16&&b<=19?Head:b==3||b==4||b==7||b==8?Feet:b>=1&&b<=8?Legs:(b>=13&&b<=15)||(b>=21&&b<=23)?Arms:Torso;
        if(style==1&&(p==Torso||p==Head)&&inSack(v))p=Pack;
        v+=13;
    }
    return out;
}
static double bodySize=1;
static void carSolid(Part part,V p,Reading &r){
    r.add(part,Dodgem::buried(p),"shell");
    auto &s=Dodgem::seats[0];
    // Upholstery is meant to give 2 cm under the seat; only what goes past that counts.
    if(std::abs(p.x)<.30&&p.y<s.top&&p.y>Dodgem::floorY&&p.z>s.hip-.24&&p.z<s.back)r.add(part,std::min(s.top-.02-p.y,p.z-(s.hip-.24)),"cushion");
    double face=s.back+(p.y-.76)*std::tan(Dodgem::recline);
    if(std::abs(p.x)<.28&&p.y>.50&&p.y<1.02&&p.z>face)r.add(part,std::min(p.z-face,1.02-p.y),"seat back");
}
using Solid=std::function<void(Part,V,Reading&)>;
static void scan(SCNNode *body,SCNNode *space,const std::vector<uint8_t> &part,const Solid &solid,Reading &total){
    auto src=[body.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
    auto bytes=(const char*)src.data.bytes+src.dataOffset;
    simd_float4x4 m=space?simd_mul(simd_inverse(space.simdWorldTransform),body.simdWorldTransform):body.simdWorldTransform;
    Reading now;
    for(NSInteger i=0;i<src.vectorCount;i++){
        auto f=(const float*)(bytes+i*src.dataStride);
        simd_float4 p=simd_mul(m,simd_make_float4(f[0],f[1],f[2],1));
        solid(Part(part[i]),{p.x,p.y,p.z},now);
    }
    for(int k=0;k<PartCount;k++)total.add(Part(k),now.deep[k],now.where[k]);
    total.frames++;total.bad+=now.worst()>.01;
    // Bone targets further apart than the bones: the skin tears or thins at the joint.
    for(int a:{1,2,5,6,13,14,21,22}){
        auto at=[&](int j){return rig[j].simdPosition+simd_act(rig[j].simdOrientation,restPos[j]*bodySize);};
        total.stretch=std::max(total.stretch,double(simd_distance(at(a),at(a+1))/(simd_distance(restPos[a],restPos[a+1])*bodySize)));
    }
}
// Wire basket, lower rack, push bar and roof, in cart space. Figures read off Cart.mesh.
static void cartSolid(Part part,V p,Reading &r){
    double gate=.415+(p.y-.494)*.2;
    double side=.265+(p.y-.494)*.08-std::abs(p.x);
    if(p.y>.49&&p.y<.93&&p.z<gate&&p.z>-.5&&side>0)r.add(part,std::min({gate-p.z,.93-p.y,p.y-.49,side}),"basket");
    if(p.y<.231&&p.y>.19&&p.z<.41&&p.z>-.35&&std::abs(p.x)<.24)r.add(part,std::min(.231-p.y,.41-p.z),"rack");
    if(part!=Arms&&std::abs(p.y-1.012)<.03&&std::abs(p.x)<.3&&p.z<.585&&p.z>.2)r.add(part,.585-p.z,"bar");
    for(double z:{-.456,.4})r.add(part,std::min(.0235-std::abs(std::abs(p.x)-.267),.062-std::hypot(p.y-.056,p.z-z)),"caster");
    if(p.y<0)r.add(part,-p.y,"roof");
}
static void lidSolid(Part part,V p,Reading &r){
    double q=std::hypot(p.x,p.z);if(q>.47)return;
    double top=Tow::lidTop(q);
    if(p.y<top&&p.y>-.1)r.add(part,top-p.y,"lid");
}
static void golfSolid(Part part,V p,Reading &r){
    Buggy::solids(p,[&](double d,const char *what){r.add(part,d,what);});
    if(part!=Arms)r.add(part,Buggy::rimDepth(p),"wheel");
}
// How suddenly the drawn skin changes speed, tick by tick: a snapped joint shows up as one large step.
struct Snap {
    std::vector<F3> a,b;struct Step {double size;int tick,bone;bool operator<(const Step &o)const{return size<o.size;}};std::vector<Step> steps;
    // The joint that carries a vertex, on whichever scan has this many.
    static int bone(size_t i,size_t count){
        NSData *mesh=count==sourceData.length/52?sourceData:nil;for(auto &b:ownBody)if(!mesh&&b.data.length/52==count)mesh=b.data;if(!mesh)return -1;
        auto v=(const float*)mesh.bytes+13*i;auto ids=(const unsigned char*)(v+8);int best=0;for(int j=1;j<4;j++)if(v[9+j]>v[9+best])best=j;return ids[best];
    }
    void take(SCNNode *body,int tick){
        auto src=[body.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;if(!src||body.hidden)return;
        auto bytes=(const char*)src.data.bytes+src.dataOffset;std::vector<F3> now;now.reserve(src.vectorCount/7+1);
        for(NSInteger i=0;i<src.vectorCount;i+=7){auto f=(const float*)(bytes+i*src.dataStride);now.push_back(simd_mul(body.simdWorldTransform,simd_make_float4(f[0],f[1],f[2],1)).xyz);}
        if(a.size()==now.size()&&b.size()==now.size()){
            float most=0;size_t at=0;for(size_t i=0;i<now.size();i++){float d=simd_length(now[i]-2*b[i]+a[i]);if(d>most){most=d;at=i;}}
            steps.push_back({most*100,tick,bone(at*7,src.vectorCount)});
        }
        a.swap(b);b.swap(now);
    }
    void tell(const char *what){
        std::sort(steps.begin(),steps.end(),[](auto &a,auto &b){return b<a;});size_t n=steps.size();if(!n){printf("%-10s nothing drawn\n",what);return;}
        printf("%-10s %4zu ticks | speed change per tick, cm: worst %5.1f at %d (joint %d), then %.1f at %d (%d), %.1f at %d (%d) | 1 in 100 over %.1f | median %.2f\n",what,n,
            steps[0].size,steps[0].tick,steps[0].bone,steps[1].size,steps[1].tick,steps[1].bone,steps[2].size,steps[2].tick,steps[2].bone,steps[n/100].size,steps[n/2].size);fflush(stdout);
    }
};
static int jumps(Play *view,const char *only){
    view.scene=nil;motion.enabled=true;life.salt=721;wardrobe();
    auto want=[&](const char *m){return !only||!strcmp(only,m);};
    auto pool=[](int n,auto f){for(int i=0;i<n;i++)@autoreleasepool{if(!f(i))break;}};
    if(want("bail")||want("ride"))for(bool ride:{false,true})if(want(ride?"ride":"bail")){
        Snap s;match.reset(game,false);game.phase=Game::Drive;
        pool(ride?720:1000,[&](int i){if(ride&&i==220)game.mount();if(!ride&&i==516)game.eject(true);match.step(game,ride?0:i>120&&i<400?.5*sin(i*.05):0,ride&&i>=360);syncScene(game);s.take(actor,i);return true;});
        s.tell(ride?"ride":"bail");
    }
    for(bool sling:{false,true})if(want(sling?"sling":"hill")){
        [view selectEvent:sling?21:20];view.scene=nil;Snap s;hill.press();if(sling){for(int i=0;i<100;i++)hill.step(0,0);hill.launch();}
        pool(1100,[&](int i){hill.step(sling?0:sin(-hill.time),0);if(hill.state!=Canyon::Flying)return false;syncHill();s.take(hero,i);return true;});
        s.tell(sling?"sling":"hill");
    }
    if(want("spill")){
        [view selectEvent:23];view.scene=nil;Snap s;
        pool(900,[&](int i){if(i==1)tow.jump();if(i==400)tow.spill(true);tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));syncTow();s.take(skater,i);return tow.phase!=Tow::Done;});
        s.tell("spill");
    }
    if(want("golf")){
        [view selectEvent:26];view.scene=nil;roundGolf.phase=Golf::Drive;Snap s;
        pool(1100,[&](int i){if(i==500)roundGolf.bail();roundGolf.step(.3*sin(i*.01),1);Links::sync();s.take(Links::driver,i);return roundGolf.phase!=Golf::Done;});
        s.tell("golf");
    }
    if(want("dodgem")){
        [view selectEvent:22];view.scene=nil;matchCars.phase=Bumper::Driving;Snap s;
        pool(700,[&](int i){if(i==400)matchCars.bail();matchCars.step(0,1);syncArena();s.take(matchCars.bailed?ejected:drivers[0],i);return true;});
        s.tell("dodgem");
    }
    for(int who=0;who<4;who++)if(want("street")){
        // Two seconds on the beat, then knocked down, up again and on.
        [view selectEvent:23];view.scene=nil;Snap s;auto &w=tow.kerb.people[who];int up=0;
        pool(1700,[&](int i){
            if(i==240){Route r(w.s);w.v=r.right*(w.x>0?-2.5:2.5)+V{0,1,0};tow.kerb.topple(who,true);}
            tow.time+=dt;tow.stepKerb();up+=w.state==Kerb::Walker::Rise;
            Route r(w.s);V kept=tow.board;tow.board=w.p+r.right*-3;syncTow();tow.board=kept;s.take(folk[who],i);return true;});
        char name[16];snprintf(name,16,"street %d",who);s.tell(name);
    }
    if(want("walk"))for(bool home:{false,true}){
        life.home=home;[view enterTown];view.scene=nil;district=District{};if(home)district.enter(true);else district.distance=62;Snap s;
        pool(840,[&](int i){int leg=i/120;static constexpr double way[][2]={{0,0},{0,1},{1,0},{0,-1},{-1,0},{0,0},{0,1}};
            district.step(way[leg][0],way[leg][1],dt);syncTown();s.take(resident,i);return true;});
        s.tell(home?"walk":"run");
    }
    if(want("chair")){
        // From standing about to the pouf and back, then to the railing.
        life.home=true;[view enterTown];view.scene=nil;district=District{};district.enter(true);district.roomX=-.9;district.roomZ=1.2;Snap s;
        pool(1500,[&](int i){if(i==400)district.seated=true;if(i==900)district.seated=false;district.step(0,0,dt);syncTown();s.take(resident,i);return true;});
        s.tell("chair");
    }
    return 0;
}
struct Cast {int id;const char *why;};
static std::vector<Cast> crowd(){
    life.salt=0xC1A1D;
    std::vector<Cast> all{{0,"Max"},{1,"Kit"},{2,"Sam"},{3,"Vic"}};
    int wide[4]={4,4,4,4},low=4,high=4;double most[4]={-9,-9,-9,-9};
    for(int c=4;c<400;c++){
        auto p=Claims::Performer::make(c,life.salt);
        if(p.girth>most[p.base]){most[p.base]=p.girth;wide[p.base]=c;}
        if(p.height<Claims::Performer::make(low,life.salt).height)low=c;
        if(p.height>Claims::Performer::make(high,life.salt).height)high=c;
    }
    static const char *names[]={"wide-runner","wide-hiker","wide-boxer","wide-fisher"};
    for(int b=0;b<4;b++)all.push_back({wide[b],names[b]});
    all.push_back({low,"shortest"});all.push_back({high,"tallest"});
    return all;
}
// The braking pose as drawn: how straight the dragged leg is, how high the braced foot sits, and how far the dragged
// shoe is still pointing its toe down once the brake is on.
struct Hang {
    double knee=0,left=0,spare=0,hip=0,peel=0,high=0,caught=0,hover=0;int frames=0;
    static F3 at(int j){return rig[j].simdPosition+simd_act(rig[j].simdOrientation,restPos[j]*bodySize);}
    void take(const Game &g,int since){
        const F3 heel=at(7),ball=at(8);
        if(since>=0&&since<=36){
            // Slope of the shoe against its slope on level ground.
            static const float flat=[]{F3 d=restPos[8]-restPos[7];return std::atan2(-d.y,std::hypot(d.x,d.z));}();
            const F3 d=ball-heel;if(since>=6)peel=std::max(peel,double(std::atan2(-d.y,std::hypot(d.x,d.z))-flat));
            // At the press the foot is wherever the stride had it; what counts is how far up it still is 0.05 s later.
            (since<6?caught:high)=std::max(since<6?caught:high,double(heel.y)-.145*bodySize);
        }
        if(g.hang()<.98)return;
        const F3 thigh=simd_normalize(at(5)-at(6)),shin=simd_normalize(heel-at(6));
        knee+=std::acos(std::clamp(simd_dot(thigh,shin),-1.f,1.f))*180/M_PI;left+=at(3).y-g.cart.y;hip+=at(0).y;
        for(int a:{13,21})spare=std::max(spare,double(simd_distance(at(a),at(a+2))/((simd_distance(restPos[a],restPos[a+1])+simd_distance(restPos[a+1],restPos[a+2]))*bodySize)));
        frames++;
    }
    void tell(const char *mode)const{
        if(frames)printf("            %s: dragged knee %.0f degrees, braced ankle %.1f cm up, hips %.1f cm, arms %.3f of full length, dragged shoe %.1f cm off the roof at most",mode,knee/frames,left*100/frames,hip*100/frames,spare,hover*100);
        if(caught>0)printf("; first 0.3 s: shoe toe-down %.0f degrees at most, ankle caught %.1f cm up in mid-stride, %.1f cm after 0.05 s",peel*180/M_PI,caught*100,high*100);
        printf("\n");
    }
};
struct Shot {const char *tag;V eye,at;double fov;};
static void photograph(SCNScene *scene,SCNNode *space,const Shot &shot,NSString *file){
    static SCNRenderer *r=[SCNRenderer rendererWithDevice:nil options:nil];
    static SCNNode *lens=nil;if(!lens){lens=[SCNNode node];lens.camera=showLens();lens.camera.zNear=.02;lens.camera.zFar=175;}
    [lens removeFromParentNode];[scene.rootNode addChildNode:lens];
    auto at=[&](V p){auto q=simd_mul(space.simdWorldTransform,simd_make_float4(float(p.x),float(p.y),float(p.z),1));return SCNVector3Make(q.x,q.y,q.z);};
    lens.position=at(shot.eye);lens.camera.fieldOfView=shot.fov;
    [lens lookAt:at(shot.at) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    r.scene=scene;r.pointOfView=lens;[SCNTransaction flush];
    (void)[r snapshotAtTime:0 withSize:CGSizeMake(480,480) antialiasingMode:SCNAntialiasingModeMultisampling4X];
    auto image=[r snapshotAtTime:0 withSize:CGSizeMake(480,480) antialiasingMode:SCNAntialiasingModeMultisampling4X];
    auto rep=[NSBitmapImageRep imageRepWithData:image.TIFFRepresentation];
    if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.93}]writeToFile:file atomically:YES])abort();
}
// Moments where a body changes hands, from cameras that do not move between builds. One per run: dodgem, golf, kick, lid or roof.
static int handover(Play *view,const char *only,int cast){
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/handover" withIntermediateDirectories:YES attributes:nil error:nil];
    view.scene=nil;motion.enabled=true;life.salt=721;life.cast=cast;wardrobe();auto space=[SCNNode node];
    auto save=[&](SCNScene *scene,const Shot &s,int at){photograph(scene,space,s,[NSString stringWithFormat:@".build/handover/%s-%02d.jpg",s.tag,at]);};
    auto among=[](int i,std::initializer_list<int> all){return std::find(all.begin(),all.end(),i)!=all.end();};
    if(!strcmp(only,"dodgem")){
        [view selectEvent:22];view.scene=nil;matchCars.phase=Bumper::Driving;matchCars.rider.stature=life.performer().stature();auto &c=matchCars.cars;double deep=0;int bad=0;c[0].p={-3,0,3};c[1].p={-12,0,-12};c[2].p={12,0,-12};c[3].p={-12,0,12};
        matchCars.bail();
        for(int i=0;i<=50;i++)@autoreleasepool{
            if(i)matchCars.step(0,0);syncArena();space.position=xyz(c[0].p);
            Reading r;scan(ejected,dodgems[0],parts(look),[](Part p,V q,Reading &r){r.add(p,Dodgem::buried(q),"shell");},r);deep=std::max(deep,r.worst());bad+=r.bad;
            if(among(i,{1,18,34,48}))save(arena,{"dodgem",{-3.3,1.7,-1.2},{0,1.05,-.1},40},i);
        }
        printf("dodgem: body deeper than 1 cm in the shell for %d of 51 ticks, worst %.1f cm\n",bad,deep*100);
    }
    if(!strcmp(only,"golf")){
        [view selectEvent:26];view.scene=nil;roundGolf.phase=Golf::Drive;
        for(int i=0;i<=190;i++)@autoreleasepool{
            if(i==150)roundGolf.bail();
            roundGolf.step(0,1);Links::sync();space.simdTransform=Links::car.simdTransform;
            if(among(i-150,{0,2,10,26}))save(Links::scene,{"golf",{-3.4,1.9,-2.4},{-.6,1.2,-.1},40},i-150);
        }
    }
    if(!strcmp(only,"kick")){
        match.reset(game,false);game.phase=Game::Drive;
        for(int i=0;i<=242;i++)@autoreleasepool{
            match.step(game,0,false);if(i<230)continue;syncScene(game);space.position=xyz(game.cart);
            if(among(i,{234,237,238,241}))save(roofScene,{"kick",{1.5,.55,2.3},{.1,.25,1.5},26},i);
        }
    }
    if(!strcmp(only,"roof")){
        // Shoes, wheels and a fallen body from just above the roof: pushing, the first beats of the brake, the full hang, and after a bail.
        for(bool bail:{false,true}){
            match.reset(game,true);game.phase=match.rival.phase=Game::Drive;Dark::shoot();   // CLAIMS_HOUR=1 for the shade by night
            for(int i=0;i<=(bail?900:360);i++)@autoreleasepool{
                if(bail&&i==440)game.eject(true);
                match.step(game,0,!bail&&i>=300);
                const bool near=!bail&&among(i,{270,300,304,308,316,360}),lying=bail&&among(i,{640,900});if(!near&&!lying)continue;
                syncScene(game);
                // Contact shade belongs on the roof. Any higher and it draws a line across soles and wheels.
                for(auto &lane:shadows)for(auto n:lane)assert(n.position.y<.025);
                if(near){space.position=xyz(game.cart);save(roofScene,{"roof",{-1.9,.22,.75},{0,.22,.62},30},i);save(roofScene,{"roof-back",{.55,.5,2.4},{.05,.12,.6},26},i);}
                if(near&&i==270){space.position=xyz(match.rival.cart);save(roofScene,{"roof-rival",{-1.9,.22,.75},{0,.22,.62},30},i);}
                if(lying){V p=game.body[0];space.position=xyz({p.x,0,p.z});save(roofScene,{"roof-down",{-2.6,1.3,2.2},{0,.2,0},40},i);}
            }
        }
    }
    if(!strcmp(only,"lid")){
        [view selectEvent:23];view.scene=nil;
        for(int i=0;i<=240;i++)@autoreleasepool{
            if(i==1)tow.jump();
            if(i==200)tow.spill(true);
            tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));if(i<199)continue;
            syncTow();space.simdTransform=skater.simdTransform;
            if(among(i-200,{0,2,8,20}))save(avenue,{"lid",{-2.4,1.2,-1.6},{0,.8,0},40},i-200);
        }
    }
    return 0;
}
static void report(const char *mode,const Cast &c,const Reading &r){
    auto p=life.performer();
    printf("%-11s %-12s %3.0f cm girth %+.2f | %4d/%4d frames >1 cm |",mode,c.why,p.height*100,p.girth,r.bad,r.frames);
    for(int k=0;k<PartCount;k++)if(r.deep[k]>.0005)printf(" %s %.1f (%s)",partNames[k],r.deep[k]*100,r.where[k]);
    printf(" | bone stretch %.3f\n",r.stretch);fflush(stdout);
}
static double spent=0;static int poses=0;
template<class F> static void timed(F f){auto a=std::chrono::steady_clock::now();f();spent+=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count();poses++;}
// piece k of n: every nth performer from the kth, so several processes can share the work.
static int run(Play *view,bool shots,const char *only,int k0=0,int n0=1){
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/contact" withIntermediateDirectories:YES attributes:nil error:nil];
    auto all=crowd();
    view.scene=nil;   // a hidden view renders on its own queue and can deadlock with the offscreen renderer
    Reading sum[4];double loose=0,air=0;
    auto want=[&](const char *m){return !only||!strcmp(only,m);};
    int turnOf=-1;
    for(auto &c:all){
        if(++turnOf%n0!=k0)continue;
        life.cast=c.id;wardrobe();bodySize=life.performer().stature();
        auto part=parts(look);
        if(want("cart")){
            // push: run at full speed, weaving. skid: brake on foot. ride: hop on, coast, drag, step off.
            const char *takes[]={"cart-push","cart-skid","cart-ride"};
            for(int take=0;take<3;take++){
                Reading r;Hang pose;match.reset(game,false);game.phase=Game::Drive;
                for(int i=0;i<(take==2?720:take?500:516)&&game.phase==Game::Drive;i++)@autoreleasepool{
                    double steer=take||i<120?0:i%180<60?.6:i%180<120?-.6:0;
                    if(take==2&&i==220)game.mount();
                    match.step(game,steer,(take==1&&i>=300)||(take==2&&i>=360));
                    bool shot=shots&&((take==0&&(i==4||i==300||i==324))||(take==1&&i==345)||(take==2&&(i==300||i==450)));
                    if(i%2&&!shot)continue;
                    timed([&]{syncScene(game);});
                    scan(actor,cart,part,cartSolid,r);
                    if(take){pose.take(game,take==1?i-300:-1);if(game.hang()>.98){Reading none;double low=9;scan(actor,cart,part,[&](Part k,V p,Reading&){if(k==Feet)low=std::min(low,p.y);},none);pose.hover=std::max(pose.hover,low);}}
                    if(shot)for(auto &s:{Shot{"side",{-2.6,1.05,.75},{0,.82,.62},38},Shot{"rear",{-1.0,1.5,2.9},{0,.85,.5},36}})
                        photograph(roofScene,cart,s,[NSString stringWithFormat:@".build/contact/%s-%s-%d-%s.jpg",takes[take],c.why,i,s.tag]);
                }
                report(takes[take],c,r);if(take)pose.tell(takes[take]);
                for(int k=0;k<PartCount;k++)sum[0].add(Part(k),r.deep[k],r.where[k]);sum[0].bad+=r.bad;sum[0].frames+=r.frames;sum[0].stretch=std::max(sum[0].stretch,r.stretch);
            }
        }
        if(want("car")){
            [view selectEvent:22];view.scene=nil;matchCars.phase=Bumper::Driving;Reading r;
            for(int i=0;i<960;i++)@autoreleasepool{
                if(i==130||i==510)matchCars.boost();
                matchCars.step(i>175&&i<390?.48:0,i<240||i>390?1.:.35);
                // The same four knocks for everybody: from ahead, behind and either side.
                auto &mine=matchCars.cars[0];V nose=mine.nose(),flank={-nose.z,0,nose.x};int knock=i>=240&&i<480?(i-240)/60:-1;
                if(knock>=0&&(i-240)%60==0)Bumper::rock(mine,(knock<2?nose:flank)*(knock%2?10.:-10.));
                bool jolt=knock>=0&&(i-240)%60==12,shot=shots&&(i==60||jolt);
                if(i%2&&!shot)continue;
                if(matchCars.phase!=Bumper::Driving)break;
                timed([&]{syncArena();});
                scan(drivers[0],dodgems[0],part,carSolid,r);
                if(shot)for(auto &s:{Shot{"side",{-3.1,1.55,-.35},{0,.85,.12},36},Shot{"rear",{-1.3,2.1,2.9},{0,.75,.05},36},Shot{"top",{.5,3.4,-1.6},{0,.7,.05},32}})
                    photograph(arena,dodgems[0],s,[NSString stringWithFormat:@".build/contact/car-%s-%s-%s.jpg",c.why,i==60?"sit":knock==0?"ahead":knock==1?"behind":knock==2?"left":"right",s.tag]);
            }
            report("dodgem",c,r);
            for(int k=0;k<PartCount;k++)sum[1].add(Part(k),r.deep[k],r.where[k]);sum[1].bad+=r.bad;sum[1].frames+=r.frames;sum[1].stretch=std::max(sum[1].stretch,r.stretch);
        }
        if(want("lid")){
            [view selectEvent:23];view.scene=nil;Reading r;
            for(int i=0;i<=1920;i++)@autoreleasepool{
                if(i==1)tow.jump();
                for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance())tow.jump();
                double curve=Route(tow.station).bend*.5;
                tow.step(tow.station>30&&tow.station<60?1.:std::clamp(curve-tow.lateral()*.37,-1.,1.));
                if(i&&tow.phase!=Tow::Ride)break;
                bool shot=shots&&(i==180||i==510||i==844);
                if(i%2&&!shot)continue;
                timed([&]{syncTow();});
                scan(skater,boardNode,part,lidSolid,r);
                if(shot)for(auto &s:{Shot{"side",{-2.7,1.2,-.4},{0,.8,-.1},38},Shot{"feet",{-1.0,.55,.75},{0,.2,0},36}})
                    photograph(avenue,boardNode,s,[NSString stringWithFormat:@".build/contact/lid-%s-%d-%s.jpg",c.why,i,s.tag]);
            }
            report("lid",c,r);
            for(int k=0;k<PartCount;k++)sum[2].add(Part(k),r.deep[k],r.where[k]);sum[2].bad+=r.bad;sum[2].frames+=r.frames;sum[2].stretch=std::max(sum[2].stretch,r.stretch);
        }
        if(want("golf")){
            // One fixed drive: wait with a hand up, over the ramp and the creek, weave, then a knock from each side.
            [view selectEvent:26];view.scene=nil;roundGolf.phase=Golf::Count;Reading r;double slack=0,lift=0;
            for(int i=0;i<1500;i++)@autoreleasepool{
                int t=i-360;double steer=t<560?.16*std::sin(t*.012):std::sin(t*.013);
                if(t>=900&&(t-900)%60==0){V f=roundGolf.forward(),q=roundGolf.right();int k=(t-900)/60;if(k<4)roundGolf.vel=roundGolf.vel+(k<2?f:q)*(k%2?4.:-4.);}
                roundGolf.step(t<0?0:steer,t<0?0:1);
                if(roundGolf.phase!=Golf::Count&&roundGolf.phase!=Golf::Drive)break;
                bool shot=shots&&(i==200||i==420||t==480||t==700||t==912||t==1032);
                if(i%2&&!shot)continue;
                timed([&]{Links::sync();});
                scan(Links::driver,Links::car,part,golfSolid,r);
                // Palms: how far each drawn wrist is from where it should be to hold the rim.
                for(int k=0;k<2;k++)if(t>30||!k){
                    auto w=rig[15+8*k].simdPosition+simd_act(rig[15+8*k].simdOrientation,restPos[15+8*k]*bodySize);
                    slack=std::max(slack,-Buggy::rimDepth({w.x,w.y,w.z})-.078*bodySize);
                }
                lift=std::max(lift,roundGolf.sway.y);
                if(shot)for(auto &s:{Shot{"side",{-3.0,1.5,-.9},{-.1,1.0,-.1},36},Shot{"rear",{1.3,2.0,2.9},{-.1,1.0,-.1},36},Shot{"front",{-1.2,1.55,-3.1},{-.1,1.05,0},34}})
                    photograph(Links::scene,Links::car,s,[NSString stringWithFormat:@".build/contact/golf-%s-%d-%s.jpg",c.why,i,s.tag]);
            }
            report("golf",c,r);printf("            seat hip %.3f %.3f, hand off the rim by %.1f cm at worst, rises %.1f cm off the seat; at rest %.1f cm into the cushion, soles %.1f cm up on %d files\n",Buggy::fit.y,Buggy::fit.z,slack*100,lift*100,-Buggy::fit.air*100,Buggy::fit.sole*100,3-int(Buggy::binders[0].hidden)-int(Buggy::binders[1].hidden)-int(Buggy::binders[2].hidden));
            loose=std::max(loose,slack);air=std::max(air,std::abs(Buggy::fit.air+.016));
            for(int k=0;k<PartCount;k++)sum[3].add(Part(k),r.deep[k],r.where[k]);sum[3].bad+=r.bad;sum[3].frames+=r.frames;sum[3].stretch=std::max(sum[3].stretch,r.stretch);
        }
    }
    static const char *modes[]={"TOTAL cart","TOTAL car","TOTAL lid","TOTAL golf"};
    for(int m=0;m<4;m++)if(sum[m].frames){
        printf("%s: %d of %d frames deeper than 1 cm;",modes[m],sum[m].bad,sum[m].frames);
        for(int k=0;k<PartCount;k++)printf(" %s %.1f",partNames[k],sum[m].deep[k]*100);printf(" cm; bone stretch %.3f\n",sum[m].stretch);
    }
    printf("pose and skinning %.2f ms per frame over %d frames (offline CPU time, not a frame rate)\n",spent*1000/std::max(1,poses),poses);
    // Upholstery, soles and wire: what is left must stay too small to see.
    bool good=true;for(auto &r:sum)if(r.frames)good&=r.worst()<.025&&r.bad*50<=r.frames&&r.stretch<1.005;
    // A driver must also be sitting down and holding on, not hovering clear of everything.
    good&=air<.01&&loose<.045;
    return good?0:1;
}
}

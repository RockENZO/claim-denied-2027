// --contact crew: how close the carts, the riders and the marshal by the bar really get, measured on his drawn skin, and
// how suddenly he moves. --contact crew shots: the same moments from cameras that do not move between builds.
namespace Crew {
struct Gap {double cart=9,rider=9;};
static Gap gap(const Game &g){
    Gap out;auto src=[marshal.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;if(!src)return out;
    auto bytes=(const char*)src.data.bytes+src.dataOffset;auto m=marshal.simdWorldTransform;
    static constexpr struct {int a,b;double r;} flesh[]={{0,1,.15},{1,2,.12},{7,8,.06},{9,10,.06},{0,7,.08},{0,9,.08},{3,4,.045},{5,6,.045},{1,3,.05},{1,5,.05}};
    for(NSInteger i=0;i<src.vectorCount;i+=std::max(1,int(src.vectorCount/2500))){
        auto f=(const float*)(bytes+i*src.dataStride);auto w=simd_mul(m,simd_make_float4(f[0],f[1],f[2],1));V p={w.x,w.y,w.z},q=p-g.cart;
        // Outline of Cart.mesh, casters to handle.
        V o={std::abs(q.x)-.339,std::abs(q.y-.52)-.52,std::abs(q.z-.008)-.61};
        double inside=std::min(0.,std::max({o.x,o.y,o.z}));V far={std::max(0.,o.x),std::max(0.,o.y),std::max(0.,o.z)};
        out.cart=std::min(out.cart,far.len()+inside);
        for(auto &b:flesh){V d=g.body[b.b]-g.body[b.a],e=p-g.body[b.a];double t=std::clamp(dot(e,d)/std::max(1e-9,dot(d,d)),0.,1.);out.rider=std::min(out.rider,(e-d*t).len()-b.r*g.stature);}
    }
    return out;
}
// Five ways to swing across at the last moment: run into the bar, let go, brake, ride, or feint and steer back.
static constexpr const char *ways[]={"bar","bail","brake","ride","feint"};
static void tick(int way,int from,int i){
    if(way==3&&i==220)game.mount();
    if(way==1&&game.cart.z<-22)game.eject(true);
    double steer=i<from?0:way==4&&i>=from+36?-1:1;
    match.step(game,steer,way==2?game.barGap()<3.4:way==3&&game.barGap()<5.5);
}
// One way per process keeps this under a minute; no name runs them all.
static int run(Play *view,const char *only){
    view.scene=nil;double worst=9;int total=0,touch=0,close=0;double snap=0;
    for(int way=0;way<5;way++)if(!only||!strcmp(only,ways[way])){
        Gap least;int at=0,runs=0,frames=0,bad=0,near=0;double other=9,jolt=0,spent=0;int joltFrom=0,joltAt=0;
        for(int from=190;from<=514;from+=18)@autoreleasepool{
            match.reset(game,true);match.round=1+runs%3;match.setup(game);game.phase=Game::Drive;Contact::Snap s;double mine=9;
            for(int i=0;i<800&&!match.settled;i++)@autoreleasepool{
                tick(way,from,i);
                bool here=std::abs(game.cart.z-marshal.position.z)<2.4||(game.body[0]-V{0,.9,-24.6}).len()<2.6||(match.rival.body[0]-V{0,.9,-24.6}).len()<2.6;
                if(i<330)continue;
                // Closed transactions: left open, each tick's old skin stays in memory and a run grows to gigabytes.
                [SCNTransaction begin];[SCNTransaction setDisableActions:YES];double clock=CACurrentMediaTime();cueStarter(game,opponent(),true);spent+=CACurrentMediaTime()-clock;frames++;[SCNTransaction commit];
                if(i%60==0)[SCNTransaction flush];
                s.take(marshal,i);
                if(!here||i%2)continue;
                auto a=gap(game),b=gap(match.rival);
                if(a.cart<least.cart){least.cart=a.cart;at=from;}
                least.rider=std::min(least.rider,a.rider);mine=std::min({mine,a.cart,a.rider});other=std::min({other,b.cart,b.rider});
            }
            runs++;bad+=mine<=0;near+=mine<.15;
            for(auto &x:s.steps)if(x.size>jolt){jolt=x.size;joltFrom=from;joltAt=x.tick;}
        }
        printf("%-6s %d runs | cart to marshal %6.1f cm at worst (swing from tick %d), rider %6.1f, Ed's side %6.1f | touched %d, under 15 cm %d | sharpest move %.1f cm per tick (from %d, tick %d) | %.2f ms to pose the crew\n",
            ways[way],runs,least.cart*100,at,least.rider*100,other*100,bad,near,jolt,joltFrom,joltAt,spent*1000/std::max(1,frames));fflush(stdout);
        worst=std::min({worst,least.cart,least.rider,other});total+=runs;touch+=bad;close+=near;snap=std::max(snap,jolt);
    }
    printf("TOTAL %d runs: touched in %d, under 15 cm in %d, closest %.1f cm, sharpest move %.1f cm per tick\n",total,touch,close,worst*100,snap);
    return worst>.1&&snap<6?0:1;
}
static void still(const char *name,V eye,V at,double fov){
    static SCNNode *space=[SCNNode node];
    Contact::photograph(roofScene,space,{"crew",eye,at,fov},[NSString stringWithFormat:@".build/crew/%s.jpg",name]);
}
static int shots(Play *view){
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/crew" withIntermediateDirectories:YES attributes:nil error:nil];
    view.scene=nil;motion.enabled=true;
    auto take=[&](const char *tag,int way,int from,std::initializer_list<int> ticks,V eye,V at,double fov){
        match.reset(game,true);Dark::shoot();game.phase=Game::Drive;
        for(int i=0;i<=*std::max_element(ticks.begin(),ticks.end());i++)@autoreleasepool{
            tick(way,from,i);if(std::find(ticks.begin(),ticks.end(),i)==ticks.end())continue;
            syncScene(game);char name[40];snprintf(name,40,"%s-%d",tag,i);still(name,eye,at,fov);
            printf("%s: cart x %.2f z %.2f\n",name,game.cart.x,game.cart.z);
        }
    };
    take("late",0,420,{400,470,500,516,530,560},{2.6,1.5,-29.2},{.1,.95,-24.4},34);
    take("early",0,340,{420,470,516,530},{2.6,1.5,-29.2},{.1,.95,-24.4},34);
    take("front",0,420,{400,480,500,516,530,560},{1.9,1.35,-20.6},{.1,.95,-24.6},34);
    take("watch",0,900,{60,440,516,560,640},{-1.6,1.45,-29},{-.1,1.0,-24.6},30);
    // Braking on foot, beside the cart.
    match.reset(game,false);Dark::shoot();game.phase=Game::Drive;
    for(int i=0;i<=440;i++)@autoreleasepool{
        match.step(game,0,i>=300);
        if(i!=299&&(i<304||i>334||(i-304)%6)&&i!=325&&i!=350&&i!=440)continue;
        syncScene(game);char name[40];snprintf(name,40,"skid-%d",i);still(name,game.cart+V{-3,1.0,.9},game.cart+V{0,.7,.75},36);
        snprintf(name,40,"skidlow-%d",i);still(name,game.cart+V{2.2,.22,1.0},game.cart+V{0,.3,.8},30);
        snprintf(name,40,"skidfoot-%d",i);still(name,game.cart+V{-1.3,.75,1.5},game.cart+V{-.1,.42,.6},36);
    }
    // The same from the lower rack, then Ed doing it in round one while the marshal watches.
    match.reset(game,false);Dark::shoot();game.phase=Game::Drive;
    for(int i=0;i<=420;i++)@autoreleasepool{
        if(i==220)game.mount();match.step(game,0,i>=330);
        if(i!=328&&i!=342&&i!=354&&i!=390)continue;
        syncScene(game);char name[40];snprintf(name,40,"drag-%d",i);still(name,game.cart+V{-3,1.0,.9},game.cart+V{0,.7,.75},36);
    }
    match.reset(game,true);Dark::shoot();game.phase=Game::Drive;
    for(int i=0;i<=600;i++)@autoreleasepool{
        match.step(game,0,game.barGap()<3.1);if(i!=560&&i!=600)continue;
        syncScene(game);char name[40];snprintf(name,40,"both-%d",i);still(name,{-7.6,1.5,-21.2},{.6,.75,-23.6},40);
    }
    match.reset(game,false);Dark::shoot();syncScene(game);still("solo",{4.5,1.5,-20.5},{8.75,.8,-24.6},28);
    return 0;
}
}

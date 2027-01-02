// --contact tumble [event] [variant] [piece/pieces] [frames] | --contact tumble shots <event> <variant> <tick>: the same speed-change ruler as --contact jumps, over many falls instead of one.
// Every event is let go at several moments, so one lucky or unlucky take does not decide a comparison.
// With `frames` it draws every other tick, as a 60 Hz screen does. With a variant, the ticks round the worst jump are printed joint by joint.
namespace Tumbles {
struct Event {const char *name;int variants,ticks;};
static constexpr Event events[]={{"golf",12,440},{"bail",6,440},{"sling",6,900},{"spill",6,360},{"dodgem",4,360},{"hill",4,900},{"street",16,760},{"rim",8,900}};
// Throws that come down at the edge of the pool: launch angle, ticks of draw, and the line steered for.
static constexpr double rims[][3]={{24,76,5},{36,68,-3},{20,84,-3},{28,72,5},{60,72,5},{64,80,-3},{20,82,5},{32,70,3}};
// Whether a drawn wrist or the middle of a forearm is inside the rib cage, read off the joints: an oval a little slimmer
// than the slimmest scan, so that a hand lying on the chest does not count.
static bool buried(SCNNode *figure,float size){
    for(auto &d:figures)if(d.node==figure){
        for(int e:{14,22})for(float u:{.5f,1.f}){
            const F3 q=simd_act(simd_conjugate(d.turn[11]),simd_mix(d.at[e],d.at[e+1],u)-d.at[11])/size+restPos[11];
            if(q.y>1.02f&&q.y<1.40f&&std::pow(q.x/.135f,2)+std::pow((q.z-.005f)/.085f,2)<1)return true;
        }
    }
    return false;
}
// How deep the skin of a hiker's arms is inside the rucksack, metres, by the same rings of points that keep it out.
static float packed(SCNNode *figure,float size){
    float deep=0;if(look!=1||!independent(1))return 0;
    for(auto &d:figures)if(d.node==figure)for(int s=0;s<2;s++)for(auto &q:Stance::sleeve(s,bulk)){
        F3 p={};for(int j=0;j<4;j++)if(q.share[j]>0)p+=q.share[j]*(d.at[q.bone[j]]+simd_act(d.turn[q.bone[j]],(q.p-restPos[q.bone[j]])*size));
        const F3 in=simd_act(simd_conjugate(d.turn[11]),p-d.at[11])/size+restPos[11];
        deep=std::max(deep,std::min({in.x-sackLow.x,sackHigh.x-in.x,in.y-sackLow.y,sackHigh.y-in.y,in.z-sackLow.z,sackHigh.z-in.z})*size);
    }
    return deep;
}
struct Frame {int tick;F3 body[11],joint[24];simd_quatf turn[24];};
// shotAt: seven stills, two ticks apart, round that tick. The camera follows the physics, which no drawing change can move.
static int beat=1;   // ticks between drawings: 2 is what a 60 Hz screen shows
static int run(Play *view,const char *only,int variant,int k0,int n0,int shotAt=-1){
    if(shotAt>=0)[NSFileManager.defaultManager createDirectoryAtPath:@".build/tumble" withIntermediateDirectories:YES attributes:nil error:nil];
    view.scene=nil;motion.enabled=true;life.salt=721;wardrobe();int turn=-1;std::vector<float> every;double worst=0;int inside=0,laden=0;float deepest=0;int sharp=0,takes=0,own=0;
    // CLAIMS_TAKES=n: that many downhill or golf takes instead of the usual few, to tell a worse drawing from an unlucky route.
    const char *more=getenv("CLAIMS_TAKES");
    for(auto &e:events)for(int v=0;v<(more&&(!strcmp(e.name,"hill")||!strcmp(e.name,"golf"))?atoi(more):e.variants);v++){
        if(only&&strcmp(only,e.name))continue;
        if(variant>=0&&v!=variant)continue;
        if(++turn%n0!=k0)continue;
        Contact::Snap s;std::vector<Frame> kept;std::array<V,11> one{},two{};int seen=0;std::map<int,double> jolt;bool street=!strcmp(e.name,"street");
        auto shot=[&](SCNNode *figure,const std::array<V,11> &body,int i){
            s.take(figure,i);inside+=buried(figure,street?1:float(life.performer().stature()));
            const float in=packed(figure,street?1:float(life.performer().stature()));laden+=in>.02f;deepest=std::max(deepest,in);
            // How hard the physics itself changed speed on the same tick: a real blow, not the drawing.
            double hit=0;if(seen>1)for(int k=0;k<11;k++)hit=std::max(hit,(body[k]-one[k]*2+two[k]).len()*100);
            two=one;one=body;seen++;jolt[i]=hit;
            if(shotAt>=0){
                if(std::abs(i-shotAt)>6||(i-shotAt)%2)return;
                static auto space=[SCNNode node];V hip=body[0];
                auto at=simd_mul(!strcmp(e.name,"spill")?figure.simdWorldTransform:matrix_identity_float4x4,simd_make_float4(point(hip),1));space.position=xyz({at.x,at.y,at.z});
                SCNScene *scene=street||!strcmp(e.name,"spill")?avenue:!strcmp(e.name,"golf")?Links::scene:!strcmp(e.name,"bail")?roofScene:!strcmp(e.name,"dodgem")?arena:valley;
                // Look across the open side of the golf cart, clear of its canopy.
                const V eye=!strcmp(e.name,"golf")?V{-2.7,.32,1.1}:V{1.5,.9,1.7};
                Contact::photograph(scene,space,{"",eye,{0,.1,0},44},[NSString stringWithFormat:@".build/tumble/%s-%d-%03d.jpg",e.name,v,i]);return;
            }
            if(variant<0)return;Frame f;f.tick=i;for(int k=0;k<11;k++)f.body[k]=point(body[k]);
            for(auto &d:figures)if(d.node==figure)for(int k=0;k<24;k++){f.joint[k]=d.at[k];f.turn[k]=d.turn[k];}kept.push_back(f);
        };
        auto pool=[&](int lead,auto step,auto draw){for(int i=0;i<lead+e.ticks;i++)@autoreleasepool{if(!step(i))break;if(i>=lead-2&&(i-lead)%beat==0)draw(i-lead);}};
        if(!strcmp(e.name,"golf")){
            const int lap=v/12,at=300+50*(v%12)+17*(lap%3);const double sway=.3*(lap%2?-1:1)*(1-.12*(lap/2));[view selectEvent:26];view.scene=nil;roundGolf.phase=Golf::Drive;
            pool(at,[&](int i){if(i==at)roundGolf.bail();roundGolf.step(sway*sin(i*.01),1);return roundGolf.phase!=Golf::Done;},[&](int i){Links::sync();shot(Links::driver,roundGolf.man.body,i);});
        }else if(!strcmp(e.name,"bail")){
            const int at=420+20*v;match.reset(game,false);game.phase=Game::Drive;
            pool(at,[&](int i){if(i==at)game.eject(true);match.step(game,i>120&&i<400?.5*sin(i*.05):0,false);return true;},[&](int i){syncScene(game);shot(actor,game.body,i);});
        }else if(!strcmp(e.name,"sling")||!strcmp(e.name,"hill")||!strcmp(e.name,"rim")){
            const bool rim=e.name[0]=='r',sling=rim||e.name[0]=='s';[view selectEvent:sling?21:20];view.scene=nil;if(rim)hill.angle=rims[v][0];hill.press();if(sling){for(int i=0;i<(rim?int(rims[v][1]):50+10*v);i++)hill.step(0,0);hill.launch();}
            pool(0,[&](int){V q=hill.man.body[0],w=(q-hill.man.prev[0])*(1/dt);hill.step(rim?std::clamp((rims[v][2]-q.x)*.6-w.x*.45,-1.,1.):sling?0:sin((v%2?1:-1)*hill.time*(1+.3*(v/2))),0);return hill.state==Canyon::Flying;},[&](int i){syncHill();shot(hero,hill.man.body,i);});
        }else if(!strcmp(e.name,"spill")){
            const int at=250+50*v;[view selectEvent:23];view.scene=nil;
            pool(at,[&](int i){if(i==1)tow.jump();if(i==at)tow.spill(true);tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));return tow.phase!=Tow::Done;},[&](int i){syncTow();shot(skater,tow.man.body,i);});
        }else if(!strcmp(e.name,"dodgem")){
            const int at=250+50*v;[view selectEvent:22];view.scene=nil;matchCars.phase=Bumper::Driving;
            pool(at,[&](int i){if(i==at)matchCars.bail();matchCars.step(0,1);return matchCars.bailed||i<at;},[&](int i){if(matchCars.bailed){syncArena();shot(ejected,matchCars.rider.body,i);}});
        }else{
            // Knocked across the pavement, along it either way, or hard and low.
            const int who=v/4,way=v%4;[view selectEvent:23];view.scene=nil;auto &w=tow.kerb.people[who];
            pool(60,[&](int i){
                if(i==60){Route r(w.s);double out=w.x>0?-1:1;V blow=way==0?r.right*(2.5*out)+V{0,1,0}:way==1?r.forward*3+V{0,.6,0}:way==2?r.forward*-3+V{0,.6,0}:r.right*(4.5*out)+V{0,.3,0};tow.kerb.topple(who,true);for(auto &p:w.prev)p=p-blow*dt;}
                tow.time+=dt;tow.stepKerb();return true;
            },[&](int i){Route r(w.s);V at=tow.board;tow.board=w.p+r.right*-3;syncTow();tow.board=at;shot(folk[who],w.body,i);});
        }
        auto steps=s.steps;if(steps.empty())continue;std::sort(steps.begin(),steps.end(),[](auto &a,auto &b){return b<a;});
        int over=0;for(auto &q:steps){const bool drawn=q.size>12+jolt[q.tick];own+=drawn;over+=q.size>12;every.push_back(q.size);}
        printf("%-7s %2d %4zu ticks | worst %5.1f cm at %d (joint %d), then %.1f at %d (%d), %.1f at %d (%d) | physics %.1f %.1f %.1f | %d over 12 cm\n",e.name,v,steps.size(),steps[0].size,steps[0].tick,steps[0].bone,steps[1].size,steps[1].tick,steps[1].bone,steps[2].size,steps[2].tick,steps[2].bone,jolt[steps[0].tick],jolt[steps[1].tick],jolt[steps[2].tick],over);fflush(stdout);
        worst=std::max(worst,steps[0].size);sharp+=over;takes++;
        if(variant>=0){
            // Some events skip their opening ticks. Use the recorded simulation clock at either cadence.
            const int at=std::lower_bound(kept.begin(),kept.end(),steps[0].tick,
                [](const Frame &f,int t){return f.tick<t;})-kept.begin(),bone=steps[0].bone;
            const int limb=bone>=20?2:bone>=12&&bone<=15?1:bone>=5&&bone<=8?4:bone>=1&&bone<=4?3:0,root=limb==1?13:limb==2?21:limb==3?1:limb==4?5:16;
            for(int i=std::max(0,at-6);i<std::min<int>(kept.size(),at+4);i++){
                auto &f=kept[i];F3 a=f.joint[root],m=f.joint[root+1],b=f.joint[root+2];
                auto spin=[&](int j){return i?simd_angle(simd_mul(f.turn[j],simd_conjugate(kept[i-1].turn[j])))*57.3f:0.f;};
                auto ang=[](float x){return std::min(x,360-x);};
                const int pm=limb==1?3:limb==2?5:limb==3?7:9;F3 pa=limb<3?f.body[1]:f.body[0];
                auto show=[](F3 p){printf(" (%6.3f %6.3f %6.3f)",p.x,p.y,p.z);};
                printf("  %4d bend %5.1f reach %.3f | spin %5.1f %5.1f %5.1f |",f.tick,simd_angle(simd_quaternion(simd_normalize(m-a),simd_normalize(b-m)))*57.3f,simd_distance(a,b),ang(spin(root)),ang(spin(root+1)),ang(spin(root+2)));
                show(m-a);show(b-a);printf(" physics");show(f.body[pm]-pa);show(f.body[pm+1]-pa);
                // How far each joint is wrung from its rest: past half a turn, blended skin has to change sides.
                auto wrung=[&](int j){return simd_angle(simd_mul(simd_conjugate(f.turn[Stance::parent[j]]),f.turn[j]))*57.3f;};
                printf(" | wrung %.0f %.0f %.0f %.0f",ang(wrung(root-(limb&&limb<3))),ang(wrung(root)),ang(wrung(root+1)),ang(wrung(root+2)));
                if(limb&&limb<3){auto rel=simd_mul(simd_conjugate(f.turn[root-1]),f.turn[root]);F3 u=simd_normalize(restPos[root+1]-restPos[root]),d=simd_act(rel,u);
                    printf(" (swung %.0f, twisted %.0f)",std::acos(std::clamp(simd_dot(u,d),-1.f,1.f))*57.3f,2*std::atan2(simd_dot(rel.vector.xyz,u),rel.vector.w)*57.3f);}
                printf(" | hip spin %.1f chest %.1f\n",ang(spin(0)),ang(spin(11)));
            }
        }
    }
    if(variant<0&&!every.empty()){std::sort(every.begin(),every.end(),std::greater<float>());printf("TOTAL tumble: %d takes, %zu ticks, worst %.1f cm, %d ticks over 12 cm (%d of them more than the blow itself explains), 1 in 100 over %.1f, median %.2f, a forearm inside the chest on %d, an arm over 2 cm inside the rucksack on %d (deepest %.1f cm)\n",takes,every.size(),worst,sharp,own,every[every.size()/100],every[every.size()/2],inside,laden,deepest*100);}
    return worst<30?0:1;
}
}

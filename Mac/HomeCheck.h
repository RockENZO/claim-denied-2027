// --homes clip: every tick of lying down, sitting and leaning, for seven bodies, measured on the drawn skin.
namespace HomeCheck {
struct Block {const char *name;V centre,size;};
static double inside(const Block &b,V p){
    V d=p-b.centre;
    return std::min({b.size.x/2-std::abs(d.x),b.size.y/2-std::abs(d.y),b.size.z/2-std::abs(d.z)});
}
static std::vector<V> skin(){
    auto src=[resident.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
    auto bytes=(const char*)src.data.bytes+src.dataOffset;
    auto m=resident.simdWorldTransform;V o=roomOrigin();std::vector<V> out(src.vectorCount);
    for(NSInteger i=0;i<src.vectorCount;i++){
        float f[3];memcpy(f,bytes+i*src.dataStride,12);
        auto p=simd_mul(m,simd_make_float4(f[0],f[1],f[2],1));out[i]={p.x-o.x,p.y-o.y,p.z-o.z};
    }
    return out;
}
// What is really drawn underfoot in the villa's lounge: the rug (Villa.h), or bare stone beside it. Written out again here on purpose.
static double lounge(V p){return p.x>-5.635&&p.x<-.985&&p.z>-2.42&&p.z<3.30?.0255:0;}
// The bone that moves each vertex most. A shoe is what the foot carries alone; cloth hanging over it goes with the shin.
static std::vector<uint8_t> owners(float cloth=.15f){
    NSData *mesh=independent(look)?ownBody[look].data:sourceData;std::vector<uint8_t> out(mesh.length/52);auto v=(const float*)mesh.bytes;
    for(auto &b:out){auto ids=(const unsigned char*)(v+8);int best=0;for(int j=1;j<4;j++)if(v[9+j]>v[9+best])best=j;b=ids[best];
        if(b==3||b==4||b==7||b==8){int shin=b<5?2:6;float w=0;for(int j=0;j<4;j++)if(ids[j]==shin)w+=v[9+j];if(w>cloth)b=shin;}
        v+=13;}
    return out;
}
struct Tally {
    std::map<std::string,std::pair<double,double>> deep;std::map<std::string,int> bad;int frames=0;
    void add(const std::map<std::string,double> &now,double at){
        frames++;
        for(auto &[k,d]:now){if(d>.01)bad[k]++;if(d>deep[k].first)deep[k]={d,at};}
    }
    void print(const char *what){
        printf("  %-6s %4d ticks",what,frames);
        for(auto &[k,d]:deep)printf(" | %s %.1f cm @%.2f, %d over 1 cm",k.c_str(),d.first*100,d.second,bad[k]);
        puts("");
    }
    double worst(const char *k)const{auto i=deep.find(k);return i==deep.end()?0:i->second.first;}
};
static int run(int part,int parts){
    static const std::vector<Block> solid[2]={
        {{"headboard",{-2.46,.44,-2.62},{1.68,.88,.1}},{"base",{-2.46,.13,-1.35},{1.58,.20,2.42}},{"base",{-2.46,.29,-1.35},{1.55,.16,2.40}},
         {"nightstand",{-.99,.36,-2.44},{.74,.72,.68}},{"wall",{-2.46,1.5,-3.2},{4,3,.42}}},
        {{"headboard",{5.62,.95,.06},{.55,1.31,2.82}},{"base",{4.16,.13,.06},{2.48,.20,2.31}},{"base",{4.17,.29,.06},{2.40,.16,2.22}},
         {"nightstand",{5.13,.34,1.68},{.79,.28,.66}},{"lamp",{5.04,1.41,1.57},{.2,.2,.2}}}};
    motion.enabled=true;
    std::vector<int> casts={0,1,2,3};
    int low=4,tall=4,wide=4;
    for(int i=4;i<64;i++){
        auto a=Claims::Performer::make(i,721);
        if(a.height<Claims::Performer::make(low,721).height)low=i;
        if(a.height>Claims::Performer::make(tall,721).height)tall=i;
        if(a.girth>Claims::Performer::make(wide,721).girth)wide=i;
    }
    for(int i:{low,tall,wide})casts.push_back(i);
    bool passed=true;
    for(int c=0;c<int(casts.size());c++){
        for(int home=0;home<2;home++)@autoreleasepool{
            if((c*2+home)%parts!=part)continue;
            life=Career{};life.cast=casts[c];life.salt=721;life.injury=42;life.home=home;life.lease=6;wardrobe();
            auto who=life.performer();auto &d=district;d=District{};d.enter(home);
            printf("%s, %.0f cm, %s\n",talent().UTF8String,who.height*100,home?"villa":"flat");
            d.roomX=home?2.1:-1;d.roomZ=home?1:.2;assert(d.lieDown(who.stature()));
            for(int i=0;i<900&&d.nap<=0;i++)d.step(0,0,dt);
            double floor=home?.0385:0;
            Tally bed;const auto worn=owners();double edgeHover=0,edgeAt=0;
            for(int i=1;i<=372;i++)@autoreleasepool{
                d.nap=i/372.;syncTown();std::map<std::string,double> now;
                for(auto &p:skin()){
                    for(auto &b:solid[home])now[b.name]=std::max(now[b.name],inside(b,p));
                    now["floor"]=std::max(now["floor"],floor-p.y);
                    // Quilt hanging over the open edge: a face about 1.2 cm proud of the mattress side.
                    double out=home?p.z-1.22:p.x+1.65,along=home?p.x-2.95:-.12-p.z;
                    if(p.y<Rest::bed-.105&&p.y>Rest::bed-.24&&along>.05&&along<2.4&&out>-.4)   // below the deepest hollow
                        now["quilt side"]=std::max(now["quilt side"],std::min(.012-out,Rest::bed-.105-p.y));
                }
                if(d.nap>.03&&d.nap<.29){
                    // Down on the edge of the bed: both shoes still carry weight.
                    auto all=skin();double low[2]={9,9};
                    for(size_t k=0;k<all.size();k++)if(int b=worn[k];b==3||b==4||b==7||b==8)low[b>=7]=std::min(low[b>=7],all[k].y-floor);
                    if(double up=std::max(low[0],low[1]);up>edgeHover){edgeHover=up;edgeAt=d.nap;}
                }
                now["mattress"]=beds[home].depth;bed.add(now,d.nap);
            }
            passed&=bed.worst("quilt side")<.01&&edgeHover<.004;
            bed.print("bed");printf("         shoes off the floor on the way down to the bed %.1f cm @%.2f\n",edgeHover*100,edgeAt);
            if(!home)continue;
            // Pouf: planted soles must not travel, and the leather has to give way under the seat.
            d.enter(true);d.roomX=-.9;d.roomZ=1.2;d.seated=true;
            const auto bone=owners(),sole=owners(.02f);
            Tally seat;std::vector<V> from[2],prev;V plant[2]{};double slip=0,scuff=0,touch=9,hover=0,hoverAt=0;
            for(int i=1;i<=289;i++)@autoreleasepool{
                d.seat=std::min(1.,i/288.);syncTown();auto now=skin();std::map<std::string,double> deep;
                double gap=9;
                double low[2]={9,9};
                for(size_t k=0;k<now.size();k++){
                    auto &p=now[k];const int b=bone[k];
                    bool shoe=b==3||b==4||b==7||b==8;
                    if(shoe)low[b>=7]=std::min(low[b>=7],p.y-lounge(p));
                    auto &under=deep[shoe?"shoe in rug":"hem in rug"];under=std::max(under,lounge(p)-p.y);
                    double x=p.x+1.78,z=p.z-1.95;
                    if(std::max(std::abs(x),std::abs(z))<.36&&p.y>.3){
                        double top=Pouf::crown(x,z)-pouf.sample(x,z);
                        if(p.y<top)deep["pouf"]=std::max(deep["pouf"],top-p.y);
                        gap=std::min(gap,p.y-top);
                    }
                }
                deep["dent"]=pouf.depth;
                if(d.approach()>=1)if(double up=std::max(low[0],low[1]);up>hover){hover=up;hoverAt=d.seat;}
                for(int leg=0;leg<2;leg++){
                    V at=d.chairFoot(leg,who.stature());
                    if(from[leg].empty()||(at-plant[leg]).len()>1e-9){plant[leg]=at;from[leg]=now;continue;}
                    for(size_t k=0;k<now.size();k++){
                        // Only this foot's own shoe: the other one swings through the same circle.
                        if(bone[k]!=3+4*leg&&bone[k]!=4+4*leg)continue;
                        V q=now[k];
                        if(q.y-lounge(q)>.0085||from[leg][k].y-lounge(from[leg][k])>.0085||std::hypot(q.x-at.x,q.z-at.z)>.2||std::hypot(from[leg][k].x-at.x,from[leg][k].z-at.z)>.2)continue;
                        double drift=std::hypot(q.x-from[leg][k].x,q.z-from[leg][k].z);
                        if(d.approach()<=.2)continue;
                        scuff=std::max(scuff,drift);if(sole[k]==bone[k])slip=std::max(slip,drift);
                    }
                }
                if(i>=288)touch=gap;
                seat.add(deep,d.seat);
            }
            seat.print("pouf");printf("         planted sole drift %.1f cm (upper %.1f), seated gap %.1f cm, shoes off the rug while sitting %.1f cm @%.2f\n",slip*100,scuff*100,touch*100,hover*100,hoverAt);
            // Hands on the terrace railing.
            d.enter(true);d.roomX=-1;d.roomZ=District::rail+.34;d.heading=0;
            Tally deck;double grip[2],leap=0;int wrap[2];std::vector<V> last,now;
            // Distance from the surface of the handrail, negative inside it.
            auto away=[](V p){return std::hypot(p.y-District::railY,p.z-District::rail)-District::railR;};
            for(int i=0;i<=96;i++)@autoreleasepool{
                d.lean=i/96.;syncTown();std::map<std::string,double> deep;now=skin();bool ring[2][24]{};grip[0]=grip[1]=9;
                for(size_t k=0;k<now.size();k++){
                    V p=now[k];const int b=bone[k];double r=away(p);
                    deep["floor"]=std::max(deep["floor"],-.01-p.y);
                    deep["rail"]=std::max(deep["rail"],-r);
                    if(b!=15&&b!=23)continue;
                    if(i)leap=std::max(leap,(p-last[k]).len());
                    grip[b==23]=std::min(grip[b==23],r);
                    if(r<.012)ring[b==23][int((std::atan2(p.y-District::railY,p.z-District::rail)/M_PI+1)*12)%24]=true;
                }
                for(int s=0;s<2;s++)wrap[s]=15*int(std::count(ring[s],ring[s]+24,true));
                last=now;deck.add(deep,d.lean);
            }
            passed&=slip<.005&&scuff<.006&&seat.worst("hem in rug")<.003&&seat.worst("shoe in rug")<.004&&deck.worst("rail")<.004&&std::abs(touch)<.005&&hover<.004&&grip[0]>-.006&&grip[1]>-.006&&grip[0]<.004&&grip[1]<.004&&std::min(wrap[0],wrap[1])>=180&&leap<.035;
            deck.print("rail");printf("         hands to rail %.1f and %.1f cm, round %d and %d degrees of it, fastest hand %.1f cm a tick\n",grip[0]*100,grip[1]*100,wrap[0],wrap[1],leap*100);
        }
    }
    puts(passed?"Soles stay put, seats are sat on, hands hold the rail":"FAILED: see the limits in HomeCheck.h");
    return !passed;
}
// Burner and boiling water: audible, unclipped, no click at the loop, silent where there is no stove.
static void sound(){
    for(int k=0;k<2;k++){
        auto x=kitchenLoop(k);double sum=0,peak=0,step=0;
        for(size_t i=0;i<x.size();i++){sum+=x[i]*x[i];peak=std::max(peak,double(std::abs(x[i])));if(i)step=std::max(step,double(std::abs(x[i]-x[i-1])));}
        double rms=std::sqrt(sum/x.size()),seam=std::abs(x.front()-x.back());
        printf("%s: %.1f s, rms %.3f, peak %.3f, seam %.3f of a largest step %.3f\n",k?"water":"burner",x.size()/22050.,rms,peak,seam,step);
        assert(rms>.01&&peak<1&&seam<=step);
    }
    District d;d.enter();assert(kitchenLevel(d,false)==0&&kitchenLevel(d,true)==0);
    d.burner=true;d.heat=.3;assert(kitchenLevel(d,false)>0&&kitchenLevel(d,true)==0);
    d.heat=1;assert(kitchenLevel(d,true)>.3);
    d.enter(true);d.burner=true;d.heat=1;assert(kitchenLevel(d,false)==0&&kitchenLevel(d,true)==0);
}
}

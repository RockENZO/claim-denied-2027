// --street lady: the woman with the cane up close. She walks, sees somebody coming, is knocked over, gets up and complains.
// --street lady shots [who]: stills from cameras that follow her. Without "shots": how far her legs come through the skirt
// and how the hand sits on the stick, tick by tick. Offline only.
namespace Lady {
struct Bars {F3 a,b,tip;float r;};   // the grip and the ferrule in the gear's own space
static int check(Play *view,bool shots,int who,Bars bar){
    [NSFileManager.defaultManager createDirectoryAtPath:@".build/lady" withIntermediateDirectories:YES attributes:nil error:nil];
    view.scene=nil;auto space=[SCNNode node];auto &w=tow.kerb.people[who];
    // Upper legs: what a skirt to the knee has to cover.
    std::vector<uint32_t> thigh,hand;auto src=(const float*)sourceData.bytes;
    for(size_t i=0;i<sourceData.length/52;i++,src+=13){
        auto ids=(const unsigned char*)(src+8);int best=0;for(int j=1;j<4;j++)if(src[9+j]>src[9+best])best=j;int b=ids[best];
        if((b==0||b==1||b==5)&&src[1]>.57f&&src[1]<.96f&&i%9==0)thigh.push_back(uint32_t(i));if(b==23)hand.push_back(uint32_t(i));
    }
    struct Tally {int n=0,bare=0,frames=0;int at=0;double worst=0,gap=0,deep=0,wrap=360,tip=0,off=0;};Tally all[4];static const char *names[]={"walking","startled","down","rising"};
    const double ready=double(clock())/CLOCKS_PER_SEC;double spent=0;int synced=0;
    const int start=240,fall=480;V last=w.p;
    for(int i=0;i<=1900;i++)@autoreleasepool{
        Route r(w.s);tow.time+=dt;
        if(i<start||i>=fall+1)tow.stepKerb();
        else if(i<fall){V from=w.p-r.right*(w.x>0?6.:-6.);tow.kerb.stroll(who,true,from,(w.p-from)*1.4);if(Kerb::beats[who].role==Kerb::Cane)tow.kerb.sticks[who].step(w,tow.kerb.up[who],Route::height);}
        else{w.v=r.right*(w.x>0?-2.5:2.5)+V{0,1,0};tow.kerb.topple(who,true);tow.stepKerb();}
        static const int extraShot=getenv("CLAIMS_TICK")?atoi(getenv("CLAIMS_TICK")):-9999;const int since=i-fall;bool shot=shots&&(since==extraShot||i==200||i==400||(since>0&&(since==40||since==400||since==640||since==730||since==840||since==1000||since==1150)));
        if(shots?!shot:i%4!=0)continue;
        V kept=tow.board;tow.board=w.p+r.right*-3;double began=CACurrentMediaTime();syncTow();spent+=CACurrentMediaTime()-began;synced++;tow.board=kept;[SCNTransaction flush];
        SCNNode *n=folk[who],*gear=folkGear[who];
        if(shot){
            V look=w.body[0]*.5+w.body[1]*.5;V f=unit({w.side.z,0,-w.side.x});space.position=xyz(look);space.simdOrientation=simd_quaternion(simd_matrix(point(w.side),F3{0,1,0},-point(f)));
            double at=look.y-Route::height(look);(void)at;
            for(int k=0;k<4;k++){static constexpr V eyes[]={{.55,.35,-2.6},{2.7,.35,-.3},{-1.4,.4,2.3},{1.7,.9,-2.0}};
                Contact::photograph(avenue,space,{"",eyes[k],{0,-.10,0},42},[NSString stringWithFormat:@".build/lady/%d-%04d-%d.jpg",who,i,k]);}
            if(gear){auto g=[SCNNode node];g.simdPosition=gear.simdPosition+simd_act(gear.simdOrientation,(bar.a+bar.b)*.5f);g.simdOrientation=space.simdOrientation;
                Contact::photograph(avenue,g,{"",{.42,.16,-.42},{0,.02,0},30},[NSString stringWithFormat:@".build/lady/%d-%04d-hand.jpg",who,i]);
                Contact::photograph(avenue,g,{"",{-.40,.10,-.46},{0,.02,0},30},[NSString stringWithFormat:@".build/lady/%d-%04d-palm.jpg",who,i]);}
            auto h=[SCNNode node];h.simdPosition=point(w.body[2]);h.simdOrientation=simd_mul(simd_quaternion(point(unit(w.body[2]-w.body[1])),F3{0,1,0}),simd_quaternion(0.f,F3{0,1,0}));h.simdOrientation=space.simdOrientation;
            Contact::photograph(avenue,h,{"",{.28,.10,-.95},{0,.05,0},26},[NSString stringWithFormat:@".build/lady/%d-%04d-face.jpg",who,i]);
            Contact::photograph(avenue,h,{"",{.95,.10,.05},{0,.05,0},26},[NSString stringWithFormat:@".build/lady/%d-%04d-side.jpg",who,i]);
            continue;
        }
        Tally &t=all[w.state==Kerb::Walker::Down?2:w.state==Kerb::Walker::Rise?3:w.state==Kerb::Walker::Dodge||w.alarm>.2?1:0];t.frames++;
        auto skin=[n.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;auto pb=(const char*)skin.data.bytes+skin.dataOffset;auto p=[pb,step=skin.dataStride](uint32_t v){return ((const simd_float4*)(pb+v*step))->xyz;};
        auto cloth=[folkSkirt[who].geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;auto cb=(const char*)cloth.data.bytes+cloth.dataOffset;
        std::vector<F3> c;for(NSInteger k=0;k<cloth.vectorCount;k++){auto q=(const SCNVector3*)(cb+k*cloth.dataStride);if(cloth.bytesPerComponent==8)c.push_back(F3{float(q->x),float(q->y),float(q->z)});else{auto s=(const float*)(cb+k*cloth.dataStride);c.push_back(F3{s[0],s[1],s[2]});}}
        // Winding number of the skirt, closed at the waist and the hem, seen from each point of the legs.
        constexpr int cols=Drape::cols,rows=Drape::rows;F3 waist={},hem={};for(int k=0;k<cols;k++){waist+=c[k]/float(cols);hem+=c[(rows-1)*cols+k]/float(cols);}
        std::vector<std::array<F3,3>> tri;for(int q=1;q<rows;q++)for(int k=0;k<cols;k++){F3 a=c[(q-1)*cols+k],b=c[(q-1)*cols+(k+1)%cols],d=c[q*cols+k],e=c[q*cols+(k+1)%cols];tri.push_back({a,b,d});tri.push_back({b,e,d});}
        for(int k=0;k<cols;k++){tri.push_back({waist,c[(k+1)%cols],c[k]});tri.push_back({hem,c[(rows-1)*cols+k],c[(rows-1)*cols+(k+1)%cols]});}
        int bare=0;
        for(uint32_t v:thigh){F3 q=p(v);double turn=0;float near=9;
            for(auto &f:tri){F3 a=f[0]-q,b=f[1]-q,d=f[2]-q;float la=simd_length(a),lb=simd_length(b),ld=simd_length(d);near=std::min({near,la,lb,ld});
                turn+=2*std::atan2(simd_dot(a,simd_cross(b,d)),la*lb*ld+simd_dot(a,b)*ld+simd_dot(b,d)*la+simd_dot(d,a)*lb);}
            if(std::abs(turn)<2*M_PI&&near>.006f)bare++;}
        t.n+=int(thigh.size());t.bare+=bare;if(bare/double(thigh.size())>t.worst){t.worst=bare/double(thigh.size());t.at=since;}
        if(gear){
            auto m=simd_mul(simd_inverse(gear.simdWorldTransform),n.simdWorldTransform);F3 axis=simd_normalize(bar.b-bar.a),up=F3{0,1,0};double near=9;bool ring[24]={};
            for(uint32_t v:hand){F3 q=simd_mul(m,simd_make_float4(p(v),1)).xyz-bar.a;float s=simd_dot(q,axis);if(s<0||s>simd_distance(bar.a,bar.b))continue;
                q-=axis*s;double d=simd_length(q)-bar.r;near=std::min(near,d);t.deep=std::max(t.deep,-d);if(d<.014)ring[int((std::atan2(simd_dot(q,simd_cross(axis,up)),simd_dot(q,up))/M_PI+1)*12)%24]=true;}
            t.gap=std::max(t.gap,near);t.wrap=std::min(t.wrap,15.*std::count(ring,ring+24,true));
            F3 tip=simd_mul(gear.simdWorldTransform,simd_make_float4(bar.tip,1)).xyz;V at{tip.x,tip.y,tip.z};t.tip=std::max(t.tip,Route::height(at)-at.y);
            F3 grip=simd_mul(gear.simdWorldTransform,simd_make_float4((bar.a+bar.b)*.5f,1)).xyz;double size=simd_distance(tip,grip);t.off=std::max(t.off,std::abs(size/simd_distance(bar.tip,(bar.a+bar.b)*.5f)-1)+0.);
        }
    }
    if(!shots)for(int k=0;k<4;k++)if(all[k].frames){auto &t=all[k];
        printf("%-9s %3d frames | seat and thighs outside the skirt %.2f%%, worst frame %.1f%% (at %d) | hand off the grip by %.1f cm at worst, fingers round at least %.0f degrees, %.1f cm in | ferrule %.1f cm under | stick length off by %.1f%%\n",names[k],t.frames,100.*t.bare/std::max(1,t.n),t.worst*100,t.at,std::max(0.,t.gap)*100,t.wrap,t.deep*100,std::max(0.,t.tip)*100,t.off*100);}
    if(!shots)printf("scene sync %.2f ms a frame over %d, %.2f s of CPU time to load (offline, not a frame rate)\n",spent/std::max(1,synced)*1e3,synced,ready);
    // Fixed short-skirt take only. Check both the average and single-frame
    // peaks so a few badly folded frames cannot hide behind a long walk.
    if(!shots&&who==2){
        constexpr double mean[]={.001,.002,.060,.092},peak[]={.01,.01,.105,.255};
        for(int k=0;k<4;k++){
            auto &t=all[k];
            if(!t.n||t.bare>mean[k]*t.n||t.worst>peak[k]){
                fprintf(stderr,"Skirt coverage regressed or missing during %s\n",names[k]);return 1;
            }
        }
    }
    (void)last;return 0;
}
}

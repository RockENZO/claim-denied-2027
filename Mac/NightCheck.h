// --nights [event] [hour ...] | --nights cost [n] | --nights gpu [event] | --nights seen | --nights lamps | --nights catch | --nights smash
// Every event from the same lens at several hours, or snapshot cost by day and by night in turn.
static int nightCheck(Play *view,int argc,char **argv){
    assert(!saveEnabled);Booth::level=0;motion.enabled=false;motion.reveal=0;padUI=false;helmet=false;
    [[NSFileManager defaultManager] createDirectoryAtPath:@".build/nights" withIntermediateDirectories:YES attributes:nil error:nil];
    struct Take {const char *name;int key;std::vector<int> at;};
    const Take takes[]={{"checkout",18,{1,405,560}},{"duel",19,{1,430,530}},{"downhill",20,{1,111,420}},{"airmail",21,{1,100,330}},
        {"rushhour",23,{1,300,510}},{"riot",22,{1,150,420}},{"parole",26,{1,265,560}}};
    auto run=[&](const Take &t,int ticks){
        [view selectEvent:t.key];
        if(t.key<=19){game.phase=Game::Drive;for(int i=0;i<ticks;i++){if(i==516&&t.key==18)game.eject(true);match.step(game,0,t.key==19&&game.barGap()<3.4);}syncScene(game);}
        else if(t.key==20){hill.press();for(int i=0;i<ticks;i++)hill.step(sin(-hill.time),0);syncHill();}
        else if(t.key==21){if(ticks>1){hill.press();for(int i=0;i<80;i++)hill.step(0,0);hill.launch();for(int i=0;i<ticks;i++)hill.step(0,0);}syncHill();}
        else if(t.key==23){tow.jump();for(int i=0;i<ticks;i++){if(tow.distance()>=hurdles[0]-5.2&&tow.distance()<hurdles[0])tow.jump();tow.step(tow.station>30?1:0);}syncTow();}
        else if(t.key==22){matchCars.phase=Bumper::Driving;for(int i=0;i<ticks;i++)matchCars.step(0,1);syncArena();}
        else{roundGolf.phase=Golf::Drive;for(int i=0;i<ticks;i++)roundGolf.step(0,1);Links::sync();}
        [SCNTransaction flush];
    };
    auto picture=[&](NSString *name,bool hud){
        [SCNTransaction flush];(void)view.snapshot;auto pic=view.snapshot;pic.size=view.bounds.size;
        if(hud){[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];}
        auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
        if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:[NSString stringWithFormat:@".build/nights/%@.jpg",name] atomically:YES])abort();
    };
    if(argc>2&&!strcmp(argv[2],"cost")){
        int rounds=argc>3?atoi(argv[3]):3;
        for(auto &t:takes){
            std::vector<double> cost[2];
            for(int pass=0;pass<rounds;pass++)for(int late:{0,1}){
                Dark::hourOverride=late?1:12;run(t,t.at[1]);for(int i=0;i<3;i++)@autoreleasepool{(void)view.snapshot;}
                for(int i=0;i<15;i++)@autoreleasepool{double from=CACurrentMediaTime();(void)view.snapshot;cost[late].push_back((CACurrentMediaTime()-from)*1000);}
            }
            for(auto &c:cost)std::sort(c.begin(),c.end());
            printf("%-9s day median %.1f p95 %.1f ms   night median %.1f p95 %.1f ms   (snapshot with read-back, %zu each)\n",t.name,
                cost[0][cost[0].size()/2],cost[0][cost[0].size()*95/100],cost[1][cost[1].size()/2],cost[1][cost[1].size()*95/100],cost[0].size());fflush(stdout);
        }
        return 0;
    }
    if(argc>2&&!strcmp(argv[2],"gpu")){
        // What the lights cost: the same still frame drawn back to back off screen, with parts of the rig taken away in turn.
        // CPU is the time to encode one frame, GPU is Metal's own clock.
        const char *only=argc>3?argv[3]:nullptr;view.rendersContinuously=NO;
        const int wide=2304,high=1296;
        auto device=view.device;auto queue=[device newCommandQueue];
        auto kind=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB width:wide height:high mipmapped:NO];
        kind.usage=MTLTextureUsageRenderTarget;kind.storageMode=MTLStorageModePrivate;auto flat=[device newTextureWithDescriptor:kind];
        kind.textureType=MTLTextureType2DMultisample;kind.sampleCount=4;auto colour=[device newTextureWithDescriptor:kind];
        kind.pixelFormat=MTLPixelFormatDepth32Float;auto depth=[device newTextureWithDescriptor:kind];
        auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture=colour;pass.colorAttachments[0].resolveTexture=flat;pass.colorAttachments[0].loadAction=MTLLoadActionClear;pass.colorAttachments[0].storeAction=MTLStoreActionMultisampleResolve;
        pass.depthAttachment.texture=depth;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
        for(auto &t:takes){
            if(only&&strcmp(only,t.name))continue;
            const char *names[]={"day","night","no lamp shadow","no fixed lights","no carried lights"};
            std::vector<double> cpu[5],gpu[5];int nodes=0;
            for(int pass3=0;pass3<4;pass3++)for(int v=0;v<5;v++)@autoreleasepool{
                Dark::hourOverride=v?1:12;run(t,t.at[1]);auto &r=Dark::rig(Dark::current());
                [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                if(v==2)r.lamp.light.castsShadow=NO;if(v==3)r.lit.hidden=YES;if(v==4)for(SCNNode *n in r.carried)n.hidden=YES;
                [SCNTransaction commit];[SCNTransaction flush];
                if(v==1&&!pass3){__block int count=0;auto tally=^(SCNNode *n,BOOL*){count+=int(n.geometry.geometryElementCount);};
                    [r.lit enumerateHierarchyUsingBlock:tally];for(SCNNode *c in r.carried)[c enumerateHierarchyUsingBlock:tally];nodes=count;}
                auto scene=view.scene;auto eye=view.pointOfView;view.scene=nil;
                auto renderer=[SCNRenderer rendererWithDevice:device options:nil];renderer.scene=scene;renderer.pointOfView=eye;
                for(int i=0;i<46;i++)@autoreleasepool{
                    auto buffer=[queue commandBuffer];double from=CACurrentMediaTime();
                    [renderer renderAtTime:100+i/60. viewport:CGRectMake(0,0,wide,high) commandBuffer:buffer passDescriptor:pass];
                    double spent=(CACurrentMediaTime()-from)*1000;[buffer commit];[buffer waitUntilCompleted];
                    if(i<16)continue;cpu[v].push_back(spent);gpu[v].push_back((buffer.GPUEndTime-buffer.GPUStartTime)*1000);
                }
                view.scene=scene;view.pointOfView=eye;
                [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                if(v==2)r.lamp.light.castsShadow=YES;if(v==3)r.lit.hidden=NO;
                [SCNTransaction commit];r.level=-1;Dark::rest();
            }
            printf("%s, %d draws in the night rig\n",t.name,nodes);
            for(int v=0;v<5;v++){auto mid=[](std::vector<double> &c,double u){std::sort(c.begin(),c.end());return c[size_t((c.size()-1)*u)];};
                printf("  %-18s encode %5.2f p95 %5.2f   gpu %6.2f p95 %6.2f ms\n",names[v],mid(cpu[v],.5),mid(cpu[v],.95),mid(gpu[v],.5),mid(gpu[v],.95));}
            fflush(stdout);
        }
        return 0;
    }
    if(argc>2&&!strcmp(argv[2],"lamps")){
        // Where the headlamps land: every moving car on every fourth tick of a street run that hits one, and of a throw into traffic.
        // "rigid" is a flat card fixed to the car, the way the light used to be drawn, "laid" is the mesh on screen.
        struct Tally{double under=0,over=0,all=0,worst=0;void add(double y){all++;under+=y<0;over+=y>.25;worst=std::max(worst,std::abs(y));}};
        int dark=0;double pushed=0;
        auto survey=[&](const char *name){
            auto &r=Dark::rig(Dark::current());auto s=Dark::current();static std::map<std::string,std::pair<Tally,Tally>> all;auto &t=all[name];
            for(auto &h:r.headsets){
                if(h.car.hidden||(V{h.car.position.x,h.car.position.y,h.car.position.z}-Dark::subject).len()>90)continue;
                dark=std::max(dark,__builtin_popcount(h.broken&3));for(int k=0;k<4;k++)pushed=std::max(pushed,(h.at[k]-h.seat[k]).len());
                for(int side=0;side<2;side++)for(int j=0;j<=13;j++)for(int i=0;i<=6;i++){
                    double u=i/6.,v=j/13.,x=h.mid+(side?1:-1)*h.wide*.34+(u-.5)*3.1,z=h.front+h.reach*(v-.03);bool along=std::abs(h.nose.x)>.5;
                    auto q=simd_mul(h.car.simdWorldTransform,simd_make_float4(along?F3{float(h.nose.x*z),float(h.lo.y+.035),float(x)}:F3{float(x),float(h.lo.y+.035),float(h.nose.z*z)},1));
                    t.first.add(q.y-Dark::roadway(s,{q.x,0,q.z}));
                }
            }
            if(auto src=[r.road.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject)for(NSInteger i=0;i<src.vectorCount;i++){
                float at[3];memcpy(at,(const char*)src.data.bytes+src.dataOffset+i*src.dataStride,sizeof at);t.second.add(at[1]-Dark::roadway(s,{at[0],0,at[2]}));}
            return t;
        };
        std::pair<Tally,Tally> t;
        auto print=[&](const char *name){for(auto k:{&t.first,&t.second})printf("%-9s %-5s under the road %5.1f%%   over 25 cm up %5.1f%%   worst %.2f m   (%.0f points)\n",name,k==&t.first?"rigid":"laid",100*k->under/k->all,100*k->over/k->all,k->worst,k->all);
            printf("%-9s headlamps out on one car: %d, furthest a lamp was pushed in: %.3f m\n",name,dark,pushed);pushed=0;assert(t.second.all>0&&!t.second.under&&!t.second.over);dark=0;};
        Dark::hourOverride=1;[view selectEvent:23];
        for(int i=0;i<1500;i++)@autoreleasepool{
            if(i==1)tow.jump();for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance())tow.jump();
            tow.step(std::clamp(Route(tow.station).bend*.5-(tow.lateral()+(tow.station>60?3:0))*.37,-1.,1.));
            if(i%4==0){syncTow();[SCNTransaction flush];t=survey("rushhour");}
        }
        assert(tow.strikes);print("rushhour");
        // A dent on one headlamp puts out that lamp and its beam, and a new take has them back.
        [view selectEvent:23];syncTow();
        {
            auto &r=Dark::rig(Dark::Avenue);auto points=[&]{Dark::follow();return [r.road.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject.vectorCount;};
            for(auto &h:r.headsets){assert(!h.broken);for(int k=0;k<4;k++)assert(std::abs(h.seat[k].x)<1.1&&h.seat[k].y>.3&&h.seat[k].y<1);}
            auto &h=r.headsets.back();auto whole=points();V p=h.seat[0];Chassis::Dent dent{{-p.z,p.y,p.x},.12};
            Dark::smashLamps(h.car,&dent,1);assert(h.broken==1&&points()==whole-7*14);
            Dark::smashLamps(h.car,&dent,0);assert(!h.broken&&points()==whole);
        }
        // The --air traffic throw: wait, draw, let go, steer for the lane.
        [view selectEvent:21];hill.angle=32;for(int i=0;i<90;i++)hill.step(0,0);[view action:49];for(int i=0;i<98;i++)hill.step(0,0);hill.launch();
        for(int i=0;i<1200&&hill.state==Canyon::Flying;i++)@autoreleasepool{
            V q=hill.man.body[0],v=(q-hill.man.prev[0])*(1/dt);hill.step(std::clamp(-q.x*.6-v.x*.45,-1.,1.),0);
            if(i%4==0){syncHill();[SCNTransaction flush];t=survey("airmail");}
        }
        print("airmail");return 0;
    }
    if(argc>2&&!strcmp(argv[2],"catch")){
        // What the headlamps fall on: moments through a street run and of the throw into traffic, drawn with and without their light.
        // The brightest moments are kept as pictures. Anything that changes has to be something marked for it, so the road must not.
        auto frame=[&]{[SCNTransaction flush];(void)view.snapshot;return [NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];};
        auto light=[](NSBitmapImageRep *rep,NSInteger x,NSInteger y){auto p=rep.bitmapData+y*rep.bytesPerRow+x*rep.samplesPerPixel;return .2126*p[0]+.7152*p[1]+.0722*p[2];};
        auto look=[&](const char *name,int i,double &best,int &last){
            auto &r=Dark::rig(Dark::current());double most=0;for(auto n:r.thrown)most=std::max(most,double(n.light.intensity));if(most<30)return;
            auto with=frame();[SCNTransaction begin];[SCNTransaction setDisableActions:YES];std::vector<double> was;
            for(auto n:r.thrown){was.push_back(n.light.intensity);n.light.intensity=0;}[SCNTransaction commit];auto without=frame();
            for(size_t k=0;k<was.size();k++)r.thrown[k].light.intensity=was[k];
            int count=0,burnt=0;double gain=0,before=0;for(NSInteger y=0;y<with.pixelsHigh;y++)for(NSInteger x=0;x<with.pixelsWide;x++){double a=light(with,x,y),b=light(without,x,y);if(a-b>6){count++;gain+=a-b;before+=b;burnt+=a>250&&b<=250;}}
            double area=100.*count/(with.pixelsWide*with.pixelsHigh);if(area<.10)return;
            printf("%-9s tick %4d   %5.2f%% of the frame brighter, from %5.1f by %5.1f, %d pixels newly burnt out\n",name,i,area,before/count,gain/count,burnt);best=std::max(best,area);
            if(i-last<16)return;last=i;
            for(int k=0;k<2;k++)[[k?with:without representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:[NSString stringWithFormat:@".build/nights/catch-%s-%04d-%c.jpg",name,i,k?'b':'a'] atomically:YES];
        };
        Dark::hourOverride=1;[view selectEvent:23];double best=0;int last=-99;
        for(int i=0;i<2100;i++)@autoreleasepool{
            if(i==1)tow.jump();for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance())tow.jump();
            tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));if(i%40==0){syncTow();look("rushhour",i,best,last);}
        }
        assert(best>.1);best=0;last=-99;
        [view selectEvent:21];hill.angle=32;for(int i=0;i<90;i++)hill.step(0,0);[view action:49];for(int i=0;i<98;i++)hill.step(0,0);hill.launch();
        for(int i=0;i<1200&&hill.state==Canyon::Flying;i++)@autoreleasepool{
            V q=hill.man.body[0],v=(q-hill.man.prev[0])*(1/dt);hill.step(std::clamp(-q.x*.6-v.x*.45,-1.,1.),0);if(i%12==0){syncHill();look("airmail",i,best,last);}
        }
        return 0;
    }
    if(argc>2&&!strcmp(argv[2],"smash")){
        // Which crashes put a headlamp out: a street run for every line across the road, and what it left of the cars it met.
        int runs=0,met=0,moving=0,out=0;
        for(double lane=-5;lane<=5.01;lane+=.2)@autoreleasepool{
            Dark::hourOverride=1;[view selectEvent:23];syncTow();auto &r=Dark::rig(Dark::Avenue);runs++;
            for(int i=0;i<9840&&tow.phase!=Tow::Done;i++){
                if(i==1)tow.jump();for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance())tow.jump();
                tow.step(std::clamp(Route(tow.station).bend*.5-(tow.lateral()-(tow.station>14?lane:0))*.5,-1.,1.));
            }
            for(int i=0;i<trafficCount;i++)if(auto &c=tow.cars[i];c.dents){met++;moving+=traffic[i].speed>0;
                Dark::smashLamps(cars[i],c.dent.data(),c.dents);
                for(auto &h:r.headsets)if(h.car==cars[i]){double in=0;for(int k=0;k<4;k++)in=std::max(in,(h.at[k]-h.seat[k]).len());out+=h.broken!=0;
                    printf("line %+.1f  car %d (%s)  lamps out %x, furthest in %.3f m, dents",lane,i,trim(traffic[i].model).name.UTF8String,h.broken,in);for(int k=0;k<c.dents;k++)printf("  %.2f %.2f %+.2f / %.2f",c.dent[k].at.x,c.dent[k].at.y,c.dent[k].at.z,c.dent[k].deep);puts("");}
                Dark::smashLamps(cars[i],nullptr,0);}
        }
        printf("street: %d runs, %d dented cars, %d of them with their lamps on, %d lost a lamp\n",runs,met,moving,out);
        std::map<int,std::array<int,3>> tally;int shots=0;
        for(double angle=24;angle<=44;angle+=2)for(double x=-1.6;x<=1.61;x+=.4)@autoreleasepool{
            Dark::hourOverride=1;[view selectEvent:21];auto &r=Dark::rig(Dark::Delivery);hill.angle=angle;for(int i=0;i<90;i++)hill.step(0,0);[view action:49];for(int i=0;i<98;i++)hill.step(0,0);hill.launch();
            for(int i=0;i<1200&&hill.state==Canyon::Flying;i++){V q=hill.man.body[0],v=(q-hill.man.prev[0])*(1/dt);hill.step(std::clamp((x-q.x)*.6-v.x*.45,-1.,1.),0);}
            syncHill();for(int i=0;i<Yard::vehicleCount;i++){auto &v=hill.yard.traffic[i];if(!v.dents)continue;auto &t=tally[v.kind];t[0]++;
                for(auto &h:r.headsets)if(h.car==vehicles[i]){t[1]+=h.broken!=0;t[2]+=std::any_of(v.dent.begin(),v.dent.begin()+v.dents,[](auto &d){return d.at.x>1.3;});
                    if(h.broken&&v.kind&&shots<3){
                        // The front of the cab from close by, as it is and as it would be without its dents.
                        shots++;auto lens=node(view.scene.rootNode,nil,{},0);lens.camera=[SCNCamera camera];lens.camera.fieldOfView=42;lens.camera.zNear=.1;lens.camera.zFar=400;
                        V at=v.at({3.3,1.1,0}),eye=v.at({7.2,1.9,h.broken&1?-2.2:2.2});lens.position=xyz(eye);[lens lookAt:xyz(at) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                        auto was=view.pointOfView;view.pointOfView=lens;picture([NSString stringWithFormat:@"cab-%d-a",shots],false);
                        crumple([vehicles[i] childNodeWithName:@"cab" recursively:NO],nullptr,0,cabCore);Dark::smashLamps(vehicles[i],nullptr,0);Dark::follow();picture([NSString stringWithFormat:@"cab-%d-b",shots],false);
                        view.pointOfView=was;[lens removeFromParentNode];h.broken=1;}
                    if(h.broken){printf("throw %.0f deg, line %+.1f: vehicle %d kind %d lamps out %x\n",angle,x,i,v.kind,h.broken);}}}
        }
        for(auto &t:tally)printf("airmail: %s, %d dented, %d at the front, %d lost a lamp\n",t.first?"flatbed":"car",t.second[0],t.second[2],t.second[1]);
        return 0;
    }
    if(argc>2&&!strcmp(argv[2],"seen")){
        // How far things stand out: draw the frame with and without each one and compare the pixels it covers.
        // The water is compared with the lit lining under it, not with the lawn round the pool.
        auto grey=[&]{
            [SCNTransaction flush];(void)view.snapshot;auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
            std::vector<float> v(rep.pixelsWide*rep.pixelsHigh);int per=int(rep.samplesPerPixel);
            for(NSInteger y=0;y<rep.pixelsHigh;y++){auto p=rep.bitmapData+y*rep.bytesPerRow;for(NSInteger x=0;x<rep.pixelsWide;x++,p+=per)v[y*rep.pixelsWide+x]=.2126f*p[0]+.7152f*p[1]+.0722f*p[2];}
            return v;
        };
        int faint=0;
        auto seen=[&](const Take &t,int ticks,const char *what,SCNNode *(^find)(void)){
            double step[2]={},area[2]={};
            for(int late:{0,1}){
                Dark::hourOverride=late?1:12;run(t,ticks);auto n=find();auto with=grey();
                [SCNTransaction begin];[SCNTransaction setDisableActions:YES];n.hidden=YES;[SCNTransaction commit];auto without=grey();n.hidden=NO;
                double sum=0;int count=0;for(size_t i=0;i<with.size();i++){double d=std::abs(with[i]-without[i]);if(d>6){sum+=d;count++;}}
                step[late]=count?sum/count:0;area[late]=100.*count/with.size();
            }
            printf("%-9s %-14s day %5.1f over %5.2f%%   night %5.1f over %5.2f%%\n",t.name,what,step[0],area[0],step[1],area[1]);
            if(area[0]>.02)faint+=step[1]<12||area[1]<area[0]*.35;else puts("          (not in this frame)");
        };
        seen(takes[0],405,"performer",^{return actor;});seen(takes[0],405,"cart",^{return cart;});seen(takes[0],560,"box",^{return cargo[0];});
        seen(takes[1],430,"rival",^{return rivalActor;});
        seen(takes[2],111,"performer",^{return hero;});for(int i:{0,1,2})seen(takes[2],1,"boulder",^{return obstacles[i];});seen(takes[2],111,"gate flag",^{return pennants[0][0];});
        seen(takes[3],190,"performer",^{return hero;});seen(takes[3],190,"pool water",^{return waters[0];});seen(takes[3],330,"red car",^{return redWreck;});seen(takes[3],330,"workman",^{return locals[Yard::Mechanic];});
        seen(takes[4],300,"performer",^{return skater;});seen(takes[4],270,"barrier",^{return gates[0];});seen(takes[4],300,"pickup",^{return tug;});seen(takes[4],300,"parked car",^{return cars[4];});
        seen(takes[5],150,"own car",^{return dodgems[0];});seen(takes[5],150,"rival car",^{return dodgems[1];});seen(takes[5],150,"far car",^{return dodgems[2];});for(int i:{3,9,15,21})seen(takes[5],150,"vent",^{return vents[i];});
        seen(takes[6],265,"cart",^{return Links::car;});for(int i=0;i<5;i++)seen(takes[6],1,"keeper",^{return Links::keepers[i];});for(int i:{2,4})for(int at:{420,560})seen(takes[6],at,at<500?"keeper, 3.5 s":"keeper, 4.7 s",^{return Links::keepers[i];});seen(takes[6],265,"flag 1",^{return Links::pins[0];});for(int i:{0,1,2})seen(takes[6],265,"sign",^{return Links::boards[i];});seen(takes[6],265,"statue",^{return Links::balls[0];});
        printf("Hard to see at night: %d\n",faint);return 0;
    }
    // An event's name limits the pictures to that one, and skips the rest of the check.
    const char *one=nullptr;for(int i=2;i<argc;i++)if(!isdigit(argv[i][0]))one=argv[i];
    std::vector<int> hours;for(int i=2;i<argc;i++)if(isdigit(argv[i][0]))hours.push_back(atoi(argv[i])%24);if(hours.empty())hours={12,18,1};
    for(auto &t:takes)if(!one||!strcmp(one,t.name))for(int hour:hours)for(int k=0;k<int(t.at.size());k++)@autoreleasepool{
        Dark::hourOverride=hour;run(t,t.at[k]);picture([NSString stringWithFormat:@"%s-%d-%02d",t.name,k,hour],false);
    }
    if(one)return 0;
    // The reaction window and the menu follow the hour, and a replay keeps the light it was shot in.
    for(int hour:hours){
        Dark::hourOverride=hour;run(takes[4],300);picture([NSString stringWithFormat:@"window-%02d",hour],true);
        menu=true;for(int k:{0,3}){selection=k;motion.reveal=1;picture([NSString stringWithFormat:@"menu-%d-%02d",k,hour],true);}
        menu=false;motion.reveal=0;
    }
    {
        Dark::hourOverride=1;run(takes[0],1);for(int i=0;i<200;i++){match.step(game,0,false);tape.push_back(game);}
        Dark::hourOverride=12;double was=Dark::level;toggleReplay();cursor=100;syncScene(tape[cursor]);assert(replay&&was==1&&Dark::level==1&&!Dark::rig(Dark::Checkout).lamp.hidden);
        picture(@"replay-01",true);replay=false;
        [view action:15];assert(Dark::level==0);   // the retake is a new take, in the light of its own hour
    }
    // Night and back again must leave no trace in a set.
    for(auto &t:takes){
        Dark::hourOverride=1;run(t,t.at[1]);auto &r=Dark::rig(Dark::current());
        assert(Dark::level==1&&!r.lit.hidden&&!r.lamp.hidden&&r.lamp.light.castsShadow&&!r.key.light.castsShadow&&r.key.light.intensity<r.keyLevel*.4);
        Dark::hourOverride=12;run(t,t.at[1]);
        assert(r.lit.hidden&&r.lamp.hidden&&r.dome.hidden&&!r.lamp.light.castsShadow&&r.key.light.castsShadow);
        assert(r.key.light.intensity==r.keyLevel&&r.fill.light.intensity==r.fillLevel&&[r.key.light.color isEqual:r.keyTint]&&[r.fill.light.color isEqual:r.fillTint]);
        assert(r.scene.lightingEnvironment.intensity==r.env&&r.scene.fogStartDistance==r.from&&r.scene.fogEndDistance==r.to&&[r.scene.fogColor isEqual:r.haze]);
        for(SCNNode *n in r.carried)assert(n.hidden);for(auto &d:r.dimmers)assert(d.map.intensity==d.day);
        for(auto &f:r.floods)assert([[f.paint valueForKey:@"flood"] floatValue]==0);
    }
    // The cart's headlamps lie on the grass, wherever the cart is, and go out when it takes off.
    Dark::hourOverride=1;run(takes[6],265);
    {
        assert(!Dark::beams.hidden&&Dark::beams.opacity>.9);auto src=[Dark::beams.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
        for(NSInteger i=0;i<src.vectorCount;i++){float at[3];memcpy(at,(const char*)src.data.bytes+src.dataOffset+i*src.dataStride,sizeof at);V q{at[0],at[1],at[2]};double up=q.y-Golf::bed({q.x,0,q.z});assert(up>0&&up<.1);}
        double was=roundGolf.pos.y;roundGolf.pos.y+=2;Links::sync();assert(Dark::beams.opacity==0);roundGolf.pos.y=was;Links::sync();assert(Dark::beams.opacity>.9);
    }
    puts("Night sets passed");return 0;
}

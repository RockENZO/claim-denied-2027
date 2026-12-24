// --nights [hour ...] | --nights cost [n] | --nights seen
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
    if(argc>2&&!strcmp(argv[2],"seen")){
        // How far things stand out: draw the frame with and without each one and compare the pixels it covers.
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
        seen(takes[3],190,"performer",^{return hero;});seen(takes[3],190,"pool",^{return waters[0];});seen(takes[3],330,"red car",^{return redWreck;});seen(takes[3],330,"workman",^{return locals[Yard::Mechanic];});
        seen(takes[4],300,"performer",^{return skater;});seen(takes[4],270,"barrier",^{return gates[0];});seen(takes[4],300,"pickup",^{return tug;});seen(takes[4],300,"parked car",^{return cars[4];});
        seen(takes[5],150,"own car",^{return dodgems[0];});seen(takes[5],150,"rival car",^{return dodgems[1];});seen(takes[5],150,"far car",^{return dodgems[2];});for(int i:{3,9,15,21})seen(takes[5],150,"vent",^{return vents[i];});
        seen(takes[6],265,"cart",^{return Links::car;});for(int i=0;i<5;i++)seen(takes[6],1,"keeper",^{return Links::keepers[i];});seen(takes[6],265,"flag 1",^{return Links::pins[0];});for(int i:{0,1,2})seen(takes[6],265,"sign",^{return Links::boards[i];});seen(takes[6],265,"statue",^{return Links::balls[0];});
        printf("Hard to see at night: %d\n",faint);return 0;
    }
    std::vector<int> hours;for(int i=2;i<argc;i++)hours.push_back(atoi(argv[i])%24);if(hours.empty())hours={12,18,1};
    for(auto &t:takes)for(int hour:hours)for(int k=0;k<int(t.at.size());k++)@autoreleasepool{
        Dark::hourOverride=hour;run(t,t.at[k]);picture([NSString stringWithFormat:@"%s-%d-%02d",t.name,k,hour],false);
    }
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
    }
    puts("Night sets passed");return 0;
}

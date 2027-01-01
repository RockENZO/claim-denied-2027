// --pace [event] [frames] [face] | --pace beat [event] [frames] [face] | --pace stills [event] | --pace draws [event] | --pace ink | --pace window | --pace portrait
// Where a frame goes, off screen, with the same fixed run of play every time: physics, posing, broadcast graphics,
// SceneKit's encoding and Metal's own clock. It needs no visible window, so it also works behind the lock screen.
// Nothing overlaps here, so the parts add up to more than the game waits for: it draws on SceneKit's own thread.
// `beat` starts a frame on every 60th of a second and never waits for the chip, as --present does, so a portrait has to share
// the chip with the picture before it. It counts the refreshes that would have gone by without a new picture. No screen is involved.
namespace Pace {
struct Take {const char *name;int key;int from;};
static const Take takes[]={{"checkout",18,0},{"duel",19,0},{"downhill",20,0},{"airmail",21,0},{"rushhour",23,0},{"riot",22,0},{"parole",26,0},{"district",0,0}};
static double middle(std::vector<double> v,double u=.5){if(v.empty())return 0;std::sort(v.begin(),v.end());return v[size_t((v.size()-1)*u)];}
// Two ticks of play, steered by the clock alone.
static void play(const Take &t,int frame){
    for(int k=0;k<2;k++){
        if(t.key==18||t.key==19)match.step(game,0,t.key==19&&game.barGap()<3.4);
        else if(t.key==20||t.key==21){if(t.key==21&&frame==40&&!k)hill.launch();hill.step(t.key==20?sin(-hill.time):0,0);}
        else if(t.key==23){for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance())tow.jump();tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));}
        else if(t.key==22)matchCars.step(0,1);
        else if(t.key==26)roundGolf.step(sin(frame*.03)*.4,.8);
        else{district.step(0,1,dt);passers.step(district,darkness()>=.5);}
    }
}
static void draw(const Take &t){
    if(t.key==18||t.key==19)syncScene(game);else if(t.key==20||t.key==21)syncHill();else if(t.key==23)syncTow();
    else if(t.key==22)syncArena();else if(t.key==26)Links::sync();else syncTown();
}
static void open(Play *view,const Take &t){
    if(!t.key){[view enterTown];return;}
    [view selectEvent:t.key];
    if(t.key<=19)game.phase=Game::Drive;else if(t.key<=21)hill.press();else if(t.key==23)tow.jump();
    else if(t.key==22)matchCars.phase=Bumper::Driving;else roundGolf.phase=Golf::Drive;
}
// Which branches of a set hand SceneKit the most pieces. Counts everything not hidden, on screen or off.
static int pieces(SCNNode *n){if(n.hidden)return 0;int sum=int(n.geometry.geometryElementCount);for(SCNNode *c in n.childNodes)sum+=pieces(c);return sum;}
static void census(const Take &t,SCNNode *stage){
    struct Row {int each,many;NSInteger at;};std::map<int,Row> rows;int total=0;NSInteger k=0;
    for(SCNNode *n in stage.childNodes){int c=pieces(n);total+=c;auto &r=rows[-c];r.each=c;if(!r.many++)r.at=k;k++;}
    printf("%s: %d pieces in %lu branches\n",t.name,total,(unsigned long)stage.childNodes.count);
    std::vector<Row> top;for(auto &r:rows)top.push_back(r.second);
    std::sort(top.begin(),top.end(),[](const Row &a,const Row &b){return a.each*a.many>b.each*b.many;});
    for(size_t i=0;i<top.size()&&i<9;i++)printf("  %4d x %4d = %5d   first is branch %ld\n",top[i].many,top[i].each,top[i].many*top[i].each,(long)top[i].at);
}
// The kept lettering has to match freshly drawn lettering, on a plain screen and on a Retina one.
static int inkCheck(Play *view){
    liveFaces=false;Ink::rises=true;int worst=0,reused=0;
    for(int density:{1,2})for(auto &t:takes){
        [view.window setContentSize:NSMakeSize(1152,648)];town=false;open(view,t);Ink::forced=density;int off=0,most=0;long changed=0;double sum=0;
        for(int f=0;f<150;f++){
            play(t,f);if(f%50!=49)continue;draw(t);
            auto page=[&]{
                auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:1152*density pixelsHigh:648*density bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
                rep=[rep bitmapImageRepByRetaggingWithColorSpace:view.window.colorSpace]?:rep;rep.size=NSMakeSize(1152,648);
                [view.hud cacheDisplayInRect:view.hud.bounds toBitmapImageRep:rep];return rep;
            };
            Ink::live=false;page();auto fresh=page();Ink::live=true;page();page();Ink::hits=0;auto kept=page();reused+=Ink::hits;off+=Ink::hits;
            if(getenv("INK_DUMP"))for(auto r:{fresh,kept})[[r representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/ink-%d-%s-%03d-%d.png",density,t.name,f,r==kept] atomically:YES];
            for(NSInteger y=0;y<fresh.pixelsHigh;y++){auto a=fresh.bitmapData+y*fresh.bytesPerRow,b=kept.bitmapData+y*kept.bytesPerRow;
                for(NSInteger x=0;x<fresh.pixelsWide*4;x++)if(a[x]!=b[x]){changed++;sum+=std::abs(a[x]-b[x]);most=std::max(most,std::abs(a[x]-b[x]));}}
        }
        printf("%dx %-9s %3d lines kept, %6ld channel values differ, by %.2f on average and at most %d of 255\n",density,t.name,off,changed,sum/std::max(1l,changed),most);worst=std::max(worst,int(sum/1000));
    }
    // A glyph may land a fraction of a pixel aside; a shadow thrown the wrong way is a hundred times this.
    return worst<=300&&reused>50?0:1;
}
// The portrait that is not waited for has to be the one snapshotAtTime makes, by day and by night, clean and battered.
static int portraitCheck(){
    auto stop=[](const char *why){printf("portrait check stopped: %s\n",why);return 1;};   // it once ended under load without a word
    int worst=0,shots=0,again=0;double sum=0;long values=0;
    for(int who=0;who<4;who++)for(int late=0;late<2;late++)for(double injury:{0.,55.})for(int go=0;go<3;go++){
        life.cast=who;wardrobe();FaceCam::late=late;FaceCam::adaptive=false;NSImage *pair[3];   // finished on the spot, handed over, and handed over while the chip is too far behind
        // The same forty beats twice, waited for and not. A portrait still on its last pose would show up here.
        static bool warm=false;if(!warm){warm=true;for(int f=0;f<40;f++)FaceCam::image(f>12?.9:.1,f/60.,false,injury);}   // the very first run after a start settles in
        for(int k=0;k<3;k++){
            // Other programs can keep the chip from finishing in time, and then a portrait is rightly waited for. So wait for it here
            // rather than for a few milliseconds, and bring about the other case on purpose at the end, with three that never finish.
            static id<MTLCommandQueue> idle=[FaceCam::renderer.device newCommandQueue];
            FaceCam::ahead=k;FaceCam::lastClock=-1;
            for(int f=0;f<40;f++){
                if(k==2&&f==39)for(int i=0;i<3;i++)FaceCam::prints.push_back({[idle commandBuffer],nil});
                pair[k]=FaceCam::image(f>12?.9:.1,f/60.,false,injury);if(k&&f<39&&!FaceCam::prints.empty())[FaceCam::prints.back().work waitUntilCompleted];
            }
            if(k==2&&!FaceCam::prints.empty())return stop("it did not wait although three were outstanding");
            if(k==1){if(FaceCam::prints.empty())return stop("no portrait was on its way");FaceCam::collect(true);if(pair[1]==FaceCam::frame)return stop("the last portrait never arrived");pair[1]=FaceCam::frame;}
            if(!pair[k])return stop("no portrait at all");
        }
        NSBitmapImageRep *rep[3];for(int k=0;k<3;k++){
            rep[k]=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:320 pixelsHigh:320 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
            [NSGraphicsContext saveGraphicsState];NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep[k]];
            [pair[k] drawInRect:NSMakeRect(0,0,320,320) fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1];[NSGraphicsContext restoreGraphicsState];
            if(getenv("FACE_DUMP"))[[rep[k] representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/portrait-%d-%d-%.0f-%d.png",who,late,injury,k] atomically:YES];
        }
        int most=0;long lit=0;for(int k:{1,2})for(NSInteger y=0;y<320;y++){auto a=rep[0].bitmapData+y*rep[0].bytesPerRow,b=rep[k].bitmapData+y*rep[k].bytesPerRow;for(int x=0;x<1280;x++){int d=std::abs(a[x]-b[x]);most=std::max(most,d);sum+=d;lit+=a[x]>0;values++;}}
        if(lit<80000)return stop("portrait mostly empty");
        // On a busy chip SceneKit now and then draws one and the same pose a few levels apart, even waited for both times (3 of 640).
        // That does not come twice. A pose that is late or a lamp that is wrong does, every time.
        if(most&&go<2){printf("performer %d %s injury %2.0f: %d of 255 apart, once more\n",who,late?"night":"day",injury,most);again++;continue;}
        printf("performer %d %s injury %2.0f: at most %d of 255 apart\n",who,late?"night":"day",injury,most);worst=std::max(worst,most);shots++;break;
    }
    printf("%d portraits, %d drawn again, worst %d, mean %.4f\n",shots,again,worst,sum/values);
    return worst?1:0;
}
// The real window, photographed with lettering drawn afresh and then with kept lettering. Same still moment.
static int windowCheck(Play *view){
    liveFaces=false;auto w=view.window;[NSApp finishLaunching];[w center];[w orderFront:nil];open(view,takes[4]);for(int f=0;f<50;f++)play(takes[4],f);draw(takes[4]);
    auto page=[&](int n){
        for(int i=0;i<3;i++){view.hud.needsDisplay=YES;[view.hud displayIfNeeded];[SCNTransaction flush];[CATransaction flush];[NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.4]];}
        auto job=[NSTask launchedTaskWithLaunchPath:@"/usr/sbin/screencapture" arguments:@[@"-x",@"-o",@"-l",[NSString stringWithFormat:@"%ld",(long)w.windowNumber],[NSString stringWithFormat:@".build/window-%d.png",n]]];
        [job waitUntilExit];return job.terminationStatus;
    };
    Ink::live=false;int bad=page(0);Ink::live=true;Ink::hits=0;bad|=page(1);printf("%d lines kept, capture status %d\n",Ink::hits,bad);return bad;
}
struct Beat {std::vector<double> busy,portrait,chip;int late=0,frames=0;};
static Beat beat(const Take &t,Play *view,SCNRenderer *renderer,NSBitmapImageRep *page,MTLRenderPassDescriptor *pass,id<MTLCommandQueue> queue,int wide,int high,int frames){
    Beat out;const double tick=1/60.;auto room=dispatch_semaphore_create(3);auto group=dispatch_group_create();
    const int all=frames+30;auto done=std::make_shared<std::vector<std::pair<double,double>>>(all);double next=CACurrentMediaTime()+tick;const double origin=next;
    for(int f=0;f<all;f++)@autoreleasepool{
        dispatch_semaphore_wait(room,DISPATCH_TIME_FOREVER);
        for(double left;(left=next-CACurrentMediaTime())>0;)if(left>.001)usleep(useconds_t((left-.0008)*1e6));
        double a=CACurrentMediaTime(),faces=FaceCam::renderMs;play(t,f);double a1=CACurrentMediaTime();draw(t);double a2=CACurrentMediaTime();[SCNTransaction flush];double a3=CACurrentMediaTime();
        [view.hud cacheDisplayInRect:view.hud.bounds toBitmapImageRep:page];
        double a4=CACurrentMediaTime();auto buffer=[queue commandBuffer];[renderer renderAtTime:100+f/60. viewport:CGRectMake(0,0,wide,high) commandBuffer:buffer passDescriptor:pass];
        static const bool trace=getenv("PACE_TRACE");
        if(trace&&CACurrentMediaTime()-a>.014)printf("  beat %3d: physics %.1f, posing %.1f, flush %.1f, graphics %.1f of which portrait %.1f, encode %.1f\n",f,(a1-a)*1e3,(a2-a1)*1e3,(a3-a2)*1e3,(a4-a3)*1e3,FaceCam::renderMs-faces,(CACurrentMediaTime()-a4)*1e3);
        dispatch_group_enter(group);[buffer addCompletedHandler:^(id<MTLCommandBuffer> b){(*done)[f]={b.GPUEndTime,b.GPUEndTime-b.GPUStartTime};dispatch_semaphore_signal(room);dispatch_group_leave(group);}];
        [buffer commit];double b=CACurrentMediaTime();
        static const bool dump=getenv("PACE_DUMP");if(dump&&f>=30)printf("each %d %.3f\n",f,(b-a)*1000);
        if(f>=30){out.busy.push_back((b-a)*1000);out.portrait.push_back(FaceCam::renderMs-faces);}
        next=std::max(next+tick,origin+std::ceil((b-origin)/tick)*tick);
    }
    dispatch_group_wait(group,DISPATCH_TIME_FOREVER);
    long shown=0;for(int f=0;f<all;f++){
        long at=std::max(shown+1,long(std::ceil(((*done)[f].first-origin)/tick)));
        if(f>=30){out.late+=int(at-shown-1);out.frames++;out.chip.push_back((*done)[f].second*1000);}shown=at;
    }
    return out;
}
static int run(Play *view,int argc,char **argv){
    if(argc>2&&!strcmp(argv[2],"window")){assert(!saveEnabled);Booth::level=0;motion.enabled=false;motion.reveal=0;helmet=false;return windowCheck(view);}
    if(argc>2&&!strcmp(argv[2],"ink")){assert(!saveEnabled);Booth::level=0;motion.enabled=false;motion.reveal=0;helmet=false;return inkCheck(view);}
    if(argc>2&&!strcmp(argv[2],"portrait")){assert(!saveEnabled);return portraitCheck();}
    Ink::live=true;
    assert(!saveEnabled);Booth::level=0;motion.enabled=false;motion.reveal=0;padUI=false;helmet=false;
    const bool stills=argc>2&&!strcmp(argv[2],"stills");const bool count=argc>2&&!strcmp(argv[2],"draws");const bool paced=argc>2&&!strcmp(argv[2],"beat");const char *only=nullptr;int frames=120;bool full=false;
    for(int i=stills||count||paced?3:2;i<argc;i++)if(isdigit(argv[i][0]))frames=std::max(10,atoi(argv[i]));else if(!strcmp(argv[i],"face"))full=true;else only=argv[i];
    FaceCam::adaptive=!full&&!stills;FaceCam::ahead=!stills;view.rendersContinuously=NO;view.hidden=YES;
    const int wide=stills?1152:2304,high=stills?648:1296;auto device=view.device;auto queue=[device newCommandQueue];
    auto kind=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB width:wide height:high mipmapped:NO];
    kind.usage=MTLTextureUsageRenderTarget;kind.storageMode=MTLStorageModePrivate;auto flat=[device newTextureWithDescriptor:kind];
    kind.textureType=MTLTextureType2DMultisample;kind.sampleCount=4;auto colour=[device newTextureWithDescriptor:kind];
    kind.pixelFormat=MTLPixelFormatDepth32Float;auto depth=[device newTextureWithDescriptor:kind];
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];auto ink=pass.colorAttachments[0];
    ink.texture=colour;ink.resolveTexture=flat;ink.loadAction=MTLLoadActionClear;ink.storeAction=MTLStoreActionMultisampleResolve;
    pass.depthAttachment.texture=depth;pass.depthAttachment.loadAction=MTLLoadActionClear;pass.depthAttachment.storeAction=MTLStoreActionDontCare;
    auto page=[view.hud bitmapImageRepForCachingDisplayInRect:view.hud.bounds];
    if(stills)[[NSFileManager defaultManager] createDirectoryAtPath:@".build/pace" withIntermediateDirectories:YES attributes:nil error:nil];
    else if(paced)printf("%dx%d MSAA4 on a 60 Hz beat, ms: median (p95, worst)\n%-9s %22s %22s %22s   refreshes missed\n",wide,high,"","main thread","portrait","GPU");
    else if(!count)printf("%dx%d MSAA4, ms: median (p95)\n%-9s %14s %14s %14s %14s %14s   main+encode\n",wide,high,"","physics","posing","graphics","encode","GPU");
    bool found=false;
    for(auto &t:takes){
        if(only&&strcmp(only,t.name))continue;
        found=true;const double from=CACurrentMediaTime();open(view,t);const double opened=(CACurrentMediaTime()-from)*1e3;
        if(paced&&getenv("PACE_TRACE"))printf("  %s opened in %.0f ms\n",t.name,opened);
        if(count){for(int f=0;f<60;f++)play(t,f);draw(t);[SCNTransaction flush];census(t,view.scene.rootNode);continue;}
        std::vector<double> part[5],sum;
        // The hidden view draws on its own thread and would hold the scene's lock, so it lets go of it for the whole run.
        SCNScene *shownScene=nil;static SCNNode *eye;
        auto take=[&]{shownScene=view.scene;eye=view.pointOfView;view.scene=nil;};
        draw(t);[SCNTransaction flush];take();auto before=filming;filming=[]{return eye;};
        auto renderer=[SCNRenderer rendererWithDevice:device options:nil];renderer.scene=shownScene;renderer.pointOfView=eye;
        // This renderer stands in for the view, which stays out of it: a set readied for both is a fifth of a millisecond dearer a frame.
        readySet(renderer,shownScene);
        if(paced){
            auto r=beat(t,view,renderer,page,pass,queue,wide,high,frames);renderer.scene=nil;view.scene=shownScene;view.pointOfView=eye;filming=before;
            printf("%-9s",t.name);for(auto &v:{r.busy,r.portrait,r.chip})printf(" %7.2f (%5.2f, %5.2f)",middle(v),middle(v,.95),middle(v,1));
            printf("   %d in %d frames, %.1f a second\n",r.late,r.frames,60.*r.frames/(r.frames+r.late));fflush(stdout);continue;
        }
        for(int f=0;f<frames+30;f++)@autoreleasepool{
            double a=CACurrentMediaTime();play(t,f);
            double b=CACurrentMediaTime();draw(t);[SCNTransaction flush];
            double c=CACurrentMediaTime();if(!stills)[view.hud cacheDisplayInRect:view.hud.bounds toBitmapImageRep:page];
            double d=CACurrentMediaTime();
            if(stills&&f%30!=29)continue;
            // A door can swap the scene in the middle of a run.
            if(view.scene){take();renderer.scene=shownScene;renderer.pointOfView=eye;}
            if(stills){
                for(int k=0;k<2;k++)[renderer snapshotAtTime:100+f/60. withSize:CGSizeMake(wide,high) antialiasingMode:SCNAntialiasingModeMultisampling4X];
                auto pic=[renderer snapshotAtTime:100+f/60. withSize:CGSizeMake(wide,high) antialiasingMode:SCNAntialiasingModeMultisampling4X];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/pace/%s-%03d.png",t.name,f] atomically:YES];
                continue;
            }
            auto buffer=[queue commandBuffer];double from=CACurrentMediaTime();
            [renderer renderAtTime:100+f/60. viewport:CGRectMake(0,0,wide,high) commandBuffer:buffer passDescriptor:pass];
            double e=CACurrentMediaTime();[buffer commit];[buffer waitUntilCompleted];
            if(f<30)continue;
            const double spent[]={b-a,c-b,d-c,e-from,buffer.GPUEndTime-buffer.GPUStartTime};
            for(int k=0;k<5;k++)part[k].push_back(spent[k]*1000);
            sum.push_back((d-a+e-from)*1000);
        }
        renderer.scene=nil;view.scene=shownScene;view.pointOfView=eye;filming=before;
        if(stills)continue;
        printf("%-9s",t.name);for(auto &v:part)printf(" %6.2f (%5.2f)",middle(v),middle(v,.95));
        printf("   %6.2f (%5.2f)\n",middle(sum),middle(sum,.95));fflush(stdout);
    }
    return found?0:1;
}
}

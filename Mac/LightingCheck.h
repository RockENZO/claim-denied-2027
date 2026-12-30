#import <Metal/Metal.h>
// Windowed SceneKit probe. Only --lighting installs the delegate. No save, input or audio loop.
@interface FrameProbe : NSObject<SCNSceneRendererDelegate>{
    std::vector<double> intervals;
    double prior;
}
@end
@implementation FrameProbe
-(void)renderer:(id<SCNSceneRenderer>)sender didRenderScene:(SCNScene *)scene atTime:(NSTimeInterval)time{
    @synchronized(self){
        double now=CACurrentMediaTime();
        if(prior)intervals.push_back((now-prior)*1000);
        prior=now;
    }
}
-(void)reset{
    @synchronized(self){intervals.clear();prior=0;}
}
-(BOOL)report:(int)mode{
    @synchronized(self){
        if(intervals.size()<2)return NO;
        std::sort(intervals.begin(),intervals.end());
        printf("event %d: %zu intervals, median %.2f ms, p95 %.2f ms\n",mode,intervals.size(),
               intervals[intervals.size()/2],intervals[(intervals.size()*95-1)/100]);
        return YES;
    }
}
@end
static int lightingCheck(NSApplication *app,NSWindow *window,Play *view,bool tour=false,bool faceTest=false){
    assert(!saveEnabled);
    [app finishLaunching];[window center];[window orderFront:nil];
    FrameProbe *probe=[FrameProbe new];view.delegate=probe;
    view.rendersContinuously=YES;view.preferredFramesPerSecond=60;
    printf("SceneKit %s %.0f x %.0f pt @%.1fx\n",view.device.name.UTF8String,
           view.bounds.size.width,view.bounds.size.height,window.backingScaleFactor);
    if(tour){
        // The whole tow in real time, one line per straight and the bend after it.
        [view selectEvent:23];tow.jump();syncTow();(void)view.snapshot;[probe reset];
        for(int leg=0;leg<Route::legCount;leg++){
            int near=0,frames=0;double busy=0;
            for(;tow.phase==Tow::Ride&&(leg+1==Route::legCount||tow.station<Route::plan.leg[leg+1].from);frames++)@autoreleasepool{
                double begin=CACurrentMediaTime();
                for(int k=0;k<2;k++){
                    for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance())tow.jump();
                    tow.step(std::clamp(Route(tow.station).bend*.5-tow.lateral()*.37,-1.,1.));
                }
                syncTow();near=std::max(near,folkDrawn);view.hud.needsDisplay=YES;[SCNTransaction flush];
                double used=CACurrentMediaTime()-begin;busy+=used;
                [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:std::max(.001,1./60-used)]];
            }
            printf("to %.0f m, up to %d people, update with waits %.2f ms: ",tow.station,near,busy/std::max(1,frames)*1000);
            if(![probe report:23])return 1;
            [probe reset];
        }
        view.delegate=nil;return tow.won()?0:1;
    }
    for(int pass=0;pass<(faceTest?2:1);pass++)for(int mode:{18,19,20,21,23,22,26})@autoreleasepool{
        if(faceTest&&mode!=23)continue;
        if(faceTest){liveFaces=pass;helmet=false;}
        [view selectEvent:mode];
        if(mode<=19)game.phase=Game::Drive;
        if(outdoors)hill.press();
        if(street)tow.jump();
        if(bumper)matchCars.phase=Bumper::Driving;
        if(golf)roundGolf.phase=Golf::Drive;
        for(int frame=0;frame<=150;frame++)@autoreleasepool{
            if(frame==30){[probe reset];FaceCam::reused=FaceCam::renders=0;FaceCam::renderMs=0;}
            double begin=CACurrentMediaTime();
            for(int step=0;step<2;step++){
                if(golf)roundGolf.step(sin(frame*.03)*.4,.8);
                else if(bumper)matchCars.step(0,1);
                else if(street)tow.step(0);
                else if(outdoors){
                    if(mode==21&&frame==40&&!step)hill.launch();
                    hill.step(0,0);
                }else match.step(game,0,false);
            }
            if(golf)Links::sync();
            else if(bumper)syncArena();
            else if(street)syncTow();
            else if(outdoors)syncHill();
            else syncScene(game);
            view.hud.needsDisplay=YES;
            if(faceTest)[view.hud displayIfNeeded];
            [SCNTransaction flush];
            double left=1./60-(CACurrentMediaTime()-begin);
            [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:std::max(.001,left)]];
        }
        if(faceTest)printf("live %d visible %d renders %d mean %.2f ms\n",pass,!!(window.occlusionState&NSWindowOcclusionStateVisible),FaceCam::renders,FaceCam::renderMs/std::max(1,FaceCam::renders));
        if(![probe report:mode])return 1;
        // GPU readback happens after the sample, never inside it.
        auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
        NSString *path=[NSString stringWithFormat:@".build/light-%d.jpg",mode];
        if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:path atomically:YES])return 1;
    }
    view.delegate=nil;
    return 0;
}

// --present [event] | --present face [full]
// A separate presentation probe. SCNView does not hand out its drawable, so this one draws on the main thread, after the
// physics, posing and graphics. The game draws beside them, so what it shows is never slower than what is printed here.
// Match the launch above, but own the Metal pass so that presentedTime is observable.
#import <QuartzCore/CAMetalLayer.h>
static void printSample(const char *name,std::vector<double> sample){
    if(sample.empty())return;
    std::sort(sample.begin(),sample.end());
    printf("%s: n=%zu median %.2f ms p95 %.2f ms max %.2f ms\n",name,sample.size(),
           sample[sample.size()/2],sample[(sample.size()*95-1)/100],sample.back());
}
static int checkLaunch(NSApplication *app,NSWindow *window,Play *view,const Pace::Take &take,bool portrait=false){
    assert(!saveEnabled);Booth::level=0;motion.enabled=false;motion.reveal=0;FaceCam::ahead=Ink::live=true;
    [app finishLaunching];helmet=false;Pace::open(view,take);Pace::draw(take);
    auto layer=[CAMetalLayer layer];layer.device=view.device;
    if(!layer.device){fprintf(stderr,"No device\n");return 1;}
    NSView *screen=[[NSView alloc]initWithFrame:view.bounds];
    screen.layer=layer;screen.wantsLayer=YES;window.contentView=screen;
    auto hud=view.hud;[hud removeFromSuperview];hud.wantsLayer=YES;[screen addSubview:hud];
    [window center];[window makeKeyAndOrderFront:nil];[app activateIgnoringOtherApps:YES];[window display];
    [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.25]];
    // runUntilDate alone does not dispatch AppKit's queued activation events.
    auto pump=[&]{
        while(NSEvent *event=[app nextEventMatchingMask:NSEventMaskAny untilDate:NSDate.distantPast inMode:NSDefaultRunLoopMode dequeue:YES])
            [app sendEvent:event];
        [app updateWindows];
    };
    // Without this the window never learns that it is on screen.
    for(int i=0;i<50&&(!window.isKeyWindow||!(window.occlusionState&NSWindowOcclusionStateVisible));i++){
        pump();[NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.02]];
    }
    printf("Display active %d key %d visible %d screen %d\n",app.isActive,window.isKeyWindow,window.isVisible,window.screen!=nil);
    CGSize size=[screen convertRectToBacking:screen.bounds].size;
    layer.drawableSize=size;
    auto renderer=[SCNRenderer rendererWithDevice:layer.device options:nil];
    static SCNNode *eye;eye=view.pointOfView;renderer.scene=view.scene;renderer.pointOfView=eye;view.scene=nil;filming=[]{return eye;};
    auto queue=[layer.device newCommandQueue];
    auto target=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:layer.pixelFormat
        width:size.width height:size.height mipmapped:NO];
    target.textureType=MTLTextureType2DMultisample;target.sampleCount=4;
    target.storageMode=MTLStorageModePrivate;target.usage=MTLTextureUsageRenderTarget;
    auto color=[layer.device newTextureWithDescriptor:target];
    target.pixelFormat=MTLPixelFormatDepth32Float;
    auto depth=[layer.device newTextureWithDescriptor:target];
    if(!color||!depth||!queue){fprintf(stderr,"No render target\n");return 1;}
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
    auto output=pass.colorAttachments[0];output.texture=color;
    output.loadAction=MTLLoadActionClear;output.storeAction=MTLStoreActionMultisampleResolve;
    pass.depthAttachment.texture=depth;pass.depthAttachment.loadAction=MTLLoadActionClear;
    pass.depthAttachment.storeAction=MTLStoreActionDontCare;
    auto probe=[FrameProbe new];renderer.delegate=probe;
    NSMutableArray<NSNumber *> *times=[NSMutableArray array];
    std::vector<double> update,encode,wait,hudTimes;int visible=0,front=0;
    auto group=dispatch_group_create();
    __block NSUInteger callbacks=0;
    __block std::vector<double> gpu;
    for(int frame=0;frame<=150;frame++)@autoreleasepool{
        if(frame==30){[probe reset];FaceCam::reused=FaceCam::renders=0;FaceCam::renderMs=0;}
        double start=CACurrentMediaTime();
        pump();Pace::play(take,frame);Pace::draw(take);
        double before=CACurrentMediaTime();
        view.hud.needsDisplay=YES;[view.hud displayIfNeeded];
        if(frame>=30){
            hudTimes.push_back((CACurrentMediaTime()-before)*1000);
            visible+=!!(window.occlusionState&NSWindowOcclusionStateVisible);
            front+=app.isActive&&window.isKeyWindow;
        }
        [SCNTransaction flush];
        double ready=CACurrentMediaTime();
        id<CAMetalDrawable> drawable=[layer nextDrawable];if(!drawable){fprintf(stderr,"No drawable at %d\n",frame);return 1;}
        double acquired=CACurrentMediaTime();
        output.resolveTexture=drawable.texture;
        auto buffer=[queue commandBuffer];
        [renderer renderAtTime:start viewport:CGRectMake(0,0,size.width,size.height)
                 commandBuffer:buffer passDescriptor:pass];
        if(frame>=30){
            update.push_back((ready-start)*1000);wait.push_back((acquired-ready)*1000);
            encode.push_back((CACurrentMediaTime()-acquired)*1000);
            dispatch_group_enter(group);
            [drawable addPresentedHandler:^(id<MTLDrawable> d){
                @synchronized(times){callbacks++;if(d.presentedTime>0)[times addObject:@(d.presentedTime)];}
                dispatch_group_leave(group);
            }];
        }
        if(frame>=30){
            dispatch_group_enter(group);
            [buffer addCompletedHandler:^(id<MTLCommandBuffer> b){
                if(b.error)NSLog(@"Presentation error %@",b.error);
                else if(b.GPUEndTime>b.GPUStartTime){
                    @synchronized(times){gpu.push_back((b.GPUEndTime-b.GPUStartTime)*1000);}
                }
                dispatch_group_leave(group);
            }];
        }
        [buffer presentDrawable:drawable];[buffer commit];output.resolveTexture=nil;
        // The next drawable keeps time with the screen. A sleep of our own would drift past every few refreshes.
        [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.0005]];
    }
    for(int i=0;i<100&&dispatch_group_wait(group,DISPATCH_TIME_NOW);i++)
        [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:.01]];
    if(dispatch_group_wait(group,DISPATCH_TIME_NOW)||gpu.size()!=121||callbacks!=121)return 1;
    printSample("physics + sync",update);printSample("drawable wait",wait);
    printSample("CPU encode",encode);printSample("GPU duration",gpu);
    printSample("HUD incl. portrait",hudTimes);
    {
        printf("Window visible %d/121 foreground %d/121 snapshots %d mean %.2f ms\n",visible,front,FaceCam::renders,FaceCam::renderMs/std::max(1,FaceCam::renders));
        printf("reused %d\n",FaceCam::reused);
        if(portrait&&!FaceCam::renders)return 1;
    }
    if(times.count<3){
        fprintf(stderr,"Presentation unavailable: %lu timestamps, %lu callbacks, window visible=%d\n",
                (unsigned long)times.count,(unsigned long)callbacks,int((window.occlusionState&NSWindowOcclusionStateVisible)!=0));
        [probe report:take.key];return 2;
    }
    [times sortUsingSelector:@selector(compare:)];
    std::vector<double> shown;
    for(NSUInteger i=1;i<times.count;i++)shown.push_back((times[i].doubleValue-times[i-1].doubleValue)*1000);
    printf("%s %s %.0fx%.0f MSAA4, %lu/121 presented\n",take.name,layer.device.name.UTF8String,size.width,size.height,(unsigned long)times.count);
    printSample("presentation intervals",shown);
    printf("mean %.2f fps, >25 ms %zu/%zu\n",shown.size()/(times.lastObject.doubleValue-times.firstObject.doubleValue),
        size_t(std::count_if(shown.begin(),shown.end(),[](double d){return d>25;})),shown.size());
    if((visible!=121||front!=121||times.count!=121))return 2;
    return [probe report:take.key]?0:1;
}

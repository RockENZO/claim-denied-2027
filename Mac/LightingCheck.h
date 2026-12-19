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
static int lightingCheck(NSApplication *app,NSWindow *window,Play *view){
    assert(!saveEnabled);
    [app finishLaunching];[window center];[window orderFront:nil];
    FrameProbe *probe=[FrameProbe new];view.delegate=probe;
    view.rendersContinuously=YES;view.preferredFramesPerSecond=60;
    printf("SceneKit %s %.0f x %.0f pt @%.1fx\n",view.device.name.UTF8String,
           view.bounds.size.width,view.bounds.size.height,window.backingScaleFactor);
    for(int mode:{18,19,20,21,23,22})@autoreleasepool{
        [view selectEvent:mode];
        if(mode<=19)game.phase=Game::Drive;
        if(outdoors)hill.press();
        if(street)tow.jump();
        if(bumper)matchCars.phase=Bumper::Driving;
        for(int frame=0;frame<=150;frame++)@autoreleasepool{
            if(frame==30)[probe reset];
            double begin=CACurrentMediaTime();
            for(int step=0;step<2;step++){
                if(bumper)matchCars.step(0,1);
                else if(street)tow.step(0);
                else if(outdoors){
                    if(mode==21&&frame==40&&!step)hill.launch();
                    hill.step(0,0);
                }else match.step(game,0,false);
            }
            if(bumper)syncArena();
            else if(street)syncTow();
            else if(outdoors)syncHill();
            else syncScene(game);
            view.hud.needsDisplay=YES;
            [SCNTransaction flush];
            double left=1./60-(CACurrentMediaTime()-begin);
            [NSRunLoop.currentRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:std::max(.001,left)]];
        }
        if(![probe report:mode])return 1;
        // GPU readback happens after the sample, never inside it.
        auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
        NSString *path=[NSString stringWithFormat:@".build/light-%d.jpg",mode];
        if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:path atomically:YES])return 1;
    }
    view.delegate=nil;
    return 0;
}

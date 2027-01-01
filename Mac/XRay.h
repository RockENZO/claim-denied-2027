#pragma once
// Atlas rows are ordered from the top. AppKit source rectangles start at the bottom.
static NSString *partName(int part){
    static NSArray *names=@[@"pelvis",@"ribs",@"skull",@"left elbow",@"left wrist",@"right elbow",
                            @"right wrist",@"left knee",@"left ankle",@"right knee",@"right ankle"];
    return names[part];
}
static void film(int part,double x,double y,double side,double angle,double alpha){
    if(part<0)return;
    static NSImage *atlas=[[NSImage alloc]initWithContentsOfURL:[NSBundle.mainBundle URLForResource:@"Films" withExtension:@"png"]];
    constexpr int tiles[]={0,1,2,3,4,3,4,6,7,6,7};
    int tile=tiles[part];
    double w=atlas.size.width/3,h=atlas.size.height/3;
    NSRect crop=NSInsetRect(NSMakeRect(tile%3*w,(2-tile/3)*h,w,h),4,4);
    rotatePrint(x+side*.5,y+side*.5,angle);
    double r=side*.5;
    auto border=[NSBezierPath bezierPathWithRect:NSMakeRect(-r+1,-r+1,side-2,side-2)];
    [[rgb(blackInk) colorWithAlphaComponent:.38*alpha]setStroke];border.lineWidth=4;[border stroke];
    [[rgb(paper) colorWithAlphaComponent:alpha]setStroke];border.lineWidth=2;[border stroke];
    if(part==5||part==6||part==9||part==10){
        auto mirror=[NSAffineTransform transform];[mirror scaleXBy:-1 yBy:1];[mirror concat];
    }
    [atlas drawInRect:NSMakeRect(-r+2,-r+2,side-4,side-4) fromRect:crop
             operation:NSCompositingOperationSourceOver fraction:alpha respectFlipped:YES hints:nil];
    [NSGraphicsContext restoreGraphicsState];
}
// The plates are only unpacked when first drawn, about 20 ms, which used to land on the very tick a bone broke.
static void readyFilms(){
    static bool done=false;if(done)return;done=true;
    auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:174 pixelsHigh:174 bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    [NSGraphicsContext saveGraphicsState];NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    film(1,0,0,174,0,1);[NSGraphicsContext.currentContext flushGraphics];[NSGraphicsContext restoreGraphicsState];
}

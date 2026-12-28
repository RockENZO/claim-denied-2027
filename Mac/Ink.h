// Outlined lettering carries a soft drop shadow, and blurring that anew for every line in every frame took longer than
// posing the performer. A line that comes back exactly where it was is kept as pixels and laid down again.
#pragma once
namespace Ink {
static bool live=false;              // only the running game and --pace keep lettering; stills for the log draw everything
static bool ready=false;static CGAffineTransform base;static double scale=1;static NSColorSpace *space;
struct Line {CGImageRef image;CGRect at;};   // where it lies in the view, in points
static std::map<std::string,Line> kept;static std::map<std::string,int> once;static int hits=0;static double forced=0;   // tests: how many lines were laid down again, and a screen of another density
static void drop(){for(auto &l:kept)CGImageRelease(l.second.image);kept.clear();once.clear();}
static double lean=1;static bool rises=false;   // shadows ignore every transform but the page's own, so some pages throw them upward
// Called with the view's own coordinates in force, before the broadcast frame is scaled to fit.
static void open(double backing,NSColorSpace *colours){
    if(backing!=scale||space!=colours&&![space isEqual:colours])drop();
    base=CGContextGetCTM(NSGraphicsContext.currentContext.CGContext);scale=backing;space=colours;ready=live&&colours;
}
static void close(){ready=false;}
// Lettering that is faded line by line, not as one sheet, lets its outline show through and has to be drawn.
struct Fresh {bool was=ready;Fresh(){ready=false;}~Fresh(){ready=was;}};
// Draws `work`, or its pixels from last time. `box` is in the coordinates in force and must hold all of it.
template<class F> static void line(const std::string &what,NSRect box,F work){
    auto c=NSGraphicsContext.currentContext.CGContext;
    if(!ready){work();return;}
    auto t=CGAffineTransformConcat(CGContextGetCTM(c),CGAffineTransformInvert(base));
    if(std::abs(t.b)>1e-9||std::abs(t.c)>1e-9){work();return;}
    char where[128];snprintf(where,sizeof where,"|%.5f %.5f %.4f %.4f",t.a,t.d,t.tx,t.ty);auto key=what+where;
    auto found=kept.find(key);
    if(found==kept.end()){
        // A running clock never says the same thing twice; keep only what does.
        if(kept.size()>400||once.size()>2000)drop();
        if(!once[key]++){work();return;}
        auto r=CGRectApplyAffineTransform(box,t);
        const double x=std::floor(r.origin.x*scale),y=std::floor(r.origin.y*scale),w=std::ceil(CGRectGetMaxX(r)*scale)-x,h=std::ceil(CGRectGetMaxY(r)*scale)-y;
        if(w<1||h<1||w>4096||h>1024){work();return;}
        auto rep=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
        rep=[rep bitmapImageRepByRetaggingWithColorSpace:space]?:rep;rep.size=NSMakeSize(w/scale,h/scale);
        auto page=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];if(!page){work();return;}
        [NSGraphicsContext saveGraphicsState];
        auto up=[NSGraphicsContext graphicsContextWithCGContext:page.CGContext flipped:YES];NSGraphicsContext.currentContext=up;
        CGContextTranslateCTM(up.CGContext,0,h/scale);CGContextScaleCTM(up.CGContext,1,-1);
        CGContextTranslateCTM(up.CGContext,-x/scale,-y/scale);CGContextConcatCTM(up.CGContext,t);
        lean=rises?-1:1;work();lean=1;[up flushGraphics];[NSGraphicsContext restoreGraphicsState];
        auto image=CGImageRetain(rep.CGImage);if(!image){work();return;}
        found=kept.emplace(key,Line{image,CGRectMake(x/scale,y/scale,w/scale,h/scale)}).first;
    }else hits++;
    auto &l=found->second;
    CGContextSaveGState(c);CGContextConcatCTM(c,CGAffineTransformInvert(t));
    CGContextTranslateCTM(c,l.at.origin.x,CGRectGetMaxY(l.at));CGContextScaleCTM(c,1,-1);
    CGContextSetInterpolationQuality(c,kCGInterpolationNone);CGContextDrawImage(c,CGRectMake(0,0,l.at.size.width,l.at.size.height),l.image);
    CGContextRestoreGState(c);
}
}

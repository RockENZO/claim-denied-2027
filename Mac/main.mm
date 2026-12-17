#import <Cocoa/Cocoa.h>
#import <SceneKit/SceneKit.h>
#import <simd/simd.h>
#include "../Unreal/Source/Claims/Stunt.h"
#include <vector>
using namespace Roof;
static NSColor *rgb(int c){return [NSColor colorWithSRGBRed:(c>>16)/255. green:(c>>8&255)/255. blue:(c&255)/255. alpha:1];}
static SCNVector3 xyz(V p){return SCNVector3Make(p.x,p.y,p.z);}
constexpr int dark=0x172032, flame=0xff481c, lime=0xe7ff38, white=0xfff8e4;
static SCNNode *node(SCNNode *parent, SCNGeometry *g,V p,int col){
    SCNNode *n=[SCNNode nodeWithGeometry:g];n.position=xyz(p);
    if(g)g.firstMaterial.diffuse.contents=rgb(col);
    [parent addChildNode:n];return n;
}
static SCNNode *box(SCNNode *parent,V p,V s,int col,double r=0){
    return node(parent,[SCNBox boxWithWidth:s.x height:s.y length:s.z chamferRadius:r],p,col);
}
static void aim(SCNNode *n,V a,V b){
    n.position=xyz((a+b)*.5);
    V d=b-a;
    n.simdOrientation=simd_quaternion((simd_float3){0,1,0},simd_normalize((simd_float3){float(d.x),float(d.y),float(d.z)}));
}
static Game game;
static bool keys[128],replay=false;
static std::vector<Game> tape;
static size_t cursor=0;
static int best;
static SCNNode *root,*cam,*cart,*head,*segments[10],*cargo[30],*shadows[11];
#include "Runner.h"
#include "Models.h"
static void makeWorld(SCNView *view){
    SCNScene *scene=[SCNScene scene];root=scene.rootNode;
    scene.background.contents=rgb(0x96cbe7);
    scene.fogColor=rgb(0xffdec1);scene.fogStartDistance=25;scene.fogEndDistance=115;
    view.scene=scene;view.antialiasingMode=SCNAntialiasingModeMultisampling4X;
    cam=node(root,nil,{},0);cam.camera=[SCNCamera camera];cam.camera.fieldOfView=61;cam.camera.zFar=180;view.pointOfView=cam;
    SCNNode *sun=node(root,nil,{-10,13,6},0);sun.light=[SCNLight light];sun.light.type=SCNLightTypeDirectional;
    sun.light.castsShadow=YES;sun.light.shadowMapSize=CGSizeMake(2048,2048);sun.light.orthographicScale=12;sun.light.shadowRadius=3;sun.light.shadowSampleCount=8;sun.light.shadowColor=[NSColor colorWithWhite:0 alpha:.55];sun.light.intensity=1050;sun.light.color=rgb(0xffe1ba);[sun lookAt:xyz({0,0,0})];
    SCNNode *fill=node(root,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;
    fill.light.color=rgb(0xe0e8f3);fill.light.intensity=710;
    box(root,{0,-.6,-29},{16,1.2,74},0x8b8a87);
    for(int i=-7;i<=7;i++)box(root,{double(i),.002,-29},{.009,.003,74},0x656563);
    for(int i=-65;i<8;i++)box(root,{0,.002,double(i)},{16,.003,.01},0x656563);
    for(int side:{-1,1}){
        double s=side;
        box(root,{s*7.95,.26,-29},{.22,.52,74},0xcbd0c8);
        box(root,{s*6.95,.01,-29},{.13,.02,73},white);
        for(int i=0;i<24;i++){
            box(root,{s*3,.014,5.-3*i},{.11,.02,1.5},white);
            box(root,{s*7.9,.55,5.-3*i},{.32,.08,1.5},flame);
        }
        for(int i=0;i<25;i++){
            double h=3+(i*19+side*4+47)%27;
            V base={s*(15.+i*13%17),h/2-12,5.-i*4.};
            int c=i%3?0x938f82:0xb2876e;
            box(root,base,{8,h+24,7.9},c);
            for(int j=0;j<h+7;j+=2)
                box(root,{base.x,-6.+j,base.z},{8.04,.93,7.93},j%6?0x425368:0x748998);
            for(int k=-3;k<=3;k+=2)
                box(root,{base.x,base.y,base.z+k},{8.11,h+24,.19},c);
            box(root,{base.x,h+1,base.z},{4,2,4},0x455162);
        }
        for(double z:{-8.,-24.,-44.}){
            box(root,{s*7.6,2,z},{.1,4,.1},dark);
            box(root,{s*7.6,3.2,z},{.14,1.5,3.5},flame);
            for(int i=-1;i<=1;i++)box(root,{s*7.6,3.2,z+i},{.17,1.45,.32},white,.02).eulerAngles=xyz({.45,0,0});
        }
    }
    for(int i=0;i<15;i++){
        box(root,{0,.018,-15.-i*.52},{13,.025,.49},0x6b7b6e);
    }
    for(int i=0;i<3;i++)for(int side:{-1,1})
        box(root,{side*.73,.042,-16.5-i*2.3},{.38,.025,2},0xd9d8ca).eulerAngles=xyz({0,side*.84,0});
    box(root,{0,.21,-26},{16,.42,.4},dark);
    for(int i=-7;i<=7;i++)
        box(root,{double(i),.22,-25.78},{.45,.4,.05},0xffb525).eulerAngles=xyz({0,0,-.3});
    for(int i=0;i<30;i++){
        cargo[i]=box(root,{}, {1,1,1},i<15?0xe57939:0x26c6b4,.04);
        box(cargo[i],{0,0,0},{.19,1.01,1.01},0xffdc91);
        box(cargo[i],{-.25,.12,.51},{.22,.26,.01},white);
    }
    makeModels();
    for(auto &n:shadows){n=node(root,[SCNSphere sphereWithRadius:.22],{},dark);n.scale=xyz({1,.018,1});n.opacity=.25;}
}
static void syncScene(const Game &g){
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    cart.position=xyz(g.cart);
    animateRunner(g);
    for(int i=0;i<11;i++){
        shadows[i].position=xyz({g.body[i].x,.055,g.body[i].z});
        shadows[i].opacity=.32*std::max(0.,1.-g.body[i].y);
    }
    for(int i=0;i<30;i++){
        cargo[i].position=xyz(g.crates[i].p);
        cargo[i].eulerAngles=xyz(g.crates[i].hit?V{0,g.crates[i].spin,0}:V{});
    }
    V p=g.body[0];
    double a=std::min(1.,g.fall*2.6);a=a*a*(3-2*a);
    double side=replay?1.:-1.;
    cam.position=xyz({p.x+side*(4.5+1.6*a),1.56+a*(2.15+.48*p.y),p.z-1.68+3.4*a});
    [cam lookAt:xyz({p.x,.93+(p.y-.8)*a,p.z-.99+.99*a}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    cam.camera.fieldOfView=34+7*a;
    V eye={cam.position.x,cam.position.y,cam.position.z};
    V line=p-eye;
    for(int i=0;i<30;i++){
        V offset=g.crates[i].p-eye;
        double t=(offset.x*line.x+offset.y*line.y+offset.z*line.z)/(line.len()*line.len());
        cargo[i].opacity=t>0&&t<.97&&(offset-line*t).len()<1.15?.16:1;
    }
    [SCNTransaction commit];
}
@interface HUD:NSView
@end
static void panel(double x,double y,double w,double h,int c){
    [rgb(c) setFill];NSRectFill(NSMakeRect(x,y,w,h));
}
static void title(NSString *s,double x,double y,double size,int c){
    NSShadow *shadow=[NSShadow new];shadow.shadowColor=NSColor.blackColor;shadow.shadowOffset=NSMakeSize(1,-2);shadow.shadowBlurRadius=3;
    [s drawAtPoint:NSMakePoint(x,y) withAttributes:@{NSFontAttributeName:[NSFont systemFontOfSize:size weight:NSFontWeightSemibold],NSForegroundColorAttributeName:rgb(c),NSShadowAttributeName:shadow}];
}
@implementation HUD
-(BOOL)isFlipped{return YES;}
-(void)drawRect:(NSRect)rect{
    const Game &g=replay?tape[cursor]:game;
    NSAffineTransform *scale=[NSAffineTransform transform];[scale scaleXBy:self.bounds.size.width/1280 yBy:self.bounds.size.height/720];[scale concat];
    if(g.phase!=Game::Result){
        title(replay?@"replay    ½×":@"round  1",578,29,30,0xffffff);
        for(int i=0;i<5;i++){
            panel(580+i*25,75,20,16,0x25252a);
            panel(582+i*25,77,16,12,g.hits>i?0xd81538:0x878789);
        }
        title(@"max  bell",1105,35,28,0xffffff);
        if(g.phase==Game::Ready){
            title(@"smash 5 boxes after jumping off",41,635,24,0xffffff);
            title(@"push    [space]",1030,636,25,0xffffff);
        }else if(g.phase==Game::Drive){
            title(@"steer   [a / d]    brake   [s]",899,591,22,0xffffff);
            title(@"bail out    [space]",992,630,25,g.cart.z< -15?0xffe992:0xffffff);
        }else{
            title([NSString stringWithFormat:@"%d ×",g.hits],1108,596,45,0xffffff);
            title(g.worst==2?@"head impact":g.worst>=7?@"leg impact":@"body impact",999,652,23,0xffffff);
        }
    }else{
        bool win=g.won();
        [[NSColor colorWithWhite:0 alpha:.53]setFill];NSRectFill(NSMakeRect(34,167,464,300));
        title(win?@"claim approved":@"claim denied",63,186,36,white);
        title(!g.manual?@"The cart did the stunt. We paid the cart.":win?(g.worst==2?@"We got the shot. You got the invoice.":@"The boxes have filed a joint complaint."):@"Cardboard wins this round.",64,245,18,white);
        title([NSString stringWithFormat:@"BOXES    %d       IMPACT    %.1f m/s",g.hits,g.impact],64,299,18,white);
        title([NSString stringWithFormat:@"total     $ %d",g.score()],64,336,31,white);
        title(@"R   TRY AGAIN       /       P   REPLAY",64,419,19,white);
    }
}
@end
@interface Play:SCNView
@property HUD *hud;
@end
@implementation Play
-(BOOL)acceptsFirstResponder{return YES;}
-(void)keyDown:(NSEvent*)e{
    if(e.isARepeat)return;
    int k=e.keyCode;
    if(k<128)keys[k]=true;
    if(k==12&&(e.modifierFlags&NSEventModifierFlagCommand))[NSApp terminate:nil];
    if(k==15){game=Game();tape.clear();replay=false;}
    if(k==35&&game.phase==Game::Result&&!tape.empty()){replay=!replay;cursor=0;}
    if(k==49&&!replay){
        if(game.phase==Game::Ready)game.phase=Game::Drive;
        else game.eject(true);
    }
}
-(void)keyUp:(NSEvent*)e{if(e.keyCode<128)keys[e.keyCode]=false;}
-(void)tick:(NSTimer*)timer{
    static double last=CACurrentMediaTime(),acc=0;
    double now=CACurrentMediaTime();acc+=std::min(.06,now-last);last=now;
    while(acc>=dt){
        acc-=dt;
        if(replay){
            if(acc>=dt){acc-=dt;if(++cursor>=tape.size())replay=false;}
            else {acc+=dt;break;}
        }else if(game.phase==Game::Drive||game.phase==Game::Fall){
            int old=game.hits;
            game.step(int(keys[2]||keys[124])-int(keys[0]||keys[123]),keys[1]||keys[125]);
            tape.push_back(game);
            if(game.hits>old)[[NSSound soundNamed:@"Pop"] play];
            if(game.phase==Game::Result){
                best=std::max(best,game.score());[NSUserDefaults.standardUserDefaults setInteger:best forKey:@"roofBest"];
                [[NSSound soundNamed:game.won()?@"Glass":@"Basso"] play];
            }
        }
    }
    static int lastPhase=-1;
    if(!replay&&(game.phase==Game::Ready||game.phase==Game::Result)&&lastPhase==game.phase)return;
    lastPhase=replay?-1:game.phase;
    syncScene(replay?tape[cursor]:game);
    self.hud.needsDisplay=YES;
}
@end
@interface Delegate:NSObject<NSApplicationDelegate>
@end
@implementation Delegate
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)a{return YES;}
-(void)applicationDidResignActive:(NSNotification*)note{std::fill_n(keys,128,false);}
@end
int main(int argc,char**argv){@autoreleasepool{
    auto app=[NSApplication sharedApplication];[app setActivationPolicy:NSApplicationActivationPolicyRegular];
    Delegate *delegate=[Delegate new];app.delegate=delegate;
    auto window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,1152,648) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
    window.title=@"Claim Denied 2027  •  Rooftop";window.contentAspectRatio=NSMakeSize(16,9);
    Play *view=[[Play alloc]initWithFrame:window.contentView.bounds options:nil];window.contentView=view;
    makeWorld(view);syncScene(game);
    view.hud=[[HUD alloc]initWithFrame:view.bounds];view.hud.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[view addSubview:view.hud];
    best=(int)[NSUserDefaults.standardUserDefaults integerForKey:@"roofBest"];
    if(argc>1&&strcmp(argv[1],"--preview")==0){
        for(int frame:{0,215,290,355,900}){
            game=Game();
            if(frame)game.phase=Game::Drive;
            for(int i=0;i<frame;i++){if(i==230)game.eject(true);game.step(0,false);}
            syncScene(game);
            [SCNTransaction flush];(void)view.snapshot; NSImage *pic=view.snapshot;
            [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
            auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
            [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/roof%d.png",frame] atomically:YES];
        }
        return 0;
    }
    [window center];[window makeKeyAndOrderFront:nil];[window makeFirstResponder:view];[app activateIgnoringOtherApps:YES];
    [NSTimer scheduledTimerWithTimeInterval:1./60 target:view selector:@selector(tick:) userInfo:nil repeats:YES];
    [app run];(void)delegate;return 0;
}}

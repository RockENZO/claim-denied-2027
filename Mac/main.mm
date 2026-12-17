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
#include "Rooftop.h"
static void makeWorld(SCNView *view){
    SCNScene *scene=[SCNScene scene];root=scene.rootNode;
    view.scene=scene;view.antialiasingMode=SCNAntialiasingModeMultisampling4X;
    cam=node(root,nil,{},0);cam.camera=[SCNCamera camera];cam.camera.fieldOfView=61;cam.camera.zFar=180;view.pointOfView=cam;
    rooftop(scene);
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
    double edge=std::clamp((side*p.x-1.8)/4.8,0.,1.);
    double lift=edge*edge*(3-2*edge);
    double distance=4.5+1.6*a;
    double orbit=lift*1.92;
    cam.position=xyz({p.x+side*distance*cos(orbit),1.56+a*(2.15+.48*p.y)+1.35*lift,
                      p.z-1.68+3.4*a+distance*sin(orbit)});
    [cam lookAt:xyz({p.x,.93+(p.y-.8)*a,p.z-.99+.99*a+.76*lift}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    cam.camera.fieldOfView=34+7*a;
    V eye={cam.position.x,cam.position.y,cam.position.z};
    sky.position=cam.position;
    keyLight.position=xyz(p+V{-12,12,-7});
    // Keep the runner visible if the tracking camera moves behind a service unit.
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
        for(int frame:{0,215,290,355,900,-215,-290,-355}){
            game=Game();
            if(frame)game.phase=Game::Drive;
            for(int i=0;i<std::abs(frame);i++){if(i==230)game.eject(true);game.step(frame<0?-1:0,false);}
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

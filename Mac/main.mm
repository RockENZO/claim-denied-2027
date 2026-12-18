#import <Cocoa/Cocoa.h>
#import <SceneKit/SceneKit.h>
#import <simd/simd.h>
#include "../Unreal/Source/Claims/Duel.h"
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
static Duel match;
static std::vector<Game> rivalTape;
static SCNNode *rivalRoot,*rivalCart,*rivalActor,*rivalCargo[30];
static SCNMaterial *rivalFabric;
static bool keys[128],replay=false;
static std::vector<Game> tape;
static size_t cursor=0;
static const Game& opponent(){return replay?rivalTape[cursor]:match.rival;}
static int best;
static SCNNode *root,*cam,*cart,*head,*segments[10],*cargo[30],*shadows[11];
#include "Runner.h"
#include "Scenery.h"
#include "Models.h"
#include "Rooftop.h"
#include "CanyonScene.h"
#include "Pad.h"
static void makeWorld(SCNView *view){
    SCNScene *scene=[SCNScene scene];root=scene.rootNode;roofScene=scene;
    view.scene=scene;view.antialiasingMode=SCNAntialiasingModeMultisampling4X;
    cam=node(root,nil,{},0);cam.camera=[SCNCamera camera];cam.camera.fieldOfView=61;cam.camera.zFar=180;view.pointOfView=cam;
    rooftop(scene);
    makeModels();
    rivalRoot=node(root,nil,{},0);
    rivalCart=[cart clone];[rivalRoot addChildNode:rivalCart];
    rivalActor=node(rivalRoot,nil,{},0);
    rivalFabric=[fabric copy];rivalFabric.shaderModifiers=@{SCNShaderModifierEntryPointSurface:
        @"#pragma body\n"
        @"float3 col = _surface.diffuse.rgb;\n"
        @"float jersey = smoothstep(0.002,0.025,col.b-col.r)*smoothstep(0.025,0.09,col.g);\n"
        @"_surface.diffuse.rgb = mix(col, col.g*float3(2.8,0.53,0.23),jersey);"};
    for(int i=0;i<30;i++){
        rivalCargo[i]=[cargo[i] clone];
        [rivalRoot addChildNode:rivalCargo[i]];
    }
    box(rivalRoot,{0,.007,-13},{.075,.005,32},0xeac797);
    for(auto &n:shadows){n=node(root,[SCNSphere sphereWithRadius:.22],{},dark);n.scale=xyz({1,.018,1});n.opacity=.25;}
}
static void syncScene(const Game &g){
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    cart.position=xyz(g.basketOrigin());
    cart.eulerAngles=xyz({g.pitch,0,0});
    for(auto w:wheels)w.eulerAngles=xyz({g.wheelAngle,0,0});
    animateRunner(g);
    rivalRoot.hidden=!match.enabled;
    if(match.enabled){
        const Game &other=opponent();
        rivalCart.position=xyz(other.basketOrigin());rivalCart.eulerAngles=xyz({other.pitch,0,0});
        for(auto wheel:wheels)[rivalCart childNodeWithName:wheel.name recursively:NO].eulerAngles=xyz({other.wheelAngle,0,0});
        animateRunner(other,rivalActor,rivalFabric);
        for(int i=0;i<30;i++){
            rivalCargo[i].position=xyz(other.crates[i].p);
            rivalCargo[i].eulerAngles=xyz({0,other.crates[i].spin,0});
        }
    }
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
    double edge=std::clamp((side*p.x-(match.enabled?3.5:1.8))/(match.enabled?3.:4.8),0.,1.);
    double lift=edge*edge*(3-2*edge);
    double distance=4.5+1.6*a;
    double orbit=lift*1.92;
    cam.position=xyz({p.x+side*distance*cos(orbit),1.56+a*(2.15+.48*p.y)+1.35*lift,
                      p.z-1.68+3.4*a+distance*sin(orbit)});
    [cam lookAt:xyz({p.x,.93+(p.y-.8)*a,p.z-.99+.99*a+.76*lift}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    if(match.enabled&&!replay){
        double chase=(1-a)*(1-lift);
        cam.position=xyz({cam.position.x,cam.position.y+.54*chase,cam.position.z+3.3*chase});
        [cam lookAt:xyz({p.x,.93+(p.y-.8)*a,p.z-.99+.99*a-.32*chase+.76*lift}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    }
    cam.camera.fieldOfView=34+7*a;
    V eye={cam.position.x,cam.position.y,cam.position.z};
    sky.position=cam.position;
    keyLight.position=xyz(p+V{-12,12,-7});
    // Keep the runner visible if the tracking camera moves behind a service unit.
    V line=p-eye;
    for(int i=0;i<30;i++){
        V offset=g.crates[i].p-eye;
        double t=(offset.x*line.x+offset.y*line.y+offset.z*line.z)/(line.len()*line.len());
        cargo[i].opacity=t>0&&t<1.045&&(offset-line*t).len()<1.21?.055:1;
    }
    if(match.enabled){
        for(int i=0;i<30;i++){
            V offset=opponent().crates[i].p-eye;
            double t=(offset.x*line.x+offset.y*line.y+offset.z*line.z)/(line.len()*line.len());
            rivalCargo[i].opacity=t>0&&t<1.045&&(offset-line*t).len()<1.21?.055:1;
        }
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
#include "Show.h"
#include "Street.h"
@implementation HUD
-(BOOL)isFlipped{return YES;}
-(void)drawRect:(NSRect)rect{

    NSAffineTransform *scale=[NSAffineTransform transform];[scale scaleXBy:self.bounds.size.width/1280 yBy:self.bounds.size.height/720];[scale concat];
    if(menu){showMenu();return;}
    if(street){drawTow();return;}
    if(outdoors){drawHill();return;}
    const Game &g=replay?tape[cursor]:game;
    if(replay||!match.done(g)){
        if(match.enabled)title([NSString stringWithFormat:@"max   %d   –   %d   ed",match.playerWins,match.rivalWins],48,32,24,0xffffff);
        title(replay?@"replay    ½×":[NSString stringWithFormat:@"round  %d",match.round],578,29,30,0xffffff);
        for(int i=0;i<5;i++){
            panel(580+i*25,75,20,16,0x25252a);
            panel(582+i*25,77,16,12,g.hits>i?0xd81538:0x878789);
        }
        title(@"max  bell",1105,35,28,0xffffff);
        if(g.phase==Game::Ready){
            title(match.enabled?@"duel    /    jump & hit 5 to qualify":@"smash 5 boxes after jumping off",41,635,24,0xffffff);
            title(padUI?@"B   events       X   reset":match.enabled?@"solo   [1]      esc   events":@"duel   [2]      esc   events",42,672,20,0xffffff);
            title(padUI?@"push    [A]":@"push    [space]",1030,636,25,0xffffff);
        }else if(g.phase==Game::Drive){
            title(padUI?@"steer   [LS]    brake   [LT]":@"steer   [a / d]    brake   [s]",899,591,22,0xffffff);
            title(padUI?@"bail out    [A]":@"bail out    [space]",992,630,25,g.cart.z< -21.5?0xffe992:0xffffff);
        }else if(!replay&&g.phase==Game::Result){
            title(@"waiting for ed",965,630,25,0xffffff);
        }else if(g.impact>.65){
            if(g.hits)title([NSString stringWithFormat:@"%d ×",g.hits],1108,596,45,0xffffff);
            title(g.worst==2?@"head impact":g.worst>=7?@"leg impact":@"body impact",999,652,23,0xffffff);
        }
    }else{
        if(match.enabled){
            [[NSColor colorWithWhite:0 alpha:.64]setFill];NSRectFill(NSMakeRect(34,167,475,305));
            int diff=match.playerWins-match.rivalWins;
            NSString *heading=match.round==3?(diff>0?@"max wins":diff<0?@"ed wins":@"dead heat"):[NSString stringWithFormat:@"round  %d  /  3",match.round];
            title(heading,59,185,36,white);
            title([NSString stringWithFormat:@"max   %d   –   %d   ed",match.playerWins,match.rivalWins],59,240,27,white);
            title([NSString stringWithFormat:@"max    %d boxes      $%d",g.hits,Duel::points(g)],59,292,21,white);
            title([NSString stringWithFormat:@"ed       %d boxes      $%d",match.rival.hits,Duel::points(match.rival)],59,328,21,white);
            title(padUI?@"A   continue     Y   replay     B   events":match.round==3?@"new match  [space]      replay  [p]":@"next round  [space]      replay  [p]",59,416,21,white);
            return;
        }
        bool win=g.won();
        [[NSColor colorWithWhite:0 alpha:.53]setFill];NSRectFill(NSMakeRect(34,167,464,300));
        title(win?@"claim approved":@"claim denied",63,186,36,white);
        title(!g.manual?@"The cart did the stunt. We paid the cart.":win?(g.worst==2?@"We got the shot. You got the invoice.":@"The boxes have filed a joint complaint."):@"Cardboard wins this round.",64,245,18,white);
        title([NSString stringWithFormat:@"BOXES    %d       IMPACT    %.1f m/s",g.hits,g.impact],64,299,18,white);
        title([NSString stringWithFormat:@"total     $ %d",g.score()],64,336,31,white);
        title(padUI?@"X   RETRY     Y   REPLAY     B   EVENTS":@"R   RETRY     P   REPLAY     ESC   EVENTS",64,419,19,white);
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
    padUI=false;self.hud.needsDisplay=YES;
    if(e.keyCode==12&&(e.modifierFlags&NSEventModifierFlagCommand))[NSApp terminate:nil];
    [self action:e.keyCode];
}
-(void)selectEvent:(int)key{
    replay=false;cursor=0;menu=false;
    tape.clear();rivalTape.clear();hillTape.clear();
    streetTape.clear();street=key==23;
    outdoors=key==20||key==21;
    selection=street?3:outdoors?key-19:0;
    if(street){
        if(!avenue)makeStreet();
        tow=Tow();self.scene=avenue;self.pointOfView=chase;
        streetBest=(int)[NSUserDefaults.standardUserDefaults integerForKey:@"towBest"];
        syncTow();
    }else if(outdoors){
        bool flat=key==21;
        if(!valley||hill.sling!=flat)makeValley(flat);
        hill=Canyon(flat);self.scene=valley;self.pointOfView=lens;
        hillHigh=(int)[NSUserDefaults.standardUserDefaults integerForKey:flat?@"airBest":@"hillBest"];
        syncHill();
    }else{
        self.scene=roofScene;self.pointOfView=cam;
        match.reset(game,key==19);syncScene(game);
    }
    self.hud.needsDisplay=YES;
}
-(void)action:(int)k{
    if(k<128)keys[k]=true;
    self.hud.needsDisplay=YES;
    if(k==53){menu=true;replay=false;return;}
    if((k>=18&&k<=21)||k==23){[self selectEvent:k];return;}
    if(menu){
        if(k==126||k==13||k==123||k==0)selection=(selection+3)%4;
        if(k==125||k==1||k==124||k==2)selection=(selection+1)%4;
        if(k==49||k==36)[self selectEvent:selection==3?23:selection==0?18:selection+19];
        return;
    }
    if(street){
        if(k==15||(k==49&&tow.phase==Tow::Done&&!replay)){
            replay=false;tow=Tow();streetTape.clear();syncTow();
        }else if(k==35&&tow.phase==Tow::Done&&!streetTape.empty()){
            replay=!replay;cursor=0;syncTow();
        }else if(!replay&&k==49)tow.jump();
        else if(!replay&&k==14)tow.spill(true);
        return;
    }
    if(outdoors){
        if(k==15||(k==49&&hill.state==Canyon::Done&&!replay)){
            replay=false;hill=Canyon(hill.sling);hillTape.clear();syncHill();return;
        }
        if(k==35&&hill.state==Canyon::Done&&!hillTape.empty()){
            replay=!replay;cursor=0;syncHill();
        }
        if(k==49&&!replay)hill.press();
        return;
    }
    if(k==15){
        if(match.enabled&&!match.settled)match.setup(game);
        else match.reset(game,match.enabled);
        tape.clear();rivalTape.clear();replay=false;
        syncScene(game);self.hud.needsDisplay=YES;
    }
    if(k==35&&match.done(game)&&!tape.empty()){replay=!replay;cursor=0;}
    if(k==49&&!replay){
        if(match.enabled&&match.settled){
            match.advance(game);tape.clear();rivalTape.clear();
        }else if(game.phase==Game::Ready)game.phase=Game::Drive;
        else game.eject(true);
    }
}
-(void)releaseKey:(int)k{
    if(k<128)keys[k]=false;
    if(!menu&&outdoors&&k==49&&hill.state==Canyon::Charging)hill.launch();
}
-(void)keyUp:(NSEvent*)e{[self releaseKey:e.keyCode];}
-(void)poll:(GCExtendedGamepad*)profile{
    Pad next=Pad::read(profile),old=pad;
    if(connected!=profile){
        if(connected&&outdoors&&hill.state==Canyon::Charging){hill=Canyon(true);syncHill();}
        connected=profile;padUI=profile!=nil;self.hud.needsDisplay=YES;
        pad=next;return;
    }
    pad=next;
    if(!profile)return;
    if(next.x||next.y||next.brake||next.a||next.b||next.xButton||next.yButton||next.menuButton||next.release){
        if(!padUI){padUI=true;self.hud.needsDisplay=YES;}
    }
    if(menu&&next.x>.6&&old.x<=.6){[self action:124];keys[124]=false;}
    else if(menu&&next.x<-.6&&old.x>=-.6){[self action:123];keys[123]=false;}
    else if(next.y>.6&&old.y<=.6&&menu){[self action:126];keys[126]=false;}
    else if(next.y<-.6&&old.y>=-.6&&menu){[self action:125];keys[125]=false;}
    if(next.b&&!old.b||next.menuButton&&!old.menuButton)[self action:53];
    else if(next.a&&!old.a)[self action:49];
    else if(next.xButton&&!old.xButton)[self action:menu?19:15];
    else if(next.yButton&&!old.yButton)[self action:35];
    else if(next.release&&!old.release&&!menu&&street)[self action:14];
    if(!next.a&&old.a)[self releaseKey:49];
}
-(void)tick:(NSTimer*)timer{
    static double last=CACurrentMediaTime(),acc=0;
    double now=CACurrentMediaTime();acc+=std::min(.06,now-last);last=now;
    if(!NSApp.isActive||!self.window.isKeyWindow){acc=0;return;}
    GCExtendedGamepad *profile=GCController.current.extendedGamepad;
    if(!profile)for(GCController *c in GCController.controllers)if(c.extendedGamepad){profile=c.extendedGamepad;break;}
    [self poll:profile];
    if(menu){acc=0;return;}
    if(street){
        bool changed=replay||tow.phase==Tow::Ride||tow.phase==Tow::Spill;
        while(acc>=dt){
            if(replay){
                if(acc<2*dt)break;
                acc-=2*dt;if(++cursor>=streetTape.size())replay=false;
            }else{
                acc-=dt;
                if(tow.phase==Tow::Ride||tow.phase==Tow::Spill){
                    int prior=tow.cleared;
                    tow.step(horizontal());streetTape.push_back(tow);
                    if(prior!=tow.cleared)[[NSSound soundNamed:@"Pop"] play];
                    if(tow.phase==Tow::Done){
                        streetBest=std::max(streetBest,tow.score());
                        [NSUserDefaults.standardUserDefaults setInteger:streetBest forKey:@"towBest"];
                        [[NSSound soundNamed:tow.won()?@"Glass":@"Basso"] play];
                    }
                }
            }
        }
        if(changed){syncTow();self.hud.needsDisplay=YES;}
        return;
    }
    if(outdoors){
        bool changed=replay||hill.state==Canyon::Flying||hill.state==Canyon::Charging||(hill.state==Canyon::Ready&&vertical()!=0);
        while(acc>=dt){
            if(replay){
                if(acc<2*dt)break;
                acc-=2*dt;if(++cursor>=hillTape.size())replay=false;
            }else{
                acc-=dt;
                if(hill.state!=Canyon::Done){
                    int prior=hill.hits;
                    hill.step(horizontal(),vertical());
                    if(hill.state>=Canyon::Flying)hillTape.push_back(hill);
                    if(prior!=hill.hits)[[NSSound soundNamed:@"Pop"] play];
                    if(hill.state==Canyon::Done){
                        hillHigh=std::max(hillHigh,hill.score());
                        [NSUserDefaults.standardUserDefaults setInteger:hillHigh forKey:hill.sling?@"airBest":@"hillBest"];
                        [[NSSound soundNamed:hill.win()?@"Glass":@"Basso"] play];
                    }
                }
            }
        }
        if(changed){syncHill();self.hud.needsDisplay=YES;}
        return;
    }
    while(acc>=dt){
        acc-=dt;
        if(replay){
            if(acc>=dt){acc-=dt;if(++cursor>=tape.size())replay=false;}
            else {acc+=dt;break;}
        }else if(game.phase!=Game::Ready&&!match.settled){
            int old=game.hits;
            match.step(game,horizontal(),pad.brake||keys[1]||keys[125]);
            tape.push_back(game);if(match.enabled)rivalTape.push_back(match.rival);
            if(game.hits>old)[[NSSound soundNamed:@"Pop"] play];
            if(match.settled){
                best=std::max(best,game.score());[NSUserDefaults.standardUserDefaults setInteger:best forKey:@"roofBest"];
                [[NSSound soundNamed:game.won()?@"Glass":@"Basso"] play];
            }
        }
    }
    static int lastPhase=-1;
    if(!replay&&(game.phase==Game::Ready||match.settled)&&lastPhase==game.phase)return;
    lastPhase=replay||(!match.settled&&game.phase==Game::Result)?-1:game.phase;
    syncScene(replay?tape[cursor]:game);
    self.hud.needsDisplay=YES;
}
@end
@interface Delegate:NSObject<NSApplicationDelegate>
@end
@implementation Delegate
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)a{return YES;}
-(void)applicationDidResignActive:(NSNotification*)note{std::fill_n(keys,128,false);pad={};connected=nil;if(outdoors&&hill.state==Canyon::Charging)hill=Canyon(true);}
@end
int main(int argc,char**argv){@autoreleasepool{
    auto app=[NSApplication sharedApplication];[app setActivationPolicy:NSApplicationActivationPolicyRegular];
    Delegate *delegate=[Delegate new];app.delegate=delegate;
    auto window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,1152,648) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
    window.title=@"Claim Denied 2027  •  Stunt Show";window.contentAspectRatio=NSMakeSize(16,9);
    Play *view=[[Play alloc]initWithFrame:window.contentView.bounds options:nil];window.contentView=view;
    makeWorld(view);syncScene(game);
    view.hud=[[HUD alloc]initWithFrame:view.bounds];view.hud.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[view addSubview:view.hud];
    best=(int)[NSUserDefaults.standardUserDefaults integerForKey:@"roofBest"];
    if(argc>1&&strcmp(argv[1],"--pad-test")==0){
        printf("Connected physical controllers: %lu\n",(unsigned long)GCController.controllers.count);
        auto virtualPad=[GCController controllerWithExtendedGamepad];
        auto g=virtualPad.extendedGamepad;
        [view poll:g];
        auto tap=[&](GCControllerButtonInput *button){
            [button setValue:1];[view poll:g];
            [button setValue:0];[view poll:g];
        };
        [g.dpad setValueForXAxis:0 yAxis:1];[view poll:g];assert(selection==0);
        [g.dpad setValueForXAxis:0 yAxis:0];[view poll:g];
        tap(g.buttonX);assert(match.enabled&&!menu);
        tap(g.buttonA);assert(game.phase==Game::Drive);
        [g.leftTrigger setValue:.85];[view poll:g];assert(pad.brake);
        [g.leftTrigger setValue:0];[view poll:g];
        tap(g.buttonA);assert(game.phase==Game::Fall);
        tap(g.buttonX);assert(game.phase==Game::Ready);
        tap(g.buttonB);assert(menu);
        [g.leftThumbstick setValueForXAxis:0 yAxis:-1];[view poll:g];
        [g.leftThumbstick setValueForXAxis:0 yAxis:0];[view poll:g];
        tap(g.buttonA);assert(outdoors&&!hill.sling&&!menu);
        tap(g.buttonA);assert(hill.state==Canyon::Flying);
        [g.leftThumbstick setValueForXAxis:.74 yAxis:0];[view poll:g];
        assert(horizontal()>.6&&horizontal()<.8);
        [g.leftThumbstick setValueForXAxis:0 yAxis:0];[view poll:g];
        while(hill.state!=Canyon::Done){hill.step(horizontal(),0);hillTape.push_back(hill);}
        tap(g.buttonY);assert(replay);tap(g.buttonY);assert(!replay);
        tap(g.buttonB);assert(menu);
        [g.dpad setValueForXAxis:0 yAxis:-1];[view poll:g];
        [g.dpad setValueForXAxis:0 yAxis:0];[view poll:g];
        tap(g.buttonA);assert(hill.sling);
        [g.buttonA setValue:1];[view poll:g];assert(hill.state==Canyon::Charging);
        for(int i=0;i<80;i++)hill.step(0,0);
        [g.buttonA setValue:0];[view poll:g];assert(hill.state==Canyon::Flying);
        tap(g.buttonX);assert(hill.state==Canyon::Ready);
        [g.buttonA setValue:1];[view poll:g];[view poll:nil];
        assert(hill.state==Canyon::Ready&&!pad.a);
        [g.buttonA setValue:0];[view poll:g];tap(g.buttonB);
        [g.dpad setValueForXAxis:1 yAxis:0];[view poll:g];
        [g.dpad setValueForXAxis:0 yAxis:0];[view poll:g];
        tap(g.buttonA);assert(street&&tow.phase==Tow::Ready);
        tap(g.buttonA);tap(g.buttonA);assert(tow.velocity.y>0);
        tap(g.rightShoulder);assert(tow.phase==Tow::Spill&&tow.released);
        while(tow.phase!=Tow::Done){tow.step(0);streetTape.push_back(tow);}
        tap(g.buttonY);assert(replay);tap(g.buttonY);assert(!replay);
        tap(g.buttonX);assert(tow.phase==Tow::Ready);
        tap(g.buttonB);assert(menu);
        puts("Native GameController snapshot test passed");
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--street")==0){
        [view selectEvent:23];streetBest=0;
        for(int i=0;i<=1920;i++){
            if(i==1)tow.jump();
            for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance())tow.jump();
            tow.step(0);
            if(i==0||i==180||i==330||i==371||i==880||i==1920){
                streetBest=tow.won()?tow.score():0;syncTow();
                [SCNTransaction flush];(void)view.snapshot;
                NSImage *pic=view.snapshot;
                [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:[NSString stringWithFormat:@".build/street%d.jpg",i] atomically:YES];
            }
        }
        return tow.won()?0:1;
    }
    if(argc>1&&strcmp(argv[1],"--hill-take")==0){
        [view selectEvent:20];[view action:49];
        for(int tick=0;tick<3600;tick++){
            hill.step(sin(-hill.time),0);
            if(hill.state==Canyon::Done)hillHigh=hill.score();
            if(tick%4==0||hill.state==Canyon::Done)@autoreleasepool {
                syncHill();[SCNTransaction flush];NSImage *pic=view.snapshot;
                [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.91}];
                if(![jpg writeToFile:[NSString stringWithFormat:@".build/descent/%04d.jpg",tick/4] atomically:YES])return 1;
            }
            if(hill.state==Canyon::Done)break;
        }
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--events")==0){
        auto grab=[&](NSString *name){
            [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
            [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
            auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
            [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:[NSString stringWithFormat:@".build/%@.jpg",name] atomically:YES];
        };
        grab(@"events");
        for(int k:{20,21}){
            [view selectEvent:k];hillHigh=0;
            grab(k==20?@"hill":@"air");
            [view action:49];
            if(k==21){for(int i=0;i<80;i++)hill.step(0,0);syncHill();grab(@"charge");[view releaseKey:49];}
            for(int i=0;i<3700&&hill.state!=Canyon::Done;i++){
                hill.step(k==20?sin(hill.time*-1):0,0);
                if(i==110||i==365||i==810||hill.state==Canyon::Done){
                    if(hill.state==Canyon::Done)hillHigh=hill.score();
                    syncHill();grab([NSString stringWithFormat:@"event%d-%d",k,hill.state==Canyon::Done?9999:i]);
                }
            }
        }
        return 0;
    }
    if(argc>1&&(!strcmp(argv[1],"--preview")||!strcmp(argv[1],"--take")))menu=false;
    bool versus=argc>2&&strcmp(argv[2],"duel")==0;
    if(argc>1&&strcmp(argv[1],"--take")==0){
        match.reset(game,versus);
        game.phase=Game::Drive;
        for(int tick=0;tick<1200;tick++){
            if(tick==516)game.eject(true);
            match.step(game,0,false);
            if(tick%4==0)@autoreleasepool {
                syncScene(game);
                [SCNTransaction flush];
                NSImage *pic=view.snapshot;
                [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.92}];
                if(![jpg writeToFile:[NSString stringWithFormat:@".build/take/%04d.jpg",tick/4] atomically:YES])return 1;
            }
        }
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--preview")==0){
        for(int frame:{0,405,516,517,565,607,645,1200,-405,-565,-645}){
            match.reset(game,versus);
            if(frame)game.phase=Game::Drive;
            for(int i=0;i<std::abs(frame);i++){if(i==516)game.eject(true);match.step(game,frame<0?-1:0,false);}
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

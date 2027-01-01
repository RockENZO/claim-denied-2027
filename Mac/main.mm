#import <Cocoa/Cocoa.h>
#import <SceneKit/SceneKit.h>
#import <simd/simd.h>
#include "../Unreal/Source/Claims/Duel.h"
#include <chrono>
#include <vector>
#include <deque>
#include <map>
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
static std::vector<Marshal> crewTape;
static SCNNode *rivalRoot,*rivalCart,*rivalActor,*rivalCargo[30];
static SCNMaterial *rivalFabric;
static bool keys[128],replay=false;
static std::vector<Game> tape;
static size_t cursor=0;
static const Game& opponent(){return replay&&cursor<rivalTape.size()?rivalTape[cursor]:match.rival;}
static const Marshal& crewman(){return replay&&cursor<crewTape.size()?crewTape[cursor]:match.marshal;}
static SCNNode *root,*cam,*cart,*head,*segments[10],*cargo[30],*shadows[2][11];
static SCNCamera *showLens(){
    auto camera=[SCNCamera camera];
    camera.screenSpaceAmbientOcclusionIntensity=.74;
    camera.screenSpaceAmbientOcclusionRadius=.43;
    camera.screenSpaceAmbientOcclusionBias=.025;
    return camera;
}
#include "Fuse.h"
static void smashLamps(SCNNode *car,const Chassis::Dent *dents,int count);   // NightSets.h
static void nightFollow(V at,V toward);   // keeps the night lamp on the performer, NightSets.h
static double onAir();                    // how dark the take on screen is, 0 by day
#include "Runner.h"
#include "Cutaway.h"
#include "Scenery.h"
#include "Models.h"
#include "Crew.h"
#include "Rooftop.h"
#include "Suburb.h"
#include "CanyonScene.h"
#include "Pad.h"
#include "Scrape.h"
#include "YardSound.h"
// Project contacts onto the roof even when the basket tips at the stop.
static SCNNode *wheelShade[2][4];
static void casterContacts(const Game &g,int lane){
    for(int i=0;i<4;i++){
        V p=g.basketOrigin()+Game::rotate({i<2?-.267:.267,wheelRadius,i%2?.4:-.456},g.pitch);
        double gap=std::max(0.,p.y-wheelRadius);
        auto n=wheelShade[lane][i];
        n.position=xyz({p.x,.016,p.z});
        n.opacity=.93*std::max(0.,1.-gap/.32);
        n.scale=xyz({.32+gap,.40+gap,1});
    }
}
// The dark under a shoe or a fallen body. These were solid discs 5 cm up, which cut a pale band through soles and wheels.
static void bodyContacts(const Game &g,int lane){
    for(int i=0;i<11;i++){
        const V p=g.body[i];auto n=shadows[lane][i];const bool shoe=(i==8||i==10)&&g.phase!=Game::Fall&&!(g.phase==Game::Result&&!g.stopped);
        const double gap=std::max(0.,p.y-(shoe?.145*g.stature:.12)),near=std::max(0.,1-gap/(shoe?.30:.55));
        n.hidden=near<=0;if(n.hidden)continue;
        n.position=xyz({p.x,.0175+.0004*i,p.z-(shoe?.075*g.stature:0)});
        n.scale=xyz(shoe?V{.26+.5*gap,.46+.5*gap,1}:V{.50+.5*gap,.50+.5*gap,1});
        n.opacity=(shoe?.62:.34)*near*near;
    }
}
static void makeWorld(SCNView *view){
    SCNScene *scene=[SCNScene scene];root=scene.rootNode;roofScene=scene;
    view.scene=scene;view.antialiasingMode=SCNAntialiasingModeMultisampling4X;
    cam=node(root,nil,{},0);cam.camera=showLens();cam.camera.fieldOfView=61;cam.camera.zFar=180;view.pointOfView=cam;
    rooftop(scene);
    makeModels();prepareCrew();
    rivalRoot=node(root,nil,{},0);
    rivalCart=[cart clone];[rivalRoot addChildNode:rivalCart];
    auto contact=drawn(64,64,^{
        auto g=[[NSGradient alloc]initWithStartingColor:[NSColor colorWithWhite:.02 alpha:.98]
                                             endingColor:[NSColor colorWithWhite:.02 alpha:0]];
        [g drawFromCenter:NSMakePoint(32,32) radius:6 toCenter:NSMakePoint(32,32) radius:32 options:0];
    });
    for(int lane=0;lane<2;lane++)for(auto &mark:wheelShade[lane]){
        mark=node(lane?rivalRoot:root,[SCNPlane planeWithWidth:1 height:1],{},0);
        mark.eulerAngles=xyz({-M_PI_2,0,0});mark.castsShadow=NO;
        auto m=mark.geometry.firstMaterial;m.lightingModelName=SCNLightingModelConstant;
        m.diffuse.contents=contact;m.writesToDepthBuffer=NO;
    }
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
    for(int lane=0;lane<2;lane++)for(int i=0;i<11;i++){
        auto &n=shadows[lane][i];n=node(lane?rivalRoot:root,[SCNPlane planeWithWidth:1 height:1],{},0);
        n.eulerAngles=xyz({-M_PI_2,0,0});n.castsShadow=NO;
        auto m=n.geometry.firstMaterial;m.lightingModelName=SCNLightingModelConstant;m.diffuse.contents=Ledge::softSpot();Ledge::shadeOnly(m);
    }
}
static void syncScene(const Game &g){
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    cueStarter(g,opponent(),match.enabled);
    cart.position=xyz(g.basketOrigin());
    cart.eulerAngles=xyz({g.pitch,0,0});
    for(auto w:wheels)w.eulerAngles=xyz({g.wheelAngle,0,0});
    auto roof=[](const Game &g){extra.ground=nullptr;if(g.phase==Game::Fall||(g.phase==Game::Result&&!g.stopped))extra.ground=[](F3 p){return -p.y;};
        else extra.rug=[](F3 p){return p.y;};};   // on his feet: trouser hems fold on the roof instead of brushing through it
    roof(g);animateRunner(g);extra.ground=extra.rug=nullptr;syncMarks(g,0);if(match.enabled)syncMarks(opponent(),1);
    casterContacts(g,0);
    rivalRoot.hidden=!match.enabled;
    if(match.enabled){
        const Game &other=opponent();casterContacts(other,1);
        rivalCart.position=xyz(other.basketOrigin());rivalCart.eulerAngles=xyz({other.pitch,0,0});
        for(auto wheel:wheels)[rivalCart childNodeWithName:wheel.name recursively:NO].eulerAngles=xyz({other.wheelAngle,0,0});
        roof(other);animateRunner(other,rivalActor,rivalFabric,nullptr,-1,(look+1)%4);extra.ground=extra.rug=nullptr;
        for(int i=0;i<30;i++){
            rivalCargo[i].position=xyz(other.crates[i].p);
            rivalCargo[i].eulerAngles=xyz({0,other.crates[i].spin,0});
        }
    }
    bodyContacts(g,0);if(match.enabled)bodyContacts(opponent(),1);
    for(int i=0;i<30;i++){
        cargo[i].position=xyz(g.crates[i].p);
        cargo[i].eulerAngles=xyz(g.crates[i].hit?V{0,g.crates[i].spin,0}:V{});
    }
    V p=g.body[0];
    double a=std::min(1.,g.fall*2.6);a=a*a*(3-2*a);
    // Choose a side for the whole take. Crossing the track mid-brake clips the driver.
    bool parkReplay=replay&&!tape.empty()&&tape.back().stopped;
    double side=replay&&!parkReplay?1.:-1.;
    double edge=std::clamp((side*p.x-(match.enabled?3.5:1.8))/(match.enabled?3.:4.8),0.,1.);
    double lift=edge*edge*(3-2*edge);
    double distance=4.5+1.6*a;
    double orbit=lift*1.92;
    cam.position=xyz({p.x+side*distance*cos(orbit),1.56+a*(2.15+.48*p.y)+1.35*lift,
                      p.z-1.68+3.4*a+distance*sin(orbit)});
    [cam lookAt:xyz({p.x,.93+(p.y-.8)*a,p.z-.99+.99*a+.76*lift}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
    cam.camera.fieldOfView=34+7*a;
    if(match.enabled&&(!replay||parkReplay)){
        // Broadside coverage holds both racers until the first impact.
        V other=opponent().body[0];
        // A rider who coasts falls behind; hold the shot on them rather than the empty middle.
        double mid=p.z+(other.z-p.z)*.5;
        if(g.mounted)mid=p.z+std::clamp((other.z-p.z)*.5,-2.2,2.2);
        double pull=std::clamp((g.time-.6)/2.6,0.,1.);
        pull=pull*pull*(3-2*pull);
        double close=std::clamp((g.fall-.14)/.64,0.,1.);
        close=close*close*(3-2*close);
        // Open close behind the near racer, then stand off on a longer lens so
        // the far lane reads close to the near one during the run.
        V track={-8.3-9.5*pull,2.12+1.38*pull,mid+3.9-2.1*pull};
        // Look down over the near parapet when the near racer hugs it.
        track.y+=2*pull*Game::ease((-3.6-p.x)/2);
        V crash=track*(1-close)+V{cam.position.x,cam.position.y,cam.position.z}*close;
        cam.position=xyz(crash);
        V focus=V{-.9,.92,mid-1.2}*(1-close)+p*close;
        [cam lookAt:xyz(focus) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
        cam.camera.fieldOfView=(42-14*pull)*(1-close)+(34+7*a)*close;
    }
    if((!replay||parkReplay)&&g.pullback>0&&g.phase!=Game::Fall){
        // Braking: swing out past the parapet, as the original does, and show the cornice below.
        double out=Game::ease(g.pullback);
        V from={cam.position.x,cam.position.y,cam.position.z};
        double z=p.z-1.2;
        if(match.enabled)z+=std::clamp((opponent().body[0].z-p.z)*.5,-2.2,2.2);
        V to={-21.6,3.0,z+1.2};
        V look=V{match.enabled?-.9:p.x,.92,z};
        F3 ahead=cam.simdWorldFront;V before=from+V{ahead.x,ahead.y,ahead.z}*(look-from).len();
        cam.position=xyz(from*(1-out)+to*out);
        [cam lookAt:xyz(before*(1-out)+V{-3.25,-.35,z}*out) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
        cam.camera.fieldOfView=cam.camera.fieldOfView*(1-out)+27*out;
    }
    V eye={cam.position.x,cam.position.y,cam.position.z};
    Cutaway::film(cam,roofScene.rootNode,actor,cart);
    sky.position=cam.position;
    keyLight.position=xyz(p+V{-12,12,-7});nightFollow(p,{0,0,-1});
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
#include "Broadcast.h"
#include "Life.h"
#include "Receipt.h"
#include "Booth.h"
#include "Sheet.h"
#include "FinalTake.h"
#include "Show.h"
#include "Street.h"
#include "District.h"
#include "BumperScene.h"
#include "GolfScene.h"
#include "GolfAudio.h"
#include "NightSets.h"
static bool resultVisible();
constexpr NSSize smallest={800,450};
// Everything the player keeps between launches, in one place so the check reads it the same way.
static void loadSaves(){
    [prefs registerDefaults:@{@"commentary.level":@2}];
    Sheet::loadRecords();
    Booth::level=std::clamp(int([prefs integerForKey:@"commentary.level"]),0,2);
    calm=[prefs boolForKey:@"motion.reduced"];
    loadLife([prefs dictionaryForKey:@"district.v1"]);
}
static size_t replayStart=0;
static void toggleReplay(){
    replay=!replay;cursor=0;replayStart=0;
    Receipt::reset();billAge=motion.enabled?0:1;
    if(street&&replay){streetTape.rewind(16);replayStart=streetTape.at;}
    if(golf&&replay)golfTape.rewind();
}
static void drawPlayback(){
    size_t frame=street?streetTape.at:golf?golfTape.at:cursor;
    size_t end=street?streetTape.beats.size():golf?golfTape.size():bumper?carTape.size():outdoors?hillTape.size():tape.size();
    double fraction=double(frame-replayStart)/std::max<size_t>(1,end-replayStart-1);
    double reveal=motion.enabled?MenuMotion::ease((frame-replayStart+1)*2*dt/.18):1;
    // The tape is already at half speed. No live steering or fast-forward hints.
    if(outdoors){
        auto &h=runNow();
        double fade=motion.envelope(h.time-h.last,1.7,.095,.22);
        if(h.hitPart>=0&&fade>0)broadcastLayer(fade,0,[&]{
            film(h.hitPart,1038,383,182,-3,.94);
            type(partName(h.hitPart),1129,577,23,paper,.5);
        });
    }
    broadcastLayer(.45+.55*reveal,14*(1-reveal),[&]{
        overlay(0,624,1280,96,blackInk,.73);
        disc(52,671,7,redInk);
        type(@"REPLAY   /   ½×",72,655,23,paper);
        panel(290,669,696,4,0x777576);
        panel(290,669,696*std::clamp(fraction,0.,1.),4,0xffce42);
        prompt(@"results",padUI?@"Y":@"P",655);
    });
}
@implementation HUD
-(BOOL)isFlipped{return YES;}
-(void)drawRect:(NSRect)rect{
    struct Sitting{Sitting(NSWindow *w){Ink::open(Ink::forced?:w.backingScaleFactor,w.colorSpace);}~Sitting(){Ink::close();}} sitting(self.window);
    NSAffineTransform *scale=[NSAffineTransform transform];[scale scaleXBy:self.bounds.size.width/1280 yBy:self.bounds.size.height/720];[scale concat];
    if(prints)pageBase=CGContextGetCTM(NSGraphicsContext.currentContext.CGContext);
    if(life.unconscious()){FinalTake::draw();return;}
    if(town){drawTown();return;}
    if(!menu&&!Booth::paused){
        if(replay)drawPlayback();
        else {
            double reveal=resultVisible()&&motion.enabled?MenuMotion::ease(billAge/.24):1;
            broadcastLayer(reveal,0,[]{
                if(golf)Links::hud();
                else if(bumper)drawArena();
                else if(street)drawTow();
                else if(outdoors)drawHill();
                else drawRoof(game);
            });
        }
    }
    double visible=motion.enabled?motion.reveal:(menu?1:0);
    if(visible>=1)showMenu();
    else if(visible>0){
        // Angled tape edge follows the same path when backing out mid-wipe.
        double x=1600*MenuMotion::ease(visible)-146;
        rotatePrint(x,0,9);
        [NSBezierPath clipRect:NSMakeRect(-1640,-260,1640,1250)];
        rotatePrint(0,0,-9);
        auto origin=[NSAffineTransform transform];[origin translateXBy:-x yBy:0];[origin concat];
        showMenu();
        [NSGraphicsContext restoreGraphicsState];
        panel(-17,-260,17,1250,paper);panel(-12,-260,12,1250,redInk);
        [NSGraphicsContext restoreGraphicsState];
    }
    if(!menu&&outdoors&&!replay&&!Booth::paused&&hill.state==Canyon::Ready)Booth::drawSlate();
    if(Booth::paused)Sheet::drawPause(match.enabled&&!outdoors&&!street&&!golf&&!bumper?int(Sheet::VersusEd):selection);
}
@end
@interface Play:SCNView
@property HUD *hud;
@end
// Has the shaders of a whole set built ahead of time. SceneKit's own preparation passes over whatever is hidden or wholly clear
// at the moment, such as a car that has yet to fade in. It cannot know either that dust will be thrown up half clear, or that
// the performer's skin takes on colour with the first bruise. So it is given a copy of the set, sharing every material, in
// which all of that is out at once, first solid and then faded. The set itself is not touched, so nothing can flash up.
static void readySet(id<SCNSceneRenderer> where,SCNScene *set){@autoreleasepool{
    const double from=CACurrentMediaTime();
    [SCNTransaction flush];
    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
    auto copy=[SCNScene scene];copy.fogColor=set.fogColor;copy.fogStartDistance=set.fogStartDistance;copy.fogEndDistance=set.fogEndDistance;copy.fogDensityExponent=set.fogDensityExponent;
    copy.lightingEnvironment.contents=set.lightingEnvironment.contents;copy.lightingEnvironment.intensity=set.lightingEnvironment.intensity;
    auto all=[set.rootNode clone];[copy.rootNode addChildNode:all];
    auto shy=[NSMutableArray<SCNNode*> array],clean=[NSMutableArray<SCNNode*> array];
    [all enumerateHierarchyUsingBlock:^(SCNNode *n,BOOL*){
        if(n.hidden||n.opacity<1){n.hidden=NO;[shy addObject:n];}
        SCNMaterial *m=n.geometry.firstMaterial;
        if(m&&(m==fabric||m==ownDress||(look<4&&m==ownBody[look].material))&&![n.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticColor].count)[clean addObject:n];
    }];
    for(SCNNode *n in clean){
        const NSInteger count=[n.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject.vectorCount;if(!count)continue;
        auto paint=[NSMutableData dataWithLength:count*12];
        auto marks=[SCNGeometrySource geometrySourceWithData:paint semantic:SCNGeometrySourceSemanticColor vectorCount:count floatComponents:YES componentsPerVector:3 bytesPerComponent:4 dataOffset:0 dataStride:12];
        auto skin=[SCNGeometry geometryWithSources:[n.geometry.geometrySources arrayByAddingObject:marks] elements:n.geometry.geometryElements];skin.firstMaterial=n.geometry.firstMaterial;
        [n addChildNode:[SCNNode nodeWithGeometry:skin]];
    }
    [SCNTransaction commit];
    for(double clear:{1.,.5}){
        [SCNTransaction begin];[SCNTransaction setDisableActions:YES];for(SCNNode *n in shy)n.opacity=clear;[SCNTransaction commit];
        [SCNTransaction flush];[where prepareObject:copy shouldAbortBlock:nil];
    }
    static const bool trace=getenv("PACE_TRACE");if(trace)printf("  set readied in %.0f ms\n",(CACurrentMediaTime()-from)*1e3);
}}
static bool resultVisible(){
    return !menu&&!town&&!replay&&!life.unconscious()&&(golf?roundGolf.phase==Golf::Done:bumper?matchCars.phase==Bumper::Done:
        street?tow.phase==Tow::Done:outdoors?hill.state==Canyon::Done:match.done(game));
}
@implementation Play
-(BOOL)acceptsFirstResponder{return YES;}
-(void)keyDown:(NSEvent*)e{
    if(e.isARepeat)return;
    padUI=false;self.hud.needsDisplay=YES;
    if(e.keyCode==12&&(e.modifierFlags&NSEventModifierFlagCommand))[NSApp terminate:nil];
    [self action:e.keyCode];
}
// Once for every set by day and once under the lamps. Left alone, SceneKit builds each shader the moment something first comes
// into the picture, and on the first run after an update that stopped the game for 80 ms a time.
-(void)readyScene{
    if(!Ink::live||!self.scene||self.hidden)return;
    static NSMapTable<SCNScene*,NSNumber*> *seen=[NSMapTable weakToStrongObjectsMapTable];
    const int had=[seen objectForKey:self.scene].intValue,now=Dark::level>0?2:1;if(had&now)return;
    [seen setObject:@(had|now) forKey:self.scene];readySet(self,self.scene);
}
-(void)selectEvent:(int)key{
    Receipt::reset();Booth::clear();Sheet::close();
    Dark::rest();
    int nextCover=key==26?5:key==22?4:key==23?3:key>=20?key-19:0;
    if(menu){
        motion.cross(false);
        if(selection!=nextCover)motion.turn(selection);
    }
    replay=false;cursor=0;menu=false;
    tape.clear();rivalTape.clear();crewTape.clear();hillTape.clear();
    golfTape.clear();golf=key==26;
    carTape.clear();bumper=key==22;streetTape.clear();street=key==23;
    outdoors=key==20||key==21;
    selection=nextCover;
    if(golf){
        roundGolf=Golf{};roundGolf.man.stature=life.performer().stature();roundGolf.seat();
        if(!Links::scene)Links::make();
        self.scene=Links::scene;self.pointOfView=Links::lens;Links::sync();
    }else if(bumper){
        matchCars=freshCars();
        if(!arena)makeArena();else for(int i=0;i<4;i++)seatDriver(i);
        self.scene=arena;self.pointOfView=boom;syncArena();
    }else if(street){
        if(!avenue){[SCNTransaction begin];[SCNTransaction setDisableActions:YES];makeStreet();[SCNTransaction commit];}
        tow=freshTow();self.scene=avenue;self.pointOfView=chase;
        syncTow();
    }else if(outdoors){
        bool flat=key==21;
        if(!valley||hill.sling!=flat)makeValley(flat);
        hill=freshHill(flat);Booth::slate=0;self.scene=valley;self.pointOfView=lens;
        syncHill();
    }else{
        self.scene=roofScene;self.pointOfView=cam;
        match.reset(game,key==19);syncScene(game);
    }
    Dark::shoot();readyToFall();
    if(Ink::live){readyFilms();FaceCam::ready();}
    [self readyScene];
    self.hud.needsDisplay=YES;
}
-(void)enterTown{
    Receipt::reset();Booth::clear();Sheet::close();
    resumeDuel=!menu&&!golf&&!bumper&&!street&&!outdoors&&match.enabled&&match.settled&&match.round<3;
    menu=false;town=true;replay=false;golf=bumper=street=outdoors=false;
    confirmBuy=false;jobs=false;notice=nil;
    district=District{};restFade=0;
    if(savedRoom>=0&&savedRoom==life.residence()&&!life.unconscious()){
        district.distance=Career::blocks[savedRoom];district.enter(life.home);
    }
    savedRoom=-1;
    Dark::rest();if(!neighborhood)makeTown();
    self.scene=neighborhood;self.pointOfView=localCamera;
    if(!district.indoors)Sheet::phone(.7);
    syncTown();[self readyScene];
    self.hud.needsDisplay=YES;
}
-(void)action:(int)k{
    if(k<128)keys[k]=true;
    self.hud.needsDisplay=YES;
    if(life.unconscious()){
        if(blackout>=FinalTake::reveal()&&(k==34||(k==53&&Receipt::open))){
            Receipt::open=!Receipt::open;
            if(!motion.enabled)Receipt::advance(0);
            return;
        }
        if((!motion.enabled||blackout>=2.4)&&(k==49||k==36)){
            int previousCast=life.cast;life.wake();menu=true;saveLife();wardrobe();blackout=0;[self enterTown];
            if(life.cast==previousCast)tell(@"Resuscitation paid. Same face, shorter receipt.",Sheet::missed()?:@"Two days gone. Nobody called.");
            else tell([NSString stringWithFormat:@"%@ wakes up. New face on the payroll.",talent()],[NSString stringWithFormat:@"First call: %@, %@.",Sheet::title(life.plan.event),Sheet::when(life.plan.slot)]);
        }
        return;
    }
    if(k==46||(Booth::paused&&k==15)){Booth::volume();return;}
    if(Booth::paused&&(k==45||k==35)){Sheet::toggleMotion();return;}
    if(menu&&(k==31||(Booth::paused&&(k==53||k==36)))){Booth::paused=!Booth::paused;Sheet::close();return;}
    if(!menu&&!town&&(k==36||(Booth::paused&&k==53))){
        Booth::paused=!Booth::paused;
        if(Booth::paused){[Booth::host stop];[Booth::crew stop];[Booth::lungs stop];Booth::say(Booth::Pause);}
        else{
            [Booth::host stop];
            if(outdoors&&hill.state==Canyon::Charging&&!keys[49]&&!pad.a){hill.relax();syncHill();}
        }
        return;
    }
    if(Booth::paused)return;
    if(menu&&(k==34||(k==53&&Sheet::open))){Sheet::toggle();return;}
    if(resultVisible()&&(k==34||(k==53&&Receipt::open))){
        billAge=1;Receipt::open=!Receipt::open;
        if(!motion.enabled)Receipt::advance(0);
        return;
    }
    if(town){
        townAction(k);
        if(!town||jobs||confirmBuy||district.indoors)[Booth::host stop];
        if(!town&&resumeDuel){
            menu=false;self.scene=roofScene;self.pointOfView=cam;syncScene(game);Dark::shoot();[self readyScene];
        }
        if(menu)motion.reveal=motion.enabled?0:1;
        return;
    }
    // A fall has already committed the take. Finish its short cutaway before accepting navigation.
    if(!menu&&!replay&&((bumper&&matchCars.phase==Bumper::Exit)||(golf&&roundGolf.phase==Golf::Bail)))return;
    if(k==48){[self enterTown];return;}

    if(k==35||k==15||k==53||(k==49&&resultVisible()))[Booth::host stop];
    if(k==53){if(!menu)motion.cross(true);menu=true;replay=false;return;}
    if(life.grounded()&&(k==49||k==36||k==15||(k>=18&&k<=22)||k==23||k==26)){[self enterTown];return;}
    if((k>=18&&k<=22)||k==23||k==26){[self selectEvent:k];return;}
    if(menu){
        if(k==126||k==13||k==123||k==0){motion.turn(selection);selection=(selection+MenuMotion::count-1)%MenuMotion::count;}
        if(k==125||k==1||k==124||k==2){motion.turn(selection);selection=(selection+1)%MenuMotion::count;}
        if(k==49||k==36)[self selectEvent:selection==5?26:selection==4?22:selection==3?23:selection==0?18:selection+19];
        return;
    }
    if(golf){
        if(k==35&&roundGolf.phase==Golf::Done&&!golfTape.empty())toggleReplay();
        else if(!replay){
            if(k==49&&roundGolf.phase==Golf::Done){[self selectEvent:26];return;}
            if(k==49&&roundGolf.phase==Golf::Ready)roundGolf.phase=Golf::Count;
            if(k==14)golfTape.bail(roundGolf);
        }
        return;
    }
    if(bumper){
        if(k==35&&matchCars.phase==Bumper::Done&&!carTape.empty())toggleReplay();
        else if(!replay){
            if(k==49&&matchCars.phase==Bumper::Done){[self selectEvent:22];return;}
            if(k==49&&matchCars.phase==Bumper::Ready)matchCars.phase=Bumper::Driving;
            if(k==3||k==15)matchCars.boost();
            if(k==14)matchCars.bail();
        }
        syncArena();return;
    }
    if(street){
        if(k==8){helmet=!helmet;syncTow();return;}
        if(k==15||(k==49&&tow.phase==Tow::Done&&!replay)){
            replay=false;tow=freshTow();streetTape.clear();syncTow();Dark::shoot();
        }else if(k==35&&tow.phase==Tow::Done&&!streetTape.empty()){
            toggleReplay();syncTow();
        }else if(!replay&&k==49)streetTape.jump(tow);
        else if(!replay&&k==14)streetTape.bail(tow);
        return;
    }
    if(outdoors){
        if(k==15||(k==49&&hill.state==Canyon::Done&&!replay)){
            Booth::slate=hill.sling?4:2.1;replay=false;hill=freshHill(hill.sling);hillTape.clear();syncHill();Dark::shoot();return;
        }
        if(k==35&&hill.state==Canyon::Done&&!hillTape.empty()){
            toggleReplay();syncHill();
        }
        if(k==49&&!replay){Booth::slate=4;hill.press();}
        return;
    }
    if(k==15){
        if(match.enabled&&!match.settled)match.setup(game);
        else match.reset(game,match.enabled);
        tape.clear();rivalTape.clear();crewTape.clear();replay=false;
        syncScene(game);Dark::shoot();self.hud.needsDisplay=YES;
    }
    if((k==13||k==126)&&!replay&&game.mount()){self.hud.needsDisplay=YES;return;}
    if(k==35&&match.done(game)&&!tape.empty()){toggleReplay();syncScene(replay?tape[0]:game);}
    if(k==49&&!replay){
        if(match.enabled&&match.settled){
            match.advance(game);tape.clear();rivalTape.clear();crewTape.clear();Dark::shoot();
        }else if(match.done(game))[self action:15];
        else if(game.phase==Game::Ready){game.phase=Game::Drive;Booth::say(Booth::Action);}
        else game.eject(true);
    }
}
-(void)releaseKey:(int)k{
    if(k<128)keys[k]=false;
    if(Booth::paused)return;
    if(!menu&&outdoors&&k==49&&hill.state==Canyon::Charging)hill.launch();
}
-(void)keyUp:(NSEvent*)e{[self releaseKey:e.keyCode];}
-(void)poll:(GCExtendedGamepad*)profile{
    Pad next=Pad::read(profile),old=pad;
    if(connected!=profile){
        if(connected&&outdoors&&hill.state==Canyon::Charging){hill.relax();syncHill();}
        connected=profile;padUI=profile!=nil;self.hud.needsDisplay=YES;
        pad=next;return;
    }
    pad=next;
    if(!profile)return;
    if(next.details||next.x||next.y||next.brake||next.a||next.b||next.xButton||next.yButton||next.menuButton||next.release||next.districtButton){
        if(!padUI){padUI=true;self.hud.needsDisplay=YES;}
    }
    if(menu&&next.x>.6&&old.x<=.6){[self action:124];keys[124]=false;}
    else if(menu&&next.x<-.6&&old.x>=-.6){[self action:123];keys[123]=false;}
    else if(next.y>.6&&old.y<=.6&&menu){[self action:126];keys[126]=false;}
    else if(next.y<-.6&&old.y>=-.6&&menu){[self action:125];keys[125]=false;}
    if(next.brake&&!old.brake&&street&&!menu&&!town)[self action:8];
    if(next.details&&!old.details&&(menu||town||resultVisible()||life.unconscious()))[self action:34];
    else if(next.districtButton&&!old.districtButton&&!(outdoors&&hill.sling&&hill.state==Canyon::Flying))[self action:48];
    else if(next.menuButton&&!old.menuButton&&!town&&!life.unconscious())[self action:menu?31:36];
    else if(next.b&&!old.b||next.menuButton&&!old.menuButton)[self action:53];
    else if(next.a&&!old.a)[self action:49];
    else if(next.xButton&&!old.xButton)[self action:menu&&!Booth::paused?19:15];
    else if(next.yButton&&!old.yButton){
        bool rolling=!Booth::paused&&!menu&&!town&&!golf&&!bumper&&!street&&!outdoors&&!replay&&game.phase==Game::Drive;
        [self action:rolling?13:35];if(rolling)keys[13]=false;
    }
    else if(next.release&&!old.release&&!menu&&(street||bumper||golf)){[self action:14];keys[14]=false;}
    if(!next.a&&old.a)[self releaseKey:49];
}
-(void)tick:(NSTimer*)timer{
    static double last=CACurrentMediaTime(),acc=0;
    double now=CACurrentMediaTime();double frameTime=std::min(.06,now-last);acc+=frameTime;last=now;
    if(!NSApp.isActive||!self.window.isKeyWindow){[Booth::host stop];[Booth::monitor stop];acc=0;hush();kitchenSound(false);Links::sound(false);return;}
    GCExtendedGamepad *profile=GCController.current.extendedGamepad;
    if(!profile)for(GCController *c in GCController.controllers)if(c.extendedGamepad){profile=c.extendedGamepad;break;}
    if(!town&&motion.advance(frameTime,menu))self.hud.needsDisplay=YES;
    if(FaceCam::live())self.hud.needsDisplay=YES;
    if(Sheet::advance(frameTime))self.hud.needsDisplay=YES;
    [self poll:profile];
    if(Booth::paused){acc=0;hush();kitchenSound(false);Links::sound(false);return;}
    if(!menu&&!town&&outdoors&&!replay&&hill.state==Canyon::Ready&&Booth::slate<2.8){
        Booth::roll(frameTime);
        // Nobody asks the performer. Once it has been called, the boot is on its way.
        if(!hill.sling&&Booth::slate>=2.8)hill.press();
        self.hud.needsDisplay=YES;
    }
    // After the landing the original lets you hurry the footage along or savour it.
    if(outdoors&&!menu&&!town&&!replay&&hill.sling&&hill.state==Canyon::Flying&&hill.touchdown>=0)
        acc+=frameTime*(keys[14]||pad.release?1.5:keys[12]||pad.districtButton?-.65:0);
    acc=[self simulate:std::max(0.,acc)];
    kitchenSound(town&&!menu&&district.indoors);
    Links::sound(golf&&!menu&&!town&&!replay&&!life.unconscious());
    bool onRoof=!menu&&!town&&!golf&&!bumper&&!street&&!outdoors&&!life.unconscious();
    bool onStreet=!menu&&!town&&street&&!life.unconscious();
    const Tow *skater=onStreet?&currentTow():nullptr;
    float skid=skater&&skater->phase==Tow::Ride?float(skater->slide*.5):0;
    const Game &near=replay&&cursor<tape.size()?tape[cursor]:game;
    bool both=onRoof&&match.enabled&&(!replay||cursor<rivalTape.size());
    scrape(onRoof?scrapeLevel(near):skid,0,both?scrapePan(near):0);
    // Ed is one lane further away.
    scrape(both?scrapeLevel(opponent())*.6f:0,1,both?scrapePan(opponent()):0);
    bool showing=resultVisible();
    if(!showing&&!life.unconscious())Receipt::reset();
    else if(showing&&Receipt::advance(frameTime))self.hud.needsDisplay=YES;
    if(!showing||!motion.enabled)billAge=motion.enabled?0:1;
    else if(billAge<.65){billAge+=frameTime;self.hud.needsDisplay=YES;}
}
-(double)simulate:(double)acc{
    if(life.unconscious()){
        FinalTake::advance(acc);acc=0;self.hud.needsDisplay=YES;
        if(!Receipt::open&&Receipt::progress==0&&blackout>=FinalTake::reveal()+4.25&&life.forcedRestart){[self action:49];keys[49]=false;}
        return acc;
    }
    if(town){
        bool fading=restFade>0;
        if(fading){
            restFade=motion.enabled?std::max(0.,restFade-acc/1.5):0;
            self.hud.needsDisplay=YES;
        }
        if(!confirmBuy&&!jobs){
            double start=district.travel,gait=district.strideBlend,seat=district.seat;
            auto was=district;
            while(acc>=dt){district.step(horizontal(),vertical(),dt);if(!district.indoors)passers.step(district,darkness()>=.5);acc-=dt;}
            Booth::answer();
            if(district.travel!=start)notice=nil;
            if(district.indoors)homeEvents(was);
            if(!district.indoors||fading||district.travel!=start||district.strideBlend!=gait||district.seat!=seat||(district.indoors&&(district.lean!=was.lean||(district.lean>0&&motion.enabled)||district.busy()||was.busy()||(district.seated&&motion.enabled)))||(motion.enabled&&!district.driving&&district.idle>0)){syncTown();self.hud.needsDisplay=YES;}
        }else acc=0;
        return acc;
    }
    if(menu){acc=0;return acc;}
    if(golf){
        if(!replay&&(roundGolf.phase==Golf::Ready||roundGolf.phase==Golf::Done))return 0;
        while(acc>=dt){
            if(replay){
                if(acc<2*dt)break;
                acc-=2*dt;
                if(!golfTape.advance()){replay=false;break;}
            }else{
                acc-=dt;
                golfTape.step(roundGolf,horizontal(),pad.brake?-1.:pad.a?1.:vertical());
                if(roundGolf.phase==Golf::Done){
                    Sheet::submit(Sheet::Parole,roundGolf.score());
                    payout(roundGolf.score(),std::max(roundGolf.peak,roundGolf.man.impact),0,-1,Sheet::Parole);
                    Booth::verdict(Links::ending(roundGolf));break;
                }
            }
        }
        Links::sync();self.hud.needsDisplay=YES;return acc;
    }
    if(bumper){
        if(!replay&&(matchCars.phase==Bumper::Ready||matchCars.phase==Bumper::Done))return 0;
        while(acc>=dt){
            if(replay){
                if(acc<2*dt)break;
                acc-=2*dt;
                if(++cursor>=carTape.size()){replay=false;break;}
            }else{
                acc-=dt;
                matchCars.step(horizontal(),pad.brake?-1.:pad.a?1.:vertical());
                carTape.push_back(matchCars);
                if(matchCars.phase==Bumper::Done){
                    Sheet::submit(Sheet::Riot,matchCars.score());
                    if(matchCars.fell()){
                        life.roofFall(matchCars.score(),arc4random_uniform(100),arc4random_uniform(100),Sheet::Riot);saveLife();blackout=0;
                    }else{
                        payout(matchCars.score(),std::max(matchCars.peak,matchCars.rider.impact),0,-1,Sheet::Riot);
                    }
                    Booth::verdict(ending(matchCars));
                    break;
                }
            }
        }
        syncArena();self.hud.needsDisplay=YES;return acc;
    }
    if(street){
        bool changed=replay||tow.phase==Tow::Ride||tow.phase==Tow::Spill;
        while(acc>=dt){
            if(replay){
                if(acc<2*dt)break;
                acc-=2*dt;if(!streetTape.advance())replay=false;
            }else{
                acc-=dt;
                if(tow.phase==Tow::Ride||tow.phase==Tow::Spill){
                    int prior=tow.cleared,strikes=tow.strikes;double horn=-9;
                    for(auto &c:tow.cars)horn=std::max(horn,c.horn);
                    int knocked=tow.kerb.bins()+tow.kerb.mail(),people=tow.kerb.bystanders();
                    streetTape.step(tow,horizontal());hearStreet(tow,strikes,horn,knocked,people);
                    if(prior!=tow.cleared)[[NSSound soundNamed:@"Pop"] play];
                    if(tow.phase==Tow::Done){
                        // A clean finish still leaves road rash, so the tow is never a risk-free fee.
                        payout(tow.score(),tow.damage,tow.won()?11:0,tow.won()&&tow.cleared>=Tow::jumpGoal?Career::Commute:-1,Sheet::RushHour);
                        Booth::verdict(ending(tow));
                        Sheet::submit(Sheet::RushHour,tow.score());
                        [[NSSound soundNamed:tow.won()?@"Glass":@"Basso"] play];
                    }
                }
            }
        }
        if(changed){syncTow();self.hud.needsDisplay=YES;}
        return acc;
    }
    if(outdoors){
        bool changed=replay||hill.sling&&hill.state!=Canyon::Done||hill.state==Canyon::Flying||hill.state==Canyon::Charging||(hill.state==Canyon::Ready&&(!hill.sling||vertical()!=0));
        while(acc>=dt){
            if(replay){
                if(acc<2*dt)break;
                acc-=2*dt;if(++cursor>=hillTape.size())replay=false;
            }else{
                acc-=dt;
                if(hill.state!=Canyon::Done){
                    int prior=hill.hits,splashes=hill.yard.splashes;double horn=-9;
                    int panes=int(std::count_if(hill.yard.shattered.begin(),hill.yard.shattered.end(),[](double t){return t>0;}));
                    for(auto &v:hill.yard.traffic)horn=std::max(horn,v.horn);
                    int struck=hill.yard.bystanders();double bark=hill.yard.dog.bark,rattle=hill.yard.rattle,rustle=hill.yard.rustle;
                    hill.step(horizontal(),vertical());
                    if(hill.sling)hearYard(hill.yard,panes,splashes,horn,struck,bark,rattle,rustle);
                    if(hill.state>=Canyon::Flying)hillTape.push_back(hill);
                    if(prior!=hill.hits&&hill.sling)[[NSSound soundNamed:@"Pop"] play];
                    Booth::ledge(hill,prior!=hill.hits);
                    if(hill.state==Canyon::Done){
                        bool booked=hill.win()&&(hill.sling?hill.goals>>Yard::Forward&1:hill.gates>=1);
                        payout(hill.score(),hill.peak,hill.hits,booked?(hill.sling?Career::Delivery:Career::Descent):-1,hill.sling?Sheet::AirMail:Sheet::Downhill);
                        Booth::verdict(ending(hill));
                        Sheet::submit(hill.sling?Sheet::AirMail:Sheet::Downhill,hill.score());
                        [[NSSound soundNamed:hill.win()?@"Glass":@"Basso"] play];
                    }
                }
            }
        }
        if(changed){syncHill();self.hud.needsDisplay=YES;}
        return acc;
    }
    while(acc>=dt){
        acc-=dt;
        if(replay){
            if(acc>=dt){acc-=dt;if(++cursor>=tape.size())replay=false;}
            else {acc+=dt;break;}
        }else if(game.phase!=Game::Ready&&!match.settled){
            int old=game.hits,cries=match.marshal.cries;
            match.step(game,horizontal(),pad.brake||keys[1]||keys[125]);
            tape.push_back(game);crewTape.push_back(match.marshal);if(match.enabled)rivalTape.push_back(match.rival);
            if(game.hits>old)[[NSSound soundNamed:@"Pop"] play];
            if(match.marshal.cries>cries)Booth::shout(match.marshal.cry,shotPan(match.marshal.w.p));
            if(match.settled){
                bool booked=game.won()&&(!match.enabled||Duel::points(game)>Duel::points(match.rival));
                payout(match.enabled?Duel::points(game):game.score(),game.impact,game.hits,
                       booked?(match.enabled?Career::Versus:Career::Checkout):-1,match.enabled?Sheet::VersusEd:Sheet::Checkout);
                Booth::verdict(ending(game,match));
                if(match.enabled)Sheet::submit(Sheet::VersusEd,Duel::points(game));
                else Sheet::submit(Sheet::Checkout,game.score());
                [[NSSound soundNamed:game.won()?@"Glass":@"Basso"] play];
            }
        }
    }
    static int lastPhase=-1;
    if(!replay&&(game.phase==Game::Ready||match.settled)&&lastPhase==game.phase)return acc;
    lastPhase=replay||(!match.settled&&game.phase==Game::Result)?-1:game.phase;
    syncScene(replay?tape[cursor]:game);
    self.hud.needsDisplay=YES;
    return acc;
}
@end
#include "PaceCheck.h"
#include "LightingCheck.h"
#include "BoothCheck.h"
#include "ScreenCheck.h"
#include "ContactCheck.h"
#include "CrewCheck.h"
#include "StreetCheck.h"
#include "HomeCheck.h"
#include "FallCheck.h"
#include "TumbleCheck.h"
#include "LeaveCheck.h"
#include "LayoutCheck.h"
#include "SaveCheck.h"
#include "NightCheck.h"
#include "FaceCheck.h"
@interface Delegate:NSObject<NSApplicationDelegate>
@end
@implementation Delegate
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)a{return YES;}
-(void)applicationDidResignActive:(NSNotification*)note{std::fill_n(keys,128,false);pad={};connected=nil;if(outdoors&&hill.state==Canyon::Charging)hill.relax();}
@end
int main(int argc,char**argv){@autoreleasepool{
    auto app=[NSApplication sharedApplication];[app setActivationPolicy:NSApplicationActivationPolicyRegular];
    Delegate *delegate=[Delegate new];app.delegate=delegate;
    auto window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,1152,648) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
    window.title=@"Claim Denied 2027  •  Stunt Show";window.contentAspectRatio=NSMakeSize(16,9);
    window.contentMinSize=smallest;   // the finest print is still 10 points here
    Play *view=[[Play alloc]initWithFrame:window.contentView.bounds options:nil];window.contentView=view;
    static Play *screen;screen=view;filming=[]{return screen.pointOfView;};
    makeWorld(view);syncScene(game);
    view.hud=[[HUD alloc]initWithFrame:view.bounds];view.hud.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;[view addSubview:view.hud];
    // Capture runs can pick the performer without touching the saved career.
    if(const char *who=getenv("CLAIMS_CAST")){life.cast=std::max(0,atoi(who));wardrobe();}
    // And the hour the take is shot at.
    if(const char *at=getenv("CLAIMS_HOUR"))Dark::hourOverride=atoi(at)%24;
    if(argc>1&&!strcmp(argv[1],"--contact")){
        // --contact [shots] [cart|car|lid|golf] [piece/pieces] | --contact jumps [bail|ride|hill|sling|spill|golf|dodgem|street|walk|chair] | --contact handover [dodgem|golf|kick|lid|roof] [performer] | --contact crew [shots|bar|bail|brake|ride|feint]
        bool shots=false;const char *only=nullptr;int k=0,n=1;
        for(int i=2;i<argc;i++)if(!strcmp(argv[i],"shots"))shots=true;else if(strchr(argv[i],'/'))sscanf(argv[i],"%d/%d",&k,&n);else only=argv[i];
        if(argc>2&&!strcmp(argv[2],"handover"))return Contact::handover(view,argc>3?argv[3]:"dodgem",argc>4?atoi(argv[4]):0);
        if(argc>2&&!strcmp(argv[2],"grip")){
            // --contact grip [cart|dodgem|golf|tow] | --contact grip shots <handle> <performer>
            bool stills=argc>3&&!strcmp(argv[3],"shots");int at=stills?4:3;
            return Falls::grips(view,stills,argc>at?argv[at]:nullptr,argc>at+1?atoi(argv[at+1]):0);
        }
        if(argc>2&&!strcmp(argv[2],"fall")){
            // --contact fall [event] [performer|hikers] [raw] [still] [frames] [trace] [piece/pieces] | --contact fall shots [event] [performer] [@tick]
            bool stills=argc>3&&!strcmp(argv[3],"shots");const char *take=nullptr;int who=stills?0:-1,k=0,n=1;
            for(int i=stills?4:3;i<argc;i++)if(strchr(argv[i],'/'))sscanf(argv[i],"%d/%d",&k,&n);else if(isdigit(argv[i][0]))who=atoi(argv[i]);else if(!strcmp(argv[i],"raw"))flattened=false;else if(argv[i][0]=='@')Falls::moment=atoi(argv[i]+1);else if(!strcmp(argv[i],"trace"))Falls::trace=true;else if(!strcmp(argv[i],"frames"))Falls::beat=2;else if(!strcmp(argv[i],"hikers"))Falls::hikers=true;else if(!strcmp(argv[i],"still"))momentous=false;else take=argv[i];
            assert(n>0&&k>=0&&k<n);return Falls::run(view,stills,take,who,k,n);
        }
        if(argc>2&&!strcmp(argv[2],"leave")){
            int who=0,k=0,n=1,beat=1;bool builds=false,trace=false;
            for(int i=3;i<argc;i++)if(strchr(argv[i],'/'))sscanf(argv[i],"%d/%d",&k,&n);else if(isdigit(argv[i][0]))who=atoi(argv[i]);else if(!strcmp(argv[i],"builds"))builds=true;else if(!strcmp(argv[i],"frames"))beat=2;else if(!strcmp(argv[i],"trace"))trace=true;
            assert(n>0&&k>=0&&k<n);return Leaving::run(view,who,builds,beat,trace,k,n);
        }
        if(argc>2&&!strcmp(argv[2],"folk")){
            // --contact folk [street|yard|golf] [piece/pieces]
            const char *place=nullptr;int k=0,n=1;for(int i=3;i<argc;i++)if(strchr(argv[i],'/'))sscanf(argv[i],"%d/%d",&k,&n);else place=argv[i];
            assert(n>0&&k>=0&&k<n);return Falls::folkRun(view,place,k,n);
        }
        if(argc>2&&!strcmp(argv[2],"jumps"))return Contact::jumps(view,argc>3?argv[3]:nullptr);
        if(argc>2&&!strcmp(argv[2],"tumble")){
            // --contact tumble [event] [variant] [kit] [piece/pieces] [frames] | --contact tumble shots <event> <variant> <tick> [kit] [frames]
            const char *event=nullptr;int variant=-1,k=0,n=1;
            if(argc>6&&!strcmp(argv[3],"shots")){
                for(int i=7;i<argc;i++)if(!strcmp(argv[i],"frames"))Tumbles::beat=2;else if(!strcmp(argv[i],"kit"))life.cast=1;
                return Tumbles::run(view,argv[4],atoi(argv[5]),0,1,atoi(argv[6]));
            }
            for(int i=3;i<argc;i++)if(strchr(argv[i],'/'))sscanf(argv[i],"%d/%d",&k,&n);else if(isdigit(argv[i][0]))variant=atoi(argv[i]);else if(!strcmp(argv[i],"frames"))Tumbles::beat=2;else if(!strcmp(argv[i],"kit"))life.cast=1;else event=argv[i];
            assert(n>0&&k>=0&&k<n);return Tumbles::run(view,event,variant,k,n);
        }
        if(argc>2&&!strcmp(argv[2],"crew"))return argc>3&&!strcmp(argv[3],"shots")?Crew::shots(view):Crew::run(view,argc>3?argv[3]:nullptr);
        assert(n>0&&k>=0&&k<n);return Contact::run(view,shots,only,k,n);
    }
    if(argc>1&&!strcmp(argv[1],"--pace"))return Pace::run(view,argc,argv);
    if(argc>1&&!strcmp(argv[1],"--booth"))return boothCheck(view);
    if(argc>1&&!strcmp(argv[1],"--nights"))return nightCheck(view,argc,argv);
    if(argc>1&&!strcmp(argv[1],"--cuts"))return screenCheck(view,true);
    if(argc>1&&!strcmp(argv[1],"--screens"))return screenCheck(view);
    if(argc>1&&!strcmp(argv[1],"--saves"))return saveCheck(argc>2?argv[2]:nullptr,argc>3?argv[3]:nullptr);
    if(argc>1&&!strcmp(argv[1],"--layout"))return layoutCheck(view,argc>2?atof(argv[2]):0);
    if(argc>1&&!strcmp(argv[1],"--present")){
        bool portrait=argc>2&&!strcmp(argv[2],"face");
        FaceCam::adaptive=!(portrait&&argc>3&&!strcmp(argv[3],"full"));
        const char *name=portrait?"rushhour":argc>2?argv[2]:"airmail";
        for(auto &t:Pace::takes)if(!strcmp(t.name,name))return checkLaunch(app,window,view,t,portrait);
        fprintf(stderr,"No event called %s\n",name);return 1;
    }
    if(argc>1&&!strcmp(argv[1],"--golf")){
        assert(!saveEnabled);motion.enabled=false;motion.reveal=0;
        if(argc>3&&!strcmp(argv[2],"wood"))return Links::bakeWood(@(argv[3]))?0:1;   // draws Assets/Scenery/woods_*.jpg again
        auto controller=[GCController controllerWithExtendedGamepad];auto g=controller.extendedGamepad;
        [view poll:g];
        auto tap=[&](GCControllerButtonInput *key){[key setValue:1];[view poll:g];[key setValue:0];[view poll:g];};
        selection=0;[view action:123];[view releaseKey:123];assert(selection==5);
        tap(g.buttonA);assert(golf&&roundGolf.phase==Golf::Ready);
        for(int k=0;k<Links::Layers;k++){
            auto wave=Links::wave(Links::Layer(k));
            auto player=[[AVAudioPlayer alloc] initWithData:wave error:nil];
            assert(player&&fabs(player.duration-2)<.001);
            [wave writeToFile:[NSString stringWithFormat:@".build/golf-loop-%d.wav",k] atomically:YES];
        }
        {
            auto wire=Links::jangle();auto player=[[AVAudioPlayer alloc] initWithData:wire error:nil];assert(player&&fabs(player.duration-1.4)<.001);
            [wire writeToFile:@".build/golf-wire.wav" atomically:YES];assert(Links::jangleLevel({{},1,.5})>1.5*Links::jangleLevel({{},1,.1}));
        }
        for(bool hull:{false,true}){
            auto thump=Links::bump(hull);auto player=[[AVAudioPlayer alloc] initWithData:thump error:nil];assert(player&&fabs(player.duration-.7)<.001);
            [thump writeToFile:hull?@".build/golf-hull.wav":@".build/golf-rock.wav" atomically:YES];assert(Links::bumpLevel({1,10,hull})>1.5*Links::bumpLevel({1,2,hull}));
        }
        {
            // On the planks the boards take over from the turf; down in the creek below them there is only water.
            Golf over;over.phase=Golf::Drive;over.pos=Golf::bridge;over.pos.y=Golf::bridgeTop;over.vel={0,0,-7};auto on=Links::mixCart(over);
            over.pos.y=-.3;auto below=Links::mixCart(over);over.pos={0,0,30};over.pos.y=Golf::height(over.pos);auto off=Links::mixCart(over);
            assert(on.gain[Links::Planks]>2*on.gain[Links::Tyres]&&!below.gain[Links::Planks]&&!off.gain[Links::Planks]&&off.gain[Links::Tyres]>on.gain[Links::Tyres]);
        }
        Golf probe;probe.phase=Golf::Drive;probe.vel={0,0,-9};
        auto turf=Links::mixCart(probe);assert(turf.gain[Links::Tyres]>0&&turf.gain[Links::Motor]>0);
        probe.air=.5;assert(!Links::mixCart(probe).gain[Links::Tyres]);
        probe.air=0;probe.pos.y=-.32;auto creek=Links::mixCart(probe);
        assert(!creek.gain[Links::Tyres]&&creek.gain[Links::Water]>0);
        probe.phase=Golf::Bail;probe.age=2;assert(Links::mixCart(probe).gain[Links::Motor]<.05*turf.gain[Links::Motor]);
        probe.phase=Golf::Done;for(double v:Links::mixCart(probe).gain)assert(v==0);
        auto setMode=[](const char *name){const char *all[]={"fort","shark","pyramid","volcano","elephant","keep","cousin","annex"};for(int k=0;k<8;k++)if(!strcmp(name,all[k]))return k;return -1;};
        auto shot=[&](int frame,bool clean=false){
            [SCNTransaction flush];auto pic=view.snapshot;pic.size=view.bounds.size;
            if(!clean){[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];}
            auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
            if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:[NSString stringWithFormat:@".build/golf%04d.jpg",frame] atomically:YES])abort();
        };
        // Stills for the change log: "look x y z  x y z ..." puts a lens at the first point, aimed at the second; heights are above the turf.
        if(argc>7&&!strcmp(argv[2],"look")){
            Links::fixedLens=true;
            for(int i=3,k=0;i+5<argc;i+=6,k++)@autoreleasepool{
                auto spot=[&](int j){V p{atof(argv[j]),0,atof(argv[j+2])};p.y=Golf::height(p)+atof(argv[j+1]);return p;};
                Links::fixedEye=spot(i);Links::fixedAt=spot(i+3);Links::sync();[SCNTransaction flush];(void)view.snapshot;shot(9000+k,true);
            }
            return 0;
        }
        (void)view.snapshot;shot(0);tap(g.buttonA);[view simulate:1.25];shot(1);
        [view simulate:1.76];assert(roundGolf.phase==Golf::Drive);
        if(argc>2&&!strcmp(argv[2],"pins")){
            constexpr int last=Golf::pinCount-1;
            V at=Golf::holes[last];at.y=Golf::height(at);
            roundGolf.flags=(1u<<last)-1;
            roundGolf.pos=at+V{.8,0,6};roundGolf.pos.y=Golf::height(roundGolf.pos);
            roundGolf.vel={0,0,-8};roundGolf.seat();
            Links::fixedEye=at+V{-6,2.6,4};Links::fixedAt=at+V{0,1.2,0};Links::fixedLens=true;
            pad.y=.7;int contact=-1;
            for(int i=0;i<140;i++){
                [view simulate:dt];
                if(i==1)shot(40000);
                if(contact<0&&roundGolf.pins()==Golf::pinCount)contact=i;
                if(contact>=0&&(i-contact==12||i-contact==30||i-contact==50))shot(40000+i-contact);
            }
            assert(contact>=0&&contact<90&&Links::pins[last].hidden&&roundGolf.score()==550*Golf::pinCount);
            printf("Final pin collected at tick %d, $%d\n",contact,roundGolf.score());return 0;
        }
        if(argc>2&&(!strcmp(argv[2],"long")||!strcmp(argv[2],"stress"))){
            bool stress=!strcmp(argv[2],"stress");
            V prev{};double jump=0,clearance=1e6;
            // dense: small frames every tenth of a second, on past the rollover, to look for anything crossing the lens.
            bool dense=argc>3&&!strcmp(argv[3],"dense");
            for(int i=0;i<5400&&(roundGolf.phase==Golf::Drive||(dense&&roundGolf.phase==Golf::Bail));i++)@autoreleasepool{
                pad.x=sin(stress?roundGolf.clock*.48:i*.0071);pad.y=stress?.67:.55;
                [view simulate:2*dt];
                auto q=Links::lens.position;V eye={q.x,q.y,q.z};
                if(i)jump=std::max(jump,(eye-prev).len());
                prev=eye;clearance=std::min(clearance,eye.y-Golf::height(eye));
                if(i%450==225)shot((stress?2000:10000)+i);
                if(dense&&i%(stress?6:20)==0)shot((stress?20000:30000)+i);
            }
            printf("Long golf: %d ticks, %.1f m, lens step max %.3f m, terrain clearance %.3f m\n",roundGolf.ticks,roundGolf.travel,jump,clearance);
            assert(clearance>1.55&&jump<1.);
            if(stress){assert(roundGolf.ejected);return 0;}
            // A route that ends pinned on the boundary would leave most of the course unchecked.
            assert(roundGolf.ticks==10800&&roundGolf.phase==Golf::Done&&clearance>1.55&&roundGolf.travel>300);
            assert(Booth::script.moment==Booth::Script::GolfTime);
            return 0;
        }
        // Close-ups for the change log: a fixed lens on one event, frames every three ticks.
        if(argc>2&&(!strcmp(argv[2],"keeper")||!strcmp(argv[2],"roll")||!strcmp(argv[2],"statue")||!strcmp(argv[2],"lady")||!strcmp(argv[2],"planter")||!strcmp(argv[2],"fence")||!strcmp(argv[2],"hut")||!strcmp(argv[2],"bridge")||!strcmp(argv[2],"brink")||setMode(argv[2])>=0)){
            const char *mode=argv[2];bool roll=!strcmp(mode,"roll"),statue=!strcmp(mode,"statue"),lady=!strcmp(mode,"lady"),bed=!strcmp(mode,"planter"),wire=!strcmp(mode,"fence"),hut=!strcmp(mode,"hut");const int set=setMode(mode);
            auto place=[&](V p,V v){roundGolf.pos=p;roundGolf.pos.y=Golf::height(p);roundGolf.vel=v;roundGolf.yaw=roundGolf.cam=0;roundGolf.seat();};
            V look;
            if(roll){V t=Golf::trees[2];place({t.x-1.7,0,t.z},{6,0,0});look=t+V{-1.2,1,0};Links::fixedEye=look+V{-1.5,2.2,8.5};}
            else if(statue){V t=Golf::statues[0];place({t.x,0,t.z+12},{0,0,-9});look=t+V{0,1.6,0};Links::fixedEye=t+V{8.5,3.2,3.5};}
            else if(lady){V t={Golf::posts[Golf::lady].x,0,Golf::posts[Golf::lady].z};place(t+V{-3,0,7.5},unit(V{3,0,-7.5})*7);roundGolf.yaw=roundGolf.cam=std::atan2(3,7.5);roundGolf.seat();look=t+V{0,1,-1.2};Links::fixedEye=t+V{-5.4,1.5,-3.6};}
            // Over the right-hand planter, into the wire by the windmill, into the far hut.
            else if(bed){V t=Golf::planters[1];place(t+V{-.35,0,5},{0,0,-6});look=t+V{0,.3,0};Links::fixedEye=t+V{4.6,1.1,-2.6};}
            else if(wire){V t={16,0,-Golf::fence};place(t+V{0,0,9},{0,0,-9});look=t+V{0,1,0};Links::fixedEye=t+V{5.6,1.5,3.4};}
            else if(hut){V t=Golf::huts[0];place(t+V{-.4,0,11},{0,0,-8});look=t+V{0,1.2,0};Links::fixedEye=t+V{-7.5,2.0,6};}
            // Over the planks from the tee side; off the side of them into the creek.
            else if(!strcmp(mode,"bridge")||!strcmp(mode,"brink")){
                const bool off=!strcmp(mode,"brink");V from=Golf::bridgeWorld({off?-.9:0,0,off?3.4:9}),to=Golf::bridgeWorld({off?2.2:0,0,off?-1.6:-9}),d=unit(to-from);
                place(from,d*(off?4.5:7));roundGolf.pos.y=Golf::ground(from);roundGolf.yaw=roundGolf.cam=std::atan2(d.x,-d.z);roundGolf.seat();
                look=Golf::bridgeWorld({off?1.:0,0,-.3});look.y=0;Links::fixedEye=Golf::bridgeWorld({7.2,0,off?4.2:3.4});Links::fixedEye.y=1.7;
            }
            else if(set>=0){
                const int k=set;auto &b=Golf::sets[k];V far=Golf::setWorld(k,{0,0,-(b.hz+(k==Golf::Keep?7:9))}),t=Golf::setBase(k),to=t-far;to.y=0;
                place(far,unit(to)*9);roundGolf.yaw=roundGolf.cam=std::atan2(to.x,-to.z);roundGolf.seat();
                look=t+V{0,1.2,0};Links::fixedEye=Golf::setWorld(k,{b.hx+9,0,-2})+V{0,3.4,0};Links::fixedEye.y-=t.y;
            }
            else{V t={Golf::posts[0].x,0,Golf::posts[0].z};place({0,0,t.z+15},{0,0,-8});look=t+V{0,1,-1.5};Links::fixedEye=t+V{5.2,1.4,-1.8};}
            look.y+=Golf::height(look)-look.y+1;Links::fixedEye.y+=Golf::height(Links::fixedEye);Links::fixedAt=look;Links::fixedLens=true;
            if(!roll)[g.buttonA setValue:1];else [g.buttonA setValue:0];[view poll:g];
            // "lady close": stays with her from the knock to the scolding, a frame every quarter of a second.
            const bool close=lady&&argc>3&&!strcmp(argv[3],"close");
            for(int i=0;i<(close?48:72);i++)@autoreleasepool{
                [view simulate:close?.25:3*dt];
                if(close){auto &w=roundGolf.people[Golf::lady];V at=w.body[0]*.5+w.body[1]*.5,f=facing(w);Links::fixedAt=at;Links::fixedEye=at+f*2.3+w.side*1.1+V{0,.7,0};
                    Links::fixedEye.y=std::max(Links::fixedEye.y,Golf::height(Links::fixedEye)+.3);[view simulate:dt];}
                [SCNTransaction flush];auto pic=view.snapshot;pic.size=view.bounds.size;
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.92}] writeToFile:[NSString stringWithFormat:@".build/golf-%s-%03d.jpg",mode,i] atomically:YES];
            }
            printf("Golf %s: staff %d statues %d (smashed %x) roll %.2f phase %d\n",mode,roundGolf.staff(),roundGolf.statuesBroken(),roundGolf.smashed,roundGolf.roll,int(roundGolf.phase));return 0;
        }
        [g.buttonA setValue:1];[view poll:g];
        bool video=argc>2&&!strcmp(argv[2],"video");
        int takes=life.takes,turn=Booth::script.turn;
        for(int i=0;i<=225;i++)@autoreleasepool{
            if(i==132)tap(g.rightShoulder);
            [view simulate:5*dt];
            if(video||i==52||i==88||i==112||i==131||i==137||i==149||i==163||i==224)shot(i+10);
            if(i==70||i==94||i==117)shot(900+i,true);
        }
        assert(roundGolf.age>3&&roundGolf.phase==Golf::Done&&life.takes==takes+1);
        [g.buttonA setValue:0];[view poll:g];auto paid=record();
        tap(g.rightTrigger);assert(Receipt::open);[view simulate:.5];shot(920);tap(g.rightTrigger);
        tap(g.buttonY);assert(replay);
        [view simulate:35];assert(!replay&&[paid isEqual:record()]);
        assert(Booth::script.turn==turn+1&&Booth::script.moment==Booth::Script::GolfBail);
        tap(g.buttonA);assert(roundGolf.phase==Golf::Ready);
        printf("Golf pad, settlement, replay and retry passed\n");return 0;
    }
    if(argc>1&&!strcmp(argv[1],"--lighting"))return lightingCheck(app,window,view,argc>2&&!strcmp(argv[2],"street"),argc>2&&!strcmp(argv[2],"face"));
    if(argc>1&&strcmp(argv[1],"--arena")==0){
        [view selectEvent:22];
        bool video=argc>2&&!strcmp(argv[2],"video");
        // rim: a rival is shoved over while the player balances on the edge. bail: the rider leaves near the edge.
        bool rimShot=argc>2&&!strcmp(argv[2],"rim"),jumpShot=argc>2&&!strcmp(argv[2],"bail");
        if(rimShot||jumpShot){
            matchCars.phase=Bumper::Driving;auto &c=matchCars.cars;
            c[0].p={9.5,0,1.8};c[0].yaw=matchCars.camYaw=M_PI_2;c[0].v={rimShot?15.:9.,0,0};
            c[1].p={rimShot?13.4:12.6,0,rimShot?1.8:1.5};c[1].yaw=0;c[2].p={-9,0,-9};c[3].p={-9,0,9};
            for(int i=0;i<=480;i++)@autoreleasepool{
                if(jumpShot&&i==20)matchCars.bail();
                if(i)matchCars.step(0,i<68?1:-1);
                if(i%(i<240?15:60))continue;
                syncArena();[SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;pic.size=view.bounds.size;
                [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.92}]writeToFile:[NSString stringWithFormat:@".build/%@%03d.jpg",rimShot?@"rim":@"drop",i] atomically:YES];
            }
            printf("rivals %d, player fell %d\n",matchCars.rivals(),matchCars.fell());return 0;
        }
        for(int i=0;i<=(video?1160:700);i++)@autoreleasepool{
            if(i==1)matchCars.phase=Bumper::Driving;
            if(i==130||i==510)matchCars.boost();
            if(video&&matchCars.phase>=Bumper::Exit)[view simulate:dt];
            else matchCars.step(video?(i<30?-.7:0):(i>175&&i<390?.48:0),i<240||i>390?1.:.35);
            if(i%(video?6:50)!=0)continue;
            if(!town)syncArena();
            [SCNTransaction flush];if(!video||!i)(void)view.snapshot;
            NSImage *pic=view.snapshot;pic.size=view.bounds.size;
            auto save=[&](NSString *file){
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:file atomically:YES])abort();
            };
            if(!video&&i==150)save(@".build/Riot.jpg");
            [pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
            if(video)save([NSString stringWithFormat:@".build/derby/%04d.jpg",i/6]);
            else save([NSString stringWithFormat:@".build/riot%d.jpg",i]);
        }
        return 0;
    }
    if(argc>1&&!strcmp(argv[1],"--acting"))return argc>2&&!strcmp(argv[2],"blood")?bloodCheck():actingCheck();
    if(argc>1&&!strcmp(argv[1],"--cutaway"))return cutawayCheck(view,argc>2?argv[2]:nullptr,argc>3?atof(argv[3]):0);
    if(argc>1&&!strcmp(argv[1],"--reaction")){
        assert(!saveEnabled);
        if(!FaceCam::prepare())return 1;
        bool profileView=argc>2&&!strcmp(argv[2],"profile");
        if(profileView){
            auto camera=FaceCam::lens;
            camera.camera.usesOrthographicProjection=YES;camera.camera.orthographicScale=.122;
            camera.position=xyz({.69,1.604,.42});[camera lookAt:xyz({0,1.598,.01})];
        }
        if(argc>2&&(!strcmp(argv[2],"front")||!strcmp(argv[2],"macro"))){
            auto camera=FaceCam::lens;
            camera.camera.usesOrthographicProjection=YES;camera.camera.orthographicScale=.1;
            camera.position=xyz({0,1.6,.8});[camera lookAt:xyz({0,1.6,0})];
            if(!strcmp(argv[2],"macro"))camera.camera.orthographicScale=.062;
        }
        [NSFileManager.defaultManager createDirectoryAtPath:@".build/f02" withIntermediateDirectories:YES attributes:nil error:nil];
        for(int who=0;who<4;who++){
            life.cast=who;wardrobe();FaceCam::lastClock=-1;
            for(int i=0;i<=144;i++)@autoreleasepool{
                double t=i/60.,stress=i<18?.05:i<48?.05+.44*(i-18)/30.:i<88?1.:.04;
                auto photo=FaceCam::image(stress,t,false,argc>3?atof(argv[3]):0);
                if(!photo)return 2;
                if(i==0||i==45||i==54||i==84||i==118||i==144||argc>2&&!strcmp(argv[2],"video")){
                    auto rep=[NSBitmapImageRep imageRepWithData:photo.TIFFRepresentation];
                    auto path=[NSString stringWithFormat:@".build/f02/%@%d-%03d.png",profileView?@"side-":@"",who,i];
                    if(![[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:path atomically:YES])return 3;
                }
            }
        }
        printf("%d frames, %.2f ms mean pose + snapshot\n",FaceCam::renders,FaceCam::renderMs/FaceCam::renders);
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--bruises")==0){
        assert(!saveEnabled);
        for(int who=0;who<4;who++){
            life.cast=who;wardrobe();
            for(int hurt:{0,40,80,-1}){
                if(hurt<0){
                    life.cash=10000;assert(life.buy(Career::Hospital));
                    assert(freshTow().startInjury==0);
                }else life.injury=hurt;
                auto img=FaceCam::image(.1,0,true,careerInjury());
                if(!img)return 2;
                auto rep=[NSBitmapImageRep imageRepWithData:img.TIFFRepresentation];
                auto path=[NSString stringWithFormat:@".build/bruise-%d-%d.png",who,hurt];
                if(![[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:path atomically:YES])return 1;
            }
        }
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--face")==0){
        // Scripted stress take for the live reaction window: idle, rope strain, impact, recovery.
        int who=argc>2?atoi(argv[2]):0;life.cast=who;wardrobe();
        // Landmark calibration for a scanned head: FACE_EYE / FACE_FRONT override its FaceMap.
        if(independent(who)){auto &m=ownBody[who].map;if(auto e=getenv("FACE_EYE"))m.eye=atof(e);if(auto e=getenv("FACE_FRONT"))m.front=atof(e);}
        auto stressAt=[](double t){
            if(t<1.2)return 0.;
            if(t<2.6)return (t-1.2)/1.4*.5;
            if(t<3.4)return 1.;
            return std::max(0.,1.-(t-3.4)*.9);
        };
        NSString *dir=[NSString stringWithFormat:@".build/face01/take%d",who];
        [NSFileManager.defaultManager createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
        double worstMs=0;FaceCam::renderMs=0;FaceCam::renders=0;
        for(int i=0;i<=600;i++)@autoreleasepool{
            double t=i/120.,before=FaceCam::renderMs;
            NSImage *img=FaceCam::image(stressAt(t),t,false);
            if(!img)return 2;
            if(i>10)worstMs=std::max(worstMs,FaceCam::renderMs-before);
            if(i%4==0){
                auto rep=[NSBitmapImageRep imageRepWithData:img.TIFFRepresentation];
                [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@"%@/%04d.png",dir,i/4] atomically:YES];
            }
            if(getenv("FACE_LOG")&&i%6==0)printf("t=%.2f s=%.2f tense=%.2f shock=%.2f squint=%.2f pain=%.2f blink=%.2f jaw=%.2f yaw=%.3f\n",t,stressAt(t),
                FaceCam::face.tense,FaceCam::face.shock,FaceCam::face.squint,FaceCam::face.pain,FaceCam::face.blink,FaceCam::face.jaw,FaceCam::face.yaw);
        }
        printf("face cam: %d renders, mean %.2f ms, worst %.2f ms (pose + snapshot)\n",FaceCam::renders,FaceCam::renderMs/FaceCam::renders,worstMs);
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--lineup")==0){
        // Front and side of each performer in the cart grip pose, for model and seam checks.
        auto studio=[SCNScene scene];auto stage=studio.rootNode;
        studio.background.contents=rgb(0x30343c);
        auto key=node(stage,nil,{-2,4,3},0);key.light=[SCNLight light];key.light.type=SCNLightTypeDirectional;key.light.intensity=1000;[key lookAt:xyz({0,1,0})];
        auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=520;
        auto lens=node(stage,nil,{},0);lens.camera=[SCNCamera camera];lens.camera.fieldOfView=24;
        auto r=[SCNRenderer rendererWithDevice:nil options:nil];r.scene=studio;r.pointOfView=lens;
        auto sheet=[[NSImage alloc]initWithSize:NSMakeSize(4*300,2*560)];
        for(int who=0;who<4;who++){
            life.cast=who;wardrobe();
            auto subject=node(stage,nil,{},0);
            Game pose;pose.stature=life.performer().stature();pose.seat();animateRunner(pose,subject,fabric);
            for(int view=0;view<2;view++){
                F3 target=simd_make_float3(point(pose.body[0]))+F3{0,.06f,0};
                lens.simdPosition=target+(view?F3{3.9f,.35f,0}:F3{0,.35f,-3.9f});
                [lens lookAt:xyz({target.x,target.y,target.z})];
                auto shot=[r snapshotAtTime:0 withSize:CGSizeMake(300,560) antialiasingMode:SCNAntialiasingModeMultisampling4X];
                [sheet lockFocus];[shot drawInRect:NSMakeRect(who*300,(1-view)*560,300,560)];[sheet unlockFocus];
            }
            [subject removeFromParentNode];
        }
        auto bitmap=[NSBitmapImageRep imageRepWithData:sheet.TIFFRepresentation];
        return [[bitmap representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}]writeToFile:@".build/body01/lineup.jpg" atomically:YES]?0:1;
    }
    if(argc>1&&strcmp(argv[1],"--hires")==0){
        // Generated hires for one save seed, front view with the hire sheet under each.
        int first=argc>2?atoi(argv[2]):4;uint32_t seed=argc>3?uint32_t(strtoul(argv[3],nullptr,10)):0xC1A1D;
        auto studio=[SCNScene scene];auto stage=studio.rootNode;
        studio.background.contents=rgb(0x30343c);
        auto key=node(stage,nil,{-2,4,-3},0);key.light=[SCNLight light];key.light.type=SCNLightTypeDirectional;key.light.intensity=1000;[key lookAt:xyz({0,1,1.2})];
        auto fill=node(stage,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;fill.light.intensity=520;
        auto lens=node(stage,nil,{},0);lens.camera=[SCNCamera camera];lens.camera.fieldOfView=24;
        auto r=[SCNRenderer rendererWithDevice:nil options:nil];r.scene=studio;r.pointOfView=lens;
        constexpr int across=4,rows=2,w=300,h=560,label=92;
        auto sheet=[[NSImage alloc]initWithSize:NSMakeSize(across*w,rows*(h+label))];
        [sheet lockFocus];[NSColor.blackColor setFill];NSRectFill(NSMakeRect(0,0,across*w,rows*(h+label)));[sheet unlockFocus];
        life.salt=seed;
        for(int k=0;k<across*rows;k++){
            life.cast=first+k;wardrobe();
            auto subject=node(stage,nil,{},0);
            Game pose;pose.stature=life.performer().stature();pose.seat();animateRunner(pose,subject,fabric);
            // One fixed camera for everyone, so differences in height are real.
            F3 target={0,1.0f,1.2f};
            lens.simdPosition=target+F3{0,.2f,-5.1f};
            [lens lookAt:xyz({target.x,target.y,target.z})];
            auto shot=[r snapshotAtTime:0 withSize:CGSizeMake(w,h) antialiasingMode:SCNAntialiasingModeMultisampling4X];
            double x=(k%across)*w,y=(rows-1-k/across)*(h+label);
            auto p=life.performer();
            NSDictionary *big=@{NSFontAttributeName:[NSFont boldSystemFontOfSize:19],NSForegroundColorAttributeName:NSColor.whiteColor};
            NSDictionary *small=@{NSFontAttributeName:[NSFont systemFontOfSize:13],NSForegroundColorAttributeName:[NSColor colorWithWhite:.85 alpha:1]};
            NSString *a=[NSString stringWithFormat:@"age %d  %.0f cm  %.0f kg  %@",p.age,p.height*100,p.mass,@[@"runner",@"hiker",@"boxer",@"fisher"][p.base]];
            NSString *b=[NSString stringWithFormat:@"grit %d  bal %d  nerve %d  heal %d  care x%.2f",
                Claims::Performer::rating(p.toughness),Claims::Performer::rating(p.balance),Claims::Performer::rating(p.nerve),Claims::Performer::rating(p.recovery/1.3),p.care];
            [sheet lockFocus];
            [shot drawInRect:NSMakeRect(x,y+label,w,h)];
            [talent() drawAtPoint:NSMakePoint(x+12,y+62) withAttributes:big];
            [a drawAtPoint:NSMakePoint(x+12,y+38) withAttributes:small];
            [b drawAtPoint:NSMakePoint(x+12,y+16) withAttributes:small];
            [sheet unlockFocus];
            [subject removeFromParentNode];
        }
        [NSFileManager.defaultManager createDirectoryAtPath:@".build/cast01" withIntermediateDirectories:YES attributes:nil error:nil];
        auto bitmap=[NSBitmapImageRep imageRepWithData:sheet.TIFFRepresentation];
        return [[bitmap representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}]writeToFile:[NSString stringWithFormat:@".build/cast01/hires%d.jpg",first] atomically:YES]?0:1;
    }
    if(argc>1&&strcmp(argv[1],"--portrait")==0){
        if(argc>2){life.cast=atoi(argv[2]);wardrobe();}
        auto studio=[SCNScene scene];auto stage=studio.rootNode;
        studio.background.contents=NSColor.clearColor;
        auto subject=node(stage,nil,{},0);
        Game poseGame;poseGame.phase=Game::Fall;
        poseGame.body[1]={0,1.32,1.26};poseGame.body[2]={0,1.58,1.28};
        int emotion=argc>3?std::clamp(atoi(argv[3]),0,2):0;
        poseGame.body[2].z+=emotion*.026;
        animateRunner(poseGame,subject,fabric,nullptr,emotion*.50f);
        auto light=node(stage,nil,{-1,3,0},0);light.light=[SCNLight light];
        light.light.type=SCNLightTypeDirectional;light.light.intensity=1050;
        [light lookAt:xyz({0,1.5,1.26})];
        auto bounce=node(stage,nil,{},0);bounce.light=[SCNLight light];bounce.light.type=SCNLightTypeAmbient;bounce.light.intensity=650;
        auto lens=node(stage,nil,{-.13,1.53,.34},0);lens.camera=[SCNCamera camera];lens.camera.zNear=.03;lens.camera.fieldOfView=37;
        [lens lookAt:xyz({0,1.49,1.26})];
        auto r=[SCNRenderer rendererWithDevice:nil options:nil];r.scene=studio;r.pointOfView=lens;
        auto shot=[r snapshotAtTime:0 withSize:CGSizeMake(400,400) antialiasingMode:SCNAntialiasingModeMultisampling4X];
        auto bitmap=[NSBitmapImageRep imageRepWithData:shot.TIFFRepresentation];
        return [[bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/%@%@.png",@[@"Max",@"Kit",@"Sam",@"Vic"][look],@[@"",@"Tense",@"Shock"][emotion]] atomically:YES]?0:1;
    }
    if(argc>1&&strcmp(argv[1],"--pad-test")==0){
        for(int i=0;i<Booth::Count;i++)assert(Booth::clip(Booth::Cue(i)).duration>.4);
        assert(!saveEnabled);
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
        tap(g.buttonMenu);assert(Booth::paused);
        tap(g.buttonX);assert(!Booth::level);
        tap(g.buttonX);tap(g.buttonX);assert(Booth::level==2);
        tap(g.buttonMenu);assert(!Booth::paused);
        [g.leftTrigger setValue:.85];[view poll:g];assert(pad.brake);
        [g.leftTrigger setValue:0];[view poll:g];
        tap(g.buttonA);assert(game.phase==Game::Fall);
        tap(g.buttonX);assert(game.phase==Game::Ready);
        // Run up, hop on with Y, coast, and stop with the trigger; then the same on keyboard W.
        tap(g.buttonA);tap(g.buttonY);assert(!game.mounted);
        for(int i=0;i<200;i++)match.step(game,0,false);
        tap(g.buttonY);assert(game.mounted&&!replay);
        for(int i=0;i<100;i++)match.step(game,0,false);
        [g.leftTrigger setValue:.85];[view poll:g];
        for(int i=0;i<600&&game.phase==Game::Drive;i++)match.step(game,0,pad.brake);
        [g.leftTrigger setValue:0];[view poll:g];assert(game.stopped);
        // Brake on foot: letting go early carries on pushing, holding it settles the take.
        [view action:15];tap(g.buttonA);for(int i=0;i<200;i++)match.step(game,0,false);
        [g.leftTrigger setValue:.85];[view poll:g];
        for(int i=0;i<150;i++)match.step(game,0,pad.brake);
        assert(game.phase==Game::Drive&&game.rest>0);
        [g.leftTrigger setValue:0];[view poll:g];for(int i=0;i<60;i++)match.step(game,0,pad.brake);
        assert(game.phase==Game::Drive&&game.vel.len()>1&&!game.stopped);
        [g.leftTrigger setValue:.85];[view poll:g];
        for(int i=0;i<600&&game.phase==Game::Drive;i++)match.step(game,0,pad.brake);
        [g.leftTrigger setValue:0];[view poll:g];assert(game.stopped&&!game.mounted);
        [view action:15];[view action:49];for(int i=0;i<200;i++)match.step(game,0,false);
        [view action:13];assert(game.mounted);[view releaseKey:13];
        [view action:15];assert(game.phase==Game::Ready&&!game.mounted);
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
        tap(g.buttonMenu);assert(Booth::paused);
        [g.buttonA setValue:0];[view poll:g];assert(hill.state==Canyon::Charging);
        tap(g.buttonMenu);assert(!Booth::paused&&hill.state==Canyon::Ready);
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
        tap(g.leftTrigger);assert(helmet);tap(g.leftTrigger);assert(!helmet);
        tap(g.buttonA);tap(g.buttonA);assert(tow.velocity.y>0);
        tap(g.rightShoulder);assert(tow.phase==Tow::Spill&&tow.released);
        while(tow.phase!=Tow::Done)streetTape.step(tow,0);
        tap(g.buttonY);assert(replay);tap(g.buttonY);assert(!replay);
        tap(g.buttonX);assert(tow.phase==Tow::Ready);
        tap(g.buttonB);assert(menu);
        [g.dpad setValueForXAxis:1 yAxis:0];[view poll:g];
        [g.dpad setValueForXAxis:0 yAxis:0];[view poll:g];
        tap(g.buttonA);assert(bumper&&matchCars.phase==Bumper::Ready);
        tap(g.buttonA);tap(g.buttonX);assert(matchCars.cars[0].cooldown>0);
        tap(g.rightShoulder);assert(matchCars.bailed);
        life.cash=10000;
        for(int j=0;j<900&&matchCars.phase!=Bumper::Done;j++)[view simulate:dt];
        assert(matchCars.phase==Bumper::Done);
        auto balance=life.cash;tap(g.buttonY);assert(replay);
        for(int j=0;j<900&&replay;j++)[view simulate:2*dt];
        assert(!replay&&life.cash==balance);
        life=Career{};life.cash=15200;life.roofFall(0,0,0);auto stored=record();
        life=Career{};loadLife(stored);assert(life.coma&&life.cost()==15000);blackout=3;tap(g.buttonA);
        assert(town&&life.cast==0&&!life.injury&&life.cash==200&&life.rescues==1);
        life=Career{};life.cash=900000;life.hype=400;life.roofFall(0,0,99);stored=record();
        life=Career{};loadLife(stored);assert(life.coma&&!life.rescueOk&&life.forcedRestart);
        double fans=life.hype;blackout=FinalTake::reveal()+1;tap(g.rightTrigger);
        assert(Receipt::open);[view simulate:6];assert(life.unconscious()&&Receipt::progress==1);
        tap(g.buttonB);assert(!Receipt::open);tap(g.buttonA);assert(!Receipt::progress);
        assert(town&&life.cast==1&&!life.cash&&std::abs(life.hype-fans*.15)<1e-9);
        tap(g.buttonB);[view selectEvent:22];
        life=Career{};life.car=true;matchCars.phase=Bumper::Driving;
        matchCars.cars[0].p.x=Bumper::edge+.1;
        for(int i=0;i<900&&matchCars.phase!=Bumper::Done;i++)[view simulate:dt];
        assert(matchCars.fell()&&life.forcedRestart);
        stored=record();life=Career{};loadLife(stored);
        for(int i=0;i<1300&&!town;i++)[view simulate:dt];
        assert(town&&!life.car&&!life.cash&&!life.injury&&life.cast==1);
        puts("Native GameController snapshot test passed");
        return 0;
    }
    if(argc>1&&(!strcmp(argv[1],"--homes")||!strcmp(argv[1],"--district")||!strcmp(argv[1],"--economy"))){
        assert(!saveEnabled);
        auto shot=[&](NSString *name){
            [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
            pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
            auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
            NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.93}];
            if(![jpg writeToFile:[NSString stringWithFormat:@".build/%@.jpg",name] atomically:YES])abort();
        };
        if(argc>2&&(!strcmp(argv[2],"walk")||!strcmp(argv[2],"run"))){
            // --homes walk [cast] | --district run [cast]: start, turn, stop and stand, 24 fps, from a lens that keeps its distance.
            bool home=!strcmp(argv[1],"--homes");Booth::level=0;motion.enabled=true;padUI=true;
            life=Career{};life.cast=argc>3?atoi(argv[3]):0;life.salt=721;life.home=home;wardrobe();
            [view enterTown];district=District{};notice=nil;
            if(home)district.enter(true);else district.distance=62;
            auto controller=[GCController controllerWithExtendedGamepad];auto g=controller.extendedGamepad;
            struct Leg {double x,y,seconds;};
            const std::vector<Leg> legs=home?std::vector<Leg>{{0,0,.5},{0,1,1.3},{1,0,1.2},{0,-1,1.},{-1,0,1.},{0,0,2.}}
                                            :std::vector<Leg>{{0,0,.5},{0,1,2.6},{.7,.7,.8},{0,1,.8},{0,0,2.}};
            int frame=0;
            for(auto &leg:legs){
                [g.leftThumbstick setValueForXAxis:leg.x yAxis:leg.y];[view poll:g];
                for(int i=0;i<leg.seconds*24;i++)@autoreleasepool{
                    [view simulate:1./24];syncTown();
                    V at=home?roomOrigin()+V{district.roomX,0,district.roomZ}:V{district.x,0,-district.distance};
                    [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                    localCamera.position=xyz(home?at+V{-1.9,1.35,2.9}:at+V{-3.4,1.25,-1.6});localCamera.camera.fieldOfView=home?38:36;
                    [localCamera lookAt:xyz(at+V{0,.88,0}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                    [SCNTransaction commit];[SCNTransaction flush];
                    if(!frame)(void)view.snapshot;
                    auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
                    NSString *file=[NSString stringWithFormat:@".build/%s-%03d.jpg",argv[2],frame++];
                    if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.92}]writeToFile:file atomically:YES])return 1;
                }
            }
            printf("%s: %d frames\n",argv[2],frame);return 0;
        }
        if(argc>2&&!strcmp(argv[2],"hours")){
            // --district hours [hour ...]: the street, both homes and the terrace from fixed lenses, round the clock.
            Booth::level=0;motion.enabled=false;padUI=false;
            std::vector<int> hours;for(int i=3;i<argc;i++)hours.push_back(atoi(argv[i])%24);
            if(hours.empty())hours={9,17,18,19,1,7};
            for(int hour:hours){
                auto stage=[&](bool villa,double at){
                    life=Career{};life.cash=310000;life.injury=42;life.salt=721;life.car=true;life.home=villa;life.lease=villa?0:6;
                    life.plan.clock=24+(hour+17)%24;life.plan.book(life.salt,1);
                    [view enterTown];district.distance=at;notice=nil;
                };
                auto save=[&](const char *what){syncTown();assert(life.plan.hour()==hour);shot([NSString stringWithFormat:@"hour-%02d-%s",hour,what]);
                    std::vector<double> cost;
                    for(int i=0;i<40;i++)@autoreleasepool{double from=CACurrentMediaTime();(void)view.snapshot;cost.push_back(CACurrentMediaTime()-from);}
                    std::sort(cost.begin(),cost.end());printf("%02d:00 %-10s %5.1f ms a snapshot, read-back included\n",hour,what,cost[20]*1000);};
                stage(false,14);district.x=-4;save("ward");
                stage(false,62);district.x=3.2;save("street");
                stage(false,100);district.driving=true;save("drive");
                stage(false,86);district.enter(false);save("flat");district.roomX=1.7;district.lightOn=true;save("flat-lamp");
                stage(true,122);district.enter(true);save("villa");
                district.roomX=-1;district.lightOn=true;save("villa-lamp");
                district.lightOn=false;district.roomZ=District::rail+.34;district.lean=1;save("terrace");
            }
            auto dome=[NSBitmapImageRep imageRepWithData:nightCity().TIFFRepresentation];
            [[dome representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.93}] writeToFile:@".build/hour-sky.jpg" atomically:YES];
            printf("Hours: %d pictures\n",int(hours.size())*8);return 0;
        }
        if(argc>2&&!strcmp(argv[2],"crowd")){
            // --district crowd [hour ...]: everybody on the street from the player's lens and from close by, a run at one of them,
            // the cost of a frame with and without them, and when the phone rings.
            Booth::level=0;motion.enabled=false;padUI=false;
            std::vector<int> hours;for(int i=3;i<argc;i++)hours.push_back(atoi(argv[i])%24);if(hours.empty())hours={12,1};
            for(int hour:hours){
                life=Career{};life.cash=9000;life.salt=721;life.plan.clock=24+(hour+17)%24;life.plan.book(life.salt,1);
                [view enterTown];notice=nil;passers=Passers{};bool night=darkness()>=.5;
                auto pass=[&](double seconds,double x=0,double y=0){for(int i=0;i<seconds*120;i++){district.step(x,y,dt);passers.step(district,night);if(i%4==0)syncTown();}syncTown();};
                auto near=[&](int who,double turn,double far,NSString *name){
                    auto &w=passers.people[who];V f=Passers::facing(w.yaw+turn);[SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                    localCamera.position=xyz(w.p+f*far+V{0,1.45,0});localCamera.camera.fieldOfView=36;[localCamera lookAt:xyz(w.p+V{0,.95,0}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];[SCNTransaction commit];view.hud.alphaValue=0;[SCNTransaction flush];(void)view.snapshot;
                    auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];[[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.93}]writeToFile:[NSString stringWithFormat:@".build/%@.jpg",name] atomically:YES];view.hud.alphaValue=1;
                };
                for(int who=0;who<Passers::crowd;who++)if(Passers::beats[who].night==night){
                    auto &w=passers.people[who];district.x=w.p.x*.45;district.distance=std::clamp(-w.p.z-5.,0.,150.);pass(1.2);
                    shot([NSString stringWithFormat:@"crowd-%02d-%d",hour,who]);near(who,.7,2.7,[NSString stringWithFormat:@"crowd-%02d-%d-near",hour,who]);
                }
                int who=night?6:0;auto &w=passers.people[who];district.x=w.p.x*.6;district.distance=std::clamp(-w.p.z-3.6,0.,150.);int dodged=0;
                for(int i=0;i<240&&dodged<45;i++){V go=unit(V{w.p.x-district.x,0,w.p.z+district.distance});district.step(go.x,-go.z,dt);passers.step(district,night);dodged+=w.state==Passers::Person::Dodge;if(i%2==0)syncTown();if(dodged==30)near(who,.9,3.2,[NSString stringWithFormat:@"crowd-%02d-dodge",hour]);}
                assert(dodged);
                double cost[2]={};for(int k=0;k<240;k++)@autoreleasepool{bool with=k%2;passers.step(district,night);if(!with)for(auto &b:strollers)b.hidden=YES;
                    double from=CACurrentMediaTime();if(with)syncPassers(district,district.x<0?V{-4,3,-district.distance+6}:V{4,3,-district.distance+6},darkness());cost[with]+=CACurrentMediaTime()-from;}
                printf("%02d:00 %d people out, %.2f ms a frame to pose them\n",hour,Passers::crowd/2,(cost[1]-cost[0])/120*1000);
                // The whole street at a run, through the lens the game uses, posing everybody and then only those in shot.
                std::vector<double> frames[2];int bodies[2]={},looked=0,most=0;
                for(int round=0;round<2;round++)for(int only:{0,1})@autoreleasepool{
                    poseEverybody=!only;passersPosed=0;[view enterTown];notice=nil;passers=Passers{};district.x=2.5;district.distance=14;syncTown();
                    for(int k=0;k<1200;k++)@autoreleasepool{
                        for(int j=0;j<2;j++){district.step(0,1,dt);passers.step(district,night);}
                        syncTown();frames[only].push_back(passersSpent);
                        if(only&&!round&&k%60==30){
                            // Bring back whoever was left out, on this very frame: nothing may show. Under 6 levels is the edge of the shadow map stirring.
                            auto grab=[&]{[SCNTransaction flush];(void)view.snapshot;return [NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];};
                            auto without=grab();int back=0;[SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                            for(int i=0;i<Passers::crowd;i++)if(Passers::beats[i].night==night&&strollers[i].hidden&&strollers[i].geometry){strollers[i].position=xyz(passers.people[i].p);strollers[i].hidden=NO;back++;}
                            [SCNTransaction commit];auto with=grab();
                            int apart=0;for(NSInteger i=0;i<with.bytesPerRow*with.pixelsHigh;i++)apart=std::max(apart,std::abs(int(with.bitmapData[i])-int(without.bitmapData[i])));
                            // A rare full-white jump has been seen under load. Keep both pictures and say whether a second look agrees.
                            if(back&&apart>6){
                                auto twice=grab();int still=0;for(NSInteger i=0;i<with.bytesPerRow*with.pixelsHigh;i++)still=std::max(still,std::abs(int(with.bitmapData[i])-int(twice.bitmapData[i])));
                                printf("%02d:00 beat %d: %d levels apart, the same view again %d\n",hour,k,apart,still);
                                [[without representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/odd-%02d-%d-without.png",hour,k] atomically:YES];
                                [[with representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/odd-%02d-%d-with.png",hour,k] atomically:YES];
                            }
                            if(back){most=std::max(most,apart);looked++;}
                        }
                    }
                    bodies[only]+=passersPosed;
                }
                poseEverybody=false;printf("%02d:00 left out, then put back: %d frames, largest change %d of 255\n",hour,looked,most);assert(looked>4&&most<=6);
                for(int only:{0,1}){auto &f=frames[only];double sum=0;for(double x:f)sum+=x;std::sort(f.begin(),f.end());
                    printf("%02d:00 run, %-9s %.3f ms a frame, p95 %.3f, %.2f bodies\n",hour,only?"in shot":"everybody",sum/f.size(),f[f.size()*95/100],double(bodies[only])/f.size());}
            }
            // The phone: once per booking, once more when it is lost, never for news already heard.
            life=Career{};life.salt=721;life.plan.book(life.salt,1,true);Booth::rung=-1;
            for(int what=0;what<Schedule::events;what++){
                life.plan.event=what;Booth::rung=-1;[view enterTown];assert(notice&&detail()&&Booth::waiting==Claims::Commentary::call(what));
                [view.hud display];if(what==0)shot(@"crowd-call");[view enterTown];assert(!notice&&Booth::waiting<0);
            }
            for(int k=0;k<3;k++){
                life.plan.pass(24*(k+1),Schedule::Slept,life.salt,1);assert(life.plan.miss.event>=0);
                [view enterTown];assert(notice&&Booth::waiting==Claims::Commentary::call(Claims::Commentary::Moved+k));[view enterTown];assert(!notice);
            }
            puts("Crowd passed");return 0;
        }
        if(!strcmp(argv[1],"--homes")){
            Booth::level=0;
            auto controller=[GCController controllerWithExtendedGamepad];auto g=controller.extendedGamepad;
            [view poll:g];
            auto tap=[&](GCControllerButtonInput *key){[key setValue:1];[view poll:g];[key setValue:0];[view poll:g];};
            [view enterTown];
            if(argc>2&&!strcmp(argv[2],"sound")){HomeCheck::sound();return 0;}
            if(argc>2&&!strcmp(argv[2],"clip"))return HomeCheck::run(argc>3?atoi(argv[3]):0,argc>4?atoi(argv[4]):1);
            if(argc>2&&!strcmp(argv[2],"grip")){
                // Hands on the railing from close by, and from the lounge with the glass in view.
                motion.enabled=true;padUI=true;
                life=Career{};life.cast=argc>3?atoi(argv[3]):0;life.salt=721;life.home=true;wardrobe();
                district=District{};district.enter(true);notice=nil;
                district.roomX=-1;district.roomZ=District::rail+.34;district.lean=1;syncTown();shot(@"grip-glass");
                localCamera.camera.zNear=.05;
                for(int k=0;k<3;k++){
                    localCamera.position=xyz(roomOrigin()+(k==0?V{-2.35,1.62,-6.05}:k==1?V{-1.75,1.42,-7.75}:V{-.35,.80,-7.65}));
                    [localCamera lookAt:xyz(roomOrigin()+(k==2?V{-.72,1.07,-6.76}:V{-1.24,1.09,-6.74})) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                    localCamera.camera.fieldOfView=26;shot([NSString stringWithFormat:@"grip-%d",k]);
                }
                // Hands on their way, then the seat from beside the pouf. syncTown() moves the lens, so place it afterwards.
                auto close=[&](V from,V to,double fov,NSString *name){
                    syncTown();localCamera.position=xyz(roomOrigin()+from);localCamera.camera.fieldOfView=fov;
                    [localCamera lookAt:xyz(roomOrigin()+to) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];shot(name);
                };
                for(int i:{0,20,35,50,65,100}){district.lean=i/100.;close({-2.55,1.62,-7.25},{-1.0,1.08,-6.6},40,[NSString stringWithFormat:@"reach-%03d",i]);}
                district.enter(true);district.roomX=-.9;district.roomZ=1.2;district.seated=true;
                for(int i:{30,50,70,80,90,100}){district.seat=i/100.;close({.75,.75,3.4},{-1.4,.52,2.3},36,[NSString stringWithFormat:@"perch-%03d",i]);}
                return 0;
            }
            if(argc>2&&!strcmp(argv[2],"soles")){
                // --homes soles [cast]: shoes and trouser legs from the floor, on the pouf, on the edge of the bed, on bare boards and across a rug's edge.
                motion.enabled=true;padUI=true;const int who=argc>3?atoi(argv[3]):0;
                auto close=[&](V from,V to,double fov,NSString *name){
                    syncTown();localCamera.camera.zNear=.05;localCamera.position=xyz(roomOrigin()+from);localCamera.camera.fieldOfView=fov;
                    [localCamera lookAt:xyz(roomOrigin()+to) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                    [SCNTransaction flush];(void)view.snapshot;auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];   // no captions over the shoes
                    if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.95}]writeToFile:[NSString stringWithFormat:@".build/%@.jpg",name] atomically:YES])abort();
                };
                for(int home:{1,0}){
                    life=Career{};life.cast=who;life.salt=721;life.home=home;life.lease=6;life.injury=42;wardrobe();district=District{};district.enter(home);notice=nil;
                    if(home){
                        district.roomX=-.9;district.roomZ=1.2;district.seated=true;
                        for(int i:{40,85,100}){district.seat=i/100.;close({-.55,.42,3.75},{-1.62,.13,2.62},24,[NSString stringWithFormat:@"soles-pouf-%d",i]);}
                        close({-3.1,.30,3.05},{-1.62,.13,2.62},22,@"soles-side");
                    }else{
                        district.roomX=-1;district.roomZ=.2;const bool down=district.lieDown(life.performer().stature());assert(down);
                        for(int i=0;i<900&&district.nap<=0;i++)district.step(0,0,dt);
                        for(int i:{2,20,29}){district.nap=i/100.;close({-.30,.34,.35},{-1.33,.12,district.bedZ()},24,[NSString stringWithFormat:@"soles-bed-%d",i]);}
                        district=District{};district.enter(false);district.roomX=1.75;district.roomZ=.4;
                        close({.55,.30,1.35},{1.75,.12,.4},24,@"soles-boards");
                        district.roomX=1.24;close({.25,.30,1.55},{1.24,.12,.4},24,@"soles-edge");
                    }
                }
                return 0;
            }
            if(argc>2&&!strcmp(argv[2],"terrace")){
                // Walk out through the open bay with real input, along the deck, to the railing and back.
                motion.enabled=true;padUI=true;
                life=Career{};life.cast=argc>3?atoi(argv[3]):0;life.salt=721;life.injury=42;life.cash=90000;life.home=true;wardrobe();
                district=District{};district.enter(true);notice=nil;syncTown();auto before=record();
                auto stick=[&](double x,double y,double seconds){
                    [g.leftThumbstick setValueForXAxis:x yAxis:y];[view poll:g];
                    if(x||y)seconds*=2.45/District::pace;   // legs were timed at the old walking pace
                    for(int i=0;i<seconds*120;i++)[view simulate:dt*1.001];
                };
                district.roomX=-.9;stick(0,1,1.9);assert(district.roomZ<-3.05&&!district.outside());shot(@"deck-door");
                stick(0,1,.5);assert(district.outside());shot(@"deck-out");
                stick(0,1,1.4);stick(0,0,1.2);assert(district.atRail()&&district.lean==1&&!district.atBed()&&!district.atLight());shot(@"deck-rail");
                tap(g.buttonA);tap(g.buttonX);assert(district.outside()&&district.errand==District::Idle&&!district.seat);
                stick(1,0,2);shot(@"deck-right");stick(-1,0,3);shot(@"deck-left");
                stick(1,.0,.75);stick(0,-1,2.6);assert(!district.outside()&&district.roomZ>-2);stick(0,0,.3);shot(@"deck-back");
                assert([before isEqual:record()]);puts("Terrace walk passed");return 0;
            }
            if(argc>2&&(!strcmp(argv[2],"bodies")||!strcmp(argv[2],"video"))){
                // Real skinned contact with the bedding and the pouf for every body, or a 24 Hz film.
                bool film=!strcmp(argv[2],"video");int frame=0;
                motion.enabled=film;padUI=true;
                std::vector<int> casts={0,1,2,3};
                if(!film){
                    int low=4,tall=4,wide=4;
                    for(int i=4;i<64;i++){
                        auto a=Claims::Performer::make(i,721);
                        if(a.height<Claims::Performer::make(low,721).height)low=i;
                        if(a.height>Claims::Performer::make(tall,721).height)tall=i;
                        if(a.girth>Claims::Performer::make(wide,721).girth)wide=i;
                    }
                    for(int i:{low,tall,wide})casts.push_back(i);
                }else casts={0};
                for(int cast:casts)for(int lot:{Career::Flats,Career::Villa}){
                    life=Career{};life.cast=cast;life.salt=721;life.injury=42;life.cash=90000;life.lease=6;life.home=lot==Career::Villa;wardrobe();
                    notice=nil;restFade=0;
                    auto who=life.performer();
                    district=District{};district.enter(life.home);
                    district.roomX=life.home?2:-1;district.roomZ=.2;syncTown();
                    if(film){
                        auto roll=[&](double seconds){for(int i=0;i<seconds*24;i++){[view simulate:1./24];shot([NSString stringWithFormat:@"home-%04d",frame++]);}};
                        roll(.5);townAction(49);roll(6.6);townAction(49);roll(3.1);
                        if(!life.home){district.roomX=1.6;district.roomZ=.4;townAction(15);roll(10);townAction(15);roll(1.6);}
                        continue;
                    }
                    townAction(49);auto &bed=beds[int(life.home)];
                    assert(district.nap==1);notice=nil;
                    printf("%-14s %3.0f cm %3.0f kg  bed %d: sinks %.1f cm, touching %.2f m2, pillow %.1f cm",talent().UTF8String,who.height*100,who.mass,lot,bed.depth*100,bed.area,bed.headDepth*100);
                    shot([NSString stringWithFormat:@"body-%d-%d",cast,lot]);
                    bool held=bed.depth>.02&&bed.depth<.105&&bed.area>.12&&bed.headDepth>.01&&bed.headDepth<.21;
                    // Every pose on the way: how deep the skin presses into the quilt.
                    double worst=0,spent=0;
                    for(int i=1;i<50;i++){auto t0=std::chrono::steady_clock::now();district.nap=i/50.;syncTown();
                        spent+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();worst=std::max(worst,bed.depth);
                        if((i==10||i==16||i==21||i==26||i==30||i==36||i==42)&&(cast==0||cast==57))shot([NSString stringWithFormat:@"step-%d-%d-%02d",cast,lot,i]);}
                    printf(", worst on the way %.1f cm, %.1f ms a step",worst*100,spent/49);
                    townAction(49);
                    if(life.home){
                        district.roomX=-.9;district.roomZ=1.2;district.seated=true;district.seat=1;syncTown();
                        auto source=[resident.geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
                        auto bytes=(const char*)source.data.bytes+source.dataOffset;
                        double seat=9,sole=9;
                        for(NSInteger i=0;i<source.vectorCount;i++){
                            float v[3];memcpy(v,bytes+i*source.dataStride,12);
                            if(v[2]>.36&&v[2]<.60&&std::abs(v[0])<.2)seat=std::min(seat,double(v[1]));
                            if(v[2]<.15)sole=std::min(sole,double(v[1]));
                        }
                        printf(", pouf %+.1f cm, soles %+.1f cm",(seat+resident.position.y-.461)*100,(sole+resident.position.y-.0255)*100);
                        shot([NSString stringWithFormat:@"pouf-%d",cast]);
                        if(cast==0||cast==2)for(int i:{0,12,18,21,24}){
                            district.seat=i/24.;syncTown();
                            localCamera.position=xyz(roomOrigin()+V{-3.9,.72,3.35});
                            [localCamera lookAt:xyz(roomOrigin()+V{-1.75,.62,2.14}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                            shot([NSString stringWithFormat:@"sit-%d-%02d",cast,i]);
                        }
                    }
                    puts("");assert(held&&worst<.115);
                }
                return 0;
            }
            for(int lot:{Career::Flats,Career::Villa}){
                life=Career{};life.cash=310000;life.injury=42;life.salt=721;life.plan.book(life.salt,1,true);
                district=District{};district.distance=Career::blocks[lot];syncTown();
                townAction(49);townAction(49);assert(life.owned(Career::Place(lot)));
                padUI=true;notice=nil;syncTown();shot(lot==Career::Flats?@"flat-door":@"villa-door");
                tap(g.buttonA);assert(district.indoors&&!district.driving);
                shot(lot==Career::Flats?@"flat-inside":@"villa-inside");
                double side=life.home?1:-1;
                [g.leftThumbstick setValueForXAxis:-side yAxis:life.home?0:.33];[view poll:g];[view simulate:.8*2.45/District::pace];
                assert(district.atLight()&&!district.atBed());auto before=record();
                tap(g.buttonA);assert(district.lightOn&&[before isEqual:record()]);
                shot(life.home?@"villa-light":@"flat-light");
                [g.leftThumbstick setValueForXAxis:0 yAxis:0];[view poll:g];[view simulate:.25];
                if(life.home){
                    tap(g.buttonX);[view simulate:District::chairSeconds*.5];assert(district.seat>.45&&district.seat<.55);
                    shot(@"villa-sitting");[view simulate:District::chairSeconds*.6];assert(district.seated&&district.seat==1);
                    shot(@"villa-seated");tap(g.buttonX);[view simulate:District::chairSeconds*1.1];
                    assert(!district.seated&&!district.seat&&[before isEqual:record()]);
                }
                tap(g.buttonA);assert(!district.lightOn);
                district.enter(life.home);syncTown();
                [g.leftThumbstick setValueForXAxis:side yAxis:1];[view poll:g];[view simulate:(life.home?1.15:.86)*2.45/District::pace];
                [g.leftThumbstick setValueForXAxis:0 yAxis:0];[view poll:g];
                [view simulate:.2];assert(district.atBed()&&district.strideBlend==0);shot(lot==Career::Flats?@"flat-bed":@"villa-bed");
                auto cashBefore=life.cash;int expected=42-life.restPoints();
                motion.enabled=true;tap(g.buttonA);
                assert(district.errand==District::Bed&&life.injury==42&&!life.rested);
                // Nothing is paid out for lying down halfway and leaving.
                [view simulate:2.];assert(!life.rested);
                while(district.nap<1)[view simulate:dt*1.001];
                assert(life.rested&&life.injury==expected&&life.cash==cashBefore&&restFade>0);
                // Down at nine, up at seven in the evening. The set changes behind the black.
                assert(life.plan.clock==12&&life.plan.moved==1&&life.plan.miss.why==Schedule::Slept&&wallClock()==2&&detail());
                tap(g.buttonA);assert(district.resting);   // the dark part cannot be skipped into a glitch
                [view simulate:1.6];assert(restFade==0&&district.nap==1&&wallClock()==12&&darkness()>.8);
                shot(lot==Career::Flats?@"flat-rest":@"villa-rest");
                auto slept=record();
                tap(g.buttonA);assert(!district.resting);[view simulate:2.8];
                assert(district.errand==District::Idle&&district.atBed()&&[slept isEqual:record()]);
                shot(lot==Career::Flats?@"flat-up":@"villa-up");
                // A second lie-down is allowed and heals nothing.
                tap(g.buttonA);[view simulate:6.5];assert(district.nap==1&&life.injury==expected&&life.plan.clock==24&&life.lease==(life.home?0:6));
                [view simulate:1.6];assert(restFade==0);
                tap(g.buttonA);[view simulate:2.8];
                motion.enabled=false;tap(g.buttonA);assert(district.nap==1&&life.plan.clock==36);tap(g.buttonA);assert(district.errand==District::Idle);slept=record();
                if(!life.home){
                    district.roomX=2;district.roomZ=.6;motion.enabled=true;
                    tap(g.buttonX);[view simulate:1.6];assert(district.burner&&[slept isEqual:record()]);shot(@"flat-cook");
                    for(int i=0;i<270;i++)[view simulate:1./30];assert(district.simmering());syncTown();shot(@"flat-boil");
                    tap(g.buttonX);[view simulate:1.2];assert(!district.burner);
                    tap(g.buttonX);for(int i=0;i<900&&!district.burnt;i++)[view simulate:1./30];[view simulate:.6];assert(district.burnt&&!district.burner);shot(@"flat-burnt");
                }
                motion.enabled=true;
                auto save=record();life=Career{};loadLife(save);[view enterTown];
                assert(district.indoors&&district.villaRoom==(lot==Career::Villa)&&life.rested&&life.residence()==lot&&!life.rest());
                tap(g.buttonB);assert(town&&!district.indoors&&district.nearby()==lot);
                life.injury=80;padUI=false;townAction(49);assert(district.indoors&&!life.rest());
                shot(@"home-critical");townAction(53);assert(!district.indoors);
                NSMutableDictionary *legacy=[save mutableCopy];[legacy removeObjectForKey:@"room"];[legacy removeObjectForKey:@"rested"];
                loadLife(legacy);assert(savedRoom<0&&!life.rested);
                legacy[@"room"]=@(lot);legacy[@"lease"]=@0;legacy[@"villa"]=@NO;
                loadLife(legacy);assert(savedRoom<0);
                puts("Home entry, walk, rest, treatment gate, exit and saves passed");
            }
            return 0;
        }
        // Export the native HUD over one frozen SceneKit frame per sequence.
        auto reel=[&](int frames,NSString *prefix,auto setTime){
            if(argc<3||strcmp(argv[2],"video"))return;
            [SCNTransaction flush];(void)view.snapshot;NSImage *still=view.snapshot;
            still.size=view.bounds.size;
            for(int i=0;i<frames;i++)@autoreleasepool{
                setTime(i/24.);
                auto image=[[NSImage alloc]initWithSize:still.size];
                [image lockFocusFlipped:YES];
                [still drawInRect:view.bounds fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1 respectFlipped:YES hints:nil];
                [view.hud drawRect:view.bounds];[image unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:image.TIFFRepresentation];
                auto jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}];
                if(![jpg writeToFile:[NSString stringWithFormat:@".build/%@-%03d.jpg",prefix,i] atomically:YES])abort();
            }
        };
        if(!strcmp(argv[1],"--economy")){
            // Deterministic UI fixtures, never touch the player's preferences.
            life=Career{};life.salt=721;life.cast=7;life.cash=1234567;life.hype=1499;
            life.completed=(1<<Career::JobCount)-1;
            wardrobe();[view selectEvent:19];
            game.phase=match.rival.phase=Game::Result;match.settled=true;
            match.round=3;match.playerWins=2;match.rivalWins=1;
            payout(0,0,0);
            assert(life.ready()&&life.last.clean&&life.last.stipend==6000);
            shot(@"economy-duel");
            [view selectEvent:22];matchCars.phase=Bumper::Done;
            for(int i=1;i<4;i++)matchCars.cars[i].drop=1;
            life.injury=70;padUI=true;
            auto balance=life.cash;
            payout(matchCars.score(),12,2);
            assert(life.grounded()&&!life.last.clean&&life.cash-balance==life.last.total);
            assert(life.last.paid+life.last.pain+life.last.stipend==life.last.total);
            shot(@"economy-grounded");
            motion.enabled=true;
            reel(120,@"commentary",[](double t){
                Receipt::open=t>=1.6&&t<4;
                Receipt::advance(1./24);
            });
            Receipt::reset();
            [view action:34];Receipt::advance(.23);
            assert(Receipt::open&&fabs(Receipt::progress-.5)<.001);
            shot(@"receipt-mid");
            [view action:34];Receipt::advance(.085);
            assert(!Receipt::open&&fabs(Receipt::progress-.25)<.001);
            [view action:34];Receipt::advance(.46);
            shot(@"receipt-open");
            [view action:53];Receipt::advance(.34);
            assert(!menu&&!Receipt::open&&Receipt::progress==0);
            motion.enabled=false;
            matchCars.cars[0].drop=1;
            for(int test=0;test<4;test++){
                life=Career{};life.salt=721;
                life.cash=test==0||test==2?20000:0;
                life.home=test==1;
                life.roofFall(0,0,test==2?99:0);
                auto saved=record();life=Career{};loadLife(saved);
                assert(life.coma&&life.forcedRestart==(test>=2));
                if(test==3){motion.enabled=true;blackout=2.4;shot(@"ending-pulse");
                    reel(237,@"final-take",[](double t){blackout=t;});}
                blackout=FinalTake::reveal()+1.33;
                shot(@[@"economy-paid",@"economy-sale",@"economy-failed",@"economy-unpaid"][test]);
                auto prior=record();[view action:34];[view releaseKey:34];assert(Receipt::open);
                if(motion.enabled){
                    [view simulate:.23];assert(fabs(Receipt::progress-.5)<.001);
                    [view action:34];[view releaseKey:34];[view simulate:.085];assert(fabs(Receipt::progress-.25)<.001);
                    [view action:34];[view releaseKey:34];[view simulate:.46];
                }
                assert(Receipt::progress==1);shot([NSString stringWithFormat:@"ward-%d",test]);
                [view action:53];[view releaseKey:53];[view simulate:.4];
                assert(!Receipt::open&&!Receipt::progress&&[prior isEqual:record()]);
                if(life.forcedRestart){[view simulate:4.3];assert(town&&!life.unconscious());}
                else life.wake();
                assert(life.cast==(test>=2)&&!life.injury&&!life.home);
                assert(life.cash==(test==0?5000:test==1?127600:0));
            }
            puts("Economy: receipts, sponsor, treatment and four rescue screens passed");
            return 0;
        }
        auto virtualPad=[GCController controllerWithExtendedGamepad];
        auto profile=virtualPad.extendedGamepad;[view poll:profile];
        auto tap=[&](GCControllerButtonInput *b){
            [b setValue:1];[view poll:profile];[b setValue:0];[view poll:profile];
        };
        // Exercise the same end-of-event transitions as the display timer, without writing defaults.
        for(int mode:{18,19,20,21,23}){
            life=Career{};life.cash=10000;
            const std::map<int,int> events={{18,Sheet::Checkout},{19,Sheet::VersusEd},{20,Sheet::Downhill},{21,Sheet::AirMail},{23,Sheet::RushHour}};
            life.plan.book(1,1,true);life.plan.event=events.at(mode);const int called=life.plan.due();
            [view selectEvent:mode];tap(profile.buttonA);
            int frames=0,turn=Booth::script.turn;
            while(!life.takes&&frames<(mode==21||mode==20?11500:3700))@autoreleasepool {
                if(mode<=19&&frames==500)tap(profile.buttonA);
                [view simulate:dt*4];frames+=4;
            }
            int money=street?tow.score():outdoors?hill.score():match.enabled?Duel::points(game):game.score();
            assert(Booth::script.turn==turn+1);   // one verdict per live take
            assert(life.takes==1&&life.last.fee==money&&life.last.total==life.last.paid+life.last.pain+called&&life.last.call==called&&life.cash==10000+life.last.total);
            assert(life.plan.clock==5&&life.plan.event!=events.at(mode)&&!life.plan.calling());
            printf("Event %d: $%d fee + $%d pain at %d ticks, %d injury\n",mode,money,life.last.pain,frames,life.injury);
            if(mode==20&&argc>2&&!strcmp(argv[2],"video")){
                assert(hill.peakPart>=0&&hill.peak>0);
                motion.enabled=true;
                reel(96,@"scan",[](double t){
                    Receipt::open=t>=.75&&t<3;
                    Receipt::advance(1./24);
                });
                Receipt::reset();motion.enabled=false;
            }
            [profile.rightTrigger setValue:1];[view poll:profile];
            assert(Receipt::open&&Receipt::progress==1);
            shot([NSString stringWithFormat:@"receipt-%d",mode]);
            [profile.rightTrigger setValue:0];[view poll:profile];
            tap(profile.buttonB);assert(!Receipt::open&&!menu);
            if(mode==20)shot(@"earned");
            if(mode==18)shot(@"ready");
            auto settled=record();
            tap(profile.buttonY);assert(replay);
            [view simulate:(frames+10)*dt*2];assert(!replay&&[record() isEqual:settled]&&Booth::script.turn==turn+1);
            if(mode==18){
                assert(life.ready()==Career::fees[0]);
                tap(profile.leftShoulder);tap(profile.buttonY);assert(jobs);shot(@"jobs");
                tap(profile.buttonA);tap(profile.buttonA);
                assert(life.cash==10000+life.last.total+Career::fees[0]&&!life.ready());
                auto value=record();life=Career{};loadLife(value);assert(life.paid==1);
                tap(profile.buttonB);tap(profile.buttonB);assert(menu);
                continue;
            }
            tap(profile.buttonX);assert([record() isEqual:settled]);
            if(mode==19){
                life=Career{};life.cash=10000;
                for(int n=1;n<=3;n++){
                    tap(profile.buttonA);[view simulate:516*dt+.00001];tap(profile.buttonA);[view simulate:5.];
                    assert(match.settled&&life.takes==n&&match.round==n);
                    if(n==1){
                        tap(profile.leftShoulder);assert(town&&resumeDuel);
                        tap(profile.buttonA);tap(profile.buttonA);tap(profile.buttonB);
                        assert(!town&&!menu&&!life.injury&&match.settled);
                    }
                    tap(profile.buttonA);
                }
            }
        }
        tap(profile.buttonB);
        life=Career{};
        payout(78000,30,46);payout(78000,30,42);
        tap(profile.buttonA);assert(town&&life.grounded());
        tap(profile.buttonA);shot(@"hospital");tap(profile.buttonB);assert(life.injury);
        tap(profile.buttonA);tap(profile.buttonA);assert(!life.injury);
        auto healed=life.cash;
        for(int i=1;i<4;i++){
            [profile.leftThumbstick setValueForXAxis:0 yAxis:1];[view poll:profile];
            [view simulate:(Career::blocks[i]-district.distance)/4+.00001];
            [profile.leftThumbstick setValueForXAxis:0 yAxis:0];[view poll:profile];
            assert(district.nearby()==i);
            if(i==3)life.cash+=120000;
            tap(profile.buttonA);shot(places[i]);tap(profile.buttonA);
            if(i==1){tap(profile.buttonX);assert(district.driving);[profile.leftThumbstick setValueForXAxis:0 yAxis:1];[view poll:profile];
                [view simulate:1.75];assert(district.distance>60);
                [profile.leftThumbstick setValueForXAxis:0 yAxis:0];[view poll:profile];shot(@"drive");tap(profile.buttonX);}
            if(i==2)assert(life.lease==6);
        }
        auto saved=record();life=Career{};loadLife(saved);
        assert(life.car&&life.home&&life.cash==healed+120000-18000-2800-Career::prices[Career::Villa]&&life.hype==[saved[@"hype"] doubleValue]);
        tap(profile.buttonB);assert(menu);
        tap(profile.leftShoulder);assert(town);tap(profile.buttonB);
        life.cash=0;life.hype=0;life.injury=70;payout(0,17,3);blackout=3;
        assert(life.unconscious()&&!life.coma&&life.bankrupt());shot(@"blackout");tap(profile.buttonA);
        assert(town&&!life.cash&&!life.car&&!life.home&&life.cast==1);shot(@"awake");
        // The fourth recast is the first generated hire: same person after a save roundtrip.
        life.cast=3;wardrobe();life.cash=0;life.hype=0;life.injury=70;payout(0,17,3);blackout=3;tap(profile.buttonA);
        assert(town&&life.cast==4&&!life.performer().founder);
        NSString *hire=talent();auto hired=record();life=Career{};loadLife(hired);
        assert([talent() isEqualToString:hire]&&look==life.performer().base&&match.heft==life.performer().heft());
        assert(life.salt==[hired[@"salt"] unsignedIntValue]&&life.salt!=0);
        shot(@"hire");
        selection=1;tap(profile.buttonB);tap(profile.buttonA);assert(outdoors&&!town);
        puts("District input, blackout and save roundtrip passed");
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--covers")==0){
        auto still=[&](NSString *name){
            [SCNTransaction flush];(void)view.snapshot;
            auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
            if(lateCovers())name=[name stringByAppendingString:@"Night"];
            NSData *jpeg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.93}];
            if(![jpeg writeToFile:[NSString stringWithFormat:@".build/%@.jpg",name] atomically:YES])abort();
        };
        [view selectEvent:18];game.phase=Game::Drive;
        for(int i=0;i<405;i++)match.step(game,0,false);
        syncScene(game);still(@"Checkout");
        [view selectEvent:20];hill.press();
        for(int i=0;i<111;i++)hill.step(sin(-hill.time),0);
        syncHill();still(@"Downhill");
        [view selectEvent:21];hill.press();
        for(int i=0;i<80;i++)hill.step(0,0);
        hill.launch();for(int i=0;i<190;i++)hill.step(0,0);
        syncHill();still(@"Airmail");
        [view selectEvent:23];tow.jump();
        for(int i=0;i<510;i++){
            if(tow.distance()>=hurdles[0]-5.2&&tow.distance()<hurdles[0])tow.jump();
            tow.step(tow.station>30?1:0);
        }
        syncTow();still(@"RushHour");
        [view selectEvent:26];roundGolf.phase=Golf::Drive;
        for(int i=0;i<265;i++)roundGolf.step(0,1);
        Links::sync();still(@"Golf");
        [view selectEvent:22];matchCars.phase=Bumper::Driving;
        for(int i=0;i<150;i++)matchCars.step(0,1);
        syncArena();still(@"Riot");
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--street")==0){
        [view selectEvent:23];Sheet::records={};
        if(argc>2&&!strcmp(argv[2],"cargo")){
            // An already detached letterbox dropping onto a parked sedan.
            assert(!saveEnabled);
            int j=0;while(j<Kerb::count&&Kerb::sites[j].kind!=Kerb::Tin)++j;
            assert(j<Kerb::count);
            auto &car=tow.cars[1];V start=car.p;
            auto &box=tow.kerb.props[j];box.loose=true;box.spin=.3;
            box.p=start+V{-.85,2.52,0};box.v={2.5,-1,0};box.tipRate=3.2;
            tow.station=13;tow.board=Route(13).p;
            for(int i=0;i<=180;i++)@autoreleasepool{
                tow.time+=dt;tow.driveTraffic();tow.stepKerb();
                if(i!=15&&i!=42&&i!=58&&i!=76&&i!=96&&i!=120&&i!=180)continue;
                printf("tick %d: centre %.3f, base %.3f, tilt %.1f degrees\n",i,box.p.y,box.p.y-Kerb::corner(box,Kerb::Tin).y,box.tip*180/M_PI);
                syncTow();[SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                chase.position=xyz(start+V{2.3,2.25,-5.1});
                [chase lookAt:xyz(start+V{0,1.20,0})];
                [SCNTransaction commit];[SCNTransaction flush];(void)view.snapshot;
                auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
                NSString *path=[NSString stringWithFormat:@".build/cargo-%03d.jpg",i];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:path atomically:YES])return 1;
            }
            assert(!box.hit&&box.tumbling);
            double base=box.p.y-Kerb::corner(box,Kerb::Tin).y;
            assert(std::abs(base-car.p.y-shape(traffic[1].model).roof)<.01);
            return 0;
        }
        if(argc>2&&!strcmp(argv[2],"dodge")){
            // Rehearse one near miss with a repeatable off-camera approach.
            assert(!saveEnabled);
            const int j=argc>3?std::clamp(atoi(argv[3]),0,Kerb::crowd-1):1;
            auto &w=tow.kerb.people[j];V start=w.p;Route r(w.s);
            tow.board=start-r.forward*10;tow.station=w.s-10;
            for(int i=0;i<240;i++)@autoreleasepool{
                tow.kerb.stroll(j,true,start+r.forward*(12*i*dt-10)+r.right*.4,r.forward*12);
                if(i%5)continue;
                syncTow();[SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                chase.position=xyz(start+r.world({3.7,1.35,-2.7}));
                [chase lookAt:xyz(start+r.world({-.55,.91,-.35}))];
                [SCNTransaction commit];[SCNTransaction flush];
                if(!i)(void)view.snapshot;
                auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
                NSString *path=[NSString stringWithFormat:@".build/dodge-%03d.jpg",i/5];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:path atomically:YES])return 1;
            }
            return 0;
        }
        if(argc>2&&!strcmp(argv[2],"rise")){
            // A fixed camera on the woman with the cane: knocked over at the start, then back on her feet and on her beat.
            assert(!saveEnabled);int who=2;auto &w=tow.kerb.people[who];
            int planted=0;double shoeGap=0,shoeSink=0;
            // Scan the deformed sole itself after the stand-up, not the ankle target.
            std::vector<size_t> sole[2];auto src=(const float*)sourceData.bytes;
            for(size_t j=0;j<sourceData.length/52;j++,src+=13){
                if(src[1]>.12)continue;
                auto bones=(const unsigned char*)(src+8);
                for(int side=0;side<2;side++){
                    float weight=0;
                    for(int k=0;k<4;k++)if(bones[k]>=2+4*side&&bones[k]<=4+4*side)weight+=src[9+k];
                    if(weight>.6)sole[side].push_back(j);
                }
            }
            for(int i=0;i<=1440;i++)@autoreleasepool{
                if(i==1){Route r(w.s);w.v=r.right*(w.x>0?-2.5:2.5)+V{0,1,0};tow.kerb.topple(who,true);}
                if(i){tow.time+=dt;tow.driveTraffic();tow.stepKerb();}   // the street carries on while the rider waits at the start
                if(i%(argc>3&&!strcmp(argv[3],"video")?5:60))continue;
                Route r(78);V at=r.p+r.right*6.2;V kept=tow.board;tow.board=at+r.right*-9;syncTow();tow.board=kept;
                if(tow.kerb.grudge[who]>0){
                    auto geom=[folk[who].geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;
                    auto pts=(const char*)geom.data.bytes+geom.dataOffset;
                    for(auto &indices:sole){
                        double gap=99;
                        for(size_t j:indices){
                            auto q=*(const simd_float4*)(pts+j*geom.dataStride);V v=w.p+V{q.x,q.y,q.z};
                            gap=std::min(gap,v.y-Route::height(v));
                        }
                        planted++;shoeGap=std::max(shoeGap,gap);shoeSink=std::max(shoeSink,-gap);
                    }
                }   // draw her as if the rider were near
                [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                chase.position=xyz(at+r.right*-3.6+r.forward*3.2+V{0,1.5,0});chase.camera.fieldOfView=48;
                [chase lookAt:xyz(at+V{0,.6,0}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                hills.position=xyz({chase.position.x,0,chase.position.z});skyline.position=chase.position;
                [SCNTransaction commit];[SCNTransaction flush];if(!i)(void)view.snapshot;
                auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}]writeToFile:[NSString stringWithFormat:@".build/rise%04d.jpg",i] atomically:YES])return 1;
                printf("t %.1f state %d y %.2f phase %d\n",i*dt,int(w.state),w.body[0].y,int(tow.phase));
            }
            printf("Shoe contact: %d samples, gap %.4f m, penetration %.4f m\n",planted,shoeGap,shoeSink);
            assert(planted>0&&shoeGap<.012&&shoeSink<.012);
            return 0;
        }
        if(argc>2&&!strcmp(argv[2],"lady")){
            bool stills=argc>3&&!strcmp(argv[3],"shots");
            return Lady::check(view,stills,argc>4?atoi(argv[4]):2,{{0,0,.045f},{0,0,-.045f},{0,-float(Kerb::Stick::length),0},stickRadius});
        }
        if(argc>2&&!strcmp(argv[2],"sights")){
            // Fixed kerbside cameras looking across at the lots: walk-ups, driveways, pickups, sheds and the hills.
            assert(!saveEnabled);tow.time=0;syncTow();
            int shot=0;
            for(double station=10;station<Tow::finish;station+=argc>3?atof(argv[3]):14)for(double side:{-1.,1.})@autoreleasepool{
                Route r(station);if(Route(station).bend!=0)continue;
                [SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                chase.position=xyz(r.p+r.right*(side*-3.5)+V{0,1.9,0});chase.camera.fieldOfView=62;
                [chase lookAt:xyz(r.p+r.right*(side*16)+V{0,2.6,0}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                hills.position=xyz({chase.position.x,0,chase.position.z});skyline.position=chase.position;
                [SCNTransaction commit];[SCNTransaction flush];if(!shot)(void)view.snapshot;
                auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
                NSString *path=[NSString stringWithFormat:@".build/sights-%03d%c.jpg",int(station),side>0?'R':'L'];shot++;
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}]writeToFile:path atomically:YES])return 1;
            }
            return 0;
        }
        if(argc>2&&!strcmp(argv[2],"mail")){
            // A fixed curbside camera, independent of the chase cam and the replay cursor.
            assert(!saveEnabled);
            int j=0;while(j<Kerb::count&&Kerb::sites[j].kind!=Kerb::Tin)++j;
            assert(j<Kerb::count);
            auto q=Kerb::sites[j];Route road(q.s);
            auto &box=tow.kerb.props[j];V start=box.p;
            tow.jump();tow.station=q.s-3;tow.time=tow.station/11.5;
            tow.board=Route(tow.station).p+road.right*q.x;
            tow.board.y=Route::height(tow.board);tow.velocity=road.forward*11.5;
            int hit=-1;
            bool video=argc>3&&!strcmp(argv[3],"video");
            for(int i=0;i<240;i++)@autoreleasepool{
                tow.step(std::clamp(q.x-tow.lateral(),-1.,1.));
                if(hit<0&&box.hit)hit=i;
                int age=i-hit;
                if(video?i%5!=0:hit<0||(age!=0&&age!=12&&age!=30&&age!=60&&age!=96))continue;
                syncTow();[SCNTransaction begin];[SCNTransaction setDisableActions:YES];
                chase.position=xyz(start+road.world({-5,1.25,1.9}));
                [chase lookAt:xyz(start+road.forward*1.4)];
                [SCNTransaction commit];[SCNTransaction flush];
                if(!video||!i)(void)view.snapshot;
                auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
                NSString *path=[NSString stringWithFormat:video?@".build/mail-frame-%03d.jpg":@".build/mail-%03d.jpg",video?i/5:age];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:path atomically:YES])return 1;
            }
            return hit<0;
        }
        bool kicker=argc>2&&!strcmp(argv[2],"ramp");helmet=kicker;
        bool cut=argc>2&&!strcmp(argv[2],"cut");
        bool crash=argc>2&&!strcmp(argv[2],"crash"),folkTake=argc>2&&!strcmp(argv[2],"folk"),kerb=folkTake||(argc>2&&!strcmp(argv[2],"kerb"));int struck=0;
        bool wide=argc>2&&!strcmp(argv[2],"wide"),drop=argc>2&&!strcmp(argv[2],"letgo");
        bool video=argc>3&&!strcmp(argv[3],"video");
        for(int i=0;i<=(video?1920:9840);i++)@autoreleasepool {
            if(i==1)tow.jump();
            if(i==1&&folkTake){
                // Drop in on the pavement just before the person with the cane.
                tow.station=68;tow.time=tow.station/11.5;Route r(68);tow.board=r.p+r.right*6.9;tow.board.y=Route::height(tow.board);tow.velocity=r.forward*11.5;
            }
            for(double d:hurdles)if(d-tow.distance()<=5.2&&d>tow.distance()&&(!kicker||Route::rampBefore(d)<0)&&!(kerb&&tow.lateral()>3))tow.jump();
            // Demonstration driver only. Live steering comes from the controller.
            double curve=Route(tow.station).bend*.5;
            if(kicker)for(double up:Route::ramps)if(tow.station>up-17&&tow.station<up+10)curve+=.51;
            if(drop&&i==500)tow.spill(true);
            if(crash){tow.step(std::clamp(curve-(tow.lateral()+(tow.station>60?3:0))*.37,-1.,1.));if(tow.strikes&&!struck)struck=i;}
            else if(kerb){
                // Along the right-hand pavement: bins, somebody with a cane, more bins.
                double lane=tow.station>44&&tow.station<81?tow.station<72?5.9:6.8:0;
                tow.step(std::clamp(curve-.8*(tow.lateral()-lane)-.12*tow.sideways(),-1.,1.));
                if(!struck&&(folkTake?tow.station>74:tow.kerb.bins()>0))struck=i;
            }
            else tow.step(wide&&tow.station>40&&tow.station<62?-.15:cut&&tow.station>30&&tow.station<60?1.:std::clamp(curve-tow.lateral()*.37,-1.,1.));
            if(tow.won()&&!life.takes)payout(tow.score(),tow.damage,11);
            if((crash||kerb)&&!video?struck&&(i-struck)%(kerb?folkTake&&i-struck>264?60:12:24)==0&&i-struck<=(folkTake?1320:264)&&tow.phase!=Tow::Done:video?i%5==0:i==0||i==180||i==330||i==371||i==430||i==510||i==570||i==660||i==760||i==815||i==844||i==880||i==930||i==1090||i==1210||i==1300||i==1600||(i>1800&&i%240==0)){
                if(tow.won())Sheet::submit(Sheet::RushHour,tow.score());syncTow();
                [SCNTransaction flush];if(!video||!i)(void)view.snapshot;
                NSImage *pic=view.snapshot;
                pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                NSString *file=video?[NSString stringWithFormat:@".build/%@/%04d.jpg",kicker?@"ride-reel":@"tow-reel",i/5]:
                    [NSString stringWithFormat:@".build/%@%d.jpg",kicker?@"ramp":cut?@"cut":wide?@"wide":drop?@"letgo":crash?@"crash":kerb?folkTake?@"folk":@"kerb":@"street",i-struck];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:file atomically:YES])return 1;
            }
        }
        return video||drop||tow.won()||((crash||kerb)&&struck)?0:1;
    }
    if(argc>1&&strcmp(argv[1],"--block")==0){
        // Fixed cameras on the sling's block: --block people | yards | lens | rise [who 0-4] [video]
        [view selectEvent:21];NSString *what=argc>2?@(argv[2]):@"yards";
        auto shoot=[&](NSString *name,V eye,V look,double lensAngle){
            syncHill();[SCNTransaction begin];[SCNTransaction setDisableActions:YES];lens.position=xyz(eye);lens.camera.fieldOfView=lensAngle;[lens lookAt:xyz(look) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
            distant.position=lens.position;sunlight.position=xyz(V{look.x*.5,0,look.z-2}+V{-19,30,21});[SCNTransaction commit];[SCNTransaction flush];(void)view.snapshot;
            auto rep=[NSBitmapImageRep imageRepWithData:view.snapshot.TIFFRepresentation];
            [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.92}]writeToFile:[NSString stringWithFormat:@".build/block-%@.jpg",name] atomically:YES];
        };
        // Put the performer somewhere on the block, so people near the lens are drawn in full.
        auto carry=[&](V at,V speed){hill.press();hill.step(0,0);hill.launch();hill.state=Canyon::Flying;hill.stroke=1;hill.time=2;V shift=at-hill.man.body[0];
            for(int k=0;k<11;k++){hill.man.body[k]=hill.man.body[k]+shift;hill.man.prev[k]=hill.man.body[k]-speed*dt;}};
        // Lowest point of the skinned mesh above the ground beneath it: shows floating or buried shoes.
        auto sole=[&](int i){auto data=[locals[i].geometry geometrySourcesForSemantic:SCNGeometrySourceSemanticVertex].firstObject;auto v=(const float*)data.data.bytes;const long step=data.dataStride/4;double low=9;
            for(long k=0;k<data.vectorCount;k++)low=std::min(low,double(v[step*k+1]));auto &w=hill.yard.people[i];return (w.p.y+low-Yard::ground(w.p.x,w.p.z))*1000;};
        if([what isEqualToString:@"yards"]){
            carry({0,12,-30},{});
            shoot(@"shop",{-1.6,3.4,-43.4},{.9,.4,-50.8},46);shoot(@"hedge",{6,3.0,-12.6},{7.6,.6,-21.4},50);shoot(@"pool",{1,3.4,-35.6},{.5,.5,-44.4},58);
        }else if([what isEqualToString:@"lens"]){
            // Every tick of 260 launches: is the lens inside a building, is a wall in front of it, and how fast does it move?
            int ticks=0,inside=0,hidden=0,jumps=0;double worst=0;static constexpr double houses[][6]={{11.4,1.2,-40,1.6,1.2,1.6},{8,2.1,-52.4,5.2,2.1,4.6},{-12.3,1.1,-55.8,1.3,1.1,1.1}};
            for(int x=-12;x<=12;x+=2)for(int angle=24;angle<=64;angle+=10)for(int draw=44;draw<=104;draw+=20){
                hill=freshHill(true);hill.angle=angle;hill.press();for(int i=0;i<draw;i++)hill.step(0,0);hill.launch();SCNVector3 last{};bool first=true;
                for(int i=0;i<1600&&hill.state==Canyon::Flying;i++){
                    V q=hill.man.body[0],v=(q-hill.man.prev[0])*(1/dt);hill.step(std::clamp((x-q.x)*.6-v.x*.45,-1.,1.),0);if(hill.state!=Canyon::Flying)break;
                    filmYard(hill);auto e=lens.position;V p=hill.man.body[0],d=p-V{e.x,e.y,e.z};ticks++;
                    for(auto &h:houses){
                        if(h[3]>4&&Yard::inBay(p))continue;
                        auto in=[&](double t){return std::abs(e.x+d.x*t-h[0])<h[3]&&std::abs(e.y+d.y*t-h[1])<h[4]&&std::abs(e.z+d.z*t-h[2])<h[5];};
                        inside+=in(0);bool wall=false;for(int k=0;k<20;k++)wall|=in(k/20.);hidden+=wall;
                    }
                    if(!first){double moved=(V{e.x,e.y,e.z}-V{last.x,last.y,last.z}).len();worst=std::max(worst,moved);jumps+=moved>.6;}last=e;first=false;
                }
            }
            printf("lens: %d ticks, inside a building %d, performer behind a wall %d, %d jumps over 0.6 m, largest %.2f m\n",ticks,inside,hidden,jumps,worst);
        }else if([what isEqualToString:@"people"]){
            for(int i=0;i<Yard::crowd;i++){
                hill=freshHill(true);auto &w=hill.yard.people[i];V front=Yard::facing(w.yaw);carry(w.p-front*4+V{0,6,0},{});
                shoot([NSString stringWithFormat:@"person%d",i],w.p+front*1.9+V{0,1.62,0},w.p+V{0,1.22,0},40);
                shoot([NSString stringWithFormat:@"stand%d",i],w.p+front*2.2+V{1.2,.75,0},w.p+V{0,.75,0},44);
                printf("person %d: lowest point of the shoes %.0f mm off the ground\n",i,sole(i));
            }
        }else{
            int who=argc>3?std::clamp(atoi(argv[3]),0,Yard::crowd-1):1;bool video=argc>4;
            auto &w=hill.yard.people[who];carry(w.p+V{0,1,.75},{0,0,-9});int shot=0,since=-1;V centre{};
            for(int i=0;i<2400;i++)@autoreleasepool{
                if(hill.state==Canyon::Flying)hill.step(0,0);else hill.yard.step(nullptr,false);
                if(since<0&&w.still>.65){since=i;centre=w.body[0];centre.y=0;}
                if(since<0)continue;
                int age=i-since;if(age>960)break;
                if(video?age%5==0:age%72==0){if(hill.state!=Canyon::Flying){hill.man.body[0]=centre+V{0,9,0};}
                    shoot(video?[NSString stringWithFormat:@"v%04d",age/5]:[NSString stringWithFormat:@"rise%d-%02d",who,shot++],centre+V{2.5,1.75,3.1},centre+V{0,.72,0},44);if(!video)printf("who %d, %.1f s: lowest point %.0f mm off the ground\n",who,age*dt,sole(who));}
            }
            printf("who %d: state %d, %.1f m from where they fell\n",who,int(w.state),(V{w.p.x,0,w.p.z}-centre).len());
        }
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--air")==0){
        // One aimed launch from fixed inputs: --air [glass|parked|smash|slide|pool|bay|traffic|forward|neighbour|bather|mechanic|courier|worker|dog|flowers|swing|hoop] [wait ticks] [all|video].
        static const char *goals[]={"glass","parked","smash","slide","pool","bay","traffic","forward","neighbour","bather","mechanic","courier","worker","dog","flowers","swing","hoop"};
        static const double plans[][3]={{36,56,9.5},{52,77,-2.6},{44,104,-3.8},{28,101,0},{64,77,0},{24,92,8},{32,98,0},{56,32,7.6},
            {60,24,7.7},{30,72,9.9},{36,76,-9.9},{36,96,3.3},{33,92,-1.1},{18,8,-11},{57,12,7.7},{18,40,2.2},{18,88,-1.1}};
        int goal=4;for(int i=0;i<int(std::size(goals));i++)if(argc>2&&!strcmp(argv[2],goals[i]))goal=i;
        int wait=argc>3?atoi(argv[3]):0;bool video=argc>4&&!strcmp(argv[4],"video");
        [view selectEvent:21];hill.angle=plans[goal][0];
        for(int i=0;i<wait;i++)hill.step(0,0);
        auto grab=[&](NSString *name){
            syncHill();[SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
            pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
            auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
            [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.9}]writeToFile:[NSString stringWithFormat:@".build/air-%s-%@.jpg",goals[goal],name] atomically:YES];
        };
        grab(@"00ready");Booth::slate=2.35;grab(@"action");[view action:49];for(int i=0;i<int(plans[goal][1]);i++)hill.step(0,0);
        grab(@"01drawn");hill.launch();int shot=0,landed=-1;double swung=0;
        for(int i=1;i<1800&&hill.state==Canyon::Flying;i++)@autoreleasepool{
            V q=hill.man.body[0],v=(q-hill.man.prev[0])*(1/dt);
            hill.step(std::clamp((plans[goal][2]-q.x)*.6-v.x*.45,-1.,1.),0);
            if(hill.state!=Canyon::Flying)break;
            for(auto &w:hill.yard.swing)swung=std::max(swung,std::abs(w.angle));if(goal==16)swung=std::max(swung,hill.yard.net.len()*3);
            if(landed<0&&(hill.touchdown>=0||hill.wet||hill.sprung))landed=i;
            int since=i-landed;
            bool take=video?i%4==0:landed<0?i==24||i%70==0:since==0||since==8||since==20||since==45||since==90||since==160||since==260||since==400;
            if(take)grab(video?[NSString stringWithFormat:@"v%04d",i/4]:[NSString stringWithFormat:@"%02d",10+shot++]);
        }
        Canyon take=hill;
        if(goal>=8&&goal<13){
            // The bill with a third party on it.
            hill.state=Canyon::Done;Receipt::progress=1;Receipt::open=true;grab(@"receipt");Receipt::reset();hill=take;
        }
        for(int scene=0;scene<2;scene++){
            // Cost of one drawn frame over sixty, next to the downhill level as a yardstick.
            if(scene){[view selectEvent:20];hill.press();for(int i=0;i<120;i++)hill.step(0,0);syncHill();(void)view.snapshot;}
            double sync=0,draw=0;auto now=[]{return std::chrono::steady_clock::now();};
            for(int i=0;i<60;i++)@autoreleasepool{
                auto a=now();syncHill();[SCNTransaction flush];auto b=now();(void)view.snapshot;auto c=now();
                sync+=std::chrono::duration<double,std::milli>(b-a).count()/60;draw+=std::chrono::duration<double,std::milli>(c-b).count()/60;
            }
            printf("%s: %.1f ms update, %.1f ms draw with readback\n",scene?"downhill":"sling",sync,draw);
        }
        printf("%s: goals %x, %d hits, peak %.1f m/s, $%d\n",goals[goal],take.goals,take.hits,take.peak,take.score());
        const auto &yard=take.yard;int down=0;for(auto &f:yard.flowers)down+=f.broken;
        if(goal>=8)printf("struck %d, dog %s, %d stems down, rim %s\n",yard.bystanders(),yard.dog.bumped?"bumped":"clear",down,yard.bent?"bent":"true");
        bool met=goal<8?take.goals>>goal&1:goal<13?yard.people[goal-8].struck:goal==13?yard.dog.bumped:goal==14?down>0:swung>.4;
        return met?0:1;
    }
    if(argc>1&&strcmp(argv[1],"--hill-take")==0){
        const bool hold=argc>3&&!strcmp(argv[2],"hold");
        if(argc>2&&!strcmp(argv[2],"portrait")){
            // --hill-take portrait: the man with the boot from close by, waiting, kicking and watching.
            [view selectEvent:20];view.scene=nil;auto spot=[SCNNode node];int shot=0;
            if(argc>3&&!strcmp(argv[3],"far")){
                // --hill-take portrait far: looking back up at him from where the performer is, 25, 40, 70 and 110 m down.
                hill.press();int missing=0;
                for(double at:{25.,40.,70.,110.})@autoreleasepool{
                    while(-hill.man.body[0].z<at&&hill.state!=Canyon::Done){hill.step(sin(-hill.time),0);syncHill();}
                    const V him=Kickoff(hill).rest.body[1]+V{0,Canyon::slab,0},from=hill.man.body[0]+V{0,6,0};
                    Contact::photograph(valley,spot,{"",from,him,150/(him-from).len()},[NSString stringWithFormat:@".build/descent/far%02d.jpg",shot++]);
                    Contact::photograph(valley,spot,{"",him+V{1.5,.8,-2.2},him+V{0,-.2,0},36},[NSString stringWithFormat:@".build/descent/far%02d.jpg",shot++]);
                    printf("%.0f m down: %s\n",at,Ledge::boss.hidden?"gone":"there");missing+=Ledge::boss.hidden;
                }
                return missing?1:0;
            }
            for(int tick=0;tick<=300;tick++){
                if(tick==20)hill.press();hill.step(0,0);if(tick!=10&&tick!=103&&tick!=280)continue;
                @autoreleasepool{
                    syncHill();Kickoff k(hill);auto &b=k.rest.body;V up={0,Canyon::slab,0},head=b[2]+up,mid=(b[0]+b[1])*.5+up;const bool down=tick==103;
                    const Contact::Shot all[]={{"",head+V{.10,.10,-.75},head+V{0,.03,0},30},{"",head+V{-.72,.08,-.18},head+V{0,.03,0},30},{"",mid+V{-1.5,.75,-1.3},mid+V{0,0,-.25},40},{"",mid+V{1.0,1.9,down?1.0:1.3},mid+V{0,0,-.3},40}};
                    if(argc>3&&!strcmp(argv[3],"near")){
                        // --hill-take portrait near: only the collar from three sides and both cuffs.
                        const V neck=b[1]+(b[2]-b[1])*.25+up;
                        const Contact::Shot close[]={{"",neck+V{.05,.16,-.62},neck,24},{"",neck+V{-.60,.14,-.10},neck,24},{"",neck+V{.12,.30,.62},neck,24},
                            {"",b[4]+up+V{-.42,.30,-.30},b[4]+up,24},{"",b[6]+up+V{.42,.30,-.30},b[6]+up,24},{"",b[4]+up+V{.10,.52,.05},b[4]+up,24}};
                        for(auto &s:close)Contact::photograph(valley,spot,s,[NSString stringWithFormat:@".build/descent/near%02d.jpg",shot++]);
                        continue;
                    }
                    for(auto &s:all)Contact::photograph(valley,spot,s,[NSString stringWithFormat:@".build/descent/portrait%02d.jpg",shot++]);
                }
            }
            return 0;
        }
        if(argc>2&&!strcmp(argv[2],"opening")){
            // --hill-take opening [side|front|rear]: the countdown, the boot and the way down, as the player sees it or from a camera nailed to the rock.
            const char *from=argc>3?argv[3]:"";const bool nailed=*from;auto spot=[SCNNode node];spot.position=xyz({0,2.0,-.1});
            [view selectEvent:20];int shot=0;motion.enabled=true;motion.reveal=0;if(nailed)view.scene=nil;
            for(int tick=0;tick<=336+430;tick++){
                if(tick==336)[view action:49];
                hill.step(0,0);if(tick<336)Booth::slate=tick/120.;
                if(tick<336?tick%28:(tick-336)%(tick<336+120?6:12))continue;
                @autoreleasepool{
                    syncHill();NSString *file=[NSString stringWithFormat:@".build/descent/%s%03d.jpg",nailed?from:"open",shot++];
                    if(nailed){Contact::photograph(valley,spot,*from=='r'?Contact::Shot{"",{0,4.4,5.6},{0,-1.1,-1.2},44}:Contact::Shot{"",*from=='s'?V{4.2,.7,.5}:V{-2.2,1.5,-3.4},{0,-.1,.5},40},file);continue;}
                    [SCNTransaction flush];NSImage *pic=view.snapshot;pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                    auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];[[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.91}] writeToFile:file atomically:YES];
                }
            }
            return 0;
        }
        [view selectEvent:20];[view action:49];
        for(int tick=0;tick<=10800;tick++){
            // "hold x" keeps to one line whatever is in the way, one still a second.
            double q=hill.man.body[0].x,v=(q-hill.man.prev[0].x)/dt;
            hill.step(hold?std::clamp((atof(argv[3])-q)*.6-v*.45,-1.,1.):sin(-hill.time),0);
            if(hill.state==Canyon::Done)Sheet::submit(hill.sling?Sheet::AirMail:Sheet::Downhill,hill.score());
            if(tick%(hold?120:4)==0||hill.state==Canyon::Done)@autoreleasepool {
                syncHill();[SCNTransaction flush];NSImage *pic=view.snapshot;
                pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.91}];
                if(![jpg writeToFile:[NSString stringWithFormat:@".build/descent/%04d.jpg",tick/4] atomically:YES])return 1;
            }
            if(hill.state==Canyon::Done)break;
        }
        printf("Downhill take: %.1f s, %.0f m, $%d, finish bonus $%d, %s\n",hill.time,hill.distance,hill.score(),hill.style,hill.win()?"approved":"denied");
        return 0;
    }
    if(argc>1&&(!strcmp(argv[1],"--events")||!strcmp(argv[1],"--motion"))){
        auto grab=[&](NSString *name){
            [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
            pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
            auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
            [[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}]writeToFile:[NSString stringWithFormat:@".build/%@.jpg",name] atomically:YES];
        };
        if(!strcmp(argv[1],"--motion")){
            motion.enabled=true;
            for(int frame=0;frame<150;frame++)@autoreleasepool{
                if(frame==15||frame==39||frame==45||frame==70)[view action:124];
                if(frame==55)[view action:123];
                if(frame==90)[view action:49];
                if(frame==125)[view action:53];
                grab([NSString stringWithFormat:@"motion%03d",frame]);
                motion.advance(1./30,menu);
            }
            assert(menu&&selection==4&&motion.reveal==1);
            return 0;
        }
        grab(@"events");
        for(int i=0;i<MenuMotion::count;i++){
            selection=i;padUI=i>=3;grab([NSString stringWithFormat:@"menu%d",i]);
        }
        padUI=false;selection=1;motion.enabled=true;motion.reveal=0;
        for(int k:{20,21}){
            [view selectEvent:k];Sheet::records={};
            grab(k==20?@"hill":@"air");
            [view action:49];
            if(k==21){for(int i=0;i<80;i++)hill.step(0,0);syncHill();grab(@"charge");[view releaseKey:49];}
            for(int i=0;i<11500&&hill.state!=Canyon::Done;i++){
                hill.step(k==20?sin(hill.time*-1):0,0);
                if(i==110||i==245||i==280||i==365||i==460||i==570||i==810||hill.state==Canyon::Done){
                    if(hill.state==Canyon::Done)Sheet::submit(hill.sling?Sheet::AirMail:Sheet::Downhill,hill.score());
                    syncHill();
                    if(k==20&&hill.state==Canyon::Done){
                        for(int frame=0;frame<=21;frame++){
                            billAge=frame/30.;
                            grab([NSString stringWithFormat:@"bill%02d",frame]);
                        }
                        billAge=1;
                    }
                    grab([NSString stringWithFormat:@"event%d-%d",k,hill.state==Canyon::Done?9999:i]);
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
            if(tick==522)game.eject(true);
            match.step(game,0,false);
            if(tick%4==0)@autoreleasepool {
                syncScene(game);
                [SCNTransaction flush];
                NSImage *pic=view.snapshot;
                pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                NSData *jpg=[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.92}];
                if(![jpg writeToFile:[NSString stringWithFormat:@".build/take/%04d.jpg",tick/4] atomically:YES])return 1;
            }
        }
        return 0;
    }
    if(argc>1&&strcmp(argv[1],"--preview")==0){
        if(versus&&argc>3&&!strcmp(argv[3],"stop")){
            [[NSFileManager defaultManager] createDirectoryAtPath:@".build/c06" withIntermediateDirectories:YES attributes:nil error:nil];
            match.reset(game,true);game.phase=Game::Drive;
            for(int tick=0;tick<720;tick++){
                match.step(game,tick>=295&&tick<390?1.:0.,game.barGap()<3.4);
                tape.push_back(game);rivalTape.push_back(match.rival);crewTape.push_back(match.marshal);
            }
            assert(tape.back().stopped);
            for(int t:{340,370,400,430,500,530,565,605})for(int pass=0;pass<2;pass++)@autoreleasepool{
                cursor=t;game=tape[t];match.rival=rivalTape[t];match.marshal=crewTape[t];replay=pass;
                syncScene(game);
                if(t==605){
                    assert(game.rest>0&&game.parkingCue()&&cam.position.x< -20);
                    for(auto at:{game.body[2],opponent().body[2]}){
                        auto point=[view projectPoint:xyz(at)];
                        assert(point.x>0&&point.x<view.bounds.size.width&&point.y>0&&point.y<view.bounds.size.height);
                    }
                }
                if(t<480){
                    cam.position=xyz({2,1.25,-28});
                    [cam lookAt:xyz({.3,.92,-24.6}) up:xyz({0,1,0}) localFront:xyz({0,0,-1})];
                    cam.camera.fieldOfView=33;
                }
                [SCNTransaction flush];(void)view.snapshot;NSImage *pic=view.snapshot;
                pic.size=view.bounds.size;
                if(t>=480){[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];}
                auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
                NSString *name=[NSString stringWithFormat:@".build/c06/%d-%d.jpg",t,pass];
                if(![[rep representationUsingType:NSBitmapImageFileTypeJPEG properties:@{NSImageCompressionFactor:@.94}] writeToFile:name atomically:YES])return 1;
                printf("%d %d x %.2f z %.2f brake %d rest %.2f camera %.2f\n",t,pass,game.cart.x,game.cart.z,game.braking,game.rest,cam.position.x);
            }
            return 0;
        }
        // 10000+n: push to top speed, then hold brake for n ticks (no bail).
        // 30000+n: run n ticks and brake on foot 3.4 m short of the bar.
        for(int frame:{0,46,180,405,-500,516,517,565,607,645,1200,-405,-565,-645,10012,10036,10072,522,530,20015,20035,20100,20170,20405,20600,-530,30440,30470,30500,30540,30580,30660,30900}){
            match.reset(game,versus);gripStretch=0;
            if(frame)game.phase=Game::Drive;
            // 20000+n: hop on at tick 220 and drag a foot from tick 330; n counts from the hop.
            bool footTake=frame>=30000,rideTake=frame>=20000&&!footTake,skidTake=frame>=10000&&frame<20000;
            int ticks=footTake?frame-30000:rideTake?220+frame-20000:skidTake?300+frame-10000:std::abs(frame);
            for(int i=0;i<ticks;i++){
                if(!skidTake&&!rideTake&&!footTake&&i==516)game.eject(true);
                if(rideTake&&i==220)game.mount();
                match.step(game,frame<0?-1:0,(skidTake&&i>=300)||(footTake&&game.barGap()<3.4)||(rideTake&&i>=330));
            }
            syncScene(game);
            if(game.phase==Game::Drive||game.phase==Game::Ready)
                printf("frame %d: lean %.2f rad, hips %.2f m, speed %.2f m/s, grip stretch %.3f, physics grip gap %.3f m\n",
                       frame,game.lean,game.body[0].y,game.vel.len(),gripStretch,game.gripGap());
            if(versus){
                auto tall=[&](SCNNode *n){
                    SCNVector3 lo,hi;[n getBoundingBoxMin:&lo max:&hi];
                    SCNVector3 a=[view projectPoint:[n convertPosition:SCNVector3Make((lo.x+hi.x)/2,lo.y,(lo.z+hi.z)/2) toNode:nil]];
                    SCNVector3 b=[view projectPoint:[n convertPosition:SCNVector3Make((lo.x+hi.x)/2,hi.y,(lo.z+hi.z)/2) toNode:nil]];
                    return std::abs(b.y-a.y);
                };
                SCNVector3 me=[view projectPoint:xyz(game.body[2])],them=[view projectPoint:xyz(opponent().body[2])];
                printf("frame %d: player head (%.0f,%.0f) rival head (%.0f,%.0f), cart heights %.0f / %.0f px\n",frame,me.x,me.y,them.x,them.y,tall(cart),tall(rivalCart));
                printf("frame %d: scrape %.2f pan %+.2f, ed %.2f pan %+.2f\n",frame,scrapeLevel(game),scrapePan(game),scrapeLevel(opponent())*.6f,scrapePan(opponent()));
            }
            [SCNTransaction flush];(void)view.snapshot; NSImage *pic=view.snapshot;
            pic.size=view.bounds.size;[pic lockFocusFlipped:YES];[view.hud drawRect:view.bounds];[pic unlockFocus];
            auto rep=[NSBitmapImageRep imageRepWithData:pic.TIFFRepresentation];
            [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:[NSString stringWithFormat:@".build/roof%d.png",frame] atomically:YES];
        }
        return 0;
    }
    FaceCam::adaptive=FaceCam::ahead=Ink::live=true;
    saveEnabled=true;loadSaves();
    if(life.unconscious())blackout=0;
    else if(savedRoom>=0)[view enterTown];
    [window center];[window makeKeyAndOrderFront:nil];[window makeFirstResponder:view];[app activateIgnoringOtherApps:YES];
    Sheet::settleMotion();
    [NSTimer scheduledTimerWithTimeInterval:1./60 target:view selector:@selector(tick:) userInfo:nil repeats:YES];
    [app run];(void)delegate;return 0;
}}

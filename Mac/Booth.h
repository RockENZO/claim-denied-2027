#pragma once
#import <AVFoundation/AVFoundation.h>
#include "../Unreal/Source/Claims/Commentary.h"
// Play only at a committed event. Rendering, replay and save loading never enqueue a line.
namespace Booth {
using Script=Claims::Commentary;
// The first lines of the script, cued directly. Settlements go through verdict().
enum Cue { Action, DuelWin, Airbags, Parking, Villa, Care, Recast, Pause, Saved, LostBeat, SavedBeat, Count };
static NSString *text(int line){return @(Script::lines()[line].text);}
static Script script;
static std::array<AVAudioPlayer*,std::tuple_size<decltype(Script::shown)>::value> bank;
static AVAudioPlayer *host,*monitor,*crew,*lungs;
static bool paused=false;
static int level=2;
static double next[Count],slate=4;
static int waiting=-1,rung=-1;static double due=0;   // a call that rings once the host has finished
// A line without a recording stays a caption.
static AVAudioPlayer *clip(int line){
    if(!bank[line]){
        NSURL *url=[NSBundle.mainBundle URLForResource:@(Script::lines()[line].clip) withExtension:@"wav" subdirectory:@"Booth"];
        if(url)bank[line]=[[AVAudioPlayer alloc] initWithContentsOfURL:url error:nil];
    }
    return bank[line];
}
static void clear(){
    [host stop];[monitor stop];[crew stop];[lungs stop];host=nil;monitor=nil;crew=nil;lungs=nil;paused=false;slate=4;waiting=-1;
}
static void say(Cue cue){
    if(!saveEnabled||!level)return;
    double now=CACurrentMediaTime();
    if(now<next[cue])return;
    [host stop];host=clip(cue);host.currentTime=0;host.volume=level*.42f;
    if([host play])next[cue]=now+(cue==Pause?45:cue==Action?8:20);
}
// The marshal's own voice from where he stands. It never interrupts a host, and goes quiet with them.
static void shout(int which,float pan){
    if(!saveEnabled||!level)return;
    [crew stop];crew=clip(Script::shout(which));crew.currentTime=0;crew.volume=level*.26f;crew.pan=pan;[crew play];
}
// Sounds that belong to a moment of the live take. A rehearsal writes them down instead of playing them.
static bool rehearsal=false;static std::vector<std::string> heard;
static bool silent(){return !saveEnabled&&!rehearsal;}
static void effect(int kind,double volume){
    if(silent())return;
    if(rehearsal)heard.push_back(kind==7?"boom":"thump");else sayYard(kind,volume);
}
static void cue(AVAudioPlayer *__strong &who,int line,float volume){
    if(silent()||!level)return;
    if(rehearsal){heard.push_back(clip(line)?Script::lines()[line].clip:"missing");return;}
    [who stop];who=clip(line);who.currentTime=0;who.pan=0;who.volume=level*volume;[who play];
}
// The top of the slope, from the take's own clock: the boot, the yell, the first landing, and whoever is up next.
static void ledge(const Canyon &h,bool struck){
    if(h.sling)return;
    auto now=[&](double at){return h.time>=at&&h.time-dt<at;};
    if(now(Canyon::punt))effect(8,.95);
    if(struck)effect(8,std::clamp(h.hitSpeed/9,.18,1.));
    if(now(Canyon::freed))cue(lungs,Script::yell(),.30f);
    if(struck&&h.hits==1)[lungs setVolume:0 fadeDuration:.05];   // the ground ends the yell
    if(now(2.3))cue(crew,Script::next(),.20f);
}
// Name the ending once, when the live take settles. The caption and the voice come from the same line.
static void verdict(Script::Moment m){
    auto v=script.settle(m,CACurrentMediaTime(),saveEnabled?arc4random():0);
    if(!saveEnabled||!level||life.unconscious())return;
    [host stop];host=nil;
    if(!v.aloud)return;
    host=clip(v.line);host.currentTime=0;host.volume=level*.42f;
    [host playAtTime:host.deviceCurrentTime+.45];   // let the settlement sting land first
}
// The production office rings once about each booking: when its shift has come, and again if it was missed.
// Returns the line, so the screen can say the same thing, or -1 when there is no news.
static int ring(double delay){
    auto &p=life.plan;int what=-1;
    if(p.miss.event>=0)what=p.miss.dropped?Script::Dropped:p.moved+1>=Schedule::chances?Script::LastChance:Script::Moved;
    else if(p.calling())what=Script::OnCall+p.event;
    int news=what<0?-1:(p.booked*8+p.moved)*16+what;
    if(what<0||news==rung)return -1;
    rung=news;waiting=Script::call(what);due=CACurrentMediaTime()+delay;return waiting;
}
static void answer(){
    if(waiting<0||CACurrentMediaTime()<due||host.playing)return;
    int line=waiting;waiting=-1;if(!saveEnabled||!level)return;
    host=clip(line);host.currentTime=0;host.volume=level*.42f;[host play];
}
static NSString *caption(Script::Moment m){return @(script.caption(m));}
static void volume(){
    level=(level+1)%3;
    if(!level){[host stop];[crew stop];}else host.volume=level*.42f;
    if(saveEnabled)[prefs setInteger:level forKey:@"commentary.level"];
}
static void roll(double elapsed){
    double before=slate;
    slate+=elapsed;
    // Each number lands with a boom. Going again starts at "action!".
    for(int i=0;i<4;i++)if(const double mark=i*.7+1e-9;before<=mark&&slate>mark){
        effect(7,i==3?.55:.42);
        if(i<3)cue(host,Script::count(3-i),.42f);else if(rehearsal)heard.push_back("action");else say(Action);
    }
}
static void drawSlate(){
    if(slate>=2.8)return;
    int i=std::min(3,int(slate/.7));
    double beat=motion.enabled?MenuMotion::ease(fmod(slate,.7)/.18):1;
    double size=(i<3?144:105)*(1.1-.1*beat);
    broadcastLayer(motion.envelope(fmod(slate,.7),.7,.055,.12),0,[&]{
        rotatePrint(640,330,i<3?0:-5);
        NSString *word=@[@"3",@"2",@"1",@"action!"][i];
        const double burst=motion.enabled?std::clamp((fmod(slate,.7)-.36)/.34,0.,1.):0;
        if(burst<=0)type(word,0,-size*.65,size,0xfff9ed,.5,@"Impact");
        else{
            // Then it breaks, as in the original: the same letters through a grid of crooked shards that drift apart.
            const double wide=i<3?100:260,tall=size*.75;const int across=i<3?4:9,down=4;
            auto corner=[&](int x,int y){double a=x*12.9+y*78.2+i*3.1,b=x*39.3+y*11.1+i*7.7;bool inner=x&&y&&x<across&&y<down;
                return NSMakePoint((2.*x/across-1)*wide+(inner?wide/across*.8*std::sin(a):0),(2.*y/down-1)*tall+(inner?tall/down*.8*std::sin(b):0));};
            for(int y=0;y<down;y++)for(int x=0;x<across;x++)for(int half=0;half<2;half++){
                NSPoint a=corner(x,y),b=corner(x+1,y),c=corner(x+1,y+1),d=corner(x,y+1),t[3]={a,half?c:b,half?d:c};
                double mx=(t[0].x+t[1].x+t[2].x)/3,my=(t[0].y+t[1].y+t[2].y)/3,r=std::sin(x*5.3+y*9.1+half*2.7);
                [NSGraphicsContext saveGraphicsState];auto move=[NSAffineTransform transform];
                [move translateXBy:mx*(1+.10*burst)+7*r*burst yBy:my*(1+.10*burst)+34*burst*burst*(.6+.4*r)];[move rotateByDegrees:16*r*burst];[move scaleBy:1-.12*burst];[move translateXBy:-mx yBy:-my];[move concat];
                auto cut=[NSBezierPath bezierPath];[cut moveToPoint:t[0]];[cut lineToPoint:t[1]];[cut lineToPoint:t[2]];[cut closePath];[cut addClip];
                type(word,0,-size*.65,size,0xfff9ed,.5,@"Impact");[NSGraphicsContext restoreGraphicsState];
            }
        }
        [NSGraphicsContext restoreGraphicsState];
    });
}
}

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
static std::array<AVAudioPlayer*,64> bank;
static AVAudioPlayer *host,*monitor;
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
    [host stop];[monitor stop];host=nil;monitor=nil;paused=false;slate=4;waiting=-1;
}
static void say(Cue cue){
    if(!saveEnabled||!level)return;
    double now=CACurrentMediaTime();
    if(now<next[cue])return;
    [host stop];host=clip(cue);host.currentTime=0;host.volume=level*.42f;
    if([host play])next[cue]=now+(cue==Pause?45:cue==Action?8:20);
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
    if(!level)[host stop];else host.volume=level*.42f;
    if(saveEnabled)[prefs setInteger:level forKey:@"commentary.level"];
}
static void roll(double elapsed){
    double before=slate;
    slate+=elapsed;
    if(before<2.1&&slate>=2.1)say(Action);
}
static void drawSlate(){
    if(slate>=2.8)return;
    int i=std::min(3,int(slate/.7));
    double beat=motion.enabled?MenuMotion::ease(fmod(slate,.7)/.18):1;
    double size=(i<3?144:105)*(1.1-.1*beat);
    broadcastLayer(motion.envelope(fmod(slate,.7),.7,.055,.12),0,[&]{
        rotatePrint(640,330,i<3?0:-5);
        type(@[@"3",@"2",@"1",@"action!"][i],0,-size*.65,size,0xfff9ed,.5,@"Impact");
        [NSGraphicsContext restoreGraphicsState];
    });
}
}

#pragma once
#import <AVFoundation/AVFoundation.h>
// Play only at a committed event. Rendering, replay and save loading never enqueue a line.
namespace Booth {
enum Cue { Action, DuelWin, Airbags, Parking, Villa, Care, Recast, Pause, Saved, LostBeat, SavedBeat, Count };
static NSString *const file[]={@"action",@"duel",@"airbags",@"parking",@"villa",@"care",@"recast",@"pause",@"saved",@"heart-lost",@"heart-saved"};
static NSString *const line[]={@"action!",@"Ed wants a rematch. The cart wants a lawyer.",
    @"At least the airbags work.",@"Parking was free. The ambulance wasn’t.",
    @"Congratulations. You now own a bigger problem.",@"We accept cash. And organs.",
    @"The studio found a cheaper lead.",@"Reality can wait.",@"Your pulse is back. Your deductible isn’t."};
static AVAudioPlayer *bank[Count],*host,*monitor;
static bool paused=false;
static int level=2;
static double next[Count],slate=4;
static AVAudioPlayer *clip(Cue cue){
    if(!bank[cue]){
        NSURL *url=[NSBundle.mainBundle URLForResource:file[cue] withExtension:@"wav" subdirectory:@"Booth"];
        if(url)bank[cue]=[[AVAudioPlayer alloc] initWithContentsOfURL:url error:nil];
    }
    return bank[cue];
}
static void clear(){
    [host stop];[monitor stop];host=nil;monitor=nil;paused=false;slate=4;
}
static void say(Cue cue){
    if(!saveEnabled||!level)return;
    double now=CACurrentMediaTime();
    if(now<next[cue])return;
    [host stop];host=clip(cue);host.currentTime=0;host.volume=level*.42f;
    if([host play])next[cue]=now+(cue==Pause?45:cue==Action?8:20);
}
static void volume(){
    level=(level+1)%3;
    if(!level)[host stop];else host.volume=level*.42f;
    if(saveEnabled)[NSUserDefaults.standardUserDefaults setInteger:level forKey:@"commentary.level"];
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
    rotatePrint(640,330,i<3?0:-5);
    type(@[@"3",@"2",@"1",@"action!"][i],0,-size*.65,size,0xfff9ed,.5,@"Impact");
    [NSGraphicsContext restoreGraphicsState];
}
static void drawPause(){
    overlay(0,0,1280,720,0x08090a,.76);
    type(@"CUT.",82,186,132,paper,0,@"Impact");
    type(line[Pause],85,350,40);
    type(padUI?@"MENU   resume":@"RETURN   resume",85,612,24);
    type([NSString stringWithFormat:@"%@   commentary   %@",padUI?@"X":@"M",@[@"off",@"low",@"full"][level]],1178,612,24,0xffce42,1);
}
}

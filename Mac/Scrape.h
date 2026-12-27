#import <AVFoundation/AVFoundation.h>
static NSData *monoLoop(const std::vector<float> &x,int count,int rate){
    float peak=1e-6f;for(int i=0;i<count;i++)peak=std::max(peak,std::abs(x[i]));
    NSMutableData *wav=[NSMutableData data];
    auto u32=[&](uint32_t v){[wav appendBytes:&v length:4];};auto u16=[&](uint16_t v){[wav appendBytes:&v length:2];};
    [wav appendBytes:"RIFF" length:4];u32(36+count*2);[wav appendBytes:"WAVEfmt " length:8];u32(16);u16(1);u16(1);u32(rate);u32(rate*2);u16(2);u16(16);
    [wav appendBytes:"data" length:4];u32(count*2);
    for(int i=0;i<count;i++)u16(uint16_t(int16_t(x[i]/peak*26000)));
    return wav;
}
// Shoe-on-roof scrape, synthesised so no audio asset is needed: band-limited noise
// with slow grain, looped, its volume following the sliding speed.
static NSData *scrapeWave(){
    constexpr int rate=22050,count=rate*2,fade=2205;
    std::vector<float> x(count+fade);
    uint32_t seed=0x51d;double low=0,band=0,grain=.6;
    for(int i=0;i<count+fade;i++){
        seed=seed*1664525u+1013904223u;
        double white=double(seed>>8)/8388608.-1;
        low+=.34*(white-low);band+=.07*(low-band);
        if(i%180==0)grain+=.5*((.45+.55*double((seed>>16)&255)/255)-grain);
        x[i]=float((low-band)*grain);
    }
    // Cross-fade the tail into the head so the loop has no click.
    for(int i=0;i<fade;i++){float t=float(i)/fade;x[i]=x[i]*t+x[count+i]*(1-t);}
    return monoLoop(x,count,rate);
}
static float scrapeLevel(const Game &g){
    if(g.phase!=Game::Drive)return 0;
    double rub=g.mounted?g.drag*.75:g.skid;
    return float(std::clamp(g.vel.len()/6.45,0.,1.)*rub*.55);
}
// Voice 0 is the player, voice 1 is Ed in the duel.
static void scrape(float level,int voice=0,float pan=0){
    static AVAudioPlayer *players[2];
    auto &player=players[voice];
    if(level<.01f){if(player.playing)[player pause];return;}
    if(!player){player=[[AVAudioPlayer alloc]initWithData:scrapeWave() error:nil];player.numberOfLoops=-1;
        // Different shoes: start elsewhere in the loop and run slightly slower.
        if(voice){player.enableRate=YES;player.rate=.88f;player.currentTime=.9;}}
    player.volume=level;player.pan=pan;if(!player.playing)[player play];
}
static void hush(){scrape(0);scrape(0,1);}
// Left or right of the current shot, never fully in one ear.
static float shotPan(V p){
    F3 to=point(p)-cam.simdWorldPosition;
    float away=simd_length(to);
    return away<.01f?0:std::clamp(1.6f*simd_dot(to/away,cam.simdWorldRight),-.7f,.7f);
}
static float scrapePan(const Game &g){return shotPan(g.cart);}
static SCNNode *rubber[2][Game::markCount][2];
static void syncMarks(const Game &g,int who){
    for(int i=0;i<Game::markCount;i++)for(int s=0;s<2;s++){
        auto &n=rubber[who][i][s];
        if(!n){
            n=node(who?rivalRoot:root,[SCNPlane planeWithWidth:.085 height:1],{},0x0d0d0e);
            n.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;n.castsShadow=NO;n.opacity=.5;
            n.geometry.firstMaterial.writesToDepthBuffer=NO;
        }
        auto &m=g.marks[i];double dx=m.x2-m.x,dz=m.z2-m.z,length=std::hypot(dx,dz);
        n.hidden=i>=g.markTotal||length<.02||(s&&m.wide==0);
        if(n.hidden)continue;
        double side=m.wide?(s?m.wide:-m.wide):0;
        n.position=xyz({(m.x+m.x2)/2+side,.0165,(m.z+m.z2)/2});
        n.simdOrientation=simd_mul(simd_quaternion(float(std::atan2(dx,dz)),F3{0,1,0}),simd_quaternion(float(-M_PI_2),F3{1,0,0}));
        n.scale=xyz({1,length+.02,1});
    }
}

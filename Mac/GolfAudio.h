#pragma once
// Tyres, reduction gear and bow wave share the cart's motion, never the driver's.
namespace Links {
enum Layer {Motor,Tyres,Water,Layers};
static NSData *wave(Layer layer){
    constexpr int rate=22050,count=2*rate,fade=rate/10;
    std::vector<float> samples(count+fade);
    uint32_t seed=721+layer;
    double low=0,bass=0,grain=0;
    for(int i=0;i<count+fade;i++){
        double t=i*(2*M_PI/rate);
        seed=seed*1664525u+1013904223u;
        double noise=double(seed>>8)/8388608.-1;
        low+=(noise-low)*(layer==Water?.52:.09);
        bass+=(low-bass)*.018;
        grain+=(noise-grain)*.002;
        double rotor=82*t+.09*sin(9*t);
        if(layer==Motor)samples[i]=.54*sin(rotor)+.27*sin(2*rotor)+.12*sin(7*rotor)+.07*sin(8*rotor)+low*.19;
        else if(layer==Water)samples[i]=(low-bass)*(.68+.17*sin(4*t)+grain*3)+.6*bass;
        else samples[i]=(low-.7*bass)*(.7+.12*sin(6*t)+grain*2);
    }
    for(int i=0;i<fade;i++){
        double a=double(i)/fade;samples[i]=samples[i]*a+samples[count+i]*(1-a);
    }
    return monoLoop(samples,count,rate);
}
struct Mix {double pitch=1,gain[Layers]{};};
static Mix mixCart(const Golf &g){
    Mix m;
    if(g.phase!=Golf::Drive&&g.phase!=Golf::Bail)return m;
    double speed=std::hypot(g.vel.x,g.vel.z);
    double drive=std::min(1.,std::abs(dot(g.vel,g.forward()))/13.);
    double fade=exp(-1.55*g.age);
    m.pitch=.57+1.33*drive;
    m.gain[Motor]=.135*sqrt(drive)*fade*(std::abs(g.roll)>.35?.22:1.);
    if(g.air>0)return m;
    double wet=Golf::smooth(-g.pos.y/.18);
    double slip=std::min(1.,std::abs(dot(g.vel,g.right()))/4.);
    double moving=fade*std::min(1.,speed/8.);
    m.gain[Tyres]=moving*(1-wet)*(.18+.13*Golf::sand(g.pos)+.15*slip);
    m.gain[Water]=moving*wet*.46;
    return m;
}
static void sound(bool active){
    static AVAudioPlayer *loops[Layers];
    Mix m=active?mixCart(roundGolf):Mix{};
    for(int k=0;k<Layers;k++){
        AVAudioPlayer *p=loops[k];
        if(m.gain[k]<.002){
            if(p.playing)[p pause];
            continue;
        }
        if(!p){
            loops[k]=p=[[AVAudioPlayer alloc] initWithData:wave(Layer(k)) error:nil];
            p.enableRate=YES;p.numberOfLoops=-1;
        }
        p.rate=k==Motor?m.pitch:.78+.26*m.pitch;
        float volume=m.gain[k]*(Booth::host.playing?.38:1.);
        if(!p.playing){p.volume=0;[p play];}
        [p setVolume:volume fadeDuration:.035];
    }
}
}

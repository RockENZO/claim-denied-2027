#pragma once
// Tyres, reduction gear and bow wave share the cart's motion, never the driver's.
namespace Links {
enum Layer {Motor,Tyres,Water,Planks,Layers};
// Boards knocking one after another under four tyres: 32 of them in two seconds, which is a cart at about 3 m/s.
static NSData *rattling(){
    constexpr int rate=22050,count=2*rate,knocks=32;std::vector<float> x(count);uint32_t seed=97;
    auto noise=[&]{seed=seed*1664525u+1013904223u;return double(seed>>8)/8388608.-1;};
    for(int k=0;k<knocks;k++){
        double at=(k+.5+.16*noise())*count/knocks,loud=.55+.35*std::abs(noise()),tone=118*(1+.16*noise()),ring=tone*2.76,slap=.5+.3*noise();
        // Wraps round, so the loop has no seam.
        for(int i=0;i<rate/5;i++){double t=double(i)/rate;x[(int(at)+i)%count]+=loud*(std::sin(2*M_PI*tone*t)*std::exp(-t*26)+.45*std::sin(2*M_PI*ring*t)*std::exp(-t*48)+slap*noise()*std::exp(-t*230));}
    }
    return monoLoop(x,count,rate);
}
static NSData *wave(Layer layer){
    if(layer==Planks)return rattling();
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
struct Mix {double pitch=1,patter=1,gain[Layers]{};};
static Mix mixCart(const Golf &g){
    Mix m;
    if(g.phase!=Golf::Drive&&g.phase!=Golf::Bail)return m;
    double speed=std::hypot(g.vel.x,g.vel.z);
    double drive=std::min(1.,std::abs(dot(g.vel,g.forward()))/13.);
    double fade=exp(-1.55*g.age);
    m.pitch=.57+1.33*drive;
    m.gain[Motor]=.135*sqrt(drive)*fade*(std::abs(g.roll)>.35?.22:1.);
    if(g.air>0)return m;
    double wet=Golf::smooth(-g.pos.y/.18);const bool deck=Golf::spans(g.pos)&&g.pos.y>Golf::bridgeTop-.12;
    double slip=std::min(1.,std::abs(dot(g.vel,g.right()))/4.);
    double moving=fade*std::min(1.,speed/8.);
    m.patter=std::clamp(speed/3.,.5,2.);
    m.gain[Planks]=deck?fade*std::min(1.,speed/5.)*.42:0;
    m.gain[Tyres]=(deck?.25:1.)*moving*(1-wet)*(.18+.13*Golf::sand(g.pos)+.15*slip);
    m.gain[Water]=moving*wet*.46;
    return m;
}
// Chain link struck once: the posts ring low, the mesh jangles in a run of small knocks that thin out as the wire swings.
static NSData *jangle(){
    constexpr int rate=22050,count=rate*14/10;std::vector<float> x(count);uint32_t seed=4711;
    auto noise=[&]{seed=seed*1664525u+1013904223u;return double(seed>>8)/8388608.-1;};
    static constexpr double post[]={143,391,768,1270},link[]={2140,2870,3410,4290,5230,6170};
    for(int i=0;i<count;i++){double t=double(i)/rate;for(int k=0;k<4;k++)x[i]+=.30/(k+1)*std::sin(2*M_PI*post[k]*t)*std::exp(-t*(4.5+3*k));x[i]+=.5*noise()*std::exp(-t*70);}
    for(int hit=0;hit<46;hit++){
        double u=hit/46.,at=.006+1.05*u*u+.012*noise(),loud=.34*std::exp(-3.1*u)*(.6+.4*std::abs(noise()));double tone=link[hit%6]*(1+.05*noise());
        for(int i=std::max(0,int(at*rate));i<count;i++){double t=double(i)/rate-at;if(t<0)continue;if(t>.09)break;x[i]+=loud*std::exp(-t*62)*(.62*std::sin(2*M_PI*tone*t)+.38*std::sin(2*M_PI*tone*1.507*t));}
    }
    for(int i=0;i<count;i++)x[i]*=std::min(1.,(count-i)/(.05*rate));
    return monoLoop(x,count,rate);
}
static float jangleLevel(const Golf::Dent &d){return float(.75*std::sqrt(std::min(1.,d.depth/.55)));}
// A body against stone, short and dull, or against the planked side of the ship, which booms behind the slap.
static NSData *bump(bool hull){
    constexpr int rate=22050,count=rate*7/10;std::vector<float> x(count);uint32_t seed=hull?311:187;double low=0;
    for(int i=0;i<count;i++){
        seed=seed*1664525u+1013904223u;double t=double(i)/rate,noise=double(seed>>8)/8388608.-1;low+=(noise-low)*(hull?.16:.10);
        x[i]=low*1.9*std::exp(-t*(hull?38:30))+.75*std::sin(2*M_PI*(hull?74:58)*t-3*std::exp(-t*40))*std::exp(-t*(hull?8.5:24));
        if(hull)for(int k=0;k<3;k++){static constexpr double f[]={131,212,337};x[i]+=.28/(k+1)*std::sin(2*M_PI*f[k]*t)*std::exp(-t*(10+5*k));}
        x[i]*=std::min(1.,t/.0015)*std::min(1.,(count-i)/(.05*rate));
    }
    return monoLoop(x,count,rate);
}
static float bumpLevel(const Golf::Thud &d){return float(.9*std::sqrt(std::min(1.,d.hard/12)));}
static void sound(bool active){
    static AVAudioPlayer *bumps[2];static double felt=-9;
    if(active&&roundGolf.thud.time!=felt){
        felt=roundGolf.thud.time;auto &p=bumps[roundGolf.thud.hull];
        if(felt>0&&roundGolf.clock-felt<.25){if(!p)p=[[AVAudioPlayer alloc]initWithData:bump(roundGolf.thud.hull) error:nil];p.currentTime=0;p.volume=bumpLevel(roundGolf.thud)*(Booth::host.playing?.5:1);[p play];}
    }
    static AVAudioPlayer *wire;static double heard=-9;
    if(active&&roundGolf.dent.time!=heard){
        heard=roundGolf.dent.time;
        if(heard>0&&roundGolf.clock-heard<.25){if(!wire)wire=[[AVAudioPlayer alloc]initWithData:jangle() error:nil];wire.currentTime=0;wire.volume=jangleLevel(roundGolf.dent)*(Booth::host.playing?.5:1);[wire play];}
    }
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
        p.rate=k==Motor?m.pitch:k==Planks?m.patter:.78+.26*m.pitch;
        float volume=m.gain[k]*(Booth::host.playing?.38:1.);
        if(!p.playing){p.volume=0;[p play];}
        [p setVolume:volume fadeDuration:.035];
    }
}
}

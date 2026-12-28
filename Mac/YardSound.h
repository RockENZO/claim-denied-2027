#pragma once
// Glass, water, a car horn, sheet metal, a body on the ground and the boom of a countdown, synthesised so no audio asset is needed.
static NSSound *yardSound(int kind){
    static NSSound *bank[9];if(bank[kind])return bank[kind];
    constexpr int rate=22050;static constexpr double lengths[]={.9,1.1,.75,.7,.5,.6,.55,.55,.40};int count=int(rate*lengths[kind]);
    std::vector<int16_t> pcm(count);unsigned seed=97;auto noise=[&]{seed=seed*1664525+1013904223;return double(seed>>8)/8388608.-1;};
    double low=0,band=0;
    for(int i=0;i<count;i++){
        double t=double(i)/rate,v=0;
        if(kind==0){
            // A crack, then shards ringing at unrelated pitches as they land.
            v=noise()*exp(-t*38)*.8;
            for(int k=0;k<14;k++){double at=.02+.045*k+.012*sin(k*7.),u=t-at;if(u>0)v+=.17*sin(6.2832*(2300+430*k%3900)*u)*exp(-u*(26+k));}
        }else if(kind==1){
            // Slap, then noise whose pitch falls as the hole closes, with a few bubbles.
            double cut=.04+.30*exp(-t*5);low+=cut*(noise()-low);band+=.02*(low-band);
            v=(low-band)*(1.6*exp(-t*3.4)+exp(-t*24));
            for(int k=0;k<5;k++){double u=t-.28-.11*k;if(u>0)v+=.12*sin(6.2832*(260+60*k+500*u)*u)*exp(-u*22);}
        }else if(kind==3){
            // Weight into a door: a low thump, the panel booming, trim rattling after it.
            low+=.12*(noise()-low);v=1.1*sin(6.2832*(62+70*exp(-t*30))*t)*exp(-t*13)+low*2.2*exp(-t*20);
            for(double f:{143.,227.,391.,618.})v+=.14*sin(6.2832*f*t+f)*exp(-t*(7+f*.02));
            for(int k=0;k<6;k++){double u=t-.09-.05*k-.01*(k*k%3);if(u>0)v+=.07*noise()*exp(-u*90);}
        }else if(kind==4){
            // Two short barks: a falling growl with breath over it.
            for(double at:{0.,.24}){double u=t-at;if(u<0||u>.17)continue;double f=620*exp(-u*5)+180,e=std::min(1.,u*140)*exp(-u*17);
                for(int h=1;h<7;h++)v+=e*.55/h*sin(6.2832*f*h*u);v+=e*.5*noise();}
        }else if(kind==5){
            // Chain links and a sprung steel ring.
            for(int k=0;k<11;k++){double u=t-.032*k-.008*sin(k*5.);if(u>0)v+=.16*sin(6.2832*(1700+370*(k*k%7))*u)*exp(-u*60);}
            v+=.2*sin(6.2832*410*t)*exp(-t*9);
        }else if(kind==6){
            // Leaves and snapping twigs.
            low+=.55*(noise()-low);v=(noise()-low)*.5*std::min(1.,t*60)*exp(-t*7)*(.6+.4*sin(t*71)*sin(t*43));
            for(double at:{.03,.09,.17,.26}){double u=t-at;if(u>0)v+=.35*noise()*exp(-u*190);}
        }else if(kind==7){
            // Something large rushing up and stopping dead, as each number of the original does.
            double swell=t<.17?std::pow(t/.17,2.2):exp(-(t-.17)*15);low+=(.10+.35*swell)*(noise()-low);
            v=low*.95*swell;double u=t-.15;if(u>0)v+=.62*sin(6.2832*(44*u+1.7*(1-exp(-u*22))))*std::min(1.,u*90)*exp(-u*9);
        }else if(kind==8){
            // Meat and denim: a dull thump, the slap of cloth on top and a little grit after it.
            low+=.16*(noise()-low);band+=.45*(noise()-band);
            v=.78*sin(6.2832*(58*t+1.5*(1-exp(-t*45))))*std::min(1.,t*400)*exp(-t*17)+low*1.4*exp(-t*30)+band*.30*exp(-t*70)+band*.05*exp(-t*11)*(t>.04);
        }else{
            // Two reeds a third apart.
            double env=std::min(1.,t*60)*std::min(1.,(lengths[2]-t)*30);
            for(double f:{392.,494.})for(int h=1;h<6;h++)v+=env*.16/h*sin(6.2832*f*h*t);
        }
        pcm[i]=int16_t(std::clamp(v,-1.,1.)*26000);
    }
    NSMutableData *wav=[NSMutableData data];
    auto u32=[&](uint32_t v){[wav appendBytes:&v length:4];};auto u16=[&](uint16_t v){[wav appendBytes:&v length:2];};
    [wav appendBytes:"RIFF" length:4];u32(36+count*2);[wav appendBytes:"WAVEfmt " length:8];u32(16);u16(1);u16(1);u32(rate);u32(rate*2);u16(2);u16(16);
    [wav appendBytes:"data" length:4];u32(count*2);[wav appendBytes:pcm.data() length:count*2];
    return bank[kind]=[[NSSound alloc]initWithData:wav];
}
static void sayYard(int kind,double volume){auto s=yardSound(kind);if(s.playing)[s stop];s.volume=volume;[s play];}
static void hearYard(const Yard &y,int panes,int splashes,double horn,int struck,double bark,double rattle,double rustle){
    if(int(std::count_if(y.shattered.begin(),y.shattered.end(),[](double t){return t>0;}))>panes)sayYard(0,.6);
    if(y.splashes>splashes)sayYard(1,std::min(.8,.2+.03*y.splash[(y.splashes-1)%y.splash.size()].size));
    double last=-9;for(auto &v:y.traffic)last=std::max(last,v.horn);if(last>horn)sayYard(2,.35);
    if(y.bystanders()>struck)sayYard(3,.22);if(y.dog.bark>bark)sayYard(4,.4);if(y.rattle>rattle)sayYard(5,.3);if(y.rustle>rustle)sayYard(6,.35);
}
template<class Street> static void hearStreet(const Street &t,int strikes,double horn,int knocked,int people){
    // Bins boom, mailboxes ring, people mostly complain.
    if(t.kerb.bins()+t.kerb.mail()>knocked)sayYard(3,.5);else if(t.kerb.bystanders()>people)sayYard(3,.22);
    if(t.strikes>strikes)sayYard(3,.8);
    double last=-9;for(auto &c:t.cars)last=std::max(last,c.horn);if(last>horn)sayYard(2,.3);
}

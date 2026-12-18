#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
// Procedural stunt performers. A performer is fully determined by (cast, salt):
// saves store only those two numbers, so reloads and replays rebuild the same
// person and never re-roll. Casts 0-3 are the founding crew with authored values.
namespace Claims {
struct Performer {
    enum Base {Runner,Hiker,Boxer,Fisherman,BaseCount};
    int base=Runner;            // which scanned body to start from
    int first=0,last=0;         // indices into the name tables
    int age=34;
    double height=1.78,mass=79; // metres, kilograms
    double muscle=.45;          // 0 soft .. 1 athletic
    double girth=0;             // -1 slim .. 1 heavy, drives the bind-space build
    // Traits on a 0..1 scale unless noted. 0.5 is an average stunt hire.
    double toughness=.5;        // how much damage a hit does
    double balance=.5;          // how readily they stay upright
    double nerve=.5;            // how calm the face stays under strain
    double recovery=1;          // healing multiplier between takes (0.45 .. 1.3)
    double care=1;              // hospital cost multiplier (0.8 .. 1.5)
    float tint[3]={1,1,1};      // clothing tint for the shared scan
    uint32_t seed=0;
    bool founder=false;

    static constexpr const char *firsts[]={"Max","Kit","Sam","Vic","Dale","Rory","Gus","Lenny","Theo","Rocco","Hank","Moe",
        "Duke","Ziggy","Earl","Benny","Otis","Clint","Wes","Jojo","Nico","Abe","Ray","Lou","Sid","Tito","Cal","Booker"};
    static constexpr const char *lasts[]={"Bell","Fox","Vale","Reed","Mercer","Pike","Dunn","Hollis","Crane","Boone","Tully",
        "Marsh","Kowalski","Okafor","Brandt","Sato","Quinn","Varga","Delgado","Haskins","Lund","Petrov","Nash","Ruiz","Ferris","Abara"};
    static constexpr int firstCount=sizeof(firsts)/sizeof(*firsts),lastCount=sizeof(lasts)/sizeof(*lasts);

    // Founder crew: Max is the neutral reference so the career balance is unchanged for him.
    static Performer founderCast(int i){
        Performer p;p.founder=true;p.base=i;p.first=i;p.last=i;p.seed=uint32_t(i);
        switch(i){
            case Runner:break;
            case Hiker:p.age=29;p.height=1.80;p.mass=82;p.muscle=.5;p.girth=.1;p.toughness=.55;p.balance=.68;p.nerve=.6;p.recovery=1.1;p.care=.9;break;
            case Boxer:p.age=26;p.height=1.76;p.mass=84;p.muscle=.85;p.girth=.15;p.toughness=.78;p.balance=.6;p.nerve=.7;p.recovery=1.18;p.care=.85;break;
            default:p.base=Fisherman;p.age=64;p.height=1.74;p.mass=77;p.muscle=.3;p.girth=.2;p.toughness=.38;p.balance=.33;p.nerve=.82;p.recovery=.62;p.care=1.32;break;
        }
        return p;
    }
    struct Rng {
        uint64_t s;
        double uniform(){s=s*6364136223846793005ULL+1442695040888963407ULL;return double(s>>11)*(1./9007199254740992.);}
        double normal(){double u=std::max(1e-12,uniform()),v=uniform();return std::sqrt(-2*std::log(u))*std::cos(2*M_PI*v);}
    };
    static uint32_t mix(uint32_t a,uint32_t b){
        uint64_t x=(uint64_t(a)<<32)^b^0x9e3779b97f4a7c15ULL;
        x^=x>>33;x*=0xff51afd7ed558ccdULL;x^=x>>33;x*=0xc4ceb9fe1a85ec53ULL;x^=x>>33;
        return uint32_t(x);
    }
    static Performer make(int cast,uint32_t salt){
        if(cast>=0&&cast<4)return founderCast(cast);
        Performer p;p.seed=mix(salt,uint32_t(cast));
        Rng r{uint64_t(p.seed)*2654435761ULL+1};
        auto clamp=[](double x,double a,double b){return std::clamp(x,a,b);};
        // Age: stunt hires skew young, with a long tail of people who should know better.
        double u=r.uniform();
        p.age=int(19+44*(u<.5?std::sqrt(u*.5):1-std::sqrt((1-u)*.5)));
        // Each scanned body only suits a range of ages.
        double weights[BaseCount]={p.age>=24&&p.age<=58?1.:0.,p.age<=50?1.:0.,p.age<=38?1.:0.,p.age>=48?1.4:0.};
        double total=weights[0]+weights[1]+weights[2]+weights[3],pick=r.uniform()*total;
        p.base=Runner;
        for(int i=0;i<BaseCount;i++){if(pick<weights[i]){p.base=i;break;}pick-=weights[i];}
        p.height=clamp(1.77+.07*r.normal(),1.60,1.97);
        double ageing=std::max(0,p.age-35)/25.;
        p.muscle=clamp((p.base==Boxer?.78:.42)+.13*r.normal()-.18*ageing,.05,.98);
        double bmi=clamp((p.base==Boxer?26.:p.base==Fisherman?27.:24.8)+3*r.normal()+2*ageing,19.,36.);
        p.mass=bmi*p.height*p.height;
        p.girth=clamp((bmi-24.5)/9-.25*(p.muscle-.45),-.8,1.);
        p.toughness=clamp(.32+.32*p.muscle+.05*(bmi-24.5)/3+.12*r.normal()-.14*ageing,.05,.95);
        p.balance=clamp(.58+.14*r.normal()-.3*(p.height-1.77)-.18*ageing+.12*(p.muscle-.45)-.08*std::max(0.,p.girth),.05,.95);
        p.nerve=clamp(.5+.17*r.normal()+.12*ageing,.05,.95);
        p.recovery=clamp(1.05-.013*(p.age-30)+.12*r.normal()+.1*(p.muscle-.45),.45,1.3);
        p.care=clamp(.86+.011*std::max(0,p.age-30)+.02*std::max(0.,bmi-30)+.05*r.normal(),.8,1.5);
        // Founder names (the first four of each table) are never reused.
        p.first=4+int(r.uniform()*(firstCount-4))%(firstCount-4);
        p.last=4+int(r.uniform()*(lastCount-4))%(lastCount-4);
        // Workwear tee colours, as linear-ish albedo. Picked, then shaded slightly per hire.
        constexpr float tees[][3]={{.13f,.17f,.32f},{.42f,.10f,.11f},{.30f,.33f,.17f},{.62f,.47f,.15f},{.48f,.48f,.48f},
            {.07f,.07f,.08f},{.80f,.79f,.75f},{.33f,.48f,.62f},{.12f,.28f,.18f},{.55f,.25f,.13f},{.30f,.20f,.40f},{.12f,.36f,.38f},{.70f,.40f,.40f},{.85f,.62f,.20f}};
        const float *tee=tees[int(r.uniform()*14)%14];
        double shade=.85+.3*r.uniform();
        for(int i=0;i<3;i++)p.tint[i]=float(tee[i]*shade);
        return p;
    }
    // Gameplay hooks, all neutral (1.0) for the reference performer.
    double damageScale()const{return 1.25-.5*toughness;}
    double heft()const{return mass/79.;}
    double stature()const{return height/1.78;}
    double stressScale()const{return 1.25-.5*nerve;}
    // Rough 1..10 ratings for the HUD.
    static int rating(double x){return std::clamp(int(std::lround(x*10)),1,10);}
};
}

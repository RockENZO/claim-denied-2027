// What grows on the slope and what comes up off it. The original has green tufts and grey dry tangles round the slab and down both
// sides, and a landing puts up a cloud of tan dust that hides the performer for a moment and hangs there after he has rolled on.
namespace Scrub {
static double chance(double n){double x=std::sin(n*12.9898+4.1)*43758.5453;return x-std::floor(x);}
// A tuft of broad green blades leaning out from one root.
static void tuft(Painted &m,V root,double size,int seed){
    for(int i=0;i<26;i++){
        const double a=i*2.39996+seed,lean=.18+.75*chance(seed*31+i),tall=size*(.65+.5*chance(seed*17+i*3));
        const V out={std::cos(a),0,std::sin(a)};const V along=unit(out*lean+V{0,1-.45*lean,0})*tall;
        m.blade(root+out*(size*.06),along,V{-out.z,0,out.x}*(size*.055),unit(V{0,.8,0}-out*.5),i%3?0x4a6433:0x3d552b,i%4==0?0x9aa862:0x74904c);
    }
}
// A dry tangle: forked grey twigs, thicker than life so that they still read from the camera.
static void tangle(Painted &m,V root,double size,int seed){
    for(int i=0;i<30;i++){
        const double a=i*2.39996+seed*1.7,up=.15+.85*chance(seed*13+i);const V way=unit({std::cos(a),up,std::sin(a)});
        V from=root+V{0,.02,0};const int col=i%3?0xb3a792:0x958a78;
        for(int k=0;k<3;k++){
            const V bent=unit(way+V{chance(seed+i*7+k)-.5,.9*(chance(seed+i*5+k)-.55),chance(seed+i*3+k)-.5}*(.5+.5*k)),to=from+bent*(size*(.44-.08*k));
            m.tube(from,to,size*(.017-.004*k),size*(.013-.004*k),col,4);
            if(k){const V fork=unit(bent+V{chance(seed*3+i+k)-.5,.3,chance(seed*5+i+k)-.5}*1.5);m.tube(from,from+fork*(size*.26),size*.010,size*.004,col,3);}
            from=to;
        }
    }
}
static void plant(SCNNode *stage){
    Painted m;
    // Round the slab, where the opening shot shows them: out of its cracks at the rim and from the dirt beside it.
    tangle(m,{-2.9,Canyon::ground(-2.9,1.0),1.0},1.5,3);tangle(m,{-4.3,Canyon::ground(-4.3,2.4),2.4},1.25,8);tangle(m,{4.5,Canyon::ground(4.5,.2),.2},1.1,5);
    tuft(m,{-2.28,Canyon::slab-.05,2.9},.62,1);tuft(m,{-2.16,Canyon::slab-.05,2.2},.40,6);tuft(m,{3.16,Canyon::slab-.05,2.5},.60,2);tuft(m,{3.3,Canyon::slab-.06,3.3},.42,9);
    // Down both sides, clear of the boulders. Nobody trips over them.
    for(int i=0;i<44;i++){
        const double side=i%2?1:-1,d=4+i*2.9+2*chance(i+.5),x=side*(4.6+2.7*chance(i*3+.2));
        bool taken=false;for(auto &b:rocks)taken|=std::hypot(x-b.x,d-b.d)<b.r+.45;
        for(double at:Canyon::splits)taken|=std::abs(d-at)<1.2;
        if(taken)continue;
        const V root={x,Canyon::ground(x,-d)-.03,-d};const double size=.38+.34*chance(i*7+.9);
        if(i%5==2)tangle(m,root,size*1.5,i);else tuft(m,root,size,i);
    }
    auto g=m.made();g.firstMaterial.selfIllumination.contents=rgb(0x1c1c1a);auto n=[SCNNode nodeWithGeometry:g];n.name=@"scrub";[stage addChildNode:n];
}
// Clouds of dust. Kept here and not in the run: each sync looks whether the last hit is a new one, and time running backwards
// (a replay, another take) clears the air.
struct Cloud {V at,drift;double time=-9,size=0;};
constexpr int clouds=6,puffs=7;
static Cloud air[clouds];static SCNNode *sprite[clouds][puffs];static SCNMaterial *haze;static int next=0;static double seen=-9,clock=0;
static constexpr double lasts=1.5;
static void make(SCNNode *stage){
    plant(stage);
    static NSImage *soft=drawn(128,128,^{
        CGFloat at[]={0,.5,1};
        auto fade=[[NSGradient alloc]initWithColors:@[[NSColor colorWithWhite:1 alpha:.85],[NSColor colorWithWhite:1 alpha:.38],[NSColor colorWithWhite:1 alpha:0]] atLocations:at colorSpace:NSColorSpace.sRGBColorSpace];
        [fade drawFromCenter:NSMakePoint(64,64) radius:0 toCenter:NSMakePoint(64,64) radius:64 options:0];
    });
    haze=[SCNMaterial material];haze.diffuse.contents=soft;haze.lightingModelName=SCNLightingModelConstant;haze.writesToDepthBuffer=NO;haze.doubleSided=YES;
    auto card=[SCNPlane planeWithWidth:2 height:2];card.firstMaterial=haze;
    for(auto &cloud:sprite)for(auto &n:cloud){n=[SCNNode nodeWithGeometry:card];n.constraints=@[[SCNBillboardConstraint billboardConstraint]];n.castsShadow=NO;n.renderingOrder=10;n.hidden=YES;[stage addChildNode:n];}
    for(auto &q:air)q=Cloud{};seen=-9;
}
static void sync(const Canyon &c,bool night){
    haze.multiply.contents=night?rgb(0x94826a):rgb(0xd9b98c);
    if(c.time<clock-1e-6||c.state!=Canyon::Flying&&c.time<.01){for(auto &q:air)q=Cloud{};seen=-9;}
    clock=c.time;
    if(c.last>seen+1e-6&&c.time-c.last<.2){
        // A hard landing makes a big one. Scuffs close together share theirs.
        const double size=std::clamp(c.hitSpeed/9.,0.,1.);
        if(size>.28&&(c.last-seen>.16||size>.6)){V at=c.hitLocation;at.y=std::max(Canyon::ground(at.x,at.z),at.y-.25);V drift=(c.man.body[0]-c.man.prev[0])*(.45/dt);drift.y=0;if(drift.len()>4)drift=unit(drift)*4;air[next]={at,drift,c.last,size};next=(next+1)%clouds;seen=c.last;}
    }
    for(int k=0;k<clouds;k++){
        // It goes a little way along with him, then hangs. Close to the lens it thins out instead of filling the picture.
        const auto &q=air[k];const double age=c.time-q.time;const bool on=age>=0&&age<lasts;V mid=q.at+q.drift*((1-std::exp(-2.2*std::max(0.,age)))/2.2);
        mid.y+=Canyon::ground(mid.x,mid.z)-Canyon::ground(q.at.x,q.at.z);const double clear=Game::ease((simd_distance(point(mid),lens.simdPosition)-1.4)/1.6);
        for(int j=0;j<puffs;j++){
            auto n=sprite[k][j];n.hidden=!on;if(!on)continue;
            const double a=j*2.4+k,wide=(.15+.55*q.size)*(1-std::exp(-age*3.2))*(.45+.55*chance(j+k*9)),grow=(.18+.40*q.size)*(.55+1.1*std::sqrt(age/lasts));
            n.position=xyz(mid+V{std::cos(a)*wide,.10+grow*.45+(.12+.22*chance(j*5+k))*age,std::sin(a)*wide});
            n.scale=xyz({grow,grow*.82,grow});n.opacity=clear*(.30+.42*q.size)*std::min(1.,age*14)*std::pow(1-age/lasts,1.3);
        }
    }
}
}

// The district after dark. Same street, same rooms: a night copy of the sky, lamps on the kerb,
// people at home behind the windows. In daylight everything here is hidden except the lamp posts.
static SCNNode *lateLights,*curbLamp,*nightDome,*headlights;
static int stageClock=Schedule::morning;   // what the set shows. Runs behind the real clock while the screen goes dark.
static int wallClock(){return stageClock;}
static double darkness(){Schedule s;s.clock=stageClock;return Schedule::darkness(s.hour());}
// Time passing off camera: down to black and back.
static void blink(){
    if(restFade>0&&motion.enabled)overlay(0,0,1280,720,blackInk,.96*motion.envelope(1-restFade,1,.22,.54));
}
static double hash1(int n){return (Schedule::mix(0x51ed,uint32_t(n))&0xffff)/65536.;}
// Repaint the dusk photograph: dark towers, a few rooms still working late, stars where there was sky.
static NSImage *nightCity(){
    constexpr int W=2048,H=1024;
    auto make=[]{return [[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:W pixelsHigh:H bitsPerSample:8 samplesPerPixel:4
        hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:4*W bitsPerPixel:32];};
    auto rep=make();
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [surface(@"Sky") drawInRect:NSMakeRect(0,0,W,H)];
    [NSGraphicsContext restoreGraphicsState];
    auto px=rep.bitmapData;
    std::vector<float> lum(W*H);
    for(int i=0;i<W*H;i++)lum[i]=(.30f*px[4*i]+.59f*px[4*i+1]+.11f*px[4*i+2])/255.f;
    // The first thing darker than the sky, coming down each column, is a roofline.
    std::vector<int> roof(W);
    for(int x=0;x<W;x++){
        int y=int(.24*H);while(y<int(.505*H)&&lum[y*W+x]>.31f)y++;
        roof[x]=y;
    }
    auto put=[&](int x,int y,double r,double g,double b){
        auto p=px+4*(y*W+(x+W)%W);double v[]={r,g,b};
        for(int c=0;c<3;c++)p[c]=(unsigned char)std::clamp(p[c]+255*v[c],0.,255.);
    };
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        auto p=px+4*(y*W+x);double L=lum[y*W+x],v=double(y)/H;
        if(y<roof[x]){
            double glow=std::exp(-std::pow((v-.485)/.085,2));
            p[0]=std::clamp(255*(.020+.040*L+.125*glow),0.,255.);
            p[1]=std::clamp(255*(.030+.055*L+.078*glow),0.,255.);
            p[2]=std::clamp(255*(.062+.095*L+.052*glow),0.,255.);
        }else{
            // Haze at street level, so the towers do not end on a ruled line.
            double haze=std::exp(-std::pow((v-.485)/.028,2))*std::clamp((L-.16)/.2,0.,1.);
            p[0]=255*std::min(1.,L*.105+.085*haze);p[1]=255*std::min(1.,L*.122+.062*haze);p[2]=255*std::min(1.,L*.175+.060*haze);
        }
    }
    for(int k=0;k<1500;k++){
        int x=int(hash1(k*3)*W),y=int(std::pow(hash1(k*3+1),.8)*.44*H);if(y>=roof[x]-6)continue;
        double b=(.16+.62*std::pow(hash1(k*3+2),5))*(1-.8*y/(.44*H));
        put(x,y,b,b,b*1.08);if(b>.42){put(x+1,y,b*.4,b*.4,b*.45);put(x-1,y,b*.4,b*.4,b*.45);}
    }
    // Windows, in floors, only where a dark wall fills the whole cell.
    for(int y=int(.30*H);y<int(.60*H);y+=9)for(int x=0;x+7<W;x+=7){
        if(hash1(x*977+y)>.17)continue;
        bool wall=true;for(int j=0;j<7&&wall;j+=3)for(int i=0;i<6;i+=5)wall&=y+j>roof[x+i]+3&&lum[(y+j)*W+x+i]<.33f;
        if(!wall)continue;
        double b=.30+.5*hash1(x*31+y*7);bool cold=hash1(x+y*331)<.16;
        for(int j=1;j<5;j++)for(int i=1;i<4;i++)put(x+i,y+j,b*(cold?.62:1.),b*(cold?.78:.68),b*(cold?1.:.30));
    }
    auto image=[[NSImage alloc]initWithSize:NSMakeSize(W,H)];[image addRepresentation:rep];return image;
}
static void nightSky(SCNNode *day){
    auto ball=[SCNSphere sphereWithRadius:103];auto m=ball.firstMaterial;
    m.lightingModelName=SCNLightingModelConstant;m.doubleSided=YES;m.writesToDepthBuffer=NO;m.diffuse.contents=nightCity();
    nightDome=[SCNNode nodeWithGeometry:ball];nightDome.castsShadow=NO;nightDome.renderingOrder=-99;nightDome.hidden=YES;
    [day addChildNode:nightDome];
}
// Additive pool of light lying on the ground.
static SCNNode *pool(SCNNode *parent,V at,double w,double d,int color,double strength){
    static NSMutableDictionary *paints=[NSMutableDictionary dictionary];
    NSString *key=[NSString stringWithFormat:@"%06x-%.2f",color,strength];SCNMaterial *m=paints[key];
    if(!m){
        m=[SCNMaterial material];m.lightingModelName=SCNLightingModelConstant;m.blendMode=SCNBlendModeAdd;m.writesToDepthBuffer=NO;
        m.diffuse.contents=drawn(128,128,^{
            [rgb(0) setFill];NSRectFill(NSMakeRect(0,0,128,128));
            NSColor *hot=[rgb(0) blendedColorWithFraction:strength ofColor:rgb(color)],*mid=[rgb(0) blendedColorWithFraction:strength*.38 ofColor:rgb(color)];
            [[[NSGradient alloc]initWithColorsAndLocations:hot,0.,mid,.45,rgb(0),1.,nil] drawFromCenter:NSMakePoint(64,64) radius:0 toCenter:NSMakePoint(64,64) radius:63 options:0];
        });
        // With an alpha the haze is added over the whole plane, and its edge shows on dark ground. Nothing is left before the plane ends.
        m.shaderModifiers=@{SCNShaderModifierEntryPointFragment:@"#pragma body\n_output.color=float4(_output.color.rgb*(1.0-smoothstep(0.55,0.95,2.0*length(_surface.diffuseTexcoord-float2(0.5)))),0.0);"};
        paints[key]=m;
    }
    auto n=[SCNNode nodeWithGeometry:[SCNPlane planeWithWidth:w height:d]];n.geometry.firstMaterial=m;
    n.position=xyz(at);n.eulerAngles=xyz({-M_PI_2,0,0});n.castsShadow=NO;[parent addChildNode:n];return n;
}
static SCNMaterial *shining(int color){
    static NSMutableDictionary *paints=[NSMutableDictionary dictionary];
    if(SCNMaterial *m=paints[@(color)])return m;
    auto m=[SCNMaterial material];m.lightingModelName=SCNLightingModelConstant;m.diffuse.contents=rgb(color);
    paints[@(color)]=m;return m;
}
// What the neighbours do in the evening. Mostly curtains.
static SCNMaterial *evening(int kind){
    static SCNMaterial *rooms[5];if(rooms[kind])return rooms[kind];
    auto m=[SCNMaterial material];m.lightingModelName=SCNLightingModelConstant;
    m.diffuse.contents=drawn(256,256,^{
        bool tv=kind==3;
        NSColor *top=rgb(tv?0x3d5f8e:kind==1?0x9c6a35:0xd79a4e),*low=rgb(tv?0x16243c:kind==1?0x5c3a1e:0x8a5426);
        [[[NSGradient alloc]initWithStartingColor:top endingColor:low] drawInRect:NSMakeRect(0,0,256,256) angle:90];
        if(!tv){inkRect(150,58,34,26,0xffe2a4);inkRect(165,84,4,60,0x4a2f1a);}
        inkRect(0,196,256,60,0x3a2415,.7);
        if(kind==2||kind==4){
            // Somebody home. The second one has clearly been in the show.
            auto at=NSMakeRect(82,92,38,44);[rgb(0x24160e) setFill];[[NSBezierPath bezierPathWithOvalInRect:at] fill];
            [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(62,138,78,130) xRadius:26 yRadius:26] fill];
            if(kind==4){inkRect(80,98,42,9,0xe8dcc4);inkRect(150,120,9,136,0x24160e);inkRect(136,118,36,9,0x24160e);}
        }
        for(int side:{0,1})for(int i=0;i<4;i++)inkRect(side?256-13*(i+1):13*i,0,12,256,i%2?0xb98a5e:0xa3744c,tv?.35:.92);
    });
    return rooms[kind]=m;
}
static void litWindow(SCNNode *lit,V at,double w,double h,double yaw,int seed){
    double roll=hash1(seed);if(roll>=.36)return;
    int kind=roll<.13?0:roll<.23?1:roll<.27?2:roll<.33?3:4;
    auto n=[SCNNode nodeWithGeometry:[SCNPlane planeWithWidth:w height:h]];n.geometry.firstMaterial=evening(kind);
    n.position=xyz(at);n.eulerAngles=xyz({0,yaw,0});n.castsShadow=NO;[lit addChildNode:n];
}
// Merged on its own: flattening drops lights that hang under a turned parent.
static void litHouse(V site,double yaw,int seed){
    auto lot=[SCNNode node];
    int k=0;for(double x:{-3.81,-1.85,1.85,3.81}){int at=seed*16+k++;litWindow(lot,{x,1.65,3.662},1.41,1.35,0,9000+at);}
    oval(lot,{0,2.66,3.9},{.09,.07,.09},0).geometry.firstMaterial=shining(0xffe0a0);
    pool(lot,{0,.235,4.5},3.4,3.0,0xffa850,.42);
    auto flat=lot.flattenedClone;flat.position=xyz(site);flat.eulerAngles=xyz({0,yaw,0});[lateLights addChildNode:flat];
}
static void signGlow(SCNNode *lit,int side,double z,int color,bool cross){
    pool(lit,{side*8.2,.071,z},6.6,11.5,color,.62);
    pool(lit,{side*8.6,.074,z},4.6,8.4,0xffd9a0,.24);
    if(!cross)return;
    // The ward never closes.
    for(V s:{V{.53,3,.94},V{.53,.94,3}}){auto n=box(lit,{side*12.,6,z},s,0);n.geometry.firstMaterial=shining(0xe5203f);}
}
static void lampPosts(SCNNode *square,SCNNode *lit){
    for(int i=0;i<District::lamps;i++){
        double s=District::lampSide(i),x=s*District::lampX,z=-(District::lampFirst+District::lampGap*i);
        box(square,{x,.16,z},{.30,.22,.30},0x3b3f42,.03);
        pipe3(square,{x,.2,z},{x,5.1,z},.062,0x454a4d);
        pipe3(square,{x,5.08,z},{x-s*1.75,5.42,z},.045,0x454a4d);
        box(square,{x-s*1.95,5.41,z},{.62,.11,.25},0x363a3d,.03);
        auto bulb=box(lit,{x-s*1.95,5.345,z},{.46,.03,.19},0);bulb.geometry.firstMaterial=shining(0xffe3ac);
        pool(lit,{x-s*2.2,.075,z},12.4,14.,0xff9d45,.52);
        pool(lit,{x-s*2.,.078,z},5.8,6.4,0xffc884,.34);
    }
}
static void headlamps(SCNNode *car){
    headlights=node(car,nil,{},0);
    for(double side:{-1.,1.}){
        pool(headlights,{side*.7,.03,-7.2},3.6,11.4,0xfff0cf,.72);
        oval(headlights,{side*.56,.60,-1.97},{.10,.07,.02},0).geometry.firstMaterial=shining(0xfff6df);
        oval(headlights,{side*.60,.66,1.99},{.10,.05,.02},0).geometry.firstMaterial=shining(0xff2a1e);
    }
}
static NSColor *blend(int day,int night,double n){return [rgb(day) blendedColorWithFraction:n ofColor:rgb(night)];}
static void lightTown(const District &d,V p){
    double n=darkness(),low=4*n*(1-n);   // low: the sun near the horizon
    auto mix=[&](double a,double b){return a+(b-a)*n;};
    townFill.light.intensity=d.indoors?mix(442,205):mix(690,300);
    townFill.light.color=blend(d.indoors?0xe3e8ff:0xffffff,0x8ea3dc,n);
    townSun.light.intensity=d.indoors?mix(1450,190):mix(1120,270);
    townSun.light.color=[blend(0xffd7aa,0x9db4f2,n) blendedColorWithFraction:.7*low ofColor:rgb(0xff8a4a)];
    neighborhood.lightingEnvironment.intensity=mix(1,.27);
    neighborhood.fogColor=[blend(0xd8c5ae,0x111723,n) blendedColorWithFraction:.45*low ofColor:rgb(0x9a6a58)];
    neighborhood.fogEndDistance=mix(120,290);
    nightDome.hidden=n<=0;nightDome.opacity=Game::ease(n);
    lateLights.hidden=n<=.1||d.indoors;lateLights.opacity=Game::ease((n-.1)/.6);
    headlights.hidden=n<=.1||!d.driving;headlights.opacity=lateLights.opacity;
    // One real lamp follows along, always the nearest post. It is out before the next one takes over.
    int i=d.lamp();double s=District::lampSide(i);
    V at={s*(District::lampX-1.95),4.9,-(District::lampFirst+District::lampGap*i)};
    double far=std::abs(p.z-at.z)/(District::lampGap*.5);
    curbLamp.position=xyz(at);curbLamp.light.intensity=d.indoors?0:900*n*Game::ease(1.15-far);
}

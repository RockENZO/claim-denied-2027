static constexpr size_t skyBit=1<<9;
static void unmirrored(SCNNode *n,bool on){
    [n enumerateHierarchyUsingBlock:^(SCNNode *k,BOOL*){k.categoryBitMask=on?skyBit:1;}];
}
// A window pane with a live planar reflection of the lit room, actor included.
// An upright mirror adds its picture on top of the view, so the skyline still shows through.
// SceneKit drops the reflection as soon as the material has a shader modifier: size it, don't trim it.
static SCNNode *pane(SCNNode *room,V centre,double w,double h,double strength){
    auto f=[SCNFloor floor];
    f.width=w/2;f.length=h/2;   // measured: drawn at twice the nominal size
    f.reflectivity=strength;f.reflectionFalloffEnd=0;f.reflectionResolutionScaleFactor=.5;
    f.reflectionCategoryBitMask=~size_t(skyBit);   // the set has no fourth wall, keep the sky out of the mirror
    auto n=node(room,f,centre,0);n.eulerAngles=xyz({M_PI_2,0,0});n.castsShadow=NO;n.renderingOrder=5;
    auto m=f.firstMaterial;m.lightingModelName=SCNLightingModelConstant;m.blendMode=SCNBlendModeAdd;
    m.writesToDepthBuffer=NO;return n;
}
// The wall behind the camera, which only the glass can see. Without it the mirror fills the open side of the
// set with a second, brighter sky: the category mask does not keep the panorama out.
static void fourthWall(SCNNode *room){
    auto n=node(room,[SCNPlane planeWithWidth:80 height:60],{0,0,9},0x0d0a08);n.eulerAngles=xyz({0,M_PI,0});
    n.geometry.firstMaterial.lightingModelName=SCNLightingModelConstant;n.castsShadow=NO;
}
static void openBay(SCNNode *r){
    int bronze=0x392d25;
    // One panel is slid back over its neighbour. A flush sill marks the opening.
    double from=District::doorLeft,to=District::doorRight,parked=from-1.91;
    box(r,{(from-5.875)/2,.035,-3.56},{from+5.875,.07,.14},bronze);
    box(r,{(to+5.875)/2,.035,-3.56},{5.875-to,.07,.14},bronze);
    box(r,{(from+to)/2,.003,-3.60},{to-from,.012,.22},0x6d5a4b);
    for(double x:{parked+.03,from-.02})box(r,{x,1.70,-3.475},{.05,3.24,.05},bronze);
    for(double y:{.09,3.28})box(r,{parked+.955,y,-3.475},{1.91,.055,.05},bronze);
    box(r,{from-.075,1.05,-3.438},{.022,.34,.03},0xb09b7c,.008);
}
// Everything beyond the glass. The walkable part is District::outside(): the furniture stands at its edges.
// Kept apart from the room because a mirror pass also draws what stands behind the mirror.
static SCNNode *terrace(){
    constexpr auto stone=RoomFinish::Stone,oak=RoomFinish::Oak;
    int bronze=0x392d25,walnut=0x795238;
    auto r=[SCNNode node],soft=[SCNNode node];
    for(int i=0;i<24;i++)finishBox(r,{0,-.065,-3.68-i*.16},{12,.11,.158},walnut,oak);
    for(int i=-4;i<=4;i++)box(r,{i*1.55,.54,-6.76},{.028,1.08,.028},bronze);
    pipe3(r,{-6,District::railY,District::rail},{6,District::railY,District::rail},District::railR,bronze);
    for(int i=0;i<18;i++){
        double a=i*2.4;
        V pot={1.69,-.03,-4.84};
        if(!i)node(r,[SCNCylinder cylinderWithRadius:.35 height:.56],pot+V{0,.28,0},0x57473f);
        V top=pot+V{.68*cos(a),.96+.094*i,.64*sin(a)};
        pipe3(r,pot+V{0,.53,0},top,.012,0x464527);
        auto leaf=oval(r,top,{.135,.51,.039},i%2?0x475a37:0x637548);
        leaf.eulerAngles=xyz({.88*sin(a),a*.33,-.93*cos(a)});
    }
    for(double y:{.14,.32,.50,.68,.86})pipe3(r,{-5.9,y,-6.76},{5.9,y,-6.76},.0055,0x6f665c);
    // Daybed at the fireplace end.
    finishBox(r,{-4.42,.17,-5.23},{1.72,.2,2.3},0x5b4231,oak,.02);
    for(double x:{-5.1,-3.74})for(double z:{-6.2,-4.26})box(r,{x,.035,z},{.07,.09,.07},bronze);
    Textile::cushion(soft,{-4.42,.365,-5.23},{1.66,.2,2.22},0xc9bda8,{},1);
    Textile::cushion(soft,{-4.83,.60,-4.36},{.58,.46,.17},0x7d4a34,{-.42,.16,0},2);
    Textile::cushion(soft,{-4.08,.60,-4.35},{.56,.46,.17},0xb7a892,{-.38,-.12,0},3);
    Textile::throwOver(soft,{-4.42,.472,-5.92},1.78,.62,.05,.30,0x4f6260,0xd8cdb6);
    // A planter of grass between the big pot and the railing closes the bedroom end.
    finishBox(r,{1.52,.24,-6.12},{.52,.52,1.04},0x8b7c6c,stone,.02);
    box(r,{1.52,.49,-6.12},{.44,.03,.96},0x2c231c);
    for(int i=0;i<64;i++){
        double a=i*2.4,h=.42+.2*std::sin(i*1.7);
        V foot={1.52+.18*std::sin(i*5.3),.49,-6.55+.86*i/63.};
        pipe3(r,foot,foot+V{.13*std::cos(a),h,.13*std::sin(a)},.0065,i%3?0x6f7d4c:0x8d8a52);
    }
    // Side table, a mug, and an ashtray nobody admits to.
    node(r,[SCNCylinder cylinderWithRadius:.2 height:.03],{-3.53,.43,-3.98},0x3f342c);
    node(r,[SCNCylinder cylinderWithRadius:.02 height:.42],{-3.53,.21,-3.98},bronze);
    node(r,[SCNCylinder cylinderWithRadius:.036 height:.09],{-3.57,.49,-3.95},0xd8cdb6);
    auto deck=r.flattenedClone;[deck addChildNode:soft.flattenedClone];
    unmirrored(deck,true);return deck;
}
// Gas and water, synthesised like the shoe scrape. Seamless two second loops.
static std::vector<float> kitchenLoop(bool water){
    constexpr int rate=22050,count=rate*2,fade=2205;
    std::vector<float> x(count+fade);uint32_t seed=water?0x7a3:0x2c9;
    auto next=[&]{seed=seed*1664525u+1013904223u;return double(seed>>8)/8388608.-1;};
    double low=0,rumble=0;
    if(!water){
        // Burner: breathy hiss with a slow flutter and a little low roar.
        for(int i=0;i<count+fade;i++){
            double t=double(i)/rate,n=next();low+=.22*(n-low);rumble+=.012*(n-rumble);
            x[i]=float((n-low)*.30*(1+.18*std::sin(2*M_PI*7*t)*std::sin(2*M_PI*2.5*t))+rumble*2.2);
        }
    }else{
        for(int i=0;i<count+fade;i++){low+=.05*(next()-low);x[i]=float(low*.30);}
        // Bubbles rise in pitch as they reach the surface.
        for(int k=0;k<150;k++){
            int at=int((next()*.5+.5)*count);double f=240+430*(next()*.5+.5),gain=.10+.16*(next()*.5+.5);
            for(int j=0;j<1500;j++){double u=double(j)/rate,v=gain*std::sin(2*M_PI*(f+f*7*u)*u)*std::min(1.,u*400)*std::exp(-u*62);
                x[(at+j)%count]+=float(v);}
        }
        // The lid lands about nine times a second.
        for(int k=0;k<18;k++){
            int at=int((k+.32*next())*count/18+count)%count;double gain=.12+.06*next();
            for(int j=0;j<1100;j++){double u=double(j)/rate,v=0;for(double f:{2140.,3370.,5210.})v+=std::sin(2*M_PI*f*u+k)*std::exp(-u*(95+f*.02));
                x[(at+j)%count]+=float(v*gain*.4);}
        }
        for(int i=0;i<fade;i++)x[count+i]=x[i];
        x.resize(count);return x;
    }
    for(int i=0;i<fade;i++){float t=float(i)/fade;x[i]=x[i]*t+x[count+i]*(1-t);}
    x.resize(count);return x;
}
static float kitchenLevel(const District &d,bool water){
    if(!d.indoors||d.villaRoom)return 0;
    // Water is heard before it boils over, and dies down with the heat.
    if(water)return float(.34*Game::ease((d.heat-.55)/.45)*(d.simmering()?1:d.burnt?.25:.7));
    return d.burner?.085f:0;
}
static void kitchenSound(bool on){
    static AVAudioPlayer *players[2];
    for(int k=0;k<2;k++){
        float level=on?kitchenLevel(district,k):0;auto &p=players[k];
        if(level<.004f){if(p.playing)[p pause];continue;}
        if(!p){auto wave=kitchenLoop(k);p=[[AVAudioPlayer alloc]initWithData:monoLoop(wave,int(wave.size()),22050) error:nil];p.numberOfLoops=-1;p.pan=.35;}
        p.volume=level;if(!p.playing)[p play];
    }
}

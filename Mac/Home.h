// Separate sets beyond the street camera's far clip. Local origin is the centre of the room.
static SCNNode *suite[2];
static V roomOrigin(){return {0,0,life.home?320.:240.};}
static void dressRoom(){
    auto &set=suite[life.home?1:0];
    if(set)return;
    bool villa=life.home;
    auto room=[SCNNode node];
    int wood=villa?0x69452f:0x996845,wall=villa?0x284445:0x98725b,trim=villa?0xd4aa67:0x523c32;
    int linen=villa?0xe9debd:0x90afaa,accent=villa?0xb15a39:0x295763;
    // Staggered oak, a low rug, plaster and trim.
    for(int i=0;i<30;i++){
        int shade=(i*7%5)*0x030303;
        box(room,{0,-.05,-2.9+i*.2},{8,.1,.199},wood+shade);
        for(int j=-1;j<=1;j++)box(room,{2.5*j+.39*(i%5)-.8,.001,-2.9+i*.2},{.008,.001,.199},0x44352a);
    }
    box(room,{0,.005,.12},{3.45,.01,3.9},accent);
    box(room,{0,.012,.12},{3.31,.006,3.76},0xcba980);
    box(room,{0,.016,.12},{3.24,.005,3.69},villa?0x926143:0x537375);
    for(int i=-6;i<=6;i++)box(room,{0,.019,.12+.27*i},{3.18,.002,.013},0xb2a68a);
    box(room,{0,1.88,-3.05},{8,3.76,.12},wall);
    box(room,{0,.1,-2.96},{8,.2,.09},trim);
    for(double side:{-1.,1.}){
        box(room,{side*4,1.85,0},{.14,3.7,6},wall);
        box(room,{side*3.9,.1,0},{.1,.2,6},trim);
    }
    // Framed location stills above the headboard.
    for(int i=0;i<2;i++){
        double x=-2.89+i*1.28;
        box(room,{x,2.15,-2.94},{1.16,.9,.06},trim);
        box(room,{x,2.15,-2.9},{1.1,.84,.025},paper);
        auto print=node(room,[SCNPlane planeWithWidth:.98 height:.56],{x,2.15,-2.875},white);
        print.geometry.firstMaterial.diffuse.contents=surface(i?@"Downhill":@"Checkout");
    }
    double width=villa?3.98:2.54;
    auto window=node(room,[SCNPlane planeWithWidth:width height:1.97],{1.25,1.94,-2.91},white);
    auto glass=window.geometry.firstMaterial;
    glass.diffuse.contents=surface(@"Sky");glass.lightingModelName=SCNLightingModelConstant;
    // Only the skyline band of the equirectangular panorama belongs in a flat window.
    auto crop=SCNMatrix4MakeScale(villa?.29:.19,.29,1);
    crop.m41=villa?.38:.19;crop.m42=.31;glass.diffuse.contentsTransform=crop;
    for(int side:{-1,1})for(int fold=0;fold<6;fold++){
        double x=1.25+side*(width*.5+.04*fold);
        box(room,{x,1.82,-2.66-.045*(fold%2)},{.07,2.48,.09},fold%2?linen:0xb2a388,.027);
    }
    for(double y:{.93,2.95})box(room,{1.25,y,-2.83},{width+.19,.09,.17},trim);
    for(int i=-2;i<=2;i++)box(room,{1.25+i*width*.25,1.94,-2.83},{.05,2,.09},trim);
    if(!villa)for(int i=0;i<10;i++)box(room,{1.25,2.9-i*.07,-2.72},{width,.035,.09},0xd1bfa3);
    // Upholstery, folded blanket and two pillows.
    box(room,{-2.55,.59,-2.58},{2.02,1.18,.19},wood,.065);
    box(room,{-2.55,.22,-1.36},{1.98,.42,2.48},wood,.07);
    box(room,{-2.55,.53,-1.36},{1.94,.29,2.45},paper,.12);
    box(room,{-2.55,.67,-.98},{1.99,.21,1.79},linen,.095);
    box(room,{-2.55,.765,-.48},{2.01,.1,.53},accent,.045);
    for(int i=0;i<2;i++)box(room,{-2.99+.89*i,.79,-2.17},{.84,.24,.52},0xf1e7d3,.11);
    box(room,{-.99,.36,-2.44},{.74,.72,.68},wood,.03);
    for(double y:{.24,.54})box(room,{-.99,y,-2.085},{.22,.035,.035},trim);
    pipe3(room,{-.99,.7,-2.43},{-.99,1.26,-2.43},.035,trim);
    auto shade=node(room,[SCNCone coneWithTopRadius:.164 bottomRadius:.26 height:.32],{-.99,1.32,-2.43},0xfbd396);
    shade.geometry.firstMaterial.selfIllumination.contents=rgb(0xffbb68);
    // Sideboard and a small stack of production binders.
    box(room,{3.27,.48,-.45},{.96,.96,3.14},wood,.035);
    for(int i=0;i<4;i++)box(room,{3.18,.99+i*.07,-1.5},{.48,.069,.65},i%2?linen:accent,.012);
    for(double z:{-.75,.39})box(room,{2.779,.5,z},{.028,.7,.037},trim);
    node(room,[SCNCylinder cylinderWithRadius:.19 height:.31],{3.21,1.12,.42},linen);
    for(int i=0;i<9;i++){
        double a=i*2.4;
        auto leaf=oval(room,{3.21+.16*cos(a),1.49+.03*i,.42+.16*sin(a)},{.09,.31,.064},i%2?0x426544:0x708951);
        leaf.eulerAngles=xyz({.62*sin(a),0,-.62*cos(a)});
    }
    if(villa){
        // Slatted walnut and brass shelving above the long console.
        for(int i=0;i<41;i++)box(room,{3.91,1.78,-2.78+.119*i},{.08,3.56,.078},wood);
        for(double y:{1.36,2.06,2.76})box(room,{3.66,y,-1.25},{.47,.055,2.6},trim);
        for(int i=0;i<16;i++){
            double h=.24+.12*std::abs(sin(i*1.96));
            box(room,{3.59,2.09+h*.5,-2.28+i*.09},{.27,h,.085},i%3?accent:linen,.009);
        }
    }
    set=room.flattenedClone;set.position=xyz(roomOrigin());[neighborhood.rootNode addChildNode:set];
    auto lamp=node(set,nil,{-.99,1.2,-2.27},0);
    lamp.light=[SCNLight light];lamp.light.type=SCNLightTypeOmni;lamp.light.color=rgb(0xffb669);
    lamp.light.intensity=360;lamp.light.attenuationStartDistance=.3;lamp.light.attenuationEndDistance=3.7;
}
static void drawHome(){
    bool bed=district.atBed();
    int points=life.restPoints();
    overlay(0,0,1280,99,blackInk,.79);
    type(places[life.residence()],46,17,32,paper);
    type(life.home?@"DEED ON FILE":[NSString stringWithFormat:@"LEASE   /   %d TAKES LEFT",life.lease],47,61,17,0xffce64);
    type([NSString stringWithFormat:@"injury %d%%    /    care %@",life.injury,cash(life.cost())],1234,36,25,life.grounded()?0xff826a:paper,1);
    overlay(0,595,1280,125,blackInk,.87);
    NSString *line=life.grounded()?@"Hospital first. The bed has no license.":
        notice?notice:life.rested?@"One nap per take. Union rules.":!life.injury?@"Nothing hurts. Suspicious.":
        bed?@"The stunt double gets the floor.":@"Walk to the bedside.";
    type(line,46,616,30,paper,0,@"HelveticaNeue-Bold",false,710);
    if(points)type([NSString stringWithFormat:@"Free rest   /   injury %d%% → %d%%",life.injury,life.injury-points],47,661,21,0xffce64);
    std::vector<Hint> options={{@"street",padUI?@"B":@"ESC"},{@"walk",padUI?@"LS":@"WASD"}};
    if(bed&&points)options.push_back({@"rest",padUI?@"A":@"SPACE"});
    footer(options);
    if(restFade>0&&motion.enabled)overlay(0,0,1280,720,blackInk,.96*motion.envelope(1-restFade,1,.22,.54));
}

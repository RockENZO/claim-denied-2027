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
    double span=villa?5.35:3.55;
    // Staggered oak, a low rug, plaster and trim.
    for(int i=0;i<30;i++){
        int shade=(i*7%5)*0x030303;
        box(room,{0,-.05,-2.9+i*.2},{2*span,.1,.199},wood+shade);
        for(int j=-1;j<=1;j++)box(room,{2.5*j+.39*(i%5)-.8,.001,-2.9+i*.2},{.008,.001,.199},0x44352a);
    }
    if(villa){
        // Hand-knotted round rug with inset rings.
        for(int i=0;i<4;i++)node(room,[SCNCylinder cylinderWithRadius:2.07-.065*i height:.009],
            {1.36,.007+.006*i,.41},i%2?0xb59a78:0x493b35);
    }else{
        for(int i=-11;i<=11;i++){
            box(room,{.1,.009,.14+.16*i},{2.28,.014,.16},i%4==0?0x305762:0x537375);
            for(int end:{-1,1})box(room,{end*.97+.1,.017,.14+.16*i},{.043,.003,.16},0xd3b691);
        }
    }
    // Cut an actual aperture. The scene camera sees the same world-space sky through
    // every pane, with no equirectangular pixels pasted onto a flat plane.
    double width=villa?5.18:2.54,centre=villa?1.92:.71,sill=villa?.09:.93;
    double left=centre-width*.5,right=centre+width*.5;
    box(room,{(left-span)*.5,1.88,-3.05},{left+span,3.76,.12},wall);
    box(room,{(right+span)*.5,1.88,-3.05},{span-right,3.76,.12},wall);
    box(room,{centre,sill*.5,-3.05},{width,sill,.12},wall);
    box(room,{centre,3.355,-3.05},{width,.81,.12},wall);
    box(room,{0,4.76,-3.05},{2*span,2,.12},wall);
    if(!villa)box(room,{0,.1,-2.96},{2*span,.2,.09},trim);
    for(double side:{-1.,1.}){
        box(room,{side*span,1.85,0},{.14,3.7,6},wall);
        box(room,{side*(span-.1),.1,0},{.1,.2,6},trim);
    }
    // Framed location stills above the headboard.
    if(!villa)for(int i=0;i<2;i++){
        double x=-2.81+i*1.16;
        box(room,{x,2.15,-2.94},{1.16,.9,.06},trim);
        box(room,{x,2.15,-2.9},{1.1,.84,.025},paper);
        auto print=node(room,[SCNPlane planeWithWidth:.98 height:.56],{x,2.15,-2.875},white);
        print.geometry.firstMaterial.diffuse.contents=surface(i?@"Downhill":@"Checkout");
    }
    for(int side:{-1,1})for(int fold=0;fold<6;fold++){
        double x=centre+side*(width*.5+.04*fold);
        box(room,{x,1.51+sill*.5,-2.66-.045*(fold%2)},{.07,3.05-sill,.09},fold%2?linen:0xb2a388,.027);
    }
    for(double y:{sill,2.95})box(room,{centre,y,-2.83},{width+.19,.09,.17},trim);
    for(int i=-2;i<=2;i++)box(room,{centre+i*width*.25,(2.95+sill)*.5,-2.83},{.05,2.95-sill,.09},trim);
    if(!villa)for(int i=0;i<10;i++)box(room,{centre,2.9-i*.07,-2.72},{width,.035,.09},0xd1bfa3);
    // A narrow rental bed and a low king on a floating platform.
    auto bedding=[&](V pos,V size,int color,double radius){
        double w=villa?1.35:.82,h=villa?.88:1.;
        box(room,{(villa?-2.99:-2.46)+pos.x*w,pos.y*h+(villa?.18:0),pos.z},
            {size.x*w,size.y*h,size.z},color,radius*h);
    };
    // Upholstery, folded blanket and two pillows.
    if(!villa)bedding({0,.59,-2.58},{2.02,1.18,.19},wood,.065);
    bedding({0,.22,-1.36},{1.98,.42,2.48},wood,.07);
    bedding({0,.53,-1.36},{1.94,.29,2.45},paper,.12);
    bedding({0,.67,-.98},{1.99,.21,1.79},linen,.095);
    bedding({0,.765,-.48},{2.01,.1,.53},accent,.045);
    for(int i=0;i<2;i++)bedding({-.44+.89*i,.79,-2.17},{.84,.24,.52},0xf1e7d3,.11);
    if(!villa)box(room,{-.99,.36,-2.44},{.74,.72,.68},wood,.03);
    if(!villa)for(double y:{.24,.54})box(room,{-.99,y,-2.085},{.22,.035,.035},trim);
    if(!villa){
        pipe3(room,{-.99,.7,-2.43},{-.99,1.26,-2.43},.035,trim);
        auto shade=node(room,[SCNCone coneWithTopRadius:.164 bottomRadius:.26 height:.32],{-.99,1.32,-2.43},0xfbd396);
        shade.geometry.firstMaterial.selfIllumination.contents=rgb(0xffbb68);
    }
    auto cylinder=[&](V pos,double radius,double height,int color){
        return node(room,[SCNCylinder cylinderWithRadius:radius height:height],pos,color);
    };
    auto plant=[&](V pos,double scale){
        cylinder(pos+V{0,.19*scale,0},.22*scale,.38*scale,linen);
        for(int i=0;i<15;i++){
            double a=i*2.4;
            auto leaf=oval(room,pos+V{.23*cos(a),.64+.043*i,.23*sin(a)}*scale,V{.104,.47,.067}*scale,i%2?0x426544:0x708951);
            leaf.eulerAngles=xyz({.82*sin(a),0,-.82*cos(a)});
        }
    };
    if(!villa){
        // Peg rail, a pair of hanging towels and a checkerboard backsplash.
        box(room,{-3.43,1.86,.64},{.09,.11,1.86},wood);
        for(int i=0;i<5;i++){
            double z=.02+i*.32;
            pipe3(room,{-3.43,1.85,z},{-3.25,1.88,z},.026,trim);
            if(i==1||i==3){
                for(int j=0;j<5;j++)box(room,{-3.31+.014*(j%2),1.41,z+.055*(j-2)},
                    {.066,.9-.034*(j%2),.065},i==1?linen:accent,.022);
            }
        }
        for(int i=0;i<14;i++)for(int j=0;j<5;j++)box(room,{3.46,1.08+j*.183,-1.63+i*.194},
            {.03,.179,.19},(i+j)%2?0xd3c8b5:0xacc1b9);
        // The stove and sink share a galley with a fridge full of notices.
        box(room,{2.82,1.02,-2.32},{1.05,2.04,1.04},0xb9c2b7,.07);
        for(int i=0;i<2;i++){
            double y=i?1.71:.69;
            box(room,{2.82,y,-1.77},{1.,i?.59:1.37,.12},0xe4dfcb,.04);
            box(room,{2.44,y,-1.69},{.042,.31,.06},0x545759,.015);
        }
        for(int i=0;i<5;i++){
            V pos={2.66+i%2*.31,1.78-i*.24,-1.696};
            box(room,pos,{.21,.263,.009},i%2?0xf6c55b:paper).eulerAngles=xyz({0,0,.19*sin(i*4.)});
            for(int k=0;k<3;k++)box(room,pos+V{0,.04-.039*k,.007},{.13,.01,.003},0x958770);
            oval(room,pos+V{0,.103,.017},{.031,.031,.018},i%2?accent:0xba4337);
        }
        for(int i=0;i<5;i++){
            double z=-1.45+i*.69;
            box(room,{3.08,.455,z},{.84,.88,.67},accent,.02);
            box(room,{2.64,.69,z},{.05,.035,.22},0xdcb37e,.01);
            if(i<4)box(room,{3.24,2.22,z},{.51,.68,.66},0xcab795,.018);
        }
        box(room,{3.05,.94,-.07},{.93,.09,3.52},0xeee2c9,.022);
        box(room,{3.02,.99,-.89},{.64,.02,.86},0x48433f);
        for(double z:{-1.11,-.67})cylinder({3.02,1.01,z},.185,.03,0x181d21);
        cylinder({3.02,1.13,-.67},.174,.22,0xb73424);
        cylinder({3.02,1.244,-.67},.178,.018,0xe9dcbe);
        cylinder({3.02,1.28,-.67},.046,.06,0x282422);
        box(room,{3.05,.99,.43},{.59,.025,.78},0x616e72,.01);
        pipe3(room,{3.38,1,.4},{3.38,1.36,.4},.029,0xaab1b0);
        pipe3(room,{3.38,1.36,.4},{3.12,1.36,.4},.029,0xaab1b0);
        for(int i=0;i<5;i++)cylinder({2.91,1.+i*.027,1.26},.21,.029,i%2?linen:paper);
        // Unpacked boxes and a stack of tapes at the foot of the bed.
        for(int i=0;i<3;i++){
            V pos={i==1?-2.19:-2.98,i==2?.78:.26,.91};
            box(room,pos,{.76,.52,.71},i==2?0x9e633d:0xb38354,.013);
            box(room,pos+V{0,0,.358},{.112,.52,.009},0xc99e6c);
            box(room,pos+V{0,.261,0},{.112,.009,.71},0xc99e6c);
            box(room,pos+V{.2,.055,.36},{.17,.09,.009},paper);
        }
        for(int i=0;i<5;i++)box(room,{-2.19,.544+i*.047,.91},{.34,.046,.19},i%2?0x333339:0xbe553a).eulerAngles=xyz({0,.22*i,0});
        plant({1.69,0,-2.43},.82);
    }else{
        // Padded headboard on a full-height slatted wall.
        for(int i=0;i<33;i++)box(room,{-5.22+.135*i,1.88,-2.91},{.094,3.72,.13},wood);
        for(int i=0;i<6;i++)box(room,{-1.57-.57*i,1.19,-2.71},{.56,1.45,.19},0x947252,.063);
        box(room,{-3,.137,-1.34},{3.36,.22,2.78},wood,.05);
        for(double x:{-4.86,-1.11}){
            box(room,{x,.48,-2.42},{.75,.18,.66},wood,.018);
            pipe3(room,{x,1.41,-2.32},{x,4,-2.32},.015,trim);
            cylinder({x,1.5,-2.32},.155,.31,trim);
            oval(room,{x,1.32,-2.32},{.14,.14,.14},paper).geometry.firstMaterial.selfIllumination.contents=rgb(0xffc075);
        }
        // Full-width timber deck and skyline railing behind the glass doors.
        for(int i=0;i<15;i++)box(room,{1.8,-.07,-3.17-i*.23},{9,.1,.222},wood+(i%3)*0x070707);
        for(int i=0;i<7;i++)box(room,{-2.+i*1.43,.52,-6.32},{.04,1.04,.04},0x252827);
        box(room,{2.,1.04,-6.32},{9,.046,.055},0x252827);
        plant({4.12,0,-4.25},1.63);
        // Gallery wall with three original location prints, above a leather bench.
        for(int i=0;i<3;i++){
            double z=-1.68+i*1.31;
            box(room,{-5.23,1.98,z},{.09,1.35,1.18},trim);
            box(room,{-5.17,1.98,z},{.04,1.29,1.12},linen);
            auto art=node(room,[SCNPlane planeWithWidth:.97 height:.76],{-5.14,1.98,z},white);
            art.eulerAngles=xyz({0,M_PI_2,0});
            art.geometry.firstMaterial.diffuse.contents=surface(i==1?@"Checkout":@"Downhill");
        }
        for(double x:{-3.91,-2.07})box(room,{x,.21,.64},{.065,.42,.59},trim);
        box(room,{-2.99,.42,.64},{2.12,.19,.67},0x56382b,.087);
        for(int i=0;i<5;i++)box(room,{-3.83+i*.42,.54,.64},{.415,.14,.66},accent,.06);
        // Reading nook with a chaise, bolster cushions and pedestal table.
        box(room,{4.09,.23,.1},{1.44,.35,3.26},wood,.12);
        box(room,{4.62,.79,.1},{.48,1.13,3.27},linen,.19);
        for(int i=0;i<3;i++)box(room,{3.91,.51,-.96+i*1.06},{1.24,.34,1.044},linen,.136);
        for(double z:{-1.39,1.59}){
            box(room,{4.08,.72,z},{1.47,.61,.32},linen,.124);
            box(room,{4.08,.979,z*.68},{.32,.67,.68},z<0?accent:0x417472,.15).eulerAngles=xyz({.21,.26,.37});
        }
        cylinder({2.94,.29,.23},.23,.58,trim);
        cylinder({2.94,.61,.23},.54,.076,0x3b3735);
        for(int i=0;i<3;i++)box(room,{2.92,.674+.049*i,.32},{.39,.049,.32},i%2?accent:paper).eulerAngles=xyz({0,.16*i,0});
        cylinder({2.99,.758,-.04},.077,.216,trim);
        plant({4.93,0,-2.18},1.42);
    }
    set=room.flattenedClone;set.position=xyz(roomOrigin());[neighborhood.rootNode addChildNode:set];
    auto lamp=node(set,nil,{villa?-1.11:-.99,1.2,-2.27},0);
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

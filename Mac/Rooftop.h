// Rooftop stage. All lengths in metres. The panorama only supplies distant scenery.
static SCNNode *sky,*keyLight;
static NSImage *surface(NSString *name){
    NSURL *file=[NSBundle.mainBundle URLForResource:name withExtension:@"jpg"];
    NSImage *img=[[NSImage alloc]initWithContentsOfURL:file];
    if(!img)abort();
    return img;
}
static void repeatMap(SCNMaterialProperty *map,NSImage *image,double x,double y){
    map.contents=image;map.wrapS=map.wrapT=SCNWrapModeRepeat;
    map.contentsTransform=SCNMatrix4MakeScale(x,y,1);
    map.mipFilter=SCNFilterModeLinear;map.maxAnisotropy=8;
}
static SCNMaterial *cement(double x,double y,int tint){
    static NSImage *stone=surface(@"Slab"),*normal=surface(@"Normal"),*rough=surface(@"Rough");
    SCNMaterial *mat=[SCNMaterial material];
    repeatMap(mat.diffuse,stone,x,y);
    repeatMap(mat.normal,normal,x,y);
    repeatMap(mat.specular,rough,x,y);
    mat.lightingModelName=SCNLightingModelBlinn;
    mat.specular.intensity=.085;mat.shininess=.16;
    mat.multiply.contents=rgb(tint);mat.normal.intensity=.8;
    return mat;
}
static void inkRect(double x,double y,double w,double h,int col,double alpha=1){
    [[rgb(col) colorWithAlphaComponent:alpha] setFill];NSRectFill(NSMakeRect(x,y,w,h));
}
static NSImage *packageArt(int variant){
    NSImage *img=[[NSImage alloc]initWithSize:NSMakeSize(512,512)];
    [img lockFocus];
    inkRect(0,0,512,512,variant?0xb08a5e:0xbe986e);
    [surface(@"Slab") drawInRect:NSMakeRect(0,0,512,512) fromRect:NSZeroRect operation:NSCompositingOperationMultiply fraction:.32];
    inkRect(0,0,512,12,0x482e1e,.25);inkRect(0,0,5,512,0x482e1e,.25);
    inkRect(226,0,60,512,0xe2bb7c,.56);inkRect(255,0,2,512,0x7e6140,.58);
    inkRect(32,281,160,179,0xf2efe3);
    for(int i=0;i<48;i++)inkRect(46+i*2.7,304,1+i*37%2,40,0x121211);
    for(int i=0;i<4;i++)inkRect(46,365+i*9,67+i*13,3,0x35332f);
    [@"RUSH" drawAtPoint:NSMakePoint(44,407) withAttributes:@{NSFontAttributeName:[NSFont boldSystemFontOfSize:36],NSForegroundColorAttributeName:rgb(0x262320)}];
    [[NSString stringWithFormat:@"LOT  %02d",variant+17] drawAtPoint:NSMakePoint(315,48) withAttributes:@{NSFontAttributeName:[NSFont fontWithName:@"Menlo-Bold" size:28],NSForegroundColorAttributeName:rgb(0x433326)}];
    [img unlockFocus];return img;
}
static void utilities(double side,double z){
    SCNNode *unit=node(root,nil,{side*9.5,-.24,z},0);
    auto pad=box(unit,{0,-15,0},{3.2,30,4.2},0x777675);
    pad.geometry.firstMaterial=cement(1,9,0xe0dacf);
    int metal=0x898e8a;
    for(double d:{-.85,.85})box(unit,{0,.09,d},{1.34,.18,.17},0x404549);
    box(unit,{0,.78,0},{1.22,1.24,2.09},metal,.035);
    box(unit,{0,1.42,0},{1.27,.07,2.16},0xb8b6aa,.02);
    for(double d:{-.53,.53}){
        box(unit,{-side*.615,.79,d},{.025,.96,.87},0x222931);
        for(int j=0;j<14;j++)box(unit,{-side*.64,.35+j*.067,d},{.056,.023,.86},0x636766);
        pipe3(unit,{0,1.46,d},{0,1.51,d},.42,0x222932);
        for(int j=-4;j<=4;j++)box(unit,{j*.085,1.525,d},{.014,.014,2*sqrt(.17-j*j*.0073)},0x828484);
    }
    for(double x:{-.23,.23}){
        pipe3(unit,{x,.4,1},{x,.4,1.55},.055,metal);
        pipe3(unit,{x,.4,1.55},{x,0,1.55},.055,metal);
    }
    [root addChildNode:unit.flattenedClone];[unit removeFromParentNode];
}
static void loft(double side,double z,double top,double distance){
    auto facade=node(root,nil,{side*distance,top,z},0);
    auto block=box(facade,{0,-22,0},{15,44,16},0x77594e);
    static NSImage *brick=surface(@"Brick");
    repeatMap(block.geometry.firstMaterial.diffuse,brick,6,16);
    block.geometry.firstMaterial.multiply.contents=rgb(0x9d9589);
    for(double x:{-7.35,7.35})for(double d:{-8.08,8.08})
        pipe3(facade,{x,-35,d},{x,0,d},.12,0x373a3d);
    for(int i=0;i<10;i++){
        double y=-2.3-i*3.45;
        box(facade,{0,y-1.35,0},{15.32,.22,16.32},0x8f8980);
        for(int j=0;j<6;j++){
            double w=-6.35+2.54*j;
            for(int face=0;face<3;face++){
                SCNNode *frame=node(facade,nil,face?V{w,y,(face==1?8.:-8.)}:V{-side*7.5,y,w},0);
                frame.eulerAngles=xyz({0,face?(face==1?0.:M_PI):-side*M_PI_2,0});
                box(frame,{0,0,.035},{1.86,2.28,.13},0x292d32);
                int c=(i*31+j*7+face*9)%19==1?0xc99761:((i+j)%3?0x455362:0x35414e);
                auto window=box(frame,{0,0,.12},{1.7,2.09,.035},c);
                auto glass=window.geometry.firstMaterial;
                glass.lightingModelName=SCNLightingModelPhysicallyBased;
                glass.metalness.contents=@.68;glass.roughness.contents=@.18;
                int seed=(i*17+j*11+face)%13;
                if(seed<6){
                    double height=.25+.245*seed;
                    box(frame,{0,1.03-height/2,.14},{1.68,height,.009},seed%2?0x727c80:0x9a9689);
                    box(frame,{0,1.03-height,.14},{1.68,.04,.01},0x474848);
                }
                box(frame,{0,0,.15},{.056,2.18,.04},0x24282d);
                box(frame,{0,.42,.15},{1.76,.06,.045},0x24282d);
                box(frame,{0,-1.16,.08},{2,.12,.46},0xada698);
            }
        }
    }
    box(facade,{0,0,0},{15.6,.35,16.6},0xb0a799);
    box(facade,{0,1,0},{5,2,6},0x736f69);
    pipe3(facade,{1,2,0},{1,6,0},.042,0x474c50);
    [root addChildNode:facade.flattenedClone];[facade removeFromParentNode];
}
// Street face of our own building, seen when the braking shot swings out past the edge:
// coping, a stepped brick cornice, brick piers and dark windows underneath.
static void cornice(){
    auto face=node(root,nil,{-8.06,0,-29},0);
    static NSImage *brick=surface(@"Brick");
    auto masonry=[&](V p,V s,int tint,double tile){
        auto n=box(face,p,s,white);
        repeatMap(n.geometry.firstMaterial.diffuse,brick,std::max(s.z,.3)/tile,s.y/tile);
        n.geometry.firstMaterial.multiply.contents=rgb(tint);return n;
    };
    masonry({.3,-7.2,0},{.6,13.4,74},0x8f8d88,1.15);
    box(face,{-.13,-.09,0},{.62,.22,74.2},0x8b8172,.02);
    box(face,{-.08,-.29,0},{.46,.16,74.1},0x6f675c,.02);
    masonry({-.04,-.60,0},{.30,.42,74},0xa29e96,1.15);
    box(face,{-.10,-.87,0},{.42,.09,74.1},0x857b6d,.01);
    // Alternating high and low blocks make the stepped band.
    for(int i=0;i<52;i++){
        double z=-36.4+i*1.42;
        masonry({-.09,-1.09,z},{.36,.34,.72},0xb3aea4,1.15);
        masonry({-.05,-1.36,z+.71},{.28,.26,.72},0x9a968d,1.15);
    }
    box(face,{-.06,-1.58,0},{.34,.08,74.1},0x7c7265,.01);
    for(int i=0;i<13;i++){
        double z=-35.6+i*5.9;
        masonry({-.09,-7.7,z},{.24,12.2,.9},0x989389,1.15);
        if(i==12)continue;
        for(int floor=0;floor<3;floor++){
            double y=-3.55-floor*3.4;
            auto pane=box(face,{-.01,y,z+2.95},{.04,2.1,4.2},0x1b222b);
            pane.geometry.firstMaterial.specular.contents=rgb(0x55606c);
            for(int k=-1;k<=1;k++)box(face,{-.04,y,z+2.95+k*1.05},{.05,2.1,.07},0x31353a);
            box(face,{-.07,y-1.12,z+2.95},{.2,.13,4.5},0x8b8172);
        }
    }
    [root addChildNode:face.flattenedClone];[face removeFromParentNode];
}
static void rooftop(SCNScene *scene){
    NSImage *city=surface(@"Sky");
    sky=node(root,[SCNSphere sphereWithRadius:105],{},white);
    sky.scale=xyz({-1,1.58,1});sky.eulerAngles=xyz({0,.1,0});
    SCNMaterial *dome=sky.geometry.firstMaterial;
    dome.doubleSided=YES;dome.lightingModelName=SCNLightingModelConstant;
    dome.diffuse.contents=city;dome.writesToDepthBuffer=NO;
    sky.castsShadow=NO;sky.renderingOrder=-100;
    scene.fogColor=rgb(0x94a1ae);scene.fogStartDistance=14;scene.fogEndDistance=375;
    scene.lightingEnvironment.contents=city;scene.lightingEnvironment.intensity=.55;
    keyLight=node(root,nil,{},0);keyLight.light=[SCNLight light];
    SCNLight *sun=keyLight.light;sun.type=SCNLightTypeDirectional;
    sun.castsShadow=YES;sun.shadowMapSize=CGSizeMake(2048,2048);sun.orthographicScale=10;
    sun.shadowRadius=3;sun.shadowSampleCount=8;sun.shadowColor=[NSColor colorWithWhite:0 alpha:.68];
    sun.intensity=1120;sun.color=rgb(0xffd7aa);
    keyLight.position=xyz({-12,12,-7});[keyLight lookAt:xyz({0,0,0})];
    SCNNode *fill=node(root,nil,{},0);fill.light=[SCNLight light];fill.light.type=SCNLightTypeAmbient;
    fill.light.color=rgb(0xc3d6fa);fill.light.intensity=640;
    auto roof=box(root,{0,-.61,-29},{16,1.2,74},0x353638);
    roof.geometry.firstMaterial=cement(4,18,0xffffff);
    auto deck=node(root,[SCNPlane planeWithWidth:16 height:74],{0,0,-29},white);
    deck.eulerAngles=xyz({-M_PI_2,0,0});deck.geometry.firstMaterial=cement(4.2,19.4,0xfff6ed);
    for(int i=-3;i<=3;i++)box(root,{2.*i,.001,-29},{.013,.002,74},0x424043);
    for(int i=-65;i<8;i+=2)box(root,{0,.001,double(i)},{16,.002,.013},0x424043);
    for(double s:{-1.,1.}){
        auto wall=box(root,{s*7.93,.29,-29},{.25,.58,74},white);
        wall.geometry.firstMaterial=cement(28,.3,0xc5c2bb);
        box(root,{s*7.93,.6,-29},{.34,.045,74},0x585f63);
        for(double z:{-3.,-16.,-29.,-43.}){
            pipe3(root,{s*7.67,.13,z},{s*7.67,.13,z-12.94},.049,0x575c5f);
            for(int k=0;k<6;k++)box(root,{s*7.67,.09,z-2*k},{.16,.19,.06},0x888680);
        }
        for(int i=0;i<36;i++){
            double z=6.-i*2;
            box(root,{s*7.77,.26,z},{.065,.55,.043},0x414348);
            if(i%5==0){
                box(root,{s*7.71,.48,z},{.065,.14,.26},0x452e24,.01);
                box(root,{s*7.66,.48,z},{.035,.08,.195},0xd59c55,.008);
            }
        }
        // A continuous strip of worn paint delineates the crew's safe side.
        box(root,{s*4.8,.004,-29},{.075,.006,73},0xa49572);
        for(double z:{-21.5,-24.8}){
            box(root,{s*2.36,.005,z},{4.65,.006,.095},0xa05834);
        }
    }
    cornice();
    // Mechanical plant on the adjacent roof, beyond the two playable lanes.
    auto plant=node(root,nil,{10.7,0,-12},0);
    auto pad=box(plant,{0,-.59,0},{5,1,26},white);
    pad.geometry.firstMaterial=cement(2,9,0xb7b5ac);
    for(double z:{-6.,-3.,5.}){
        auto tank=pipe3(plant,{0,.14,z},{0,3.12,z},1.04,0xb8bab3);
        ((SCNCylinder*)tank.geometry).radialSegmentCount=48;
        tank.geometry.firstMaterial=cement(2,1,0xf8f4e8);
        tank.geometry.firstMaterial.diffuse.intensity=.28;
        tank.geometry.firstMaterial.ambient.contents=rgb(0xbcb7ae);
        tank.geometry.firstMaterial.emission.contents=rgb(0x565451);
        for(int i=0;i<9;i++){
            double y=.36+i*.29;
            pipe3(plant,{-.99,y,z+.56},{-.99,y,z+.94},.021,0x68635e);
        }
        for(double offset:{.56,.94}){
            pipe3(plant,{-.99,.12,z+offset},{-.99,3.25,z+offset},.029,0x56504b);
            for(double y:{.26,1.68,2.95})pipe3(plant,{-.99,y,z+offset},{-.34,y,z+offset},.023,0x655d54);
        }
        pipe3(plant,{0,3.37,z},{0,3.71,z},.24,0x565354);
        pipe3(plant,{0,3.71,z},{0,3.78,z},.31,0x89847e);
        oval(plant,{0,3.11,z},{1.04,.38,1.04},0xc1c4bb);
        for(double y:{.24,1.24,2.74})pipe3(plant,{0,y,z},{0,y+.06,z},1.07,0x656968);
        pipe3(plant,{-1.05,1.6,z},{-1.59,1.6,z},.11,0xa3412b);
        pipe3(plant,{-1.59,1.6,z},{-1.59,.39,z},.11,0xa3412b);
    }
    pipe3(plant,{-1.59,.39,-11},{-1.59,.39,11},.12,0x9c3828);
    for(int j=-11;j<=11;j+=2){
        box(plant,{-1.59,.13,double(j)},{.48,.32,.21},0x747775);
        pipe3(plant,{-1.59,.39,j-.08},{-1.59,.39,j+.08},.16,0x535653);
    }
    // Paired rubber trails end where the front wheels meet the stop.
    for(double lane:{-3.25,0.,3.25})for(double wheel:{-.28,.28})
        for(int j=0;j<18;j++){
            double z=-25.68+.29*j;
            auto mark=box(root,{lane+wheel+.002*j*j,.014,z},{.055,.002,.30},0x25272a);
            mark.eulerAngles=xyz({0,.014*j,0});
            mark.opacity=.39*(1-j/18.);mark.castsShadow=NO;
        }
    for(double z:{-19.,-23.})box(root,{0,.009,z},{15.5,.006,.125},0xac3927);
    loft(1,9,6,31);loft(1,-38,8,36);loft(-1,-13,3,31);
    utilities(1,-5);utilities(1,-23);utilities(-1,-36);utilities(1,-49);
    for(int i=0;i<3;i++)for(double s:{-1.,1.})
        box(root,{s*.55,.006,-20.5-i*1.6},{.15,.004,1.47},0xc2b595).eulerAngles=xyz({0,s*.84,0});
    box(root,{0,.21,-26},{16,.42,.4},0x25252a);
    for(int i=-7;i<=7;i++)
        box(root,{double(i),.22,-25.78},{.38,.4,.05},0xc59d56).eulerAngles=xyz({0,0,-.3});
    NSImage *print[]={packageArt(0),packageArt(1)};
    for(int i=0;i<30;i++){
        cargo[i]=box(root,{}, {1,1,1},white,.012);
        auto material=cargo[i].geometry.firstMaterial;
        material.diffuse.contents=print[i%2];
        material.multiply.contents=rgb(i%3==0?0xe5dece:0xffffff);
    }
}

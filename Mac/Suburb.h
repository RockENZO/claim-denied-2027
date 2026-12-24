#include "../Unreal/Source/Claims/Canyon.h"
// Periodic dry patches with short strokes at street scale. One shared 4 m tile.
static NSImage *vergeTexture(){
    constexpr int n=512;
    auto pixels=[[NSBitmapImageRep alloc]initWithBitmapDataPlanes:nil pixelsWide:n pixelsHigh:n
        bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace
        bytesPerRow:4*n bitsPerPixel:32];
    unsigned seed=99217;
    auto noise=[&](){seed=seed*1664525u+1013904223u;return (seed>>16)/65535.;};
    for(int x=0;x<n;x++){
        double grain=0;
        for(int y=0;y<n;y++){
            double u=x*(2*M_PI/n),v=y*(2*M_PI/n);
            double dry=.43+.09*sin(2*u+sin(v*3))+.06*cos(v*4-u)+.055*sin(12*u+7*v);
            grain=.6*grain+48*(noise()-.5);
            auto px=pixels.bitmapData+4*(y*n+x);
            px[0]=85+74*dry+grain;px[1]=105+44*dry+grain;px[2]=54+37*dry+grain*.73;px[3]=255;
        }
    }
    auto image=[[NSImage alloc]initWithSize:NSMakeSize(n,n)];[image addRepresentation:pixels];return image;
}
// Street frontage faces local +Z. Shared by the tow route and the launch lawns.
static void bungalow(SCNNode *parent,V site,double yaw,int variant){
    // Four paint jobs, each merged once and shared by every house that wears it.
    static SCNNode *finished[4];
    if(auto same=finished[variant%4]){
        auto built=[same clone];built.name=@"bungalow";built.position=xyz(site);built.eulerAngles=xyz({0,yaw,0});
        [parent addChildNode:built];return;
    }
    auto lot=[SCNNode node];
    constexpr int siding[]={0xe7d3b6,0x9cacaa,0xbd8971,0xb5b5a2};
    int color=siding[variant%4];
    box(lot,{0,1.55,0},{10,3.1,7},color);
    for(int i=1;i<17;i++)box(lot,{0,.18*i,3.51},{10,.018,.025},0x887e72);
    box(lot,{0,4.48,0},{10.8,.23,.35},0x605852);
    for(double side:{-1.,1.}){
        auto slope=box(lot,{0,3.82,side*1.92},{10.74,.22,4.14},white);
        slope.eulerAngles=xyz({side*.352,0,0});
        static const int tiles[]={0x778693,0xbd9381,0x766e65,0x945f4a};
        repeatMap(slope.geometry.firstMaterial.diffuse,surface(@"Brick"),5+variant%3,3+variant%2);
        slope.geometry.firstMaterial.multiply.contents=rgb(tiles[variant%4]);
        box(lot,{0,3.08,side*3.79},{10.72,.17,.24},0xe8e4d8);
        for(int j=0;j<12;j++)box(lot,{side*4.98,3.14+.12*j,0},{.06,.13,7.1-.57*j},color);
        for(int i=0;i<2;i++){
            double x=side*(1.85+i*1.96);
            box(lot,{x,1.65,3.55},{1.62,1.55,.12},0xe8dfcf);
            box(lot,{x,1.65,3.63},{1.45,1.39,.05},i?0x344350:0x586573);
            box(lot,{x,1.65,3.68},{.06,1.39,.06},white);
            box(lot,{x,1.62,3.68},{1.49,.05,.06},white);
            box(lot,{x,.88,3.69},{1.78,.09,.33},0xc5bbad);
        }
        pipe3(lot,{side*4.94,.02,3.62},{side*4.94,3.12,3.62},.062,0xdcd4c9);
        box(lot,{side*.96,1.4,4.5},{.14,2.8,.14},white);
    }
    for(double side:{-1.,1.}){
        for(double z:{-1.48,1.48}){
            box(lot,{side*5.02,1.56,z},{.12,1.52,1.59},0xf1e4ce);
            box(lot,{side*5.10,1.56,z},{.06,1.38,1.41},0x485862);
            box(lot,{side*5.15,1.56,z},{.06,.065,1.46},0xf1e4ce);
            box(lot,{side*5.15,1.56,z},{.06,1.38,.065},0xf1e4ce);
        }
    }
    box(lot,{0,2.8,4.06},{2.45,.18,1.62},0x504d49);
    box(lot,{0,1.27,3.58},{1.21,2.5,.16},variant%2?0x59332c:0x32493e);
    box(lot,{0,1.9,3.68},{.84,.8,.04},0x627282);
    box(lot,{0,.11,4.42},{2.32,.22,1.84},0xada79b);
    auto chimney=box(lot,{3.6,4.33,-.8},{.83,2.1,.81},white);
    repeatMap(chimney.geometry.firstMaterial.diffuse,surface(@"Brick"),.6,1.5);
    box(lot,{3.6,5.39,-.8},{.98,.13,.95},0x625b55);
    finished[variant%4]=lot.flattenedClone;
    auto built=[finished[variant%4] clone];built.name=@"bungalow";
    built.position=xyz(site);built.eulerAngles=xyz({0,yaw,0});
    [parent addChildNode:built];
}
// Two-storey brick walk-up with an open steel stair and an upper deck along the front, like the
// apartment blocks on the original's street. Front faces local +Z, footprint 11 x 8 m.
static void walkup(SCNNode *parent,V site,double yaw,int variant){
    static SCNNode *finished[2];
    if(!finished[variant%2]){
        auto lot=[SCNNode node];
        constexpr int bricks[]={0xb07a62,0x9c6b5a},trims[]={0xe4dccb,0xcfc6b3};
        int brick=bricks[variant%2],trim=trims[variant%2];
        auto wall=box(lot,{0,3.25,0},{11,6.5,8},white);
        repeatMap(wall.geometry.firstMaterial.diffuse,surface(@"Brick"),7,4);
        wall.geometry.firstMaterial.multiply.contents=rgb(brick);
        box(lot,{0,6.58,0},{11.3,.18,8.3},trim);                     // coping
        box(lot,{0,3.18,4.02},{11.05,.16,.08},trim);                 // floor band
        box(lot,{2.6,6.95,-1.2},{1.3,.7,1.0},0xa3a8a6,.04);          // air conditioner on the roof
        for(int floor=0;floor<2;floor++){
            double y=floor?4.75:1.55;
            for(double x:{-4.2,-1.4,1.4,4.2}){
                bool door=(x==-1.4||x==1.4);
                double h=door?2.15:1.35,cy=door?(floor?4.33:1.10):y;
                box(lot,{x,cy,4.02},{door?1.0:1.45,h+.16,.08},trim);
                box(lot,{x,cy,4.07},{door?.86:1.3,h,.04},door?(variant%2?0x3d4a3f:0x5a2e27):0x3b4955);
                if(!door){box(lot,{x,cy,4.10},{.05,h,.04},trim);box(lot,{x,cy-h*.5-.06,4.12},{1.6,.08,.18},0xc4bba8);}
                else box(lot,{x+.3,cy,4.10},{.07,.07,.06},0xc9b27a);   // knob
            }
            // Gable windows on both ends.
            for(double side:{-1.,1.})for(double z:{-1.8,1.8}){
                box(lot,{side*5.52,y,z},{.08,1.3,1.2},trim);box(lot,{side*5.56,y,z},{.04,1.15,1.05},0x3b4955);
            }
        }
        // Upper deck on posts, with a rail.
        constexpr int steel=0x4a4f52;
        box(lot,{0,3.12,4.75},{11,.12,1.4},0x8c8b86);
        box(lot,{0,3.05,5.43},{11,.22,.06},steel);
        for(double x:{-5.3,-1.8,1.8,5.3})pipe3(lot,{x,0,5.35},{x,3.05,5.35},.06,steel);
        for(double x=-5.4;x<=5.4;x+=.12)pipe3(lot,{x,3.18,5.43},{x,4.12,5.43},.012,steel);
        pipe3(lot,{-5.45,4.14,5.43},{5.45,4.14,5.43},.03,steel);
        for(double side:{-1.,1.})pipe3(lot,{side*5.45,4.14,4.05},{side*5.45,4.14,5.43},.03,steel);
        // The stair climbs from the pavement end to the deck along the front.
        constexpr int steps=16;double run=4.6,rise=3.06,x0=5.9,w=1.0;
        for(double z:{5.0,6.0}){
            pipe3(lot,{x0,0,z},{x0-run,rise,z},.045,steel);
            pipe3(lot,{x0,.95,z},{x0-run,rise+.95,z},.025,steel);
            for(int k=0;k<=steps;k+=4){double u=k/double(steps);pipe3(lot,{x0-run*u,rise*u,z},{x0-run*u,rise*u+.95,z},.02,steel);}
        }
        for(int k=1;k<=steps;k++){double u=(k-.5)/steps;box(lot,{x0-run*u,rise*u+.02,5.5},{run/steps*1.05,.04,w},0x6c6f70);}
        pipe3(lot,{x0,0,5.0},{x0,0,6.0},.05,steel);
        // A mailbox bank and a satellite dish.
        box(lot,{-5.0,1.2,4.12},{.7,.5,.12},0x7d7f7c,.02);
        auto dish=pipe3(lot,{-4.6,6.67,-3.0},{-4.6,7.2,-3.0},.03,0xb9bbb8);(void)dish;
        oval(lot,{-4.6,7.35,-2.85},{.38,.38,.08},0xd9dad6);
        finished[variant%2]=lot.flattenedClone;
    }
    auto built=[finished[variant%2] clone];built.name=@"walkup";built.position=xyz(site);built.eulerAngles=xyz({0,yaw,0});
    [parent addChildNode:built];
}
// A backyard shed: painted boards, a gable roof of corrugated sheet and a padlocked door. Faces local +Z.
static void shed(SCNNode *parent,V site,double yaw,int variant){
    static SCNNode *finished[3];
    if(!finished[variant%3]){
        auto lot=[SCNNode node];
        constexpr int paint[]={0x8d3b2e,0xa7b39c,0xd6ccb4};int c=paint[variant%3];
        box(lot,{0,1.05,0},{3.0,2.1,2.4},c);
        for(int i=-7;i<=7;i++)box(lot,{i*.2,1.05,1.215},{.025,2.1,.02},0x5c4a3c);   // board seams
        for(double side:{-1.,1.}){
            auto roof=box(lot,{0,2.42,side*.68},{3.3,.05,1.55},0x8b9093);roof.eulerAngles=xyz({side*-.5,0,0});
            for(int i=-8;i<=8;i++){auto rib=box(roof,{i*.2,.035,0},{.04,.025,1.55},0x9aa0a3);(void)rib;}
        }
        for(double side:{-1.,1.})box(lot,{side*1.5,2.38,0},{.04,.55,2.4},c);   // gable ends
        box(lot,{.2,.95,1.23},{1.0,1.85,.05},0x4e3b2f);box(lot,{.58,1.0,1.27},{.06,.12,.04},0xb3a47a);
        box(lot,{-.95,1.45,1.23},{.5,.4,.05},0x34424a);
        box(lot,{0,.04,1.7},{1.1,.08,1.0},0xa49d90);                 // a slab at the door
        finished[variant%3]=lot.flattenedClone;
    }
    auto built=[finished[variant%3] clone];built.position=xyz(site);built.eulerAngles=xyz({0,yaw,0});
    [parent addChildNode:built];
}

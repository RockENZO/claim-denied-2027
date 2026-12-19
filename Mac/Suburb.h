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
        auto built=[same clone];built.position=xyz(site);built.eulerAngles=xyz({0,yaw,0});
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
    auto built=[finished[variant%4] clone];
    built.position=xyz(site);built.eulerAngles=xyz({0,yaw,0});
    [parent addChildNode:built];
}
